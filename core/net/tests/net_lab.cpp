// Two homes with made-up routers for two whole programs on this PC. Every packet of a program comes here (net_command "lab",
// or lab="127.0.0.1:PORT" under [direct] in user://online.cfg), with the address that it is meant for in front. Nothing leaves the PC.
//
//   net_lab PORT HOST_ROUTER FRIEND_ROUTER [--ping MS] [--jitter MS] [--loss 0..1] [--forget SECONDS] [--forward 0|1]
//           [--cut AT SECONDS]... [--restart AT 0|1]... [--seconds S] [--seed N]
// The host's program uses PORT, the friend's PORT + 1. STUN servers: 9.9.9.9:3478 and 8.8.8.8:3478.
// Routers: none full restricted port sym1 sym2 block random
// --cut: nothing gets through for so long. --restart: the router of that home forgets everything and uses other ports. AT counts from the first game packet.
#include <stdio.h>
#include <stdlib.h>
#include <queue>
#include <string>
#include "net_nat.h"

using namespace net;

struct Late { Micros at; int home; Address from, to; std::vector<uint8_t> data; bool operator<(const Late &o) const { return at > o.at; } };
struct Event { double at, value; bool cut, done; };

int main(int argc, char **argv) {
    static const struct { const char *name; Nat nat; Ports ports; int step; } kinds[] = {
        {"none", Nat::None, Ports::Step, 1}, {"full", Nat::Full, Ports::Random, 1}, {"restricted", Nat::Restricted, Ports::Random, 1}, {"port", Nat::PortRestricted, Ports::Random, 1},
        {"sym1", Nat::Symmetric, Ports::Step, 1}, {"sym2", Nat::Symmetric, Ports::Step, 2}, {"block", Nat::Symmetric, Ports::Block, 1}, {"random", Nat::Symmetric, Ports::Random, 1}};
    if (argc < 4) return 2;
    setvbuf(stdout, nullptr, _IONBF, 0);
    const int port = atoi(argv[1]);
    double ping = 60, jitter = 5, loss = 0, forget = 30, seconds = 0;
    int forward = -1, seed = 1;
    std::vector<Event> events;
    for (int i = 4; i < argc; i++) {
        const std::string a = argv[i];
        auto next = [&] { return i + 1 < argc ? atof(argv[++i]) : 0; };
        if (a == "--ping") ping = next();
        else if (a == "--jitter") jitter = next();
        else if (a == "--loss") loss = next();
        else if (a == "--forget") forget = next();
        else if (a == "--forward") forward = (int) next();
        else if (a == "--seconds") seconds = next();
        else if (a == "--seed") seed = (int) next();
        else if (a == "--cut" || a == "--restart") { const double at = next(), v = next(); events.push_back({at, v, a == "--cut", false}); }
        else return 2;
    }
    Udp line[2];
    NatBox box[2];
    Address stun[2];
    Address::parse("9.9.9.9:3478", &stun[0]);
    Address::parse("8.8.8.8:3478", &stun[1]);
    Random random((uint64_t) seed);
    for (int i = 0; i < 2; i++) {
        if (!line[i].open((uint16_t) (port + i), true)) return printf("port %d is taken\n", port + i), 1;
        int k = 0;
        while (k < 8 && strcmp(kinds[k].name, argv[2 + i])) k++;
        if (k == 8) return 2;
        NatBox &x = box[i];
        x.kind = kinds[k].nat, x.ports = kinds[k].ports, x.step = kinds[k].step, x.others = 0.02;
        x.forget = (Micros) (forget * 1e6);
        x.random = Random((uint64_t) (seed * 2 + i + 100));
        x.next = (uint16_t) (20000 + x.random.below(20000));
        x.outside[0] = 20, x.outside[1] = x.outside[2] = x.outside[3] = (uint8_t) (i + 1);
    }
    auto inside = [&](int home, uint16_t p) {
        Address a;
        Address::parse(box[home].kind == Nat::None ? (home ? "20.2.2.2:1" : "20.1.1.1:1") : "192.168.0.5:1", &a);
        a.port = p;
        return a;
    };
    std::priority_queue<Late> late;
    const Micros start = now_us();
    Micros first_game = 0, cut_until = 0;
    long sent = 0, passed = 0, stopped = 0;
    printf("ready %s %s\n", argv[2], argv[3]);
    while (!seconds || now_us() - start < seconds * 1e6) {
        line[0].wait(1);
        const Micros now = now_us();
        for (auto &e : events)
            if (first_game && !e.done && now - first_game > e.at * 1e6) {
                e.done = true;
                if (e.cut) cut_until = now + (Micros) (e.value * 1e6), printf("cut for %.1f s\n", e.value);
                else box[(int) e.value].of.clear(), box[(int) e.value].door.clear(), printf("router %d was started again\n", (int) e.value);
            }
        for (int h = 0; h < 2; h++) {
            uint8_t b[2300];
            Address from;
            while (const int n = line[h].receive(&from, b, sizeof b)) {
                if (n < 18) continue;
                Address to, seen;
                memcpy(to.ip, b, 16);
                to.port = (uint16_t) (b[16] | b[17] << 8);
                if (to.home() || !to.v4()) continue;         // the friend is in another home, and nobody has IPv6 here
                if (forward == h && !box[h].forwarded) box[h].forwarded = from.port, box[h].forward_to = inside(h, from.port);      // the first socket is the game's
                sent++;
                if (!box[h].out(inside(h, from.port), to, now, &seen) || now < cut_until || random.unit() < loss) continue;
                const Micros at = now + (Micros) ((ping / 2 + random.unit() * 2 * jitter) * 1000);
                if (to == stun[0] || to == stun[1]) {
                    late.push({at + (Micros) (ping * 500), h, to, from, stun_says(b + 18, seen)});
                    continue;
                }
                // Through the other router when it arrives there, not now
                if (!memcmp(to.ip + 12, box[1 - h].outside, 4)) late.push({at, 1 - h, seen, to, std::vector<uint8_t>(b + 18, b + n)});
                if (n - 18 > 100 && !first_game && passed > 2000) first_game = now;
            }
        }
        while (!late.empty() && late.top().at <= now) {
            const Late l = late.top();
            late.pop();
            Address real = l.to;
            if (!l.from.v4()) continue;
            if (!(l.from == stun[0] || l.from == stun[1])) {
                Address home;
                if (!box[l.home].in(l.from, l.to, now, &home)) { stopped++; continue; }
                Address::parse("127.0.0.1:1", &real);
                real.port = home.port;
                passed++;
            }
            uint8_t b[2300];
            memcpy(b, l.from.ip, 16);
            b[16] = (uint8_t) l.from.port, b[17] = (uint8_t) (l.from.port >> 8);
            memcpy(b + 18, l.data.data(), l.data.size());
            line[l.home].send(real, b, (int) l.data.size() + 18);
        }
    }
    printf("sent %ld, passed %ld, stopped by a router %ld, openings %zu and %zu\n", sent, passed, stopped, box[0].made, box[1].made);
    return 0;
}
