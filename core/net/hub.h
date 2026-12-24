// Finds a way to every other player and keeps it: own network, IPv6, or through both routers (hole punching).
// Only from PC to PC: there is no server in between, and none is needed. Difficult routers: ports.cpp.
//
// All addresses of a player are tried at the same time and the fastest that works is used. The others stay warm, so when
// one breaks in the middle of a game (Wi-Fi to cable, a router that forgets) the next one takes over without a pause.
// An address is only a place to send to: who is there is proven by the room key (secure.h).
#pragma once
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include "badnet.h"
#include "secure.h"
#include "session.h"
#include "udp.h"

namespace net {

// What a router does with the port of this PC. Easy: the same outside port for every friend. Hard: a new one for each friend.
// Steps: hard, too, but the new ports go up (or down) in equal steps, so the next ones can be calculated.
enum class RouterKind : uint8_t { Unknown, Easy, Hard, Steps };
struct RouterInfo {
    RouterKind kind = RouterKind::Unknown;
    int8_t step = 0;                  // Steps: distance between two ports
    uint16_t base = 0;                // Steps: the newest port when this was found out
};

struct HubPeer {
    struct Way {
        Address to;
        int door = 0;                 // from which socket: 0 = the main one, others see Hub::Door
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
    std::string way_now, way_said;    // the kind of way in use, and the last one that was noted
    Micros way_since = 0;
    // A friend behind a difficult router (or this PC): many ports at once, see Hub::many_ports
    RouterInfo router;                // of the friend, from the invitation or the answer
    Micros many = 0, swept = 0, opened = 0, lost = 0;
    uint32_t sweep = 0;
    int measure = -1, round = 0;
    bool laid = false;
};

// Tests: a made-up internet instead of the socket
struct Wire {
    virtual ~Wire() {}
    virtual void send(int door, const Address &to, const uint8_t *data, int size) = 0;
    virtual int receive(int *door, Address *from, uint8_t *out, int room) = 0;    // 0 = nothing there
};

class Hub : public Transport {
public:
    Wire *wire = nullptr;
    bool open(uint16_t port) { return udp_.open(port); }
    void close() { doors_.clear(); udp_.close(); }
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
    struct Outside { Address server, seen; uint8_t id[12]; Micros asked = 0; int times = 0; int door = 0; };
    const std::vector<Outside> &outside() const { return stun_; }
    // What happened while connecting, in words that may be shown to anybody: no address of a player is in it.
    std::vector<std::string> notes;
    // The own router, found out with the STUN answers. known: the test is finished, the invitation can be written.
    const RouterInfo &router() const { return router_; }
    bool router_known(Micros now) const;
    void peer_router(int place, const RouterInfo &r);        // what the friend's text says about its router
    const RouterInfo &peer_router(int place) const { return peer_[place].router; }
    // Two routers with ports in steps: this side opens its doors first, the text for the friend has to wait for it
    bool doors_laid(int place) const { const HubPeer &p = peer_[place]; return !lays(place) || p.laid; }
    int doors() const { return (int) doors_.size(); }        // for tests and reports
    int tried() const { return tried_; }                     // ports of the friend's router that were tried

    // Transport
    void tick(Micros now) override;
    bool up(int peer) override { return peer_[peer].on && peer_[peer].secure.ready() && peer_[peer].best >= 0; }
    void send(int peer, const uint8_t *data, int size, Micros now) override { send_kind(peer, 1, data, size, now); }
    int receive(int *peer, uint8_t *out, int room, Micros *arrived) override { return take(1, peer, out, room, arrived); }
    // A second, slower kind of packet for the room before the game starts (room.h)
    void send_room(int peer, const uint8_t *data, int size, Micros now) { send_kind(peer, 2, data, size, now); }
    int receive_room(int *peer, uint8_t *out, int room, Micros *arrived) { return take(2, peer, out, room, arrived); }

    std::string way(int peer) const;                         // "direct 1.2.3.4:5" or "", for reports
    int refused() const;
    BadNet bad;                                              // tests: everything that goes out passes through here

private:
    struct In { int kind, peer; Micros at; std::vector<uint8_t> data; };
    void send_kind(int peer, uint8_t kind, const uint8_t *data, int size, Micros now);
    int take(int kind, int *peer, uint8_t *out, int room, Micros *arrived);
    void raw(int door, const Address &to, const uint8_t *data, int size, Micros now);
    void arrived(int door, const Address &from, const uint8_t *data, int size, Micros now);
    void stun_answer(int door, const Address &from, const uint8_t *data, int size);
    int way_of(HubPeer &p, int door, const Address &a, Micros now);
    // More sockets than one, for difficult routers. Each has a port of its own on the router's other side.
    struct Door { int id; int peer; Address to; Micros at, sent; std::unique_ptr<Udp> udp; };
    int open_door(int peer, const Address &to, Micros now);
    void close_doors(int peer, Micros now);                  // all but those that found a way
    void hello(int peer, int door, const Address &to, Micros now);
    void find_router(Micros now);
    void many_ports(int peer, Micros now);
    void steps(int peer, const Address &to, Micros now);
    bool lays(int place) const { return own_ > 0 && place == 0 && router_.kind == RouterKind::Steps && peer_[0].router.kind == RouterKind::Steps; }
    int measure(Micros now);                                 // asks for the outside port of a new socket. Its number in measured_
    std::vector<Address> outside_of(const HubPeer &p) const; // one address of each of the friend's routers
    void choose(HubPeer &p, Micros now);
    void probe(int peer, HubPeer::Way &w, uint8_t kind, uint32_t stamp, Micros now);

    Udp udp_;
    uint8_t key_[32] = {};
    int own_ = 0;
    HubPeer peer_[MAX_PLAYERS];
    std::deque<In> in_;
    void note(const char *format, ...);
    void out(int door, const Address &to, const uint8_t *data, int size);
    std::vector<Address> seen_;
    std::vector<std::pair<int, Address>> bad_to_;
    std::vector<Outside> stun_;
    std::deque<Door> doors_;
    int next_door_ = 1, turn_ = 0, tried_ = 0;
    RouterInfo router_;
    std::vector<Outside> measured_;                          // sockets that only ask for their outside port
    std::vector<int> steps_;                                 // the three of them that show what the router does
    Micros first_ask_ = 0, steps_at_ = 0;
    bool router_done_ = false;
};

}  // namespace net
