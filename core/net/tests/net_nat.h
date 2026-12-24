// Home routers for tests: who gets through to whom.
//   Full        one door per game, open for everybody
//   Restricted  the door opens for every PC that the game has sent something to
//   Port        ... only for exactly that program on that PC. Most home routers
//   Symmetric   a new door for every destination, and only for it
#pragma once
#include <unordered_map>
#include "../udp.h"

namespace net {

enum class Nat { None, Full, Restricted, PortRestricted, Symmetric };
enum class Ports { Step, Random, Block, Keep };  // which port a new door gets: the next one, any, any of a block of 2048, the one inside

struct NatBox {
    Nat kind = Nat::None;
    uint8_t outside[4] = {};
    Ports ports = Ports::Step;
    int step = 7;
    uint16_t next = 40000;
    double others = 0;                           // chance that another program in the house has just taken a port, too
    Micros forget = 30000000;                    // an unused door closes after this time
    size_t most = 4096;                          // doors, as in a small router
    Random random{1};
    uint16_t forwarded = 0;                      // by hand: this outside port leads to forward_to
    Address forward_to;
    size_t made = 0;

    static uint64_t hash(const Address &a) { uint64_t h = 1469598103934665603ull; for (uint8_t b : a.ip) h = (h ^ b) * 1099511628211ull; return (h ^ a.port) * 1099511628211ull; }
    static uint64_t host(Address a) { a.port = 0; return hash(a); }
    struct Door { Address inside, outside; Micros used; std::unordered_map<uint64_t, Micros> sent; };
    std::unordered_map<uint64_t, uint16_t> of;   // inside, or inside + destination -> outside port
    std::unordered_map<uint16_t, Door> door;

    Address at(uint16_t port) const {
        Address a;
        a.ip[10] = a.ip[11] = 0xff;
        memcpy(a.ip + 12, outside, 4);
        a.port = port;
        return a;
    }
    uint16_t fresh(uint16_t inside) {
        if (ports == Ports::Keep && !door.count(inside) && inside != forwarded) return inside;
        for (;;) {
            if (ports == Ports::Random || ports == Ports::Keep) next = (uint16_t) (1024 + random.below(64512));
            else if (ports == Ports::Block) next = (uint16_t) (30720 + random.below(2048));
            else next = (uint16_t) (next + step * (random.unit() < others ? 2 : 1));
            if (next >= 1024 && !door.count(next) && next != forwarded) return next;
            if (ports == Ports::Step && next < 1024) next = 1024;
        }
    }
    bool out(const Address &from, const Address &to, Micros now, Address *seen) {
        if (kind == Nat::None) { *seen = from; return true; }
        const uint64_t key = hash(from) ^ (kind == Nat::Symmetric ? hash(to) * 31 : 0);
        // The router keeps an answer to somebody who came in through the forwarded port on that port
        if (forwarded && from == forward_to && came.count(hash(to))) { *seen = at(forwarded); return true; }
        auto it = of.find(key);
        if (it != of.end() && now - door[it->second].used > forget) door.erase(it->second), of.erase(it), it = of.end();
        if (it == of.end()) {
            if (door.size() >= most) {
                for (auto d = door.begin(); d != door.end();) d = now - d->second.used > forget ? door.erase(d) : std::next(d);
                if (door.size() >= most) return false;
            }
            Door d;
            d.inside = from;
            d.outside = at(fresh(from.port));
            made++;
            it = of.emplace(key, d.outside.port).first;
            door.emplace(d.outside.port, d);
        }
        Door &d = door[it->second];
        d.used = now;
        d.sent[hash(to)] = now;
        d.sent[host(to)] = now;
        *seen = d.outside;
        return true;
    }
    std::unordered_map<uint64_t, bool> came;
    bool in(const Address &from, const Address &to, Micros now, Address *home) {
        if (kind == Nat::None) { *home = to; return true; }
        if (forwarded && to.port == forwarded) { came[hash(from)] = true; *home = forward_to; return true; }
        auto it = door.find(to.port);
        if (it == door.end() || now - it->second.used > forget) return false;
        Door &d = it->second;
        if (kind != Nat::Full) {
            auto s = d.sent.find(kind == Nat::Restricted ? host(from) : hash(from));
            if (s == d.sent.end() || now - s->second > forget) return false;
            s->second = now;
        }
        d.used = now;
        *home = d.inside;
        return true;
    }
};

// What a STUN server answers to the request d: the address that it sees
inline std::vector<uint8_t> stun_says(const uint8_t *d, const Address &seen) {
    std::vector<uint8_t> a(32);
    const uint8_t head[8] = {1, 1, 0, 12, 0x21, 0x12, 0xa4, 0x42}, body[6] = {0, 0x20, 0, 8, 0, 1};
    memcpy(a.data(), head, 8);
    memcpy(&a[8], d + 8, 12);
    memcpy(&a[20], body, 6);
    a[26] = (uint8_t) (seen.port >> 8 ^ 0x21), a[27] = (uint8_t) (seen.port ^ 0x12);
    for (int i = 0; i < 4; i++) a[28 + (size_t) i] = seen.ip[12 + i] ^ head[4 + i];
    return a;
}

}  // namespace net
