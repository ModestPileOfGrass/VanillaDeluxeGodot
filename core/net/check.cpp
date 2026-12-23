// See check.h
#include "check.h"

namespace net {

Check check_connection(const Hub &hub, const Upnp &router, Micros since, Micros now) {
    Check c;
    const double s = (now - since) / 1e6;
    int asked = 0, answered = 0;
    bool same = true, open_here = false, v6 = false;
    uint16_t port = 0;
    const std::vector<Address> home = Udp::own(hub.port());
    for (auto &a : home) v6 |= !a.v4() && !a.home();
    for (auto &o : hub.outside()) {
        asked++;
        if (!o.seen.port) continue;
        answered++;
        if (!o.seen.v4()) continue;
        if (port && port != o.seen.port) same = false;
        port = o.seen.port;
        for (auto &a : home) open_here |= a == o.seen;       // no router in between
    }
    const Upnp::State r = router.state();
    c.done = s > 9 || (r != Upnp::Working && (answered == asked || s > 4));
    if (!c.done) return c;
    const std::string six = v6 ? " Your line also has IPv6, which helps when your friend has it, too." : "";
    if (!asked) {
        c.verdict = "";
        c.text = "No test server is set in this version.";
    } else if (!answered) {
        c.verdict = "blocked";
        c.text = "Nothing comes back from the internet. A firewall blocks the game, or this PC is offline. Allow Vanilla Deluxe in the firewall and test again.";
    } else if (open_here || (r == Upnp::Open && !router.behind_another())) {
        c.verdict = "good";
        c.text = "Very good. Friends can reach you directly." + six;
    } else if (!same) {
        c.verdict = "hard";
        c.text = "Difficult. Your router opens another door for every friend. It works when your friend's test says very good. You can also switch on UPnP in your router and test again." + six;
    } else {
        c.verdict = "likely";
        c.text = std::string("Good. A direct connection will probably work.") + (answered < 2 ? " Only one test server answered, so this is less sure." : "") + six;
    }
    return c;
}

}  // namespace net
