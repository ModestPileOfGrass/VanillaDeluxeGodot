// Sound of an online game: plays one match of two players again and again with the partner's buttons arriving late, and
// compares every sound that is heard with the same match without delay. Opens no sound device.
//
//   sound_online_test ROM KEYS1 KEYS2 MATCH [--ping MS,MS] [--verbose]      files as for partner_test.cpp
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../coop/coop.h"
#include "../hw/snd_internal.h"
#include "ahead.h"
#include "host_sound.h"
#include "platform.h"
#include "state.h"

static const int64_t RATE = 1000000;
static std::vector<uint8_t> sRom, sStart;
struct Pads { uint16_t p[2]; };
static std::vector<Pads> sMatch;
static uint32_t sFirst;
static unsigned sSeed;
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

struct Heard { uint32_t step, from, key, end; int owner; bool found, by_command; };
static std::vector<Heard> sTrue, sGot;
static std::vector<int16_t> sGame, sShown;
static bool sKeep;

static void heard(uint32_t step, uint32_t from, uint32_t key, int owner) { sGot.push_back({step, from, key, 0, owner, false, false}); }
static void ended(uint32_t step, uint32_t from, uint32_t key, int by_command) {
    Heard *best = nullptr;  // two of the same kind can sound at once
    for (auto &g : sGot)
        if (g.key == key && g.end == 0 && abs((int) (g.from - from)) < 12 && (!best || abs((int) (g.from - from)) < abs((int) (best->from - from)))) best = &g;
    if (best) best->end = step, best->by_command = by_command;
}

static std::vector<Pads> sUsed;  // buttons of the last run of each step
static void run(uint32_t step, const AheadInput *in) {
    const size_t at = step - sFirst - 1;
    if (at < sUsed.size()) sUsed[at] = {{(uint16_t) in->pad[0], (uint16_t) in->pad[1]}};
    two(in->pad[0], in->pad[1]);
    if (!sKeep) return;
    int16_t part[AHEAD_SOUND * 2];
    const int n = std::min(snd_ready(), (int) AHEAD_SOUND);
    snd_mix(part, n);
    sGame.insert(sGame.end(), part, part + n * 2);
}

static int replay(double ping, int own, unsigned seed) {  // returns how many steps had other buttons than the match
    if (state_import(sStart.data(), sStart.size())) printf("import failed\n"), exit(2);
    sGot.clear(), sShown.clear(), sGame.clear();
    sSeed = seed;
    sUsed.assign(sMatch.size(), Pads());
    int16_t rest[256 * 2];
    while (snd_ready() > 0) snd_mix(rest, std::min(snd_ready(), 256));
    AheadConfig c = {};
    c.rate = RATE;
    c.show = ping < 0 ? 0 : 2;
    c.back = 20;
    c.local = 1u << own;
    c.remote = 2u >> own;
    c.run = run;
    int64_t now = RATE;
    sound_show_own(own);
    ahead_stamp((uint32_t) own, 0, -1, -1, 1);
    if (ahead_start(&c, now + RATE / 60)) printf("cannot start\n"), exit(2);
    struct Event { int64_t time; int what; uint32_t step, pad; };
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
            if (p == own) list.push_back({(int64_t) t, 0, step, pad});
            else {
                const double arrives = ping < 0 ? from - 5 * len : t + (ping / 2 - 5 * log(uniform())) * 1000;
                list.push_back({(int64_t) arrives, 1, step, pad});
                done = std::max(done, arrives + 1);
            }
        }
        done = std::max(done, ping < 0 ? from - 4 * len : from + len + (ping / 2 - 5 * log(uniform())) * 1000);
        list.push_back({(int64_t) done, 2, step, 0});
    }
    std::stable_sort(list.begin(), list.end(), [](const Event &a, const Event &b) { return a.time < b.time; });
    size_t e = 0;
    const int64_t end = ahead_step_time(sFirst + (uint32_t) sMatch.size() - 30);
    while (now < end) {
        int64_t until = ahead_next_time();
        if (e < list.size()) until = std::min(until, list[e].time);
        now = until > now ? until : now + 100;
        for (; e < list.size() && list[e].time <= now; e++) {
            const Event &v = list[e];
            if (v.what == 0) ahead_stamp((uint32_t) own, v.pad, -1, -1, v.time);
            else if (v.what == 1) {
                const AheadStamp s = {0, v.step, 0, (uint32_t) (1 - own), v.pad, v.pad, -1, -1, 0};
                ahead_partner(&s);
            } else ahead_partner_done((uint32_t) (1 - own), v.step);
        }
        for (int i = 0; i < 100; i++) {
            const int did = ahead_work(now);
            if (!did) break;
            if (did & AHEAD_DID_RUN) now += 500;
        }
        int16_t part[2048 * 2];
        for (int n; (n = ahead_take_sound(part, 2048)) > 0;) sShown.insert(sShown.end(), part, part + n * 2);
    }
    ahead_stop();
    int other = 0;
    for (size_t i = 0; i + 40 < sMatch.size(); i++) other += memcmp(&sUsed[i], &sMatch[i], sizeof(Pads)) != 0;
    return other;
}

int main(int argc, char **argv) {
    if (argc < 5) return printf("see the head of the file\n"), 2;
    host_install_crash_reports();
    hw_no_draw = 1, hw_fixed_clock = 1;
    bool verbose = false;
    std::vector<double> pings = {80, 160, 220};
    for (int i = 5; i < argc; i++) {
        if (!strcmp(argv[i], "--verbose")) verbose = true;
        else if (!strcmp(argv[i], "--ping") && ++i < argc) {
            pings.clear();
            for (char *w = strtok(argv[i], ","); w; w = strtok(nullptr, ",")) pings.push_back(atof(w));
        }
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    fseek(f, 0, SEEK_END), sRom.resize((size_t) ftell(f)), rewind(f);
    fread(sRom.data(), 1, sRom.size(), f), fclose(f);
    if (!read_keys(argv[2], 0) || !read_keys(argv[3], 1) || !to_level()) return printf("the level was not reached\n"), 2;
    f = fopen(argv[4], "r");
    unsigned a, b;
    while (f && fscanf(f, "%x %x", &a, &b) == 2) sMatch.push_back({{(uint16_t) a, (uint16_t) b}});
    sFirst = hw_frame;
    if (state_open(STATE_MAX_SAVES)) return 2;
    sStart.resize(state_export(nullptr, 0));
    sStart.resize(state_export(sStart.data(), sStart.size()));
    sound_show_heard = heard, sound_show_ended = ended;
    int bad = 0;

    // Without delay: the second driver must sound exactly like the game's own
    sKeep = true;
    replay(-1, 0, 77);
    sKeep = false;
    sTrue = sGot;
    const size_t n = std::min(sGame.size(), sShown.size());
    size_t other = 0, first = n;
    int64_t power = 0;
    for (size_t i = 0; i < n; i++) first = first == n && abs(sGame[i] - sShown[i]) > 1 ? i : first, other += abs(sGame[i] - sShown[i]) > 1, power += abs(sGame[i]);
    printf("no delay: %zu sounds, %zu samples, loudness %.0f, %zu differ from the game's own sound (first %zu)\n", sTrue.size(), n, n ? (double) power / n : 0, other, first);
    bad += other > n / 50 || n == 0 || power == 0;  // sounds that began before the match go on from another place in a wave

    for (int own = 0; own < 2; own++)
        for (double ping : pings) {
            // A press right at the edge of a step can count for the next one. Then it is another match: try other moments
            int other = 1;
            for (unsigned seed = 77; other && seed < 85; seed++) other = replay(ping, own, seed);
            if (other) printf("player %d, ping %3.0f ms: no run with the buttons of the match, not compared\n", own + 1, ping), bad++;
            if (other) continue;
            for (auto &t : sTrue) t.found = false;
            int doubled = 0, unreal = 0, unrealOwn = 0, cut = 0, stolen = 0, ownLate = 0, count = 0, ownCount = 0;
            double wait = 0;
            const uint32_t last = sFirst + (uint32_t) sMatch.size() - 60;
            for (auto &g : sGot) {
                Heard *best = nullptr;
                for (auto &t : sTrue)
                    if (t.key == g.key && !t.found && abs((int) (t.step - g.from)) <= 8 && (!best || abs((int) (t.step - g.from)) < abs((int) (best->step - g.from)))) best = &t;
                if (!best) {
                    bool same = false;
                    for (auto &t : sTrue) same |= t.key == g.key && abs((int) (t.step - g.from)) <= 8;
                    same ? doubled++ : g.owner == own + 1 ? unrealOwn++ : unreal++;
                    if (verbose) printf("  step %u key %x owner %d: %s\n", g.from, g.key, g.owner, same ? "twice" : "did not happen");
                    continue;
                }
                best->found = true;
                if (g.owner == own + 1) ownCount++, ownLate += g.step > best->step + 1;
                else count++, wait += (int) (g.step - best->step);
                if (g.end && best->end && g.end < last && (int) (g.end - g.step) + 3 < (int) (best->end - best->step)) {
                    // Without a command it lost its channel to a more important sound, as happens on the console, too
                    g.by_command ? cut++ : stolen++;
                    if (verbose) printf("  step %u key %x owner %d: %u steps instead of %u\n", g.from, g.key, g.owner, g.end - g.step, best->end - best->step);
                }
            }
            int missing = 0;
            for (auto &t : sTrue) {
                missing += !t.found && t.step < last;
                if (verbose && !t.found && t.step < last) printf("  step %u key %x owner %d: missing\n", t.step, t.key, t.owner);
            }
            SoundShowStats s;
            sound_show_stats(&s);
            printf("player %d, ping %3.0f ms: %zu heard, missing %d, twice %d, cut off %d (channel taken %d), never happened %d (own %d). own %d, late %d; others %d, %.1f steps later on average\n", own + 1,
                   ping, sGot.size(), missing, doubled, cut, stolen, unreal, unrealOwn, ownCount, ownLate, count, count ? wait / count : 0);
            bad += missing + doubled + cut + unreal;
        }
    printf(bad ? "FAILED\n" : "all passed\n");
    return bad != 0;
}
