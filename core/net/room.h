// The room before the game, for playing without any online service: the two texts that bring friends together, who is there, who is
// ready, the host's settings, and the start. Services with rooms of their own (YouGame) do not use it, they only give
// the hub a key and addresses. See docs/ONLINE.md.
#pragma once
#include <string>
#include <vector>
#include "card.h"
#include "hub.h"

namespace net {

struct RoomMember {                          // one PC
    bool here = false;
    std::string name;
    bool ready = false;
    uint32_t build = 0, rom = 0;             // rom: first 4 bytes of its SHA-1
    Micros heard = 0;
    std::vector<Address> addresses;
    int wish = 1;                            // how many players it wants to have
    int seats = 0;                           // how many it has: the host says so. 0 = not in the room
};

class Room {
public:
    explicit Room(Hub &hub) : hub_(hub) {}
    std::string name = "Player";
    bool ready = false;
    std::string settings;                    // text of the host, up to 900 bytes. For the others: what the host has
    uint32_t build = 0, rom = 0;

    int most = 2;                            // host: players in the room, all PCs together. More than 2 only in the minigames
    int wish = 1;                            // players on this PC, 1..3. The host gives them seats as long as there are some

    bool open_router = false;                // the own router lets everybody in (UPnP, PCP)

    // The host's invitation has the own addresses in it. place: which player it is for (1..3).
    void host_direct();
    std::string invitation(int place) const;
    bool join_invitation(const char *text);
    // The friend's answer, back to the host: most routers let nobody in whom their own PC has not called first.
    std::string answer() const;
    bool take_answer(const char *text);
    // The own addresses are known, the text can be copied. router_busy: UPnP or PCP is still being asked
    bool text_ready(Micros now, bool router_busy) const;
    bool friend_open() const { return friend_open_; }       // joining: the host can be reached without an answer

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
    // Players, not PCs. Player 1 is the host, then come the others on his PC, then those of the next place.
    int seats(int place) const { return member_[place].seats; }
    int seats_before(int place) const { int n = 0; for (int p = 0; p < place; p++) n += member_[p].seats; return n; }
    int seats_all() const { return seats_before(MAX_PLAYERS); }
    const RoomMember &member(int place) const { return member_[place]; }
    std::string error;                           // plain words, empty = fine
    std::vector<Address> own() const;
    const std::vector<Address> &home() const { own(); return home_; }    // of this PC, inside the home network

private:
    void begin(const uint8_t key[32], int place);
    void give_seats();
    Card own_card() const;
    Hub &hub_;
    bool open_ = false, started_ = false, friend_open_ = false;
    int place_ = -1, players_ = 0, seat_[MAX_PLAYERS] = {0, 1, 2, 3};
    uint8_t key_[32] = {}, short_[CARD_KEY] = {};      // key_ comes from short_, the secret in the invitation
    RoomMember member_[MAX_PLAYERS];
    Micros said_ = 0, opened_ = 0;
    mutable std::vector<Address> home_;          // of this PC, asked every 5 seconds: Windows takes some time for it
    mutable Micros home_at_ = 0;
};

// The hub with the numbers of the started PCs instead of places, for the session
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
