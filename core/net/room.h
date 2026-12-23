// The room before the game, for playing without any online service: a code or an invitation text, who is there, who is
// ready, the host's settings, and the start. Services with rooms of their own (YouGame) do not use it, they only give
// the hub a key and addresses. See docs/ONLINE.md.
#pragma once
#include <string>
#include <vector>
#include "hub.h"

namespace net {

struct RoomMember {
    bool here = false;
    std::string name;
    bool ready = false;
    uint32_t build = 0, rom = 0;             // rom: first 4 bytes of its SHA-1
    Micros heard = 0;
    std::vector<Address> addresses;
};

class Room {
public:
    explicit Room(Hub &hub) : hub_(hub) {}
    std::string name = "Player";
    bool ready = false;
    std::string settings;                    // text of the host, up to 900 bytes. For the others: what the host has
    uint32_t build = 0, rom = 0;

    // With a meeting server: a short code. server: found by the caller.
    bool host_code(const Address &server, char code[16]);
    bool join_code(const Address &server, const char *code);
    // With a mailbox (tools/mailbox, a small web service): the scripts carry the cards. host_mail makes a short code;
    // invitations use the mailbox by themselves when there is one.
    bool host_mail(char code[16]);
    bool join_mail(const char *code);
    std::string mail_tag() const;                // name of the box, tells nothing about the players. "" = no room
    std::string mail_card();                     // the own card, sealed. New when an address was found
    void mail_place(int place);                  // given by the mailbox to the one who joined with a code
    bool mail_take(int place, const char *card);

    // Without any server: an invitation with the own addresses. place: which player it is for (1..3).
    void host_direct();
    std::string invitation(int place) const;     // give it to the friend. Changes while addresses are still being found
    bool join_invitation(const char *text);
    std::string answer() const;                  // only when the invitation alone does not connect: back to the host
    bool take_answer(const char *text);

    void start();                                // host: everybody who is here plays
    void leave(Micros now);
    void tick(Micros now);

    bool open() const { return open_; }
    int place() const { return place_; }         // -1 = not known yet
    bool started() const { return started_; }
    // Of the started game: how many play, the own seat, and which place of the room has a seat. Places may have holes,
    // for example when somebody left again; seats 0..players - 1 never do.
    int players() const { return players_; }
    int seat() const { for (int s = 0; s < players_; s++) if (seat_[s] == place_) return s; return -1; }
    int place_of(int seat) const { return seat_[seat]; }
    const RoomMember &member(int place) const { return member_[place]; }
    std::string error;                           // plain words, empty = fine
    std::vector<Address> own() const;

private:
    void begin(const uint8_t key[32], int place);
    void make_card();
    bool read_card(int place, const std::vector<uint8_t> &sealed);
    std::vector<uint8_t> sealed_card() const;
    Hub &hub_;
    bool open_ = false, started_ = false, with_server_ = false;
    int place_ = -1, players_ = 0, seat_[MAX_PLAYERS] = {0, 1, 2, 3};
    uint8_t key_[32] = {}, short_[16] = {};      // key_ comes from short_ (invitation) or from the code
    RoomMember member_[MAX_PLAYERS];
    Micros said_ = 0, card_at_ = 0, opened_ = 0;
    size_t card_known_ = 99;
    char box_[5] = {};                           // mailbox: the first letters of the code, "" = an invitation
    std::string mail_card_;
    std::vector<Address> mail_of_;
    mutable std::vector<Address> home_;          // of this PC, asked every 5 seconds: Windows takes some time for it
    mutable Micros home_at_ = 0;
};

// The hub with seats instead of places, for the session
class Seats : public Transport {
public:
    Seats(Hub &hub, const Room &room) : hub_(hub), room_(room) {}
    void tick(Micros now) override { hub_.tick(now); }
    bool up(int seat) override { return hub_.up(room_.place_of(seat)); }
    void send(int seat, const uint8_t *data, int size, Micros now) override { hub_.send(room_.place_of(seat), data, size, now); }
    int receive(int *seat, uint8_t *out, int room, Micros *arrived) override {
        while (const int n = hub_.receive(seat, out, room, arrived))
            for (int s = 0; s < room_.players(); s++)
                if (room_.place_of(s) == *seat) { *seat = s; return n; }
        return 0;
    }

private:
    Hub &hub_;
    const Room &room_;
};

}  // namespace net
