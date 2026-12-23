// Asks the own router to let packets for one UDP port through (UPnP IGD). Many home routers do it by themselves. In the
// background: nothing waits for it. The opening is taken back by close().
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
    bool behind_another() const;        // that address is not a public one: a second router or the provider is in between

    // For tests: where to look for the router instead of the whole home network
    static Address search_at;

private:
    struct Job;
    Job *job_ = nullptr;
};

}  // namespace net
