// One UDP socket for IPv4 and IPv6. Never waits.
#pragma once
#include <string>
#include <vector>
#include "net_types.h"

namespace net {

struct Address {
    uint8_t ip[16] = {};       // IPv4 as ::ffff:a.b.c.d
    uint16_t port = 0;
    uint32_t zone = 0;         // only for the own router's IPv6 address: which network adapter
    bool operator==(const Address &o) const { return port == o.port && !memcmp(ip, o.ip, 16); }
    bool v4() const { static const uint8_t p[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff}; return !memcmp(ip, p, 12); }
    bool ok() const;           // an address that a packet may be sent to: no broadcast, no multicast, not empty
    bool home() const;         // only valid inside a home network
    std::string text() const;  // "1.2.3.4:5" or "[2001:db8::1]:5"
    static bool parse(const char *text, Address *out);                 // numbers only, no name lookup
    static bool find(const char *host, uint16_t port, bool v6, Address *out);  // with name lookup: may take seconds
};

class Udp {
public:
    ~Udp() { close(); }
    bool open(uint16_t port, bool only_v4 = false, int memory = 1 << 20);   // 0 = any
    void close();
    bool is_open() const { return socket_ != -1; }
    uint16_t port() const { return port_; }
    bool send(const Address &to, const void *data, int size);
    bool send_any(const Address &to, const void *data, int size);  // also to a group of the home network (upnp.cpp)
    int receive(Address *from, void *out, int room);   // 0 = nothing there
    bool wait(int ms);                 // until something can be received
    // Tests: every packet goes to this address instead, with the real one in front (tests/net_lab.cpp, made-up routers)
    static Address lab;
    static std::vector<Address> own(uint16_t port);    // addresses of this PC in its own network, the one in use first
    static bool router(bool v6, Address *router, Address *own);        // the own router, and this PC's address towards it

private:
    intptr_t socket_ = -1;
    bool v6_ = false;
    uint16_t port_ = 0;
};

Micros now_us();                       // the clock of this PC

}  // namespace net
