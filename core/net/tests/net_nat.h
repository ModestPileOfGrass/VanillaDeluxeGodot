// Home routers for tests, all in simulated time: who gets through to whom.
//   Full        one door per game, open for everybody
//   Address     the door opens for every PC that the game has sent something to
//   Port        ... only for exactly that program on that PC. Most home routers
//   Symmetric   a new door for every destination, and only for it
#pragma once
#include <map>
#include <utility>
#include "../udp.h"

namespace net {

enum class Nat { None, Full, Restricted, PortRestricted, Symmetric };

struct NatBox {
    Nat kind;
    uint8_t outside[4];
    uint16_t next = 40000;
    int step = 7;                                              // symmetric: distance between two doors
    std::map<std::pair<std::string, std::string>, Address> door;    // (inside, destination or "") -> outside
    std::map<std::string, std::string> inside;                 // outside address -> inside address
    std::map<std::string, std::map<std::string, bool>> sent;   // door -> where something was sent to
    static std::string ip(const Address &a) { const std::string t = a.text(); return t.substr(0, t.rfind(':')); }
    Address out(const Address &from, const Address &to) {
        if (kind == Nat::None) return from;
        const auto key = std::make_pair(from.text(), kind == Nat::Symmetric ? to.text() : std::string());
        auto it = door.find(key);
        if (it == door.end()) {
            Address a;
            a.ip[10] = a.ip[11] = 0xff;
            memcpy(a.ip + 12, outside, 4);
            a.port = next;
            next = (uint16_t) (next + step);
            it = door.emplace(key, a).first;
            inside[a.text()] = from.text();
        }
        sent[it->second.text()][to.text()] = true;
        sent[it->second.text()][ip(to)] = true;
        return it->second;
    }
    bool in(const Address &from, const Address &to, Address *home) {
        if (kind == Nat::None) { *home = to; return true; }
        auto it = inside.find(to.text());
        if (it == inside.end()) return false;
        if (kind == Nat::Restricted && !sent[to.text()].count(ip(from))) return false;
        if ((kind == Nat::PortRestricted || kind == Nat::Symmetric) && !sent[to.text()].count(from.text())) return false;
        return Address::parse(it->second.c_str(), home);
    }
};

}  // namespace net
