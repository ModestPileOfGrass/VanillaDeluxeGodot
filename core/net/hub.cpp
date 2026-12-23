// See hub.h
#include "hub.h"
#include <stdarg.h>
#include <stdio.h>
#include <algorithm>

namespace net {

namespace {
// How a way is called in the log: what it is, not where it leads
const char *kind_of(const Address &a) { return a.home() ? "home network" : a.v4() ? "internet, IPv4" : "internet, IPv6"; }
}

void Hub::note(const char *format, ...) {
    char t[240];
    va_list v;
    va_start(v, format);
    vsnprintf(t, sizeof t, format, v);
    va_end(v);
    if (notes.size() < 400) notes.push_back(t);
}

void Hub::add_outside(const Address &a) {
    if (a.ok() && !a.home() && seen_.size() < 6 && std::find(seen_.begin(), seen_.end(), a) == seen_.end()) seen_.push_back(a);
}

void Hub::room(const uint8_t key[32], int own_place) {
    memcpy(key_, key, 32);
    own_ = own_place;
    for (auto &p : peer_) p = HubPeer();
    in_.clear();
}
void Hub::add_player(int place) {
    if (place < 0 || place >= MAX_PLAYERS || place == own_ || peer_[place].on) return;
    peer_[place] = HubPeer();
    peer_[place].on = true;
    peer_[place].secure.begin(key_, own_, place);
}
void Hub::remove_player(int place) {
    if (place >= 0 && place < MAX_PLAYERS) peer_[place] = HubPeer();
}
void Hub::add_address(int place, const Address &a) {
    add_player(place);
    if (place < 0 || place >= MAX_PLAYERS || !peer_[place].on || !a.ok()) return;
    auto &t = peer_[place].tries;
    if (t.size() < 12 && std::find(t.begin(), t.end(), a) == t.end()) {
        t.push_back(a);
        note("player %d: address %d (%s)", place + 1, (int) t.size(), kind_of(a));
    }
}
void Hub::relay(const Address &server, const uint8_t tag[8], bool create) {
    relay_ = server;
    has_relay_ = true;
    relay_create_ = create;
    joined_ = false;
    memcpy(tag_, tag, 8);
    random_bytes(member_, 8);
    memset(cookie_, 0, 8);
    relay_sent_ = 0;
}
void Hub::ask_outside(const Address &server) {
    for (auto &o : stun_) if (o.server == server) return;
    if (stun_.size() >= 6) return;
    Outside o;
    o.server = server;
    random_bytes(o.id, 12);
    stun_.push_back(o);
}

// ---------------------------------------------------------------- sending
void Hub::raw(const Address &to, const uint8_t *data, int size, Micros now) {
    const BadNetSettings &b = bad.set;
    if (b.delay_ms <= 0 && b.jitter_ms <= 0 && b.loss <= 0 && b.burst <= 0 && b.break_every_s <= 0 && b.copies <= 0) {
        out(to, data, size);
        return;
    }
    size_t i = 0;
    while (i < bad_to_.size() && !(bad_to_[i] == to)) i++;
    if (i == bad_to_.size()) bad_to_.push_back(to);
    bad.put((int) i, data, size, now);
}

void Hub::to_way(int peer, const HubPeer::Way &w, const uint8_t *data, int size, Micros now) {
    if (!w.relay) return raw(w.to, data, size, now);
    uint8_t b[MAX_PACKET + 128];
    Writer o(b, sizeof b);
    o.u8(FIRST_RELAY);
    o.u8(RELAY_TO);
    o.raw(tag_, 8);
    o.u8((uint32_t) peer);
    o.raw(data, size);
    if (!o.bad) raw(relay_, b, o.at, now);
}

void Hub::send_kind(int peer, uint8_t kind, const uint8_t *data, int size, Micros now) {
    HubPeer &p = peer_[peer];
    if (!p.on || p.best < 0) return;
    uint8_t plain[MAX_PACKET + 1], out[MAX_PACKET + 64];
    if (size < 0 || size > MAX_PACKET) return;
    plain[0] = kind;
    memcpy(plain + 1, data, (size_t) size);
    const int n = p.secure.lock(out, sizeof out, plain, size + 1);
    if (!n) return;
    const HubPeer::Way &w = p.ways[(size_t) p.best];
    to_way(peer, w, out, n, now);
    // The way in use went quiet: try all of them at once. The other side takes the first copy.
    if (now - w.heard > 150000)
        for (size_t i = 0; i < p.ways.size(); i++)
            if ((int) i != p.best) to_way(peer, p.ways[i], out, n, now);
}

void Hub::probe(int peer, HubPeer::Way &w, uint8_t kind, uint32_t stamp, Micros now) {
    uint8_t plain[6], out[64];
    Writer o(plain, sizeof plain);
    o.u8(0);
    o.u8(kind);
    o.u32(stamp);
    const int n = peer_[peer].secure.lock(out, sizeof out, plain, o.at);
    if (n) to_way(peer, w, out, n, now);
}

// ---------------------------------------------------------------- ways
int Hub::way_of(HubPeer &p, const Address &a, bool relay) {
    for (size_t i = 0; i < p.ways.size(); i++)
        if (p.ways[i].relay == relay && (relay || p.ways[i].to == a)) return (int) i;
    if (p.ways.size() >= 16) return -1;
    HubPeer::Way w;
    w.to = a;
    w.relay = relay;
    p.ways.push_back(w);
    return (int) p.ways.size() - 1;
}

void Hub::choose(HubPeer &p, Micros now) {
    int best = -1;
    double best_cost = 1e18;
    for (size_t i = 0; i < p.ways.size(); i++) {
        const auto &w = p.ways[i];
        if (!w.heard) continue;
        double cost = (w.rtt > 0 ? w.rtt : 400000) + (w.relay ? 15000 : 0);
        const Micros quiet = now - w.heard;
        if (quiet > 700000) cost += 2e6 + (double) quiet;       // probes come every 250 ms
        if ((int) i == p.best) cost = cost * 0.85 - 3000;       // stay unless another one is clearly better
        if (cost < best_cost) best_cost = cost, best = (int) i;
    }
    if (p.best >= 0 && best >= 0 && best != p.best && p.told)
        note("another way: %s", p.ways[(size_t) best].relay ? "relay" : kind_of(p.ways[(size_t) best].to));
    p.best = best;
}

std::string Hub::way(int peer) const {
    const HubPeer &p = peer_[peer];
    if (p.best < 0) return "";
    const auto &w = p.ways[(size_t) p.best];
    return w.relay ? "relay" : "direct " + w.to.text();
}
int Hub::refused() const {
    int n = 0;
    for (auto &p : peer_) n += p.secure.refused;
    return n;
}

// ---------------------------------------------------------------- receiving
void Hub::arrived(const Address &from, const uint8_t *d, int size, Micros now, int relay_place) {
    if (size < 2) return;
    const bool relay = relay_place >= 0;
    if (d[0] == FIRST_HELLO && size == HELLO_SIZE) {
        const int place = d[2];
        if (place >= MAX_PLAYERS || !peer_[place].on || (relay && place != relay_place)) return;
        if (relay_only_ && !relay) return;
        HubPeer &p = peer_[place];
        bool answer;
        if (!p.secure.take_hello(d, size, &answer)) return;
        const int i = way_of(p, from, relay);
        if (i < 0) return;
        if (answer) {
            uint8_t h[HELLO_SIZE];
            p.secure.hello(h);
            to_way(place, p.ways[(size_t) i], h, HELLO_SIZE, now);
        }
        probe(place, p.ways[(size_t) i], 1, (uint32_t) now | 1, now);
        return;
    }
    if (d[0] == FIRST_DATA) {
        const uint16_t id = Secure::id_of(d, size);
        for (int k = 0; k < MAX_PLAYERS; k++) {
            HubPeer &p = peer_[k];
            if (!p.on || p.secure.id() != id) continue;
            uint8_t plain[MAX_PACKET + 16];
            const int n = p.secure.open(plain, sizeof plain, d, size);
            if (n < 1) return;
            const int i = way_of(p, from, relay);
            if (i < 0) return;
            HubPeer::Way &w = p.ways[(size_t) i];
            w.heard = now;
            if (p.best < 0) choose(p, now);
            if (plain[0] == 0 && n == 6) {
                Reader r(plain + 2, 4);
                const uint32_t stamp = r.u32();
                if (plain[1] == 1) probe(k, w, 2, stamp, now);
                else {
                    const double rtt = (double) (int32_t) ((uint32_t) now - stamp);
                    if (rtt > -1000 && rtt < 5e6) w.rtt = w.rtt > 0 ? w.rtt * 0.7 + std::max(rtt, 1.0) * 0.3 : std::max(rtt, 1.0);
                    choose(p, now);
                }
            } else if ((plain[0] == 1 || plain[0] == 2) && in_.size() < 2000) {
                in_.push_back({plain[0], k, now, std::vector<uint8_t>(plain + 1, plain + n)});
            }
            return;
        }
        return;
    }
    if (d[0] == FIRST_RELAY && has_relay_ && !relay && from == relay_) return from_relay(d, size, now);
    // STUN answer (RFC 8489)
    if (d[0] == 1 && d[1] == 1 && size >= 20 && !stun_.empty()) {
        static const uint8_t cookie[4] = {0x21, 0x12, 0xa4, 0x42};
        Outside *of = nullptr;
        for (auto &o : stun_) if (!memcmp(d + 8, o.id, 12) && o.server == from) of = &o;
        if (memcmp(d + 4, cookie, 4) || !of) return;
        const int end = std::min(size, 20 + (d[2] << 8 | d[3]));
        for (int at = 20; at + 4 <= end;) {
            const int type = d[at] << 8 | d[at + 1], n = d[at + 2] << 8 | d[at + 3];
            if (at + 4 + n > end) return;
            const uint8_t *v = d + at + 4;
            if (type == 0x20 && ((v[1] == 1 && n == 8) || (v[1] == 2 && n == 20))) {
                Address a;
                a.port = (uint16_t) ((v[2] ^ 0x21) << 8 | (v[3] ^ 0x12));
                if (v[1] == 1) {
                    a.ip[10] = a.ip[11] = 0xff;
                    for (int i = 0; i < 4; i++) a.ip[12 + i] = v[4 + i] ^ cookie[i];
                } else for (int i = 0; i < 16; i++) a.ip[i] = v[4 + i] ^ (i < 4 ? cookie[i] : of->id[i - 4]);
                if (!of->seen.port) note("server %d says how this PC looks from outside (%s)", (int) (of - stun_.data()) + 1, a.v4() ? "IPv4" : "IPv6");
                of->seen = a;
                add_outside(a);
            }
            at += 4 + (n + 3) / 4 * 4;
        }
    }
}

void Hub::from_relay(const uint8_t *d, int size, Micros now) {
    Reader r(d + 2, size - 2);
    switch (d[1]) {
        case RELAY_COOKIE:
            r.raw(cookie_, 8);
            relay_sent_ = 0;
            break;
        case RELAY_WELCOME: {
            const int place = (int) r.u8();
            Address a;
            r.raw(a.ip, 16);
            a.port = (uint16_t) r.u16();
            if (r.bad || place >= MAX_PLAYERS) return;
            joined_ = true;
            place_given = place;
            if (a.ok() && seen_.size() < 6 && std::find(seen_.begin(), seen_.end(), a) == seen_.end()) seen_.push_back(a);
            break;
        }
        case RELAY_MEMBER: {
            const int place = (int) r.u8();
            if (r.bad || place >= MAX_PLAYERS || r.left() > 700) return;
            const std::vector<uint8_t> c(d + 3, d + size);
            for (auto &m : members)
                if (m.place == place) { m.card = c; return; }
            if (members.size() < MAX_PLAYERS) members.push_back({place, c});
            break;
        }
        case RELAY_FROM: {
            const int place = (int) r.u8();
            if (!r.bad && place < MAX_PLAYERS) arrived(relay_, d + 3, size - 3, now, place);
            break;
        }
        case RELAY_NO:
            relay_error = std::string((const char *) d + 2, (size_t) std::min(size - 2, 120));
            break;
    }
}

int Hub::take(int kind, int *peer, uint8_t *out, int room, Micros *arrived) {
    for (size_t i = 0; i < in_.size(); i++) {
        if (in_[i].kind != kind) continue;
        const In p = in_[i];
        in_.erase(in_.begin() + (long) i);
        if ((int) p.data.size() > room) continue;
        *peer = p.peer;
        *arrived = p.at;
        memcpy(out, p.data.data(), p.data.size());
        return (int) p.data.size();
    }
    return 0;
}

void Hub::tick(Micros now) {
    BadNet::Packet late;
    while (bad.take(now, &late)) out(bad_to_[(size_t) late.to], late.data.data(), (int) late.data.size());
    uint8_t data[2048];
    Address from;
    for (int i = 0; i < 500; i++) {
        const int n = (wire ? wire->receive(&from, data, sizeof data) : udp_.receive(&from, data, sizeof data));
        if (!n) break;
        arrived(from, data, n, now, -1);
    }
    // How do we look from outside? Asked again every 20 seconds, which also keeps the router's opening alive.
    for (auto &o : stun_) {
        if (o.asked && now - o.asked < (o.seen.port ? 20000000 : o.times < 8 ? 400000 : 5000000)) continue;
        o.asked = now;
        if (++o.times == 8 && !o.seen.port) note("server %d does not answer", (int) (&o - stun_.data()) + 1);
        uint8_t q[20] = {0, 1, 0, 0, 0x21, 0x12, 0xa4, 0x42};
        memcpy(q + 8, o.id, 12);
        out(o.server, q, 20);
    }
    // The meeting server hears from us often until it answers, then every 5 seconds.
    if (has_relay_ && now - relay_sent_ > (joined_ ? 5000000 : 300000)) {
        relay_sent_ = now;
        uint8_t b[900];
        Writer w(b, sizeof b);
        w.u8(FIRST_RELAY);
        w.u8(RELAY_JOIN);
        w.raw(tag_, 8);
        w.raw(member_, 8);
        w.raw(cookie_, 8);
        w.u8(relay_create_);
        w.u16((uint32_t) card_.size());
        w.raw(card_.data(), (int) card_.size());
        while (w.at < 64) w.u8(0);                 // never smaller than an answer: useless for attacks on others
        raw(relay_, b, w.at, now);
    }
    for (int k = 0; k < MAX_PLAYERS; k++) {
        HubPeer &p = peer_[k];
        if (!p.on) continue;
        if (!p.first) p.first = now;
        // Knock on every known address. Both sides do this, that opens the way through both routers.
        const bool ready = p.secure.ready();
        const Micros pause = now - p.first < 10000000 ? 50000 : 400000;
        if ((!ready || p.best < 0) && now - p.last_hello > pause) {
            p.last_hello = now;
            uint8_t h[HELLO_SIZE];
            p.secure.hello(h);
            if (!relay_only_)
                for (auto &a : p.tries) raw(a, h, HELLO_SIZE, now);
            if (has_relay_ && joined_) {
                HubPeer::Way w;
                w.relay = true;
                to_way(k, w, h, HELLO_SIZE, now);
            }
        }
        // Some routers give every friend another port, often the next one: knock on the neighbours, too.
        if (!ready && !relay_only_ && now - p.first > 3000000 && now - p.last_near > 300000) {
            p.last_near = now;
            uint8_t h[HELLO_SIZE];
            p.secure.hello(h);
            for (auto &a : p.tries)
                for (const int by : {1, 2, 3, -1}) {
                    Address n = a;
                    n.port = (uint16_t) (a.port + by);
                    if (!a.home() && a.v4() && n.ok()) raw(n, h, HELLO_SIZE, now);
                }
        }
        if (!ready) continue;
        if (!p.told && p.best >= 0) {
            p.told = true;
            const auto &w = p.ways[(size_t) p.best];
            size_t which = 0;
            while (which < p.tries.size() && !(p.tries[which] == w.to)) which++;
            if (w.relay) note("player %d: connected through the relay after %.1f s", k + 1, (now - p.first) / 1e6);
            else note("player %d: connected after %.1f s, %s, %s", k + 1, (now - p.first) / 1e6, kind_of(w.to),
                      which < p.tries.size() ? "one of the known addresses" : "an address that was not in the list");
        }
        // Late ways: addresses that did not answer in the first moment get more chances while the game already runs.
        if (now - p.last_hello > (now - p.first < 20000000 ? 250000 : 3000000)) {
            p.last_hello = now;
            uint8_t h[HELLO_SIZE];
            p.secure.hello(h);
            if (!relay_only_)
                for (auto &a : p.tries) {
                    bool known = false;
                    for (auto &w : p.ways) known |= !w.relay && w.to == a && w.heard;
                    if (!known) raw(a, h, HELLO_SIZE, now);
                }
        }
        for (auto &w : p.ways)
            if (now - w.asked > (w.relay ? 1000000 : 250000)) {
                w.asked = now;
                probe(k, w, 1, (uint32_t) now | 1, now);
            }
        choose(p, now);
    }
}

}  // namespace net
