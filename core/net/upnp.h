// Asks the own router to let packets for one UDP port through: PCP and NAT-PMP (RFC 6887, 6886), or UPnP IGD. Many home routers
// do it by themselves. PCP also opens the firewall for IPv6. Behind two routers the second one is asked, too. In the background:
// nothing waits for it. It is renewed as long as the game is open and taken back by close().
#pragma once
#include <string>
#include "udp.h"

namespace net {

class Upnp {
public:
    enum State { Off, Working, Open, Failed };
    ~Upnp() { close(); }
    void open(uint16_t port);
    void close();                       // waits up to a few seconds when an opening has to be taken back
    State state() const;
    std::string why() const;            // Failed: plain words
    Address outside() const;            // Open: the router's own address on its other side, with the port
    bool behind_another() const;        // that address is not a public one: a router that cannot be asked, or the provider, is in between
    std::string how() const;            // "PCP", "NAT-PMP", "UPnP", and what else was opened

    // For tests: where to look for the router instead of the whole home network
    static Address search_at, ask_at;   // UPnP, PCP
    static int renew_seconds;           // 0 = half of the time that the router gave

private:
    struct Job;
    Job *job_ = nullptr;
};

}  // namespace net
