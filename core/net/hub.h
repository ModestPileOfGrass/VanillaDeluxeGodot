// Finds a way to every other player and keeps it: own network, IPv6, through both routers (hole punching), or a relay.
//
// All addresses of a player are tried at the same time and the fastest that works is used. The others stay warm, so when
// one breaks in the middle of a game (Wi-Fi to cable, a router that forgets) the next one takes over without a pause.
// An address is only a place to send to: who is there is proven by the room key (secure.h).
#pragma once
#include <deque>
#include <mutex>
#include <string>
#include "badnet.h"
#include "secure.h"
#include "session.h"
#include "udp.h"

namespace net {

enum : uint8_t {                      // second byte of a packet to or from the meeting server (relay/relay.cpp)
    RELAY_JOIN = 1, RELAY_COOKIE, RELAY_WELCOME, RELAY_CARD, RELAY_MEMBER, RELAY_TO, RELAY_FROM, RELAY_NO,
};

struct HubPeer {
    struct Way {
        Address to;
        bool relay = false;
        Micros heard = 0, asked = 0;
        double rtt = 0;               // microseconds, 0 = unknown
    };
    bool on = false;
    Secure secure;
    std::vector<Address> tries;
    std::vector<Way> ways;
    int best = -1;
    Micros first = 0, last_hello = 0, last_near = 0;
    bool told = false;                // the first connection was noted
};

// Tests: a made-up internet instead of the socket
struct Wire {
    virtual ~Wire() {}
    virtual void send(const Address &to, const uint8_t *data, int size) = 0;
    virtual int receive(Address *from, uint8_t *out, int room) = 0;    // 0 = nothing there
};

class Hub : public Transport {
public:
    Wire *wire = nullptr;
    bool open(uint16_t port) { return udp_.open(port); }
    void close() { udp_.close(); }
    uint16_t port() const { return udp_.port(); }
    bool wait(int ms) { return udp_.wait(ms); }

    void room(const uint8_t key[32], int own_place);         // forgets all players
    void add_player(int place);
    void remove_player(int place);
    void add_address(int place, const Address &a);
    // Asks a public STUN server how this PC looks from outside. The answer shows up in seen().
    void ask_outside(const Address &server);
    const std::vector<Address> &seen() const { return seen_; }
    void add_outside(const Address &a);                      // known from somewhere else, for example the router (upnp.h)
    // What the STUN servers said, for the connection test. seen.port 0 = no answer (yet)
    struct Outside { Address server, seen; uint8_t id[12]; Micros asked = 0; int times = 0; };
    const std::vector<Outside> &outside() const { return stun_; }
    // What happened while connecting, in words that may be shown to anybody: no address of a player is in it.
    std::vector<std::string> notes;
    // A meeting server: exchanges cards and passes packets on when there is no direct way.
    void relay(const Address &server, const uint8_t tag[8], bool create);
    void relay_only(bool on) { relay_only_ = on; }           // never shows the own address to other players
    bool relay_only() const { return relay_only_; }
    void card(const uint8_t *data, int size) { card_.assign(data, data + size); }
    struct Member { int place; std::vector<uint8_t> card; };
    std::vector<Member> members;                             // cards of the others, as they came (still sealed)
    int place_given = -1;                                    // by the meeting server
    std::string relay_error;

    // Transport
    void tick(Micros now) override;
    bool up(int peer) override { return peer_[peer].on && peer_[peer].secure.ready() && peer_[peer].best >= 0; }
    void send(int peer, const uint8_t *data, int size, Micros now) override { send_kind(peer, 1, data, size, now); }
    int receive(int *peer, uint8_t *out, int room, Micros *arrived) override { return take(1, peer, out, room, arrived); }
    // A second, slower kind of packet for the room before the game starts (room.h)
    void send_room(int peer, const uint8_t *data, int size, Micros now) { send_kind(peer, 2, data, size, now); }
    int receive_room(int *peer, uint8_t *out, int room, Micros *arrived) { return take(2, peer, out, room, arrived); }

    std::string way(int peer) const;                         // "direct 1.2.3.4:5", "relay", "" for reports
    bool relayed(int peer) const { const HubPeer &p = peer_[peer]; return p.best >= 0 && p.ways[(size_t) p.best].relay; }
    int refused() const;
    BadNet bad;                                              // tests: everything that goes out passes through here

private:
    struct In { int kind, peer; Micros at; std::vector<uint8_t> data; };
    void send_kind(int peer, uint8_t kind, const uint8_t *data, int size, Micros now);
    int take(int kind, int *peer, uint8_t *out, int room, Micros *arrived);
    void raw(const Address &to, const uint8_t *data, int size, Micros now);
    void to_way(int peer, const HubPeer::Way &w, const uint8_t *data, int size, Micros now);
    void arrived(const Address &from, const uint8_t *data, int size, Micros now, int relay_place);
    void from_relay(const uint8_t *data, int size, Micros now);
    int way_of(HubPeer &p, const Address &a, bool relay);
    void choose(HubPeer &p, Micros now);
    void probe(int peer, HubPeer::Way &w, uint8_t kind, uint32_t stamp, Micros now);

    Udp udp_;
    uint8_t key_[32] = {};
    int own_ = 0;
    HubPeer peer_[MAX_PLAYERS];
    std::deque<In> in_;
    void note(const char *format, ...);
    void out(const Address &to, const uint8_t *data, int size) { if (wire) wire->send(to, data, size); else udp_.send(to, data, size); }
    std::vector<Address> seen_, bad_to_;
    std::vector<Outside> stun_;
    Address relay_;
    bool has_relay_ = false, relay_create_ = false, relay_only_ = false, joined_ = false;
    uint8_t tag_[8] = {}, member_[8] = {}, cookie_[8] = {};
    std::vector<uint8_t> card_;
    Micros relay_sent_ = 0;
};

}  // namespace net
