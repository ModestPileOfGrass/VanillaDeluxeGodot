// Difficult routers: those that give this PC another outside port for every friend, so nobody can know it beforehand.
// Two PCs still find each other without help from a third one:
//
// One difficult router: its PC opens 256 sockets and sends from all of them to the friend's one address. The friend tries the
// 64512 ports of that router one after the other, about 300 per second. With 256 of them open, one of the first 1000 fits in
// 98 of 100 cases, one of the first 2000 practically always. The first answer wins, the other sockets are closed.
//
// Two difficult routers whose ports go up in equal steps: the guest opens 256 doors, each towards another future port of the
// host's router (8 steps apart). The host measures where its own router is now, and sends from its next ports to the door that
// waits for exactly them. Two difficult routers with random ports: no sensible way. The menu then says what can be changed.
#include <stdlib.h>
#include <algorithm>
#include "hub.h"

namespace net {

namespace {
enum { DOORS = 256, APART = 8, AHEAD = 4 };      // steps(): door j waits for the host's port number AHEAD + APART * j
const Micros SECOND = 1000000, LONGEST = 900 * SECOND;
bool hard(RouterKind k) { return k == RouterKind::Hard || k == RouterKind::Steps; }
int gcd(int a, int b) { return b ? gcd(b, a % b) : a; }
}  // namespace

int Hub::open_door(int peer, const Address &to, Micros now) {
    Door d;
    d.id = next_door_++;
    d.peer = peer;
    d.to = to;
    d.at = now;
    d.sent = 0;
    if (!wire) {
        d.udp = std::make_unique<Udp>();
        if (!d.udp->open(0, true, 1 << 16)) return 0;
    }
    doors_.push_back(std::move(d));
    return doors_.back().id;
}

void Hub::close_doors(int peer, Micros now) {
    for (size_t i = doors_.size(); i-- > 0;) {
        if (doors_[i].peer != peer) continue;
        bool used = false;
        if (peer >= 0) for (auto &w : peer_[peer].ways) used |= w.door == doors_[i].id && w.heard && now - w.heard < 5 * SECOND;
        if (!used) doors_.erase(doors_.begin() + (long) i);
    }
    if (peer < 0) return;
    HubPeer &p = peer_[peer];
    for (size_t i = p.ways.size(); i-- > 0;) {               // ways of sockets that are closed now
        bool there = !p.ways[i].door || (int) i == p.best;
        for (auto &d : doors_) there |= d.id == p.ways[i].door;
        if (there) continue;
        p.ways.erase(p.ways.begin() + (long) i);
        if (p.best > (int) i) p.best--;
    }
    p.many = p.swept = p.opened = 0;
    p.measure = -1;
    p.round = 0;
}

void Hub::peer_router(int place, const RouterInfo &r) {
    if (place < 0 || place >= MAX_PLAYERS || !peer_[place].on) return;
    HubPeer &p = peer_[place];
    if (p.router.kind == r.kind && p.router.step == r.step && p.router.base == r.base) return;
    p.router = r;
    close_doors(place, now_us());
    p.laid = false;
    p.sweep = 0;
}

std::vector<Address> Hub::outside_of(const HubPeer &p) const {
    std::vector<Address> out;
    for (auto &a : p.tries) {
        if (!a.v4() || a.home()) continue;
        bool known = false;
        for (auto &o : out) known |= !memcmp(o.ip, a.ip, 16);
        if (!known) out.push_back(a);
    }
    return out;
}

// ---------------------------------------------------------------- what kind of router is it?
bool Hub::router_known(Micros now) const { return router_done_ || stun_.empty() || (first_ask_ && now - first_ask_ > 10 * SECOND); }

int Hub::measure(Micros now) {
    const Outside *server = nullptr;
    for (auto &o : stun_) if (!server && o.seen.port && o.seen.v4()) server = &o;
    if (!server) return -1;
    Outside o;
    o.server = server->server;
    random_bytes(o.id, 12);
    o.door = open_door(-1, o.server, now);
    if (!o.door) return -1;
    measured_.push_back(o);
    return (int) measured_.size() - 1;
}

void Hub::find_router(Micros now) {
    if (router_done_ || stun_.empty()) return;
    int n = 0, asked = 0;
    bool same = true;
    Address first;
    for (auto &o : stun_) {
        asked += o.server.v4();
        if (!o.seen.port || !o.seen.v4()) continue;
        if (n++) same = same && o.seen == first;
        else first = o.seen;
    }
    if (n >= 2 && same && n == asked) router_.kind = RouterKind::Easy, router_done_ = true;
    if (n >= 2 && !same) {
        // Three new sockets, one after the other: do the ports go up in steps?
        if (steps_.empty() || (steps_.size() < 3 && measured_[(size_t) steps_.back()].seen.port)) {
            if (steps_.empty()) steps_at_ = now;
            const int m = measure(now);
            if (m >= 0) steps_.push_back(m);
        }
        const bool all = steps_.size() == 3 && measured_[(size_t) steps_[2]].seen.port;
        if (!all && now - steps_at_ < 4 * SECOND) return;
        router_.kind = RouterKind::Hard;
        if (all) {
            const Address &a = measured_[(size_t) steps_[0]].seen, &b = measured_[(size_t) steps_[1]].seen, &c = measured_[(size_t) steps_[2]].seen;
            const int x = b.port - a.port, y = c.port - b.port;
            if (!memcmp(a.ip, b.ip, 16) && !memcmp(b.ip, c.ip, 16) && x && y && (x > 0) == (y > 0) && abs(x) <= 100 && abs(y) <= 100) {
                router_.kind = RouterKind::Steps;
                router_.step = (int8_t) (x > 0 ? gcd(x, y) : -gcd(-x, -y));
                router_.base = c.port;
            }
        }
        close_doors(-1, now);
        router_done_ = true;
    }
    if (!router_done_ && n && now - first_ask_ > 5 * SECOND) {          // a server that does not answer
        if (n >= 2) router_.kind = RouterKind::Easy;
        router_done_ = true;
    }
    if (router_done_)
        note("own router: %s", router_.kind == RouterKind::Easy ? "the same port for every friend" : router_.kind == RouterKind::Steps ? "another port for every friend, in steps"
                             : router_.kind == RouterKind::Hard ? "another port for every friend" : "not known, only one server answered");
}

// ---------------------------------------------------------------- many ports at once
void Hub::many_ports(int k, Micros now) {
    HubPeer &p = peer_[k];
    std::vector<Address> to = outside_of(p);
    if (to.empty() || !router_known(now)) return;
    const bool me = hard(router_.kind), other = hard(p.router.kind);
    // Connected before, and nothing gets through any more: one of the routers was started again and uses another port now. Its owner
    // may not know, so both PCs do both. It takes a few seconds, the game waits 30.
    const bool again = p.told;
    std::vector<int> from = {0};
    if (again && p.best >= 0) {                             // from and to where it worked last. The other PC may have used another of these ways
        const Micros last = p.ways[(size_t) p.best].heard;
        to.clear();
        from.clear();
        for (auto &w : p.ways) {
            if (!w.heard || last - w.heard > 2 * SECOND || !w.to.v4() || w.to.home() || to.size() >= 4) continue;
            if (std::find(to.begin(), to.end(), w.to) == to.end()) to.push_back(w.to);
            if (std::find(from.begin(), from.end(), w.door) == from.end()) from.push_back(w.door);
        }
        if (to.empty()) return;
    }
    const bool unsure = again || router_.kind == RouterKind::Unknown || p.router.kind == RouterKind::Unknown;
    if (!me && !other && !unsure) return;                   // two easy ones: knocking is enough
    if (!p.many) p.many = now, p.sweep = 0;
    const Micros since = now - p.many;
    if (since < (unsure && !again ? 3 * SECOND : 300000) || since > LONGEST) return;
    if (me && other && !again) {
        if (router_.kind == RouterKind::Steps && p.router.kind == RouterKind::Steps) steps(k, to[0], now);
        return;
    }
    int own = 0;
    if (!other || again) {                                  // this PC opens many sockets, or a few when nothing is known
        for (auto &d : doors_) own += d.peer == k;
        const int want = !me && !again ? 64 : since < 6 * SECOND ? DOORS : 2 * DOORS;
        if (own < want && now - p.opened > 20000) {
            p.opened = now;
            for (int i = 0; i < 16 && own < want; i++, own++) if (!open_door(k, to[(size_t) own % to.size()], now)) break;
        }
        const Micros pause = since < 20 * SECOND ? 1500000 : 8 * SECOND;
        int some = 0;
        for (auto &d : doors_)
            if (d.peer == k && now - d.sent > pause && ++some <= 16) d.sent = now, hello(k, d.id, d.to, now);
    }
    if (!me || again) {                                     // this PC tries the friend's ports
        const double rate = since < 10 * SECOND ? 300 : 64; // then only as many as keep about 2000 openings in the own router
        if (!p.swept) p.swept = now;
        int n = (int) ((double) (now - p.swept) / 1e6 * rate);
        if (n < 1) return;
        p.swept += (Micros) (n / rate * 1e6);
        for (n = std::min(n, 20); n > 0; n--) {
            const uint32_t i = p.sweep++;
            Address a = to[i / 2 / from.size() % to.size()];
            int port;
            if (i < 512 && (i & 1)) {                       // many routers stay near the last one: first those around the known ports
                const int by = (int) (i / 4) + 1;
                port = a.port + (i & 2 ? by : -by);
            } else port = 1024 + (int) (((uint64_t) (i < 512 ? i / 2 : i - 256) * 25717 + a.port) % 64512);
            if (port < 1024 || port > 65535) continue;
            a.port = (uint16_t) port;
            tried_++;
            hello(k, from[i / 2 % from.size()], a, now);
        }
    }
}

// Both routers count in steps, see the top of this file
void Hub::steps(int k, const Address &to, Micros now) {
    HubPeer &p = peer_[k];
    if (!lays(k) && !(own_ == 0 && k > 0)) return;
    int some = 0;
    const Micros again = lays(k) ? 8 * SECOND : 300000;
    for (auto &d : doors_) if (d.peer == k && d.at + 2 * SECOND + (lays(k) ? LONGEST : 0) > now && now - d.sent > again && ++some <= 32) d.sent = now, hello(k, d.id, d.to, now);
    if (p.laid || p.round > 7) return;
    if (p.measure < 0) {
        if (p.round && now - p.opened < 1500000) return;
        const int round = p.round;
        const Micros many = p.many;
        close_doors(k, now);                                // of the last round
        p.round = round;
        p.many = many;
        p.measure = measure(now);
        return;
    }
    const Address seen = measured_[(size_t) p.measure].seen;
    if (!seen.port) return;
    Address a = to;
    if (lays(k)) {
        for (int j = 0; j < DOORS; j++) {
            a.port = (uint16_t) (p.router.base + p.router.step * (AHEAD + APART * j));
            if (const int id = open_door(k, a, now)) hello(k, id, a, now), doors_.back().sent = now;
        }
        router_.base = seen.port;                           // travels to the host with the answer
        p.laid = true;
        return;
    }
    // Other programs in the friend's home may have taken a few ports in between: every block of 9 supposes one more
    int out_of = 0;
    for (int n = 0; n < 9 * 10; n++) {
        const int number = (uint16_t) ((seen.port - router_.base) * (router_.step < 0 ? -1 : 1)) / abs(router_.step) + n + 1;
        const int j = std::max(0, (number - AHEAD + APART / 2) / APART);
        out_of += j >= DOORS;
        a.port = (uint16_t) (p.router.base + p.router.step * (1 + j + n / 9));
        if (const int id = open_door(k, a, now)) tried_++, hello(k, id, a, now), doors_.back().sent = now;
    }
    if (out_of) note("the own router has given away too many ports since the invitation was made");
    p.opened = now;
    p.measure = -1;
    p.round++;
}

}  // namespace net
