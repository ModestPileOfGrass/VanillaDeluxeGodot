// How a partner far away looks: plays one recorded match of two players again and again, with the partner's buttons arriving
// late, and judges what every drawn frame shows against what really happened.
//
//   partner_test ROM KEYS1 KEYS2 MATCH [--ping MS,MS] [--fps N] [--own P] [--seed N] [--strip FILE] [--make SECONDS SEED]
//                [--rule NAME near far catch speed margin reach hold] ...
// KEYS: from power-on to the level, as for coop_test. MATCH: lines "pad1 pad2" (hex), one per step, 150 steps after the start of the
// level. --make writes such a file with two players who hunt each other. --strip writes the places around one partner jump.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <map>
#include <math.h>
#include <set>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../coop/coop.h"
#include "../net/smooth.h"
#include "ahead.h"
#include "partner_view.h"
#include "platform.h"
#include "state.h"

static const int64_t RATE = 1000000;  // the made-up clock counts microseconds
static std::vector<uint8_t> sRom, sStart;
struct Pads { uint16_t p[2]; };
static std::vector<Pads> sMatch;
static std::vector<ActorStep> sTrue;  // [i] = after step sFirst + i
static uint32_t sFirst;
static double sRing = 512;   // of the first stage
static unsigned sSeed = 1;
static double uniform(void) {
    sSeed = sSeed * 1664525 + 1013904223;
    return ((sSeed >> 8) + 0.5) / 16777216.0;
}

struct Key { int player, kind, nth, from, to; unsigned pad; };
static std::vector<Key> sKeys;
static bool read_keys(const char *path, int player) {
    static const char *names[] = {"A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L", "X", "Y"};
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[256], keys[100];
    while (fgets(line, sizeof line, f)) {
        Key k = {player, -1, 0, 0, 0, 0};
        char *at = line;
        if (*at == '@') k.kind = strtol(at + 1, &at, 10);
        if (*at == '#' && at != line) k.nth = strtol(at + 1, &at, 10);
        if (line[0] == '#' || sscanf(at, "%d %d %99s", &k.from, &k.to, keys) != 3) continue;
        for (char *w = strtok(keys, "+"); w; w = strtok(nullptr, "+"))
            for (int b = 0; b < 12; b++)
                if (!strcmp(names[b], w)) k.pad |= 1u << b;
        sKeys.push_back(k);
    }
    fclose(f);
    return true;
}

static void two(uint32_t a, uint32_t b) {
    CoopPad pads[COOP_MAX_PLAYERS];
    for (auto &p : pads) p = {0, -1, -1};
    pads[0].buttons = (uint16_t) a, pads[1].buttons = (uint16_t) b;
    coop_step(pads);
}

static bool to_level(void) {
    if (hw_boot(sRom.data(), (uint32_t) sRom.size())) return false;
    CoopSession session = {COOP_VERSUS, 2, 0, COOP_START_VERSUS, 1, 0, {}};
    if (coop_start(&session)) return false;
    int after = 0, scene = -1, since = 0, count[400] = {};
    for (int i = 0; i < 20000 && after < 150; i++) {
        uint32_t pad[2] = {0, 0};
        for (auto &k : sKeys) {
            const int at = k.kind < 0 ? i : i - since;
            if (k.kind >= 0 && (k.kind != scene || (k.nth && k.nth != count[scene]))) continue;
            if (at >= k.from && at <= k.to) pad[k.player] |= k.pad;
        }
        two(pad[0], pad[1]);
        if (state_scene() != scene) {
            scene = state_scene();
            since = i + 1;
            if (scene >= 0 && scene < 400) count[scene]++;
        }
        if (scene == 3) after++;
    }
    return state_scene() == 3;
}

static const ActorRecord *slot(const ActorStep &s, int p) {
    for (int i = 0; i < s.count; i++)
        if (s.actor[i].slot == p + 1) return &s.actor[i];
    return nullptr;
}
static const ActorRecord *by_id(const ActorStep &s, uint32_t id) {
    for (int i = 0; i < s.count; i++)
        if (s.actor[i].id == id) return &s.actor[i];
    return nullptr;
}
static double turn(double dx) {   // the short way around the ring, in 1/4096 pixels
    const double r = sRing * 4096;
    if (r <= 0) return dx;
    dx = fmod(dx, r);
    return dx > r / 2 ? dx - r : dx < -r / 2 ? dx + r : dx;
}
static std::vector<uint32_t> sTouch;   // steps in which the players hit each other
static void find_touches(void) {
    for (size_t i = 3; i < sTrue.size(); i++) {
        const ActorRecord *a[3], *b[3];
        for (int k = 0; k < 3; k++) a[k] = slot(sTrue[i - (size_t) k], 0), b[k] = slot(sTrue[i - (size_t) k], 1);
        if (!a[0] || !a[1] || !a[2] || !b[0] || !b[1] || !b[2]) continue;
        const double dx = fabs(turn((double) a[1]->x - b[1]->x)) / 4096, dy = fabs((double) a[1]->y - b[1]->y) / 4096;
        if (dx > 28 || dy > 44) continue;
        bool hit = false;
        for (int p = 0; p < 2; p++) {
            const ActorRecord **q = p ? b : a;
            hit |= sTrue[i].result[p].hurt && !sTrue[i - 1].result[p].hurt;
            hit |= q[1]->y < q[2]->y - 4096 && q[0]->y > q[1]->y + 2 * 4096 && dy > 8;     // fell, and bounces up from the other one
            hit |= fabs((double) (q[0]->x - q[1]->x) - (q[1]->x - q[2]->x)) > 2.5 * 4096 && dy < 20;  // pushed away
        }
        if (hit && (sTouch.empty() || sTouch.back() + 12 < sTrue[i].step)) sTouch.push_back(sTrue[i].step);
    }
}
static const ActorStep *truth(double step) {
    const int i = (int) floor(step) - (int) sFirst;
    return i >= 0 && i < (int) sTrue.size() ? &sTrue[(size_t) i] : nullptr;
}

// Two players who hunt each other: run at the other one, jump when he is near or something is in the way
static void make_match(const char *path, int seconds) {
    FILE *f = fopen(path, "w");
    unsigned held[2] = {0, 0};
    int hold[2] = {0, 0}, wait[2] = {0, 0}, away[2] = {0, 0}, still[2] = {0, 0}, last[2] = {0, 0};
    for (int i = 0; i < seconds * 60; i++) {
        ActorStep s;
        actors_read(&s);
        const ActorRecord *who[2] = {slot(s, 0), slot(s, 1)};
        for (int p = 0; p < 2; p++) {
            if (!who[0] || !who[1]) continue;
            const double dx = (who[1 - p]->x - who[p]->x) / 4096.0, dy = (who[1 - p]->y - who[p]->y) / 4096.0;
            still[p] = who[p]->x == last[p] ? still[p] + 1 : 0;
            last[p] = who[p]->x;
            if (wait[p] > 0) wait[p]--;
            if (hold[p] > 0 && --hold[p] == 0) held[p] &= ~(unsigned) PADB_B, wait[p] = 8 + (int) (uniform() * 30);
            if (away[p] > 0) away[p]--;
            else if (uniform() < 0.006) away[p] = 30 + (int) (uniform() * 60);
            if (i % 6 == p * 3) {   // a person looks a few times per second
                bool right = dx > 0;
                if (away[p]) right = !right;
                held[p] = (held[p] & PADB_B) | (right ? PADB_RIGHT : PADB_LEFT) | (uniform() < 0.7 ? PADB_Y : 0);
                const bool close = fabs(dx) < 70 && dy < 40;
                if (!hold[p] && !wait[p] && (close ? uniform() < 0.5 : still[p] > 4 ? true : uniform() < 0.05)) held[p] |= PADB_B, hold[p] = 4 + (int) (uniform() * 22);
            }
        }
        fprintf(f, "%x %x\n", held[0], held[1]);
        two(held[0], held[1]);
    }
    fclose(f);
}

// ---------------------------------------------------------------- one way of drawing
struct Shot { bool there; double x, y, tau; uint32_t state; int animation; };
struct Way {
    std::string name;
    int kind;                 // 0 newest guess, 1 newest guess with fading offsets (smooth.h), 2 partner_view
    PartnerRules rules;
    PartnerView *view;
    net::Smooth smooth;
    // results
    int frames = 0, wrong = 0, own_off = 0;
    int sunk = 0;
    double deepest = 0, own_most = 0, last_x = 0, last_y = 0, last_tau = 0;
    bool any = false;
    std::vector<double> pops, excess, delay, error, off, near_delay, touch;
    std::map<uint32_t, ActorRecord> there;  // of the last frame
    std::set<std::pair<uint32_t, uint32_t>> told;
    ActorResult result[2];
    bool have_result = false;
    std::map<uint32_t, double> onset;     // step of a real new action of the partner -> when it was first shown
    std::vector<Shot> strip;
};
static std::vector<Way> sWays;
static std::map<uint32_t, ActorStep> sNow;   // newest version of every step
static int sOwn;
static double sMs;                            // of the clock, for smooth.h
static uint32_t sFinal;
static int sTell;

static bool lerp(double present, uint32_t id, double out[2], const ActorRecord **rec) {
    const uint32_t k = (uint32_t) floor(present);
    auto a = sNow.find(k), b = sNow.find(k + 1);
    const ActorRecord *p = a == sNow.end() ? nullptr : by_id(a->second, id), *q = b == sNow.end() ? nullptr : by_id(b->second, id);
    if (!p) return false;
    if (!q) q = p;
    if (abs(q->x - p->x) > 64 * 4096 || abs(q->y - p->y) > 64 * 4096) p = q;
    const double f = present - k;
    out[0] = p->x + (q->x - p->x) * f, out[1] = p->y + (q->y - p->y) * f;
    *rec = q;
    return true;
}

static double sPresent;
static void after(uint32_t step, int) {
    static ActorStep s;
    s.step = step;
    actors_read(&s);
    sNow[step] = s;
    for (Way &w : sWays)
        if (w.kind == 2) partner_put(w.view, &s);
}
static void run(uint32_t, const AheadInput *in) { two(in->pad[0], in->pad[1]); }

static double real_speed(uint32_t id, double at) {   // most pixels per step around this moment, really
    double most = 0;
    const ActorRecord *last = nullptr;
    for (double t = at - 16; t <= at + 4; t++) {
        const ActorStep *s = truth(t);
        const ActorRecord *r = s ? by_id(*s, id) : nullptr;
        if (r && last) {
            const double d = hypot((double) r->x - last->x, (double) r->y - last->y) / 4096;
            if (d < 64) most = std::max(most, d);
        }
        last = r;
    }
    return most;
}

static double off_way(uint32_t id, double at, double x, double y) {  // distance to the real way of the last and next steps
    double best = 1e9;
    const ActorRecord *last = nullptr;
    for (double t = at - 20; t <= at + 4; t++) {
        const ActorStep *s = truth(t);
        const ActorRecord *r = s ? by_id(*s, id) : nullptr;
        if (r && last && abs(r->x - last->x) < 64 * 4096) {
            const double px = turn(x - last->x), dx = r->x - last->x, dy = r->y - last->y, l = dx * dx + dy * dy;
            double u = l > 0 ? (px * dx + (y - last->y) * dy) / l : 0;
            u = u < 0 ? 0 : u > 1 ? 1 : u;
            best = std::min(best, hypot(px - u * dx, y - last->y - u * dy) / 4096);
        }
        last = r;
    }
    return best;
}

static void draw(double present, double ms) {
    const ActorStep *now_true = truth(present);
    if (!now_true) return;
    const ActorRecord *he = slot(*now_true, 1 - sOwn), *me = slot(*now_true, sOwn);
    const double gap = he && me ? hypot(turn((double) he->x - me->x), (double) he->y - me->y) / 4096 : 1e9;
    for (Way &w : sWays) {
        std::map<uint32_t, ActorRecord> there;
        std::vector<ViewActor> list;
        static ViewActor out[ACTOR_MAX + 32];
        if (w.kind == 2) {
            const int n = partner_draw(w.view, present, sFinal, sOwn, ms, out);
            list.assign(out, out + n);
            partner_results(w.view, w.result);
        } else {
            auto a = sNow.find((uint32_t) floor(present));
            if (a == sNow.end()) continue;
            for (int i = 0; i < a->second.count; i++) {
                const ActorRecord *rec;
                double at[2];
                if (!lerp(present, a->second.actor[i].id, at, &rec)) continue;
                ViewActor v = {a->second.actor[i].id, rec->slot == sOwn + 1 ? (uint32_t) VIEW_OWN : 0u, present, at[0], at[1], 0, {at[0], at[1], 0}, rec, rec};
                if (w.kind == 1) {
                    double o[3];
                    w.smooth.offset(v.id, sMs, o);
                    v.x += o[0] * 4096, v.y += o[1] * 4096;
                }
                list.push_back(v);
            }
            memcpy(w.result, a->second.result, sizeof w.result);
        }
        w.frames++;
        // At the moment of a hit: how far is the shown gap between the two from the real one?
        for (uint32_t e : sTouch) {
            if (!(present >= e && present < e + ms * 0.06)) continue;
            const ViewActor *a = nullptr, *b = nullptr;
            for (const ViewActor &v : list) {
                if (v.to->slot == sOwn + 1) a = &v;
                if (v.to->slot == 2 - sOwn) b = &v;
            }
            if (a && b && me && he) w.touch.push_back(hypot(turn((b->x - a->x) - (he->x - me->x)), (b->y - a->y) - (he->y - me->y)) / 4096);
        }
        for (const ViewActor &v : list) {
            there[v.id] = *v.to;
            if (v.flags & VIEW_OWN) {
                double at[2];
                const ActorRecord *rec;
                if (w.kind == 2 && lerp(present, v.id, at, &rec) && hypot(turn(at[0] - v.x), at[1] - v.y) > 0.3 * 4096) w.own_off++, w.own_most = std::max(w.own_most, hypot(turn(at[0] - v.x), at[1] - v.y) / 4096);
                continue;
            }
            const bool partner = v.to->slot == 2 - sOwn;
            if (!partner) continue;
            const double speed = real_speed(v.id, present);
            if (w.any) {
                const double move = hypot(turn(v.x - w.last_x), v.y - w.last_y) / 4096;
                if (move < 64) {
                    const double more = move - speed * ms * 0.06;
                    if (more > 0) w.excess.push_back(more);
                    if (more > 1) w.pops.push_back(move);
                }
            }
            w.last_x = v.x, w.last_y = v.y, w.any = true;
            w.delay.push_back((present - v.step) / 0.06);
            if (gap < 48) w.near_delay.push_back((present - v.step) / 0.06);
            if (he) w.error.push_back(hypot(turn(he->x - v.x), he->y - v.y) / 4096);
            w.off.push_back(off_way(v.id, present, v.x, v.y));
            // Inside a wall or the ground? 6 pixels above the feet
            double deep = 0;
            while (deep < 40 && actors_solid((int32_t) v.x, (int32_t) (v.y + (6 + deep) * 4096))) deep++;
            if (deep > 0) w.sunk++;
            w.deepest = std::max(w.deepest, deep);
            // A new action of the partner, when does it show?
            for (double t = present - 24; t <= present + 1; t++) {
                const ActorStep *s = truth(t), *p = truth(t - 1);
                const ActorRecord *r = s ? slot(*s, 1 - sOwn) : nullptr, *q = p ? slot(*p, 1 - sOwn) : nullptr;
                if (r && q && r->state != q->state && v.to->state == r->state && v.step >= s->step - 1.01 && !w.onset.count(s->step))
                    w.onset[s->step] = (present - s->step) / 0.06;
            }
            if (w.name.size()) w.strip.push_back({true, v.x / 4096, v.y / 4096, v.step, v.to->state, v.to->animation});
        }
        // Things that came or went although that never happened
        auto lives = [&](const ActorRecord &q, double from, double to) {   // by kind and place: numbers change
            for (double t = from; t <= to; t++) {
                const ActorStep *s = truth(t);
                for (int i = 0; s && i < s->count; i++)
                    if (s->actor[i].kind == q.kind && hypot(turn((double) s->actor[i].x - q.x), (double) s->actor[i].y - q.y) < 48 * 4096) return true;
            }
            return false;
        };
        for (auto &o : w.there)
            if (![&] { for (auto &n : there) if (n.second.kind == o.second.kind && hypot(turn((double) n.second.x - o.second.x), (double) n.second.y - o.second.y) < 48 * 4096) return true; return false; }() && lives(o.second, present + 3, present + 9)) {
                if (w.told.insert({(uint32_t) o.second.kind << 16 | (uint32_t) (o.second.x >> 18 & 0xffff), (uint32_t) present / 30}).second) w.wrong++;
            }
        for (auto &o : there)
            if (![&] { for (auto &n : w.there) if (n.second.kind == o.second.kind && hypot(turn((double) n.second.x - o.second.x), (double) n.second.y - o.second.y) < 48 * 4096) return true; return false; }() && w.frames > 1 && !lives(o.second, present - 14, present + 3))
                if (w.told.insert({(uint32_t) o.second.kind << 16 | (uint32_t) (o.second.x >> 18 & 0xffff), (uint32_t) present / 30}).second) w.wrong++;
        w.there = there;
        // Counters, damage, power
        if (w.frames > 1)
            for (int p = 0; p < 2; p++) {
                int right = 0;
                const int32_t *shown = &w.result[p].lives;
                for (double t = present - 24; t <= present + 2; t++) {
                    const ActorStep *s = truth(t);
                    if (s && !memcmp(&s->result[p], shown, sizeof(ActorResult))) right = 1;
                }
                if (!right && w.told.insert({0xf0000000u + (uint32_t) p, (uint32_t) present / 30}).second) {
                    w.wrong++;
                    const ActorResult &r = w.result[p], &t = now_true->result[p];
                    if (w.kind == 2 && sTell) printf("    step %.1f player %d shows lives %d coins %d score %d stars %d power %d hurt %d, really %d %d %d %d %d %d\n", present, p + 1, r.lives, r.coins, r.score,
                                                     r.stars, r.power, r.hurt, t.lives, t.coins, t.score, t.stars, t.power, t.hurt);
                }
            }
    }
}

static double pct(std::vector<double> &v, double at) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[(size_t) ((double) (v.size() - 1) * at)];
}

static void replay(double ping, double fps, const char *strip) {
    if (state_import(sStart.data(), sStart.size())) printf("import failed\n"), exit(2);
    sNow.clear();
    for (Way &w : sWays) {
        Way n;
        n.name = w.name, n.kind = w.kind, n.rules = w.rules, n.view = w.view;
        if (n.view) partner_clear(n.view), n.rules.ring_px = sRing, partner_set_rules(n.view, &n.rules);
        w = n;
    }
    AheadConfig c = {};
    c.rate = RATE;
    c.show = 2;
    c.back = 20;
    c.local = 1u << sOwn;
    c.remote = 2u >> sOwn;
    c.run = run;
    c.after = after;
    int64_t now = RATE;
    ahead_stamp((uint32_t) sOwn, 0, -1, -1, 1);
    if (ahead_start(&c, now + RATE / 60)) printf("cannot start\n"), exit(2);
    after(hw_frame, 0);
    sFinal = hw_frame;
    struct Event { int64_t time; int what; uint32_t step, pad; };   // 0 own press, 1 partner's early change, 2 partner's step is complete
    std::vector<Event> list;
    uint32_t before[2] = {0, 0};
    double done = 0;
    for (size_t i = 0; i < sMatch.size(); i++) {
        const uint32_t step = sFirst + (uint32_t) i + 1;
        const double from = (double) ahead_step_time(step - 1), len = RATE / 60.0;
        for (int p = 0; p < 2; p++) {
            const uint32_t pad = sMatch[i].p[p];
            if (pad == before[p]) continue;
            before[p] = pad;
            const double t = from + 1 + uniform() * (len - 3);
            if (p == sOwn) list.push_back({(int64_t) t, 0, step, pad});
            else {
                const double arrives = t + (ping / 2 - 5 * log(uniform())) * 1000;
                list.push_back({(int64_t) arrives, 1, step, pad});
                done = std::max(done, arrives + 1);   // a step is complete only with all its changes
            }
        }
        done = std::max(done, from + len + (ping / 2 - 5 * log(uniform())) * 1000);
        list.push_back({(int64_t) done, 2, step, 0});
    }
    std::stable_sort(list.begin(), list.end(), [](const Event &a, const Event &b) { return a.time < b.time; });
    // Buttons that arrive in another order than they were pressed would be sorted by the network code
    const double frame = RATE / fps;
    double next = (double) now + 3 * frame;
    size_t e = 0;
    std::map<uint32_t, ActorStep> last;   // what the last frame was made of
    const int64_t end = ahead_step_time(sFirst + (uint32_t) sMatch.size() - 30);
    auto work = [&] {
        for (int i = 0; i < 100; i++) {
            const int did = ahead_work(now);
            if (!did) break;
            if (did & AHEAD_DID_RUN) now += 500;
        }
        sFinal = ahead_final_step();
    };
    while (now < end) {
        int64_t until = std::min((int64_t) ceil(next), ahead_next_time());
        if (e < list.size()) until = std::min(until, list[e].time);
        if (until > now) now = until;
        for (; e < list.size() && list[e].time <= now; e++) {
            const Event &v = list[e];
            if (v.what == 0) ahead_stamp((uint32_t) sOwn, v.pad, -1, -1, v.time);
            else if (v.what == 1) {
                const AheadStamp s = {0, v.step, 0, (uint32_t) (1 - sOwn), v.pad, v.pad, -1, -1, 0};
                ahead_partner(&s);
            } else ahead_partner_done((uint32_t) (1 - sOwn), v.step);
        }
        work();
        while (next <= (double) now) {
            const uint32_t due = ahead_due_step((int64_t) next);
            sPresent = due + (next - (double) ahead_step_time(due)) / (RATE / 60.0);
            sMs = next / 1000;
            // smooth.h: what does the same moment look like in the pictures of the last frame?
            for (Way &w : sWays) {
                if (w.kind != 1 || last.empty()) continue;
                const auto a = sNow.find(due);
                if (a == sNow.end()) continue;
                w.smooth.own_ms = 4;
                const ActorRecord *me = slot(a->second, sOwn);
                w.smooth.own[0] = me ? me->id : 0;
                for (int i = 0; i < a->second.count; i++) {
                    const uint32_t id = a->second.actor[i].id;
                    double x[2], y[2];
                    const ActorRecord *r;
                    if (!lerp(sPresent, id, x, &r)) continue;
                    std::swap(sNow, last);
                    const bool was = lerp(sPresent, id, y, &r) && sNow.count(due + 1);
                    std::swap(sNow, last);
                    if (!was) continue;
                    const double by[3] = {(y[0] - x[0]) / 4096, (y[1] - x[1]) / 4096, 0};
                    if (fabs(by[0]) + fabs(by[1]) > 0.02) w.smooth.moved(id, by, sMs);
                }
            }
            draw(sPresent, frame / 1000);
            while (!sNow.empty() && sNow.begin()->first + 40 < due) sNow.erase(sNow.begin());
            last.clear();
            for (auto i = sNow.lower_bound(due > 2 ? due - 2 : 0); i != sNow.end(); ++i) last[i->first] = i->second;
            next += frame;
        }
    }
    AheadStats st;
    ahead_get_stats(&st);
    // The steps that became real must be those of the match
    int differ = 0;
    for (auto &s : sNow)
        if (s.first <= sFinal && truth(s.first)) {
            const ActorStep &t = *truth(s.first);
            for (int p = 0; p < 2; p++) {
                const ActorRecord *a = slot(s.second, p), *b = slot(t, p);
                differ += !a != !b || (a && (a->x != b->x || a->y != b->y));
            }
        }
    ahead_stop();
    state_drop_after(0);
    const double minutes = (double) sMatch.size() / 3600;
    printf("ping %.0f ms, %.0f fps, own player %d: %u corrections by the scheduler, end %s\n", ping, fps, sOwn + 1, st.corrections, differ ? "DIFFERENT FROM THE MATCH" : "equal to the match");
    for (Way &w : sWays) {
        std::vector<double> on;
        for (auto &o : w.onset) on.push_back(o.second);
        const double pops = (double) w.pops.size() / minutes;
        if (differ) continue;
        printf("  %-16s pops/min %5.0f median %4.1f 95%% %4.1f most %4.1f px | beyond real speed 99.9%% %4.1f most %4.1f px/frame | wrong/min %4.1f | behind: all %3.0f near %3.0f ms, new action shown after %3.0f (95%% %3.0f) ms | "
               "away from true place median %4.1f 95%% %4.1f | off the true way 99%% %4.1f most %4.1f px | own character glides in %d frames, most %.1f px | gap at a hit wrong by median %.1f 95%% %.1f most %.1f (%d) | inside solid ground in %d frames, most %.1f px\n",
               w.name.c_str(), pops, pct(w.pops, 0.5), pct(w.pops, 0.95), pct(w.pops, 1), pct(w.excess, 0.999), pct(w.excess, 1), w.wrong / minutes, pct(w.delay, 0.5), pct(w.near_delay, 0.5),
               pct(on, 0.5), pct(on, 0.95), pct(w.error, 0.5), pct(w.error, 0.95), pct(w.off, 0.99), pct(w.off, 1), w.own_off, w.own_most, pct(w.touch, 0.5), pct(w.touch, 0.95), pct(w.touch, 1), (int) w.touch.size(), w.sunk, w.deepest);
        if (strip)
            if (FILE *f = fopen((std::string(strip) + "_" + w.name + ".csv").c_str(), "w")) {
                for (const Shot &s : w.strip) fprintf(f, "%.2f,%.2f,%.3f,%x,%d\n", s.x, s.y, s.tau, s.state, s.animation);
                fclose(f);
            }
    }
}

int main(int argc, char **argv) {
    host_install_crash_reports();
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 5) return printf("partner_test ROM KEYS1 KEYS2 MATCH [options]\n"), 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return printf("no ROM\n"), 1;
    fseek(f, 0, SEEK_END);
    sRom.resize((size_t) ftell(f));
    fseek(f, 0, SEEK_SET);
    if (fread(sRom.data(), 1, sRom.size(), f) != sRom.size()) return 1;
    fclose(f);
    if (!read_keys(argv[2], 0) || !read_keys(argv[3], 1)) return printf("no keys\n"), 1;
    std::vector<double> pings = {80, 160, 220};
    double fps = 144;
    int make = 0, kinds = 0;
    const char *strip = nullptr;
    PartnerRules normal;
    partner_rules(&normal);
    sWays.resize(3);
    sWays[0].name = "newest guess", sWays[0].kind = 0;
    sWays[1].name = "faded 35 ms", sWays[1].kind = 1;
    sWays[2].name = "partner view", sWays[2].kind = 2, sWays[2].rules = normal;
    for (int i = 5; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--ping") {
            pings.clear();
            for (char *w = strtok(argv[++i], ","); w; w = strtok(nullptr, ",")) pings.push_back(atof(w));
        } else if (a == "--fps") fps = atof(argv[++i]);
        else if (a == "--own") sOwn = atoi(argv[++i]);
        else if (a == "--seed") sSeed = (unsigned) atoi(argv[++i]);
        else if (a == "--strip") strip = argv[++i];
        else if (a == "--ring") sRing = atof(argv[++i]);
        else if (a == "--tell") sTell = 1;
        else if (a == "--kinds") kinds = 1;
        else if (a == "--make") make = atoi(argv[++i]), sSeed = (unsigned) atoi(argv[++i]);
        else if (a == "--rule" && i + 8 < argc) {
            Way w;
            w.name = argv[i + 1], w.kind = 2, w.rules = {atof(argv[i + 2]), atof(argv[i + 3]), atof(argv[i + 4]), atof(argv[i + 5]), atof(argv[i + 6]), atof(argv[i + 7]), atoi(argv[i + 8]), 0};
            i += 8;
            sWays.push_back(w);
        }
    }
    for (Way &w : sWays) w.view = w.kind == 2 ? partner_new() : nullptr;
    hw_fixed_clock = 1;
    snd_muted = 1;
    hw_no_draw = 1;
    if (!to_level()) return printf("the level was not reached\n"), 1;
    state_open(STATE_MAX_SAVES);
    sStart.resize(state_export(nullptr, 0));
    sStart.resize(state_export(sStart.data(), sStart.size()));
    if (make) make_match(argv[4], make);
    if (state_import(sStart.data(), sStart.size())) return printf("import failed\n"), 1;
    f = fopen(argv[4], "r");
    unsigned x, y;
    while (f && fscanf(f, "%x %x", &x, &y) == 2) sMatch.push_back({{(uint16_t) x, (uint16_t) y}});
    if (f) fclose(f);
    if (sMatch.empty()) return printf("no match\n"), 1;
    sFirst = hw_frame;
    std::map<int, int> kind;
    int hurt = 0, stomp = 0, gone = 0, lowest = INT32_MAX, highest = INT32_MIN;
    double close = 0, wrap = 0;
    for (size_t i = 0; i <= sMatch.size(); i++) {
        ActorStep s;
        s.step = hw_frame;
        actors_read(&s);
        if (!sTrue.empty()) {
            const ActorStep &o = sTrue.back();
            for (int k = 0; k < s.count; k++)
                if (!by_id(o, s.actor[k].id)) kind[s.actor[k].kind]++;
            for (int k = 0; k < o.count; k++) gone += !by_id(s, o.actor[k].id);
            for (int p = 0; p < 2; p++) {
                hurt += s.result[p].hurt && !o.result[p].hurt;
                stomp += s.result[p].score != o.result[p].score || s.result[p].stars != o.result[p].stars || s.result[p].lives != o.result[p].lives;
                const ActorRecord *a = slot(s, p), *b = slot(o, p);
                if (a && b && abs(a->x - b->x) > 256 * 4096) wrap = wrap ? std::min(wrap, floor(abs(a->x - b->x) / 4096.0 / 16 + 0.5) * 16) : floor(abs(a->x - b->x) / 4096.0 / 16 + 0.5) * 16;
                if (a) lowest = std::min(lowest, a->x), highest = std::max(highest, a->x);
            }
        }
        const ActorRecord *a = slot(s, 0), *b = slot(s, 1);
        close += a && b && hypot((double) a->x - b->x, (double) a->y - b->y) < 64 * 4096;
        sTrue.push_back(s);
        if (i < sMatch.size()) two(sMatch[i].p[0], sMatch[i].p[1]);
    }
    if (state_scene() != 3) printf("the match ended before the recording did\n");
    if (sRing < 0) sRing = wrap;
    find_touches();
    printf("match: %.0f s, players within 64 px %.0f %% of the time, %d times hurt, %d counter changes, %d things gone, places %d..%d px, ring %.0f px, %d hits between the players\n", (double) sMatch.size() / 60,
           100 * close / (double) sTrue.size(), hurt, stomp, gone, lowest / 4096, highest / 4096, sRing, (int) sTouch.size());
    if (kinds) for (auto &k : kind) printf("  new things of kind %d: %d\n", k.first, k.second);
    for (double p : pings) replay(p, fps, strip);
    state_close();
    hw_shutdown();
    return 0;
}
