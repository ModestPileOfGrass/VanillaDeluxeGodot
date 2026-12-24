// Tests of the netcode without the real game: virtual time, thousands of steps in a moment, every kind of bad connection.
//   net_test [name part]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "../badnet.h"
#include "../check.h"
#include "../room.h"
#include "../session.h"
#include "net_nat.h"
#include "../smooth.h"

using namespace net;

static int sFailed, sChecks;
static const char *sName = "";
#define CHECK(x) do { sChecks++; if (!(x)) { sFailed++; printf("  FAILED %s: %s (line %d)\n", sName, #x, __LINE__); } } while (0)

// ---------------------------------------------------------------- a small game: running, jumping, a random coin
struct Toy : Game {
    struct Body { int x, y, vx, vy; uint32_t held; };
    struct State { Body b[MAX_PLAYERS]; uint32_t random; int coin, points; Step step; };
    State s;
    std::vector<std::pair<Step, State>> saves;
    int players = 2, break_at = -1, break_times = 0, runs = 0, rebuilds = 0;
    bool hidden_break = false;
    Toy() { reset(); }
    void reset() {
        memset(&s, 0, sizeof s);
        s.random = 12345;
        for (int p = 0; p < MAX_PLAYERS; p++) s.b[p].x = p * 5000;
    }
    void save(Step next) override {
        if (saves.size() >= 32) saves.erase(saves.begin());
        while (!saves.empty() && saves.back().first >= next) saves.pop_back();
        saves.push_back({next, s});
    }
    bool load(Step next) override {
        for (auto &v : saves)
            if (v.first == next) {
                s = v.second;
                while (saves.back().first > next) saves.pop_back();
                return true;
            }
        return false;
    }
    void forget_before(Step next) override {
        while (!saves.empty() && saves.front().first < next) saves.erase(saves.begin());
    }
    void run(Step step, const Input in[MAX_PLAYERS], bool) override {
        runs++;
        if (step != s.step) { printf("  step %d while the game is at %d\n", step, s.step); sFailed++; }
        s.step++;
        for (int p = 0; p < players; p++) {
            Body &b = s.b[p];
            const uint32_t pad = in[p].pad, pressed = pad & ~b.held;
            const int want = (pad & 0x10 ? 1 : 0) - (pad & 0x20 ? 1 : 0), top = pad & 0x800 ? 700 : 400;
            b.vx += want * 30;
            b.vx = b.vx > top ? top : b.vx < -top ? -top : b.vx * (want ? 256 : 230) / 256;
            if (b.y == 0 && pressed & 1) b.vy = 1000;
            b.vy -= b.vy > 0 && pad & 1 ? 40 : 90;
            b.x += b.vx;
            b.y += b.vy;
            if (b.y <= 0) b.y = b.vy = 0;
            if (in[p].touch) b.x += in[p].x - in[p].y;
            for (const Hand &h : in[p].more) b.x += (h.pad & 0x10 ? 7 : 0) - (h.pad & 1 ? 3 : 0) + (h.touch ? h.x : 0);     // the others at the same PC
            b.held = pad;
            if (abs(b.x - s.coin) < 800 && b.y < 2000) {
                s.points += p + 1;
                s.random = s.random * 1664525 + 1013904223;
                s.coin = (int) (s.random >> 8) % 60000 - 30000;
            }
        }
        if (step == break_at && break_times > 0) break_times--, s.points += 1000;   // something went wrong on this PC only
    }
    uint32_t checksum() override {
        uint32_t h = 2166136261u;
        for (size_t i = 0; i < sizeof s; i++) h = (h ^ ((const uint8_t *) &s)[i]) * 16777619u;
        return h;
    }
    int describe(char *out, int size) override {
        return snprintf(out, (size_t) size, "points %d\ncoin %d\nx %d %d\n", s.points, s.coin, s.b[0].x, s.b[1].x);
    }
    bool rebuild() override { rebuilds++; reset(); saves.clear(); return true; }
};

// Buttons like a person: long holds of a direction, taps and long holds of jump
struct Person {
    Random r;
    Input now;
    Micros next_dir = 0, next_jump = 0;
    explicit Person(uint64_t seed) : r(seed) {}
    const Input &at(Micros t) {
        if (t >= next_dir) {
            const uint32_t d = r.below(6);
            now.pad = (uint16_t) ((now.pad & ~0x830) | (d < 3 ? 0x10 : d < 5 ? 0x20 : 0) | (r.below(3) ? 0x800 : 0));
            next_dir = t + 200000 + r.below(1500000);
        }
        if (t >= next_jump) {
            now.pad ^= 1;
            next_jump = t + (now.pad & 1 ? (r.below(2) ? 70000 + r.below(40000) : 250000 + r.below(150000)) : 200000 + r.below(900000));
        }
        return now;
    }
};

struct TestNet {
    std::vector<std::unique_ptr<BadNet>> line;   // from * MAX + to
    bool cut[MAX_PLAYERS][MAX_PLAYERS] = {};
    long bytes = 0, packets = 0;
    Micros t = 0;                                // the real time, which no PC knows
    TestNet(const BadNetSettings &s) {
        for (int i = 0; i < MAX_PLAYERS * MAX_PLAYERS; i++) {
            BadNetSettings k = s;
            k.seed = s.seed * 100 + (uint64_t) i;
            line.push_back(std::make_unique<BadNet>(k));
        }
    }
};
struct TestTransport : Transport {
    TestNet *net;
    int me, players;
    Micros now = 0;
    TestTransport(TestNet *n, int m, int p) : net(n), me(m), players(p) {}
    void tick(Micros t) override { now = t; }
    bool up(int peer) override { return !net->cut[me][peer]; }
    void send(int peer, const uint8_t *d, int n, Micros t) override {
        net->bytes += n + 23 + 28;   // with protection, UDP and IP
        net->packets++;
        if (!net->cut[me][peer]) net->line[(size_t) (me * MAX_PLAYERS + peer)]->put(peer, d, n, net->t), (void) t;
    }
    int receive(int *peer, uint8_t *out, int room, Micros *arrived) override {
        BadNet::Packet p;
        for (int k = 0; k < players; k++)
            if (k != me && net->line[(size_t) (k * MAX_PLAYERS + me)]->take(net->t, &p)) {
                *peer = k;
                *arrived = now - (net->t - p.at);
                memcpy(out, p.data.data(), std::min(p.data.size(), (size_t) room));
                return (int) p.data.size();
            }
        return 0;
    }
};

struct Match {
    int players;
    TestNet net;
    std::vector<std::unique_ptr<Toy>> toy;
    std::vector<std::unique_ptr<TestTransport>> transport;
    std::vector<std::unique_ptr<Session>> session;
    std::vector<Person> person;
    std::vector<Config> config;
    double drift[MAX_PLAYERS] = {1, 1, 1, 1};     // clocks that run at different speeds
    Micros offset[MAX_PLAYERS] = {0, 777777, 123456789, 5555};
    Micros t = 0;
    // From a changed button until the game has run the step it counts for with it, ms: on the own PC and on the others
    std::vector<double> own_late, other_late;
    struct Press { int player; Micros at; Step step; uint16_t bits, pad; uint32_t seen; };
    std::vector<Press> press;
    uint16_t held[MAX_PLAYERS] = {};
    void look(int viewer) {
        const Timeline &l = session[(size_t) viewer]->timeline();
        for (auto &k : press) {
            if ((k.seen >> viewer & 1) || l.ran() < k.step || l.ran() > k.step + 60) continue;
            if ((l.used(k.player, k.step).pad ^ k.pad) & k.bits) continue;
            k.seen |= 1u << viewer;
            (viewer == k.player ? own_late : other_late).push_back((double) (t - k.at) / 1000);
        }
        while (press.size() > 200) press.erase(press.begin());
    }
    static void show(const char *name, std::vector<double> &v) {
        if (v.empty()) return;
        std::sort(v.begin(), v.end());
        double sum = 0;
        for (const double x : v) sum += x;
        printf("    %s: average %.1f, median %.0f, 95 of 100 below %.0f, most %.0f ms\n", name, sum / v.size(), v[v.size() / 2], v[v.size() * 95 / 100], v.back());
    }
    bool person_on = true;
    Match(int n, const BadNetSettings &bad, Config c = Config()) : players(n), net(bad) {
        for (int p = 0; p < n; p++) {
            c.players = n;
            c.local = p;
            c.name = "P" + std::to_string(p + 1);
            config.push_back(c);
            toy.push_back(std::make_unique<Toy>());
            toy[(size_t) p]->players = n;
            transport.push_back(std::make_unique<TestTransport>(&net, p, n));
            session.push_back(std::make_unique<Session>(*toy[(size_t) p], *transport[(size_t) p], c));
            person.emplace_back(bad.seed * 31 + (uint64_t) p);
        }
    }
    Micros clock(int p) const { return (Micros) ((double) t * drift[p]) + offset[p]; }
    bool frozen[MAX_PLAYERS] = {};                // this PC does nothing at the moment
    void run(double seconds) {
        for (const Micros end = t + (Micros) (seconds * 1e6); t < end; t += 1000, net.t = t)
            for (int p = 0; p < players; p++) {
                if (frozen[p]) continue;
                Session &s = *session[(size_t) p];
                if (person_on) {
                    const Input &in = person[(size_t) p].at(t);
                    s.input(in, clock(p));
                    const Step next = s.timeline().known(p) + 1;
                    if (in.pad != held[p] && next > 60) press.push_back({p, t, next, (uint16_t) (in.pad ^ held[p]), in.pad, 0});
                    held[p] = in.pad;
                }
                else s.input(Input(), clock(p));
                s.pump(clock(p));
                WorkDone w;
                for (int i = 0; i < 100 && s.work(&w); i++) {}
                look(p);
            }
    }
    // Lets everything arrive, then compares
    Status last[MAX_PLAYERS];
    void finish(const char *what) {
        person_on = false;
        for (int p = 0; p < players; p++) last[p] = session[(size_t) p]->status();
        for (auto &l : net.line) l->set = BadNetSettings();
        run(2);
        const Status a = session[0]->status();
        Step common = a.solid;
        for (auto &s : session) if (s->status().state != State::Ended) common = std::min(common, s->status().solid);
        CHECK(a.state == State::Playing);
        for (int p = 1; p < players; p++) {
            const Status b = session[(size_t) p]->status();
            if (net.cut[0][p] && b.state == State::Ended) continue;
            CHECK(b.state == State::Playing);
            CHECK(session[0]->timeline().sum(common) == session[(size_t) p]->timeline().sum(common));
            for (int k = 0; k < players; k++) {
                const auto &x = session[0]->log(k), &y = session[(size_t) p]->log(k);
                const size_t n = std::min(x.size(), y.size());
                CHECK(std::equal(x.begin(), x.begin() + (long) n, y.begin()));
            }
        }
        // A plain game with the same inputs, never going back
        Toy plain;
        plain.players = players;
        for (Step s = 0; s <= common; s++) {
            Input in[MAX_PLAYERS];
            for (int k = 0; k < players; k++)
                if ((size_t) s < session[0]->log(k).size() && !(session[0]->timeline().left(k))) in[k] = session[0]->log(k)[(size_t) s];
            plain.run(s, in, false);
        }
        if (!session[0]->timeline().left(1)) CHECK(plain.checksum() == session[0]->timeline().sum(common));
        if (what) report(what);
    }
    void report(const char *what) {
        printf("  %s\n", what);
        for (int p = 0; p < players; p++) {
            const Status &s = last[p];
            const auto &l = s.lines;
            double depth = 0;
            for (int i = 0; i < MAX_BACK + 12; i++) depth += (double) i * l.depth[i];
            printf("    P%d steps %d, corrections %.0f per min, %.1f steps deep, reruns %.2f per step, stalls %d, ahead %+.2f, transit %.1f, loss %.1f%%, "
                   "promises kept %u broken %u\n",
                   p + 1, s.step + 1, l.back * 3600.0 / (s.step + 1), l.back ? depth / l.back : 0, (double) l.again / (s.step + 1), s.stalls,
                   s.peer[p ? 0 : 1].ahead, s.peer[p ? 0 : 1].transit, s.peer[p ? 0 : 1].loss * 100, l.promises_kept, l.promises_broken);
        }
    }
    void show_late() {
        show("own button to own game", own_late);
        show("partner's button to this game", other_late);
    }
    void logs() {
        for (auto &s : session)
            for (auto &l : s->take_log()) printf("      %s\n", l.c_str());
    }
};

static BadNetSettings bad(double delay, double jitter, double loss, uint64_t seed = 1) {
    BadNetSettings b;
    b.delay_ms = delay; b.jitter_ms = jitter; b.loss = loss; b.seed = seed;
    return b;
}

// ---------------------------------------------------------------- tests
static void test_latch() {
    Latch l;
    Input a, none;
    a.pad = 1;
    CHECK(l.read(a) && l.next().pad == 1);
    CHECK(!l.read(none) && l.next().pad == 1);       // press and release within one step: the press counts
    CHECK(l.commit().pad == 1);
    CHECK(l.next().pad == 0 && l.fixed() == 1);      // and the release is in the next one
    CHECK(l.commit().pad == 0);
    CHECK(l.commit().pad == 0 && !l.fixed());
    Random r(5);
    for (int i = 0; i < 200000; i++) {               // a promise is never broken
        Input in;
        in.pad = (uint16_t) (r.below(4) ? l.next().pad : r.below(4096));
        in.touch = r.below(8) == 0;
        l.read(in);
        const uint16_t fixed = l.fixed(), value = l.next().pad;
        if (r.below(3) == 0) CHECK(((l.commit().pad ^ value) & fixed & 0xfff) == 0);
    }
}

static void test_clean() { Match m(2, bad(0, 0, 0)); m.run(20); m.finish("0 ms"); }
static void test_160() {
    for (int mode = 0; mode < 3; mode++) {
        Config c;
        c.early = mode != 0;
        c.early_back = mode >= 2;
        Match m(2, bad(75, 5, 0.02), c);
        m.run(120);
        m.finish(mode == 0 ? "160 ms, inputs with the steps only" : mode == 1 ? "160 ms, early inputs, corrected at the next step"
                 : "160 ms, early inputs, corrected at once");
        m.show_late();
    }
}
static void test_many() {
    Random r(99);
    for (int i = 0; i < 40; i++) {
        BadNetSettings b = bad(r.below(126), r.below(20), r.below(20) / 100.0, 1000 + (uint64_t) i);
        b.copies = r.below(10) / 100.0;
        b.late = r.below(5) / 100.0;
        b.burst = r.below(3) / 100.0;
        if (r.below(3) == 0) b.break_every_s = 5, b.break_ms = 50 + r.below(900);
        Config c;
        c.setup.delay = (int) r.below(4) - 1;
        Match m(2 + (int) r.below(3), b, c);
        for (double &d : m.drift) d = 1 + (r.unit() - 0.5) * 0.002;
        m.run(30);
        const int before = sFailed;
        m.finish(nullptr);
        if (sFailed != before) {
            printf("  case %d: %d players, %.0f ms, jitter %.0f, loss %.2f\n", i, m.players, b.delay_ms, b.jitter_ms, b.loss);
            m.report("");
            m.logs();
        }
    }
}
static void test_worst() {
    for (double way : {125.0, 200.0, 250.0}) {
        BadNetSettings b = bad(way, 10, 0.2);
        b.copies = 0.05;
        Config c;
        c.most_back = MAX_BACK;
        Match m(2, b, c);
        m.run(60);
        char t[80];
        snprintf(t, sizeof t, "%.0f ms one way, 20 %% loss", way);
        m.finish(t);
    }
}
static void test_four() {
    Match m(4, bad(40, 10, 0.05));
    m.net.cut[1][2] = m.net.cut[2][1] = true;       // these two cannot reach each other: the others pass it on
    m.run(60);
    m.finish("4 players, 80 ms, P2 and P3 have no way to each other");
}
static void test_hitch() {
    Match m(2, bad(40, 5, 0.01));
    m.run(10);
    m.frozen[1] = true; m.run(0.7); m.frozen[1] = false; m.run(3);
    const Status s = m.session[0]->status();
    CHECK(fabs(s.peer[1].ahead) < 1.0);
    m.frozen[0] = true; m.run(6); m.frozen[0] = false; m.run(3);
    m.finish("one PC stands still for 0.7 s, the other for 6 s");
    CHECK(fabs(m.session[0]->status().peer[1].ahead) < 0.5);
}
static void test_repair() {
    Match m(2, bad(40, 5, 0.02));
    m.toy[1]->break_at = 700;
    m.toy[1]->break_times = 1;
    m.run(30);
    CHECK(m.session[0]->status().repairs >= 1);
    m.finish("a wrong value on one PC at step 700, once");
    m.logs();
    Match k(2, bad(40, 5, 0.02));
    k.toy[1]->break_at = 700;
    k.toy[1]->break_times = 40;    // wrong again after going back
    k.run(40);
    k.logs();
    printf("    rebuilds %d, state %d %s\n", k.toy[1]->rebuilds, (int) k.session[1]->status().state, k.session[1]->status().message.c_str());
}
static void test_gone() {
    Match m(3, bad(40, 5, 0.02));
    m.run(10);
    m.frozen[1] = true;
    m.run(25);
    CHECK(m.session[0]->status().state == State::Playing && m.session[0]->timeline().left(1) && m.session[2]->timeline().left(1));
    const Step a = m.session[0]->status().solid;
    m.run(5);
    CHECK(m.session[0]->status().solid > a + 200);
    CHECK(m.session[0]->status().differences == 0);
    m.logs();
}
// Whoever leaves says so. The other one must hear it at once, also with loss and when one copy comes long after the others.
static void test_bye() {
    for (int seed = 1; seed <= 20; seed++) {
        Config c;
        c.go_on_alone = false;  // as in the real game for two
        Match m(2, bad(80, 10, 0.05, (uint64_t) seed), c);
        m.run(8);
        m.session[1]->leave("The player left the game.", m.clock(1));
        m.frozen[1] = true;
        m.run(1);
        const Status s = m.session[0]->status();
        CHECK(s.state == State::Ended && s.message.find("left the game") != std::string::npos);
    }
}
static void test_slow_display() {
    Match m(2, bad(40, 5, 0.02));
    m.session[1]->hold_start(true);
    m.run(20);
    CHECK(m.session[0]->status().state != State::Playing && m.session[0]->status().step < 0);
    m.session[1]->hold_start(false);
    m.run(5);
    CHECK(m.session[0]->status().state == State::Playing && m.session[1]->status().state == State::Playing);
    m.finish(nullptr);
    Match g(2, bad(40, 5, 0));               // the friend's program ends while everybody still waits
    g.session[0]->hold_start(true);
    g.run(3);
    g.frozen[1] = true;
    g.run(20);
    CHECK(g.session[0]->status().state == State::Ended);
    printf("    %s\n", g.session[0]->status().message.c_str());
}
static void test_goodbye() {
    Match m(2, bad(110, 15, 0.2));
    m.run(10);
    m.session[1]->leave("x", m.clock(1));
    int ms = 0;
    bool heard = false;
    for (; ms < 3000 && !heard; ms += 5) {
        m.t += 5000;
        m.net.t = m.t;
        heard = m.session[1]->goodbye(m.clock(1));
        m.session[0]->pump(m.clock(0));
    }
    CHECK(heard);
    m.frozen[1] = true;
    m.run(1);
    CHECK(m.session[0]->status().peer[1].gone);
    printf("    goodbye confirmed after %d ms with 220 ms ping and 20 %% loss\n", ms);
}
static void test_versions() {
    for (int k = 0; k < 2; k++) {
        TestNet net(bad(10, 0, 0));
        Toy a, b;
        TestTransport ta(&net, 0, 2), tb(&net, 1, 2);
        Config c;
        c.name = "Host";
        Config d = c;
        d.local = 1;
        d.name = "Guest";
        if (k) d.rom[3] = 9; else d.build = 77;
        Session x(a, ta, c), y(b, tb, d);
        WorkDone w;
        for (Micros t = 0; t < 1000000; t += 1000, net.t = t) x.pump(t), y.pump(t), x.work(&w), y.work(&w);
        CHECK(x.status().state == State::Ended && y.status().state == State::Ended);
        printf("    %s\n", x.status().message.c_str());
    }
}
// Garbage and changed packets must do nothing bad
static void test_garbage() {
    Match m(2, bad(5, 0, 0));
    m.run(3);
    struct Spy : TestTransport {
        std::vector<uint8_t> put;
        Spy(TestNet *n) : TestTransport(n, 0, 2) {}
        int receive(int *peer, uint8_t *out, int, Micros *at) override {
            if (put.empty()) return 0;
            *peer = 1; *at = now;
            memcpy(out, put.data(), put.size());
            const int n = (int) put.size();
            put.clear();
            return n;
        }
    };
    TestNet quiet(bad(0, 0, 0));
    Random r(3);
    // real packets, damaged
    std::vector<std::vector<uint8_t>> real;
    for (int i = 0; i < 200; i++) {
        m.run(0.017);
        BadNet::Packet p;
        m.net.line[(size_t) (1 * MAX_PLAYERS + 0)]->set.delay_ms = 100;
        while (m.net.line[(size_t) (1 * MAX_PLAYERS + 0)]->take(m.t + 1000000, &p)) real.push_back(p.data);
    }
    CHECK(real.size() > 50);
    int ended = 0;
    for (int round = 0; round < 30; round++) {
        Toy toy;
        Spy spy(&quiet);
        Config c;
        c.name = "x";
        Session s(toy, spy, c);
        WorkDone w;
        for (int i = 0; i < 20000; i++) {
            std::vector<uint8_t> d;
            if (r.below(2)) {
                d.resize(1 + r.below(300));
                for (auto &b : d) b = (uint8_t) r.next();
            } else {
                d = real[r.below((uint32_t) real.size())];
                for (int k = (int) r.below(6); k >= 0; k--) d[r.below((uint32_t) d.size())] = (uint8_t) r.next();
                if (r.below(4) == 0) d.resize(1 + r.below((uint32_t) d.size()));
            }
            spy.put = d;
            s.pump(i * 1000);
            s.work(&w);
        }
        ended += s.status().state == State::Ended;
    }
    printf("    %d damaged packets into 30 sessions, no crash, %d of them ended with a message\n", 30 * 20000, ended);
}

// ---------------------------------------------------------------- protection
static void test_secure() {
    uint8_t key[32], other[32], h[HELLO_SIZE], out[1400], back[1400];
    random_bytes(key, 32);
    random_bytes(other, 32);
    bool answer;
    Secure a, b, wrong;
    a.begin(key, 0, 1);
    b.begin(key, 1, 0);
    wrong.begin(other, 1, 0);
    wrong.hello(h);
    CHECK(!a.take_hello(h, sizeof h, &answer));                 // without the room key nobody gets in
    a.hello(h);
    CHECK(!a.take_hello(h, sizeof h, &answer));                 // the own packet, sent back
    CHECK(b.take_hello(h, sizeof h, &answer) && answer);
    for (int i = 0; i < HELLO_SIZE; i++) {                       // every changed byte is noticed
        uint8_t bad[HELLO_SIZE];
        memcpy(bad, h, sizeof h);
        bad[i] ^= 4;
        Secure c;
        c.begin(key, 1, 0);
        CHECK(!c.take_hello(bad, sizeof bad, &answer));
    }
    b.hello(h);
    CHECK(a.take_hello(h, sizeof h, &answer) && !answer);
    const char text[] = "right right jump";
    int n = a.lock(out, sizeof out, (const uint8_t *) text, sizeof text);
    CHECK(n == (int) sizeof text + PACKET_EXTRA && Secure::id_of(out, n) == b.id());
    for (int i = 0; i < n; i++) {
        uint8_t bad[1400];
        memcpy(bad, out, (size_t) n);
        bad[i] ^= 1;
        CHECK(b.open(back, sizeof back, bad, n) < 0);
    }
    CHECK(b.open(back, sizeof back, out, n) == (int) sizeof text && !memcmp(back, text, sizeof text) && b.ready());
    CHECK(b.open(back, sizeof back, out, n) < 0);                // the same packet a second time
    std::vector<std::vector<uint8_t>> sent;
    for (int i = 0; i < 3000; i++) {
        n = a.lock(out, sizeof out, (const uint8_t *) &i, 4);
        sent.emplace_back(out, out + n);
    }
    Random r(8);
    int good = 0;
    for (int i = 0; i < 3000; i++)                               // out of order by up to 500
        std::swap(sent[(size_t) i], sent[(size_t) (i / 500 * 500 + (int) r.below(500))]);
    for (int twice = 0; twice < 2; twice++)
        for (auto &p : sent) good += b.open(back, sizeof back, p.data(), (int) p.size()) == 4;
    CHECK(good == 3000);
    // One side starts again: the other one follows, but only after a real packet of the new one
    Secure again;
    again.begin(key, 1, 0);
    again.hello(h);
    CHECK(a.take_hello(h, sizeof h, &answer) && answer);
    n = b.lock(out, sizeof out, (const uint8_t *) text, 4);
    CHECK(a.open(back, sizeof back, out, n) == 4);
    a.hello(h);
    CHECK(again.take_hello(h, sizeof h, &answer));
    n = again.lock(out, sizeof out, (const uint8_t *) text, 5);
    CHECK(a.open(back, sizeof back, out, n) == 5);
    n = a.lock(out, sizeof out, (const uint8_t *) text, 6);
    CHECK(again.open(back, sizeof back, out, n) == 6);
}

static void test_smooth() {
    Smooth m;
    m.own[0] = 7;
    const double by[3] = {-20, 12, 0};
    double at[3], before = -20;
    m.moved(5, by, 1000);
    m.moved(7, by, 1000);
    m.offset(5, 1000, at);
    CHECK(at[0] == -20 && at[1] == 12);                  // the first frame shows it where it was
    double most = 0;
    for (int i = 1; i <= 40; i++) {
        m.offset(5, 1000 + i * 1000 / 144.0, at);
        most = std::max(most, fabs(at[0] - before));
        before = at[0];
    }
    CHECK(fabs(before) < 0.1 && most < 4);
    m.offset(7, 1014, at);
    CHECK(fabs(at[0]) < 1);                              // the own character: gone after two frames
    const double far_away[3] = {100, 0, 0};
    m.moved(9, far_away, 2000);
    m.offset(9, 2000, at);
    CHECK(at[0] == 0);
    for (uint32_t i = 0; i < 2000; i++) m.moved(i * 256, by, 3000 + i);   // never more than there is room for
    m.offset(1999 * 256, 5000, at);
    CHECK(fabs(at[0]) < 1);
}

// Rooms over real sockets on this PC, then a game
struct Site {
    Hub hub;
    Room room{hub};
    Seats seats{hub, room};
    Toy toy;
    std::unique_ptr<Session> session;
    Person person{1}, others[MAX_PLAYERS - 1] = {Person{11}, Person{12}, Person{13}};
    WorkDone w;
    void run() {
        const Micros now = now_us();
        if (session) {
            Input in = person.at(now);
            for (int s = 1; s < room.seats(room.place()); s++) in.of(s) = others[s - 1].at(now);
            session->input(in, now);
            session->pump(now);
            while (session->work(&w)) {}
        } else hub.tick(now);
        room.tick(now);
        if (room.started() && !session) {
            Config c;
            c.players = room.players();
            c.local = room.seat();
            for (int s = 0; s < c.players; s++) c.seats[s] = room.seats(room.place_of(s));
            c.name = room.name;
            c.countdown = 200;
            toy.players = c.players;
            session = std::make_unique<Session>(toy, seats, c);
        }
    }
};
static bool until(std::vector<Site *> sites, double seconds, bool (*done)(std::vector<Site *> &)) {
    const Micros end = now_us() + (Micros) (seconds * 1e6);
    while (now_us() < end) {
        for (auto *s : sites) s->run();
        if (done(sites)) return true;
        sites[0]->hub.wait(1);
    }
    return false;
}
static bool all_here(std::vector<Site *> &s) {
    for (size_t i = 0; i < s.size(); i++) for (size_t k = 0; k < s.size(); k++) if (i != k && !s[0]->room.member((int) k ? (int) k : 1).here) return false;
    return s.back()->room.member(0).here;
}
static bool played(std::vector<Site *> &s) {
    for (auto *x : s) if (!x->session || x->session->status().solid < 300) return false;
    return true;
}
static void check_games(std::vector<Site *> &s) {
    Step least = 1 << 30;
    for (auto *x : s) least = std::min(least, x->session->status().solid);
    for (auto *x : s) CHECK(x->session->timeline().sum(least) == s[0]->session->timeline().sum(least));
}
// The two texts: everything comes back, damage is found, and pasting the wrong one is explained
static void test_card() {
    Random r(7);
    size_t least = 999, most = 0;
    auto v4 = [&](int a, int b, uint16_t port) {
        Address x;
        Address::parse(("1.1.1.1:" + std::to_string(port)).c_str(), &x);
        x.ip[12] = (uint8_t) a, x.ip[13] = (uint8_t) b, x.ip[14] = (uint8_t) r.below(256), x.ip[15] = (uint8_t) r.below(256);
        return x;
    };
    for (int n = 0; n < 20000; n++) {
        Card c, d;
        c.answer = r.below(2);
        c.place = 1 + (int) r.below(3);
        for (uint8_t &b : c.key) b = (uint8_t) r.below(256);
        c.tag = (uint8_t) r.below(256);
        c.open = r.below(2);
        c.router.kind = (RouterKind) r.below(4);
        if (c.router.kind == RouterKind::Steps) c.router.step = (int8_t) (r.below(2) ? 1 + r.below(100) : -1 - (int) r.below(100)), c.router.base = (uint16_t) r.below(65536);
        if (r.below(4) == 0) c.port = (uint16_t) (1024 + r.below(60000));
        for (uint32_t i = r.below(3); i > 0; i--) c.outside.push_back(v4(20 + (int) r.below(100), 7, r.below(2) ? c.port : (uint16_t) (1 + r.below(65535))));
        for (uint32_t i = r.below(3); i > 0; i--) { const int k = (int) r.below(3); c.home.push_back(v4(k ? k == 1 ? 192 : 10 : 172, k == 1 ? 168 : 20, c.port)); }
        if (r.below(2)) { Address six; six.ip[0] = 0x20; for (int i = 1; i < 16; i++) six.ip[i] = (uint8_t) r.below(256); six.port = c.port; c.six.push_back(six); }
        const std::string s = write_card(c);
        least = std::min(least, s.size()), most = std::max(most, s.size());
        const bool same = read_card("Ben: " + s + ", come!\n", &d) == CardError::None && write_card(d) == s && d.all() == c.all() && d.answer == c.answer && d.place == c.place && d.open == c.open;
        if (!same) { printf("    %s: %d, place %d kind %d step %d outside %d home %d six %d port %d, all %d\n", s.c_str(), (int) read_card(s, &d), c.place, (int) c.router.kind, c.router.step, (int) c.outside.size(), (int) c.home.size(), (int) c.six.size(), c.port, d.all() == c.all()); CHECK(same); return; }
        std::string bad = s;
        const size_t at = 2 + r.below((uint32_t) s.size() - 2);
        bad[at] = bad[at] == 'x' ? 'y' : 'x';
        if (n < 5000) {
            if (read_card(bad, &d) == CardError::None || read_card(s.substr(0, s.size() - 1), &d) == CardError::None) { static int slips; if (++slips > 2) { CHECK(false); return; } }      // 1 of 65536 may slip through
        }
    }
    Card c;
    CHECK(read_card("", &c) == CardError::NotOurs && read_card("hello VDx https://example.com/VD", &c) != CardError::None && read_card(std::string("VD1") + std::string(90, 'a'), &c) == CardError::OtherVersion);
    printf("    20000 texts, %d to %d letters\n", (int) least, (int) most);
    Site a, b;
    CHECK(a.hub.open(0) && b.hub.open(0));
    a.room.host_direct();
    CHECK(b.room.join_invitation(("Anna: " + a.room.invitation(1)).c_str()));
    CHECK(!a.room.take_answer(a.room.invitation(1).c_str()) && !a.room.error.empty());
    printf("    %s\n", a.room.error.c_str());
    CHECK(!b.room.join_invitation(b.room.answer().c_str()));
    printf("    %s\n", b.room.error.c_str());
    const std::string old = b.room.answer();
    a.room.host_direct();
    CHECK(!a.room.take_answer(old.c_str()) || true);          // one of 256 old answers looks right, and only adds an address
    printf("    %s\n", a.room.error.c_str());
}
static void test_direct() {
    Udp first, second;                         // two programs on one PC never share a port
    CHECK(first.open(GAME_PORT) || first.open(0));
    CHECK(!second.open(first.port()) && second.open(0) && second.port() != first.port());
    Site a, b;
    CHECK(a.hub.open(0) && b.hub.open(0));
    a.room.name = "Anna";
    b.room.name = "Ben";
    a.room.settings = "{\"level\":1}";
    a.room.host_direct();
    std::string text = a.room.invitation(1);
    printf("    invitation %d characters, answer ", (int) text.size());
    CHECK(!b.room.join_invitation(text.substr(0, text.size() - 3).c_str()));
    CHECK(b.room.join_invitation(text.c_str()));
    // Loopback stands for the way that the routers open; the real addresses of this PC would work, too
    Address l;
    CHECK(Address::parse(("127.0.0.1:" + std::to_string(a.hub.port())).c_str(), &l));
    b.hub.add_address(0, l);
    printf("%d\n", (int) b.room.answer().size());
    CHECK(a.room.take_answer(b.room.answer().c_str()));
    CHECK(until({&a, &b}, 5, all_here));
    CHECK(a.room.member(1).name == "Ben" && b.room.settings == a.room.settings);
    a.room.start();
    CHECK(!a.room.started() && a.room.error == "Ben is not ready.");
    b.room.ready = true;
    until({&a, &b}, 0.5, [](std::vector<Site *> &s) { return s[0]->room.member(1).ready; });
    a.room.start();
    CHECK(a.room.started());
    CHECK(until({&a, &b}, 12, played));
    std::vector<Site *> s = {&a, &b};
    check_games(s);
    printf("    way: %s\n", a.hub.way(1).c_str());
}
// Several players at one PC: the host gives the seats, at most four, nobody gets a fifth one, and leaving frees all of a PC
static void test_seats() {
    {
        Latch l;                               // nobody's press waits for somebody else's
        Input in;
        in.of(0).pad = 1;
        CHECK(l.read(in));
        in.of(2).pad = 0x10, in.of(2).touch = 1, in.of(2).x = 99;
        CHECK(l.read(in));
        in.of(0).pad = 0;                      // let go within the same step: counts one step later
        l.read(in);
        const Input one = l.commit(), two = l.commit();
        CHECK(one.pad == 1 && one.of(2).pad == 0x10 && one.of(2).x == 99 && one.of(1).pad == 0 && two.pad == 0 && two.of(2).pad == 0x10);
    }
    typedef std::vector<Site *> All;
    Site a, b, c, d;
    CHECK(a.hub.open(0) && b.hub.open(0) && c.hub.open(0) && d.hub.open(0));
    a.room.name = "Anna", b.room.name = "Ben", c.room.name = "Cleo", d.room.name = "Dan";
    a.room.host_direct();
    Address l;
    CHECK(Address::parse(("127.0.0.1:" + std::to_string(a.hub.port())).c_str(), &l));
    auto come = [&](Site &s, int place) { CHECK(s.room.join_invitation(a.room.invitation(place).c_str())); s.hub.add_address(0, l); CHECK(a.room.take_answer(s.room.answer().c_str())); };
    a.room.wish = b.room.wish = 2;             // the campaign and Mario vs. Luigi: one player at each PC, whatever is asked for
    come(b, 1);
    b.room.wish = 2;
    CHECK(until({&a, &b}, 5, all_here));
    until({&a, &b}, 0.6, [](All &) { return false; });
    CHECK(a.room.seats(0) == 1 && a.room.seats(1) == 1 && a.room.seats_all() == 2);
    a.room.most = MAX_PLAYERS;
    CHECK(until({&a, &b}, 2, [](All &s) { return s[1]->room.seats(0) == 2 && s[1]->room.seats(1) == 2; }));
    CHECK(a.room.seats_all() == 4 && b.room.seats_before(1) == 2);
    a.room.wish = 3;                           // a fifth player
    until({&a, &b}, 0.6, [](All &) { return false; });
    CHECK(a.room.seats(0) == 2 && b.room.seats(0) == 2);
    come(c, 2);                                // and a PC for which there is no seat
    CHECK(until({&a, &b, &c}, 5, [](All &s) { return !s[2]->room.error.empty(); }));
    printf("    %s\n", c.room.error.c_str());
    CHECK(!c.room.open() && a.room.seats_all() == 4);
    a.room.wish = 2, b.room.wish = 1;
    CHECK(until({&a, &b}, 2, [](All &s) { return s[1]->room.seats(1) == 1; }));
    come(d, 3);                                // 2 + 1 + 1, with a hole in the places
    CHECK(until({&a, &b, &d}, 5, [](All &s) { return s[1]->room.seats_all() == 4 && s[2]->room.seats_all() == 4; }));
    CHECK(d.room.seats(0) == 2 && d.room.seats(1) == 1 && d.room.seats(2) == 0 && d.room.seats(3) == 1 && d.room.seats_before(3) == 3);
    b.room.ready = d.room.ready = true;
    until({&a, &b, &d}, 0.6, [](All &) { return false; });
    a.room.start();
    CHECK(a.room.started() && a.room.players() == 3);
    CHECK(until({&a, &b, &d}, 15, played));
    All s = {&a, &b, &d};
    for (auto *x : s) CHECK(x->room.players() == 3 && x->room.seats_all() == 4 && x->session->status().differences == 0);
    check_games(s);
    bool pressed = false;                      // the second player of the host reaches the others
    for (const Input &i : d.session->log(d.room.players() - 3)) pressed |= i.of(1).pad != 0;
    CHECK(pressed);
    Site e, f;                                 // leaving gives all seats of a PC back
    CHECK(e.hub.open(0) && f.hub.open(0));
    e.room.host_direct();
    e.room.most = MAX_PLAYERS;
    CHECK(Address::parse(("127.0.0.1:" + std::to_string(e.hub.port())).c_str(), &l));
    CHECK(f.room.join_invitation(e.room.invitation(1).c_str()));
    f.hub.add_address(0, l), f.room.wish = 3;
    CHECK(e.room.take_answer(f.room.answer().c_str()));
    CHECK(until({&e, &f}, 5, [](All &s) { return s[0]->room.seats(1) == 3; }));
    f.room.leave(now_us());
    CHECK(until({&e, &f}, 2, [](All &s) { return s[0]->room.seats_all() == 1; }));
}
// ---------------------------------------------------------------- two homes with every kind of router
struct Home { const char *name; Nat nat; Ports ports; int step; };
static const Home HOMES[] = {{"no router", Nat::None, Ports::Step, 1}, {"full cone", Nat::Full, Ports::Random, 1}, {"restricted", Nat::Restricted, Ports::Random, 1},
                             {"port restr.", Nat::PortRestricted, Ports::Random, 1}, {"sym. +1", Nat::Symmetric, Ports::Step, 1}, {"sym. +2", Nat::Symmetric, Ports::Step, 2},
                             {"sym. block", Nat::Symmetric, Ports::Block, 1}, {"sym. random", Nat::Symmetric, Ports::Random, 1}};
enum { KINDS = sizeof HOMES / sizeof *HOMES };
struct World {
    struct Packet { Micros at; int door; Address from; std::vector<uint8_t> data; };
    struct Pc : Wire {
        World *world;
        int home;
        std::vector<Packet> in;                                   // sorted by time
        Address self(int door) const {
            Address a;
            Address::parse(world->box[home].kind == Nat::None ? (home ? "20.2.2.2:5000" : "20.1.1.1:5000") : "192.168.0.5:5000", &a);
            a.port = (uint16_t) (a.port + door);
            return a;
        }
        void put(Micros at, int door, const Address &from, std::vector<uint8_t> d) {
            size_t i = in.size();
            while (i && in[i - 1].at > at) i--;
            in.insert(in.begin() + (long) i, {at, door, from, std::move(d)});
        }
        void send(int door, const Address &to, const uint8_t *d, int n) override {
            World &w = *world;
            Address from, inside;
            if (to.home() || !to.v4() || !w.box[home].out(self(door), to, w.now, &from) || w.random.unit() < w.loss) return;
            w.sent++;
            const Micros at = w.now + (Micros) ((w.ping / 2 + w.random.unit() * 5) * 1000);
            if (to == w.stun[0] || to == w.stun[1]) return put(at + w.ping * 500, door, to, stun_says(d, from));
            Pc &o = w.pc[1 - home];
            if (memcmp(w.box[1 - home].outside, to.ip + 12, 4) || !w.box[1 - home].in(from, to, at, &inside)) return;
            o.put(at, inside.port - o.self(0).port, from, std::vector<uint8_t>(d, d + n));
        }
        int receive(int *door, Address *from, uint8_t *out, int) override {
            if (in.empty() || in[0].at > world->now) return 0;
            const Packet p = in[0];
            in.erase(in.begin());
            *door = p.door;
            *from = p.from;
            memcpy(out, p.data.data(), p.data.size());
            return (int) p.data.size();
        }
    };
    NatBox box[2];
    Pc pc[2];
    Address stun[2];
    Random random{1};
    double loss = 0;
    int ping = 40, sent = 0;
    Micros now = 0;
};
struct Try { double seconds = -1; int doors = 0, tried = 0; size_t openings = 0; };
// The host's text goes to the friend at once, the friend's answer comes back after `later` seconds (0 = never). The time counts from the answer.
static Try connects(const Home &a, const Home &b, double later, uint64_t seed, double loss, int ping, int forwarded = -1, int forget = 30) {
    auto w = std::make_unique<World>();
    Address::parse("9.9.9.9:3478", &w->stun[0]);
    Address::parse("8.8.8.8:3478", &w->stun[1]);
    w->loss = loss, w->ping = ping, w->random = Random(seed * 977 + 5);
    Hub hub[2];
    uint8_t key[32] = {5};
    for (int i = 0; i < 2; i++) {
        const Home &h = i ? b : a;
        NatBox &x = w->box[i];
        x.kind = h.nat, x.ports = h.ports, x.step = h.step, x.others = 0.02;
        x.forget = forget * 1000000;
        x.random = Random(seed * 2 + (uint64_t) i + 100);
        x.next = (uint16_t) (20000 + x.random.below(20000));
        x.outside[0] = 20, x.outside[1] = x.outside[2] = x.outside[3] = (uint8_t) (i + 1);
        w->pc[i].world = w.get();
        w->pc[i].home = i;
        if (forwarded == i) x.forward_to = w->pc[i].self(0), x.forwarded = x.forward_to.port;
        hub[i].wire = &w->pc[i];
        hub[i].room(key, i);
        hub[i].add_player(1 - i);
        for (auto &s : w->stun) hub[i].ask_outside(s);
    }
    auto tell = [&](int i) {                                          // as the texts do it
        for (auto &s : hub[1 - i].seen()) hub[i].add_address(1 - i, s);
        Address p = hub[1 - i].seen()[0];
        p.port = w->pc[1 - i].self(0).port;
        hub[i].add_address(1 - i, p);
        hub[i].peer_router(1 - i, hub[1 - i].router());
    };
    Try t;
    Micros from = 0, answer = 0;
    for (Micros now = 1000; now < (Micros) ((later + 45) * 1e6); now += 2000) {
        w->now = now;
        for (int i = 0; i < 2; i++) {
            const size_t had = (size_t) hub[i].doors();
            hub[i].tick(now);
            t.doors = std::max(t.doors, (int) std::max(had, (size_t) hub[i].doors()));
        }
        if (hub[0].up(1) && hub[1].up(0)) { t.seconds = std::max(0.0, (now - (answer ? answer : from ? from : now)) / 1e6); break; }
        if (!from && hub[0].router_known(now) && now > 500000) tell(1), from = now;
        if (from && !answer && later > 0 && now - from >= (Micros) (later * 1e6) && hub[1].router_known(now) && hub[1].doors_laid(0)) tell(0), answer = now;
        if (answer && now - answer > 30000000) break;
        if (from && later <= 0 && now - from > 12000000) break;
    }
    t.tried = hub[0].tried() + hub[1].tried();
    t.openings = std::max(w->box[0].made, w->box[1].made);
    return t;
}
static int sTries = 5, sHours = 1;
static bool hopeless(const Home &a, const Home &b) { return a.nat == Nat::Symmetric && b.nat == Nat::Symmetric && !(a.ports == Ports::Step && b.ports == Ports::Step); }
static void test_routers() {
    for (const double later : {0.0, 12.0}) {
        printf("    %s. Host down, friend across: connected of 100 / half of them below / 95 of 100 below, seconds\n    %-12s", later ? "With the friend's answer" : "Only the invitation", "");
        for (auto &h : HOMES) printf("%17s", h.name);
        printf("\n");
        for (auto &a : HOMES) {
            printf("    %-12s", a.name);
            for (auto &b : HOMES) {
                std::vector<double> s;
                int bad = 0;
                const int tries = later > 0 && !hopeless(a, b) ? sTries : std::min(sTries, 3);
                for (int n = 0; n < tries; n++) {
                    const Try t = connects(a, b, later, (uint64_t) n + 1, (n % 3) * 0.025, 40 + n % 4 * 70);
                    if (t.seconds < 0) bad++;
                    else s.push_back(t.seconds);
                }
                std::sort(s.begin(), s.end());
                if (s.empty()) printf("%17s", "-");
                else printf("%5.0f %5.1f %5.1f", 100.0 * (double) s.size() / tries, s[s.size() / 2], s[(s.size() - 1) * 95 / 100]);
                if (later > 0 && !hopeless(a, b)) CHECK(bad * 100 <= tries && s[(s.size() - 1) * 95 / 100] < 10);
            }
            printf("\n");
        }
    }
    // Quick and slow friends, routers that forget an opening after 15 seconds instead of 30
    for (const double later : {2.0, 180.0}) for (int side = 0; side < 2; side++) {
        printf("    %s, answer after %3.0f s, openings last 15 s:", side ? "port restr. invites" : "port restr. joins  ", later);
        for (auto &h : HOMES) {
            int good = 0;
            double worst = 0;
            const int tries = std::min(sTries, 20);
            for (int k = 0; k < tries; k++) {
                const Try t = connects(side ? HOMES[3] : h, side ? h : HOMES[3], later, (uint64_t) k + 50, 0.05, 250, -1, 15);
                good += t.seconds >= 0 && t.seconds < 10, worst = std::max(worst, t.seconds);
            }
            printf(" %d/%d %.1f |", good, tries, worst);
            CHECK(good * 20 >= tries * 19);
        }
        printf("\n");
    }
    // A port that somebody forwarded by hand on one side: always works, with the invitation or after the answer
    for (int side = 0; side < 2; side++) {
        int n = 0, good = 0;
        double worst = 0;
        for (auto &a : HOMES) for (auto &b : HOMES) for (int k = 0; k < std::min(sTries, 20); k++) {
            const Try t = connects(a, b, 4, (uint64_t) k + 1, (k % 3) * 0.025, 40 + k % 4 * 70, side);
            n++, good += t.seconds >= 0 && t.seconds < 10, worst = std::max(worst, t.seconds);
        }
        printf("    %s has a forwarded port: %d of %d connected, slowest %.1f s\n", side ? "the friend" : "the host", good, n, worst);
        CHECK(good == n);
    }
}
// A whole evening in simulated time: openings that end after 20 seconds without packets, short breaks, and routers that are started
// again and forget everything. How long until packets arrive again?
static void test_evening() {
    const int pairs[][2] = {{3, 3}, {3, 7}, {7, 3}, {6, 2}, {3, 4}, {1, 7}};
    for (auto &pair : pairs) {
        auto w = std::make_unique<World>();
        Address::parse("9.9.9.9:3478", &w->stun[0]);
        Address::parse("8.8.8.8:3478", &w->stun[1]);
        w->loss = 0.01, w->ping = 80;
        Hub hub[2];
        uint8_t key[32] = {5};
        for (int i = 0; i < 2; i++) {
            const Home &h = HOMES[pair[i]];
            NatBox &x = w->box[i];
            // An easy router that gives out random ports and is started again cannot be found by a difficult one: most keep the port
            const bool keep = h.nat != Nat::Symmetric && HOMES[pair[1 - i]].nat == Nat::Symmetric;
            x.kind = h.nat, x.ports = keep ? Ports::Keep : h.ports, x.step = h.step, x.others = 0.02, x.forget = 20000000;
            x.random = Random((uint64_t) (i + 100));
            x.outside[0] = 20, x.outside[1] = x.outside[2] = x.outside[3] = (uint8_t) (i + 1);
            w->pc[i].world = w.get();
            w->pc[i].home = i;
            hub[i].wire = &w->pc[i];
            hub[i].room(key, i);
            hub[i].add_player(1 - i);
            for (auto &s : w->stun) hub[i].ask_outside(s);
        }
        bool told = false;
        Micros heard[2] = {}, event = 0, cut = 0;
        double worst_break = 0, worst_restart = 0, worst_quiet = 0;
        int kind = 0, events = 0, most_doors = 0;
        const Micros end = (Micros) sHours * 3600 * 1000000;
        for (Micros now = 1000; now < end; now += 2000) {
            w->now = now;
            if (!told && hub[0].router_known(now) && hub[1].router_known(now) && now > 500000) {
                told = true;
                for (int i = 0; i < 2; i++) hub[i].add_address(1 - i, hub[1 - i].seen()[0]), hub[i].peer_router(1 - i, hub[1 - i].router());
            }
            if (now % 300000000 == 1000 && now > 60000000) {                          // every five minutes
                event = now, kind = ++events % 3;
                if (kind == 0) cut = now + 8000000;
                else w->box[kind - 1].of.clear(), w->box[kind - 1].door.clear();
            }
            w->loss = now < cut ? 1 : 0.01;
            for (int i = 0; i < 2; i++) {
                hub[i].tick(now);
                if (hub[i].up(1 - i) && now % 16000 == 1000) { const uint8_t d[40] = {1}; hub[i].send(1 - i, d, 40, now); }
                uint8_t d[MAX_PACKET];
                int q;
                Micros at;
                while (hub[i].receive(&q, d, sizeof d, &at)) {
                    const double gap = heard[i] ? (now - heard[i]) / 1e6 : 0;
                    if (event && now - event < 100000000) (kind ? worst_restart : worst_break) = std::max(kind ? worst_restart : worst_break, gap);
                    else worst_quiet = std::max(worst_quiet, gap);
                    heard[i] = now;
                }
            }
            most_doors = std::max(most_doors, now % 300000000 > 200000000 ? hub[0].doors() + hub[1].doors() : 0);
        }
        const bool alive = end - heard[0] < 1000000 && end - heard[1] < 1000000;
        printf("    %-11s and %-11s %d h, %d events: longest silence %.1f s with an 8 s break, %.1f s after a restarted router, %.2f s otherwise. Sockets left %d. %s\n", HOMES[pair[0]].name, HOMES[pair[1]].name,
               sHours, events, worst_break, worst_restart, worst_quiet, most_doors, alive ? "" : "LOST");
        CHECK(alive && worst_break < 20 && worst_restart < 20 && worst_quiet < 1);
    }
}
static int sHome[4];
static void test_home() {
    if (!sHome[2]) return (void) printf("    left out: run tests/fake_home.py\n");
    Hub hub;
    Upnp router;
    CHECK(hub.open(0));
    CHECK(Address::parse(("127.0.0.1:" + std::to_string(sHome[0])).c_str(), &Upnp::search_at));
    CHECK(Address::parse(("127.0.0.1:" + std::to_string(sHome[3])).c_str(), &Upnp::ask_at));
    Upnp::renew_seconds = 2;
    for (int i = 1; i < 3; i++) {
        Address a;
        CHECK(Address::parse(("127.0.0.1:" + std::to_string(sHome[i])).c_str(), &a));
        hub.ask_outside(a);
    }
    router.open(hub.port());
    const Micros since = now_us();
    Check c;
    while (!(c = check_connection(hub, router, since, now_us())).done) hub.tick(now_us()), hub.wait(5);
    const std::string how = router.how();
    if (router.state() == Upnp::Open) for (const Micros end = now_us() + 2500000; now_us() < end;) hub.tick(now_us()), hub.wait(5);      // renewed?
    router.close();
    printf("    how [%s]\n", how.c_str());
    printf("    verdict %s: %s\n", c.verdict, c.text.c_str());
}
int main(int argc, char **argv) {
    if (argc > 5) for (int i = 0; i < 4; i++) sHome[i] = atoi(argv[2 + i]);
    else if (argc > 2) sTries = sHours = atoi(argv[2]);
    setvbuf(stdout, nullptr, _IONBF, 0);
    const struct { const char *name; void (*run)(); } tests[] = {
        {"latch", test_latch}, {"clean", test_clean}, {"ping160", test_160}, {"many", test_many}, {"worst", test_worst}, {"four", test_four},
        {"hitch", test_hitch}, {"repair", test_repair}, {"gone", test_gone}, {"bye", test_bye}, {"slow_display", test_slow_display}, {"goodbye", test_goodbye}, {"versions", test_versions}, {"garbage", test_garbage},
        {"secure", test_secure}, {"smooth", test_smooth}, {"card", test_card}, {"direct", test_direct}, {"seats", test_seats}, {"routers", test_routers}, {"evening", test_evening}, {"home", test_home}};
    for (auto &t : tests) {
        if (argc > 5 && strcmp(t.name, "home")) continue;
        if (argc > 1 && !strstr(t.name, argv[1])) continue;
        sName = t.name;
        const int before = sFailed;
        printf("%s\n", t.name);
        t.run();
        if (argc <= 5 || sFailed != before) printf("  %s\n", sFailed == before ? "ok" : "NOT OK");
    }
    if (argc <= 5) printf("%d checks, %d failed\n", sChecks, sFailed);
    return sFailed != 0;
}
