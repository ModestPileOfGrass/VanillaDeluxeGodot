// The real game online: start this program once per player, on one PC, with a simulated bad connection between them.
//
//   net_core_test ROM --place P --players N --port PORT --peer PORT ... [options]
//   --seconds S        play so long (default 60)
//   --bad D,J,L[,B,C,O] one way delay ms, average jitter ms, loss 0..1, bursts, doubled, overtaken 0..1, for what this program sends
//   --breaks EVERY,MS  nothing gets through for MS, about every EVERY seconds
//   --keys FILE        buttons until the level starts, lines "from to BUTTONS" in turns (as core_test)
//   --versus           Mario vs. Luigi for two: everybody has a character. --keys once per player, lines as in coop_test
//   --same-view        everybody shows player 1's view: then the complete states can be compared
//   --driver P         whose buttons move the only player there is (default 0), -1 = both together
//   --random           wild buttons instead of a person's
//   --no-early         send buttons with the steps only.  --no-early-back  correct at the next step only
//   --delay N          steps of input delay (default 0)
//   --show N           see ahead.h (default 2)
//   --minigames G      2 to 4 players in the minigames, player 1 chooses game G. --seed S, --tour, --leave-at SECOND
//   --break-at STEP    changes the game's memory on this PC there, to see the repair
//   --break-hidden     the same after the checksum was taken: the last equal step is damaged, too
//   --hitch AT,MS      the game thread sleeps for MS at that second
//   --log FILE         everything for net_report.py.  --state FILE  the complete final state
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <timeapi.h>
#include <atomic>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "ahead.h"
#include "coop.h"
#include "../../coop/group.h"
#include "../../coop/tests/mini_players.h"
#include "platform.h"
#include "state.h"
#include "../hub.h"
#include "../net_ahead.h"
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "advapi32.lib")

using namespace net;

static std::vector<uint8_t> read_file(const char *path) {
    std::vector<uint8_t> d;
    if (FILE *f = fopen(path, "rb")) {
        fseek(f, 0, SEEK_END);
        d.resize((size_t) ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear();
        fclose(f);
    }
    return d;
}

struct Key { int player, kind, nth, from, to; unsigned pad; };
static std::vector<Key> sKeys;
static void read_keys(const char *path) {
    static int files;
    static const char *names[] = {"A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L", "X", "Y"};
    if (FILE *f = fopen(path, "r")) {
        char line[256], keys[100];
        while (fgets(line, sizeof line, f)) {
            Key k = {files, -1, 0, 0, 0, 0};
            char *at = line;
            if (*at == '@') k.kind = strtol(at + 1, &at, 10);
            if (*at == '#' && at != line) k.nth = strtol(at + 1, &at, 10);
            if (line[0] == '#' || sscanf(at, "%d %d %99s", &k.from, &k.to, keys) != 3) continue;
            for (char *w = strtok(keys, "+"); w; w = strtok(nullptr, "+"))
                for (int b = 0; b < 12; b++) if (!strcmp(names[b], w)) k.pad |= 1u << b;
            sKeys.push_back(k);
        }
        fclose(f);
        files++;
    }
}

static std::vector<uint8_t> sRom;
static bool sVersus, sSameView, sMinigames;
static int sPlace;
static int sDriver = 0, sBreakAt = -1;
static bool sLogOn;
static NetAhead *sAhead;

// ---------------------------------------------------------------- log, read by net_report.py: one text line each
//  R end_us start_us step pad0 pad1 x0 y0 x1 y1 due_us shown things      a step ran (things: a number for the list of objects)
//  P us step pad                                   own buttons changed, counting for this step
//  W begin_us end_us did                           one piece of work of the game thread
static std::vector<std::string> sLines;
static void note(const char *format, ...) {
    if (!sLogOn) return;
    char t[200];
    va_list v;
    va_start(v, format);
    vsnprintf(t, sizeof t, format, v);
    va_end(v);
    sLines.push_back(t);
}

static Micros sRunStart;
static uint32_t sPads[2];
static bool sDraw = true, sBreakHidden;
static uint32_t sStep;
static int sResults, sWanted, sStopAt;    // --results: everybody stops 240 steps after so many results
// Something goes wrong on this PC only: the number of coins. Again after every correction, until the other PC has noticed it
// (sBreakAt = -1 in main).
static void break_game(uint32_t step) {
    if (!sAhead || sBreakAt < 0 || (int) (step - sAhead->first()) != sBreakAt) return;
    extern int gCoinCounts[2] __asm__("_gCoinCounts");
    gCoinCounts[0] += 7;
}
static void before(uint32_t step, int shown) {
    sStep = step;
    hw_no_draw = !(sDraw && shown);       // steps that nobody will see need no picture
    sRunStart = now_us();
}
static void run(const Input in[MAX_PLAYERS]) {
    const Input &a = in[sDriver < 0 ? 0 : sDriver];
    const uint32_t pad = sDriver < 0 ? (uint32_t) (in[0].pad | in[1].pad | in[2].pad | in[3].pad) : a.pad;
    sPads[0] = in[0].pad;
    sPads[1] = in[1].pad;
    if (sVersus || sMinigames) {
        CoopPad pads[COOP_MAX_PLAYERS];
        for (int p = 0; p < COOP_MAX_PLAYERS; p++)
            pads[p] = {in[p].pad, (int16_t) (in[p].touch ? in[p].x : -1), (int16_t) (in[p].touch ? in[p].y : -1)};
        coop_step(pads);
    } else hw_step(pad, a.touch ? a.x : -1, a.y);
    if (!sBreakHidden) break_game(sStep);
}
// Minigames: what the made-up player sees, and a line for every scene that is certain
static void look(uint32_t step) {
    const int was = sLook[0];
    coop_minigames_look(sLook);
    sSince = sLook[0] == was ? sSince + 1 : 0;
    static struct { uint32_t step; int32_t look[11]; } seen[64];
    seen[step % 64].step = step;
    memcpy(seen[step % 64].look, sLook, sizeof sLook);
    static uint32_t told;
    static int scene;
    if (!sAhead) return;
    if (!told) told = sAhead->first();
    for (const uint32_t end = ahead_final_step(); told < end; told++) {
        const auto &s = seen[told % 64];
        if (s.step != told || s.look[0] == scene) continue;
        if (scene >= 0x166 && scene <= 0x180 && ++sResults == sWanted) sStopAt = (int) (told - sAhead->first()) + 240;
        scene = s.look[0];
        printf("[P%d] step %d scene %03x game %d ranks %d %d %d %d\n", sPlace + 1, (int) (told - sAhead->first()), scene, s.look[1], s.look[3], s.look[4], s.look[5], s.look[6]);
    }
}
static void after(uint32_t step, int shown) {
    if (sBreakHidden) break_game(step);
    if (sMinigames) look(step);
    if (!sLogOn) return;
    int at[2][2] = {};
    unsigned size;
    for (int p = 0; p < 2; p++)
        if (const int *o = state_scene() == 3 ? (const int *) state_player_memory(p, &size) : nullptr) at[p][0] = o[0x60 / 4], at[p][1] = o[0x64 / 4];
    static LARGE_INTEGER rate;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    const int64_t due = ahead_step_time(step);
    static uint32_t poses[4 * 256];
    uint32_t things = 0;
    for (int i = 1, n = state_poses(poses, 256); i < n; i++) things = things * 31 + poses[i * 4];
    note("R %lld %lld %d %x %x %d %d %d %d %lld %d %x", now_us(), sRunStart, (int) (step - sAhead->first()), sPads[0], sPads[1], at[0][0], at[0][1],
         at[1][0], at[1][1], due / rate.QuadPart * 1000000 + due % rate.QuadPart * 1000000 / rate.QuadPart, shown, things);
}

struct CoreGame : Game {
    void save(Step) override {}
    bool load(Step) override { return false; }
    void forget_before(Step) override {}
    void run(Step, const Input *, bool) override {}
    uint32_t checksum() override { return net_ahead_checksum(); }
};

// Boots and plays the keys until the level runs. The same on every PC.
static bool prepare(void *, const Setup &) {
    if (state_is_open()) state_close();
    if (sMinigames) {
        if (!hw_rom && hw_boot(sRom.data(), (uint32_t) sRom.size())) return false;
        CoopSession session = {COOP_MINIGAMES, sPlayers, sPlace, 0, sSeed, 0, {}, {}};
        const int error = group_start(&session, 0);
        if (error) printf("group_start: %d %s\n", error, group_error());
        return !error;
    }
    if (hw_boot(sRom.data(), (uint32_t) sRom.size())) return false;
    if (sVersus) {
        CoopSession session = {COOP_VERSUS, 2, sSameView ? 0 : sPlace, COOP_START_VERSUS, 1, 0, {}};
        if (coop_start(&session)) return false;
    }
    int after_start = 0, scene = -1, since = 0, count[400] = {};
    const int draw = hw_no_draw;
    hw_no_draw = 1;
    for (int i = 0; i < 20000 && after_start < 150; i++) {
        CoopPad pads[COOP_MAX_PLAYERS];
        for (auto &p : pads) p = {0, -1, -1};
        for (auto &k : sKeys) {
            const int at = k.kind < 0 ? (sVersus ? i : state_turn()) : i - since;
            if (k.kind >= 0 && (k.kind != scene || (k.nth && k.nth != count[scene]))) continue;
            if (at >= k.from && at <= k.to) pads[k.player & 3].buttons |= (uint16_t) k.pad;
        }
        if (sVersus) coop_step(pads);
        else hw_step(pads[0].buttons, -1, -1);
        if (state_scene() != scene) {
            scene = state_scene();
            since = i + 1;
            if (scene >= 0 && scene < 400) count[scene]++;
        }
        if (scene == 3) after_start++;
    }
    hw_no_draw = draw;
    return state_scene() == 3 || sKeys.empty();
}

// Buttons like a person's, by the clock and not by steps: a direction for some time, taps and long presses of jump
struct Person {
    Random r;
    bool wild;
    uint16_t pad = 0;
    Micros dir = 0, jump = 0, next = 0;
    int away = 0;
    Person(uint64_t seed, bool w) : r(seed), wild(w) {}
    uint16_t at(Micros t) {
        if (wild) {
            if (t >= next) {
                pad ^= (uint16_t) (1u << r.below(12));
                pad &= (uint16_t) ~0x00c;       // no pause, no reset
                next = t + 1000 + r.below(120000);
            }
            return pad;
        }
        if (t >= dir) {
            // Stays near the place where the level starts, which has enemies, blocks and coins
            const int go = away > 2 ? 0x20 : away < -1 ? 0x10 : r.below(2) ? 0x10 : 0x20;
            away += go == 0x10 ? 1 : -1;
            pad = (uint16_t) ((pad & 1) | (r.below(8) ? go : 0) | (r.below(2) ? 0x800 : 0));
            dir = t + 250000 + r.below(1300000);
        }
        if (t >= jump) {
            pad ^= 1;
            jump = t + (pad & 1 ? (r.below(2) ? 60000 + r.below(60000) : 220000 + r.below(200000)) : 150000 + r.below(900000));
        }
        return pad;
    }
};

struct Shared {
    Hub hub;
    Session *session;
    Person *person;
    std::atomic<bool> stop{false}, quiet{false};
    std::vector<std::string> presses;
    HANDLE wake;
};

static DWORD WINAPI net_thread(void *p) {
    Shared &s = *(Shared *) p;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* high resolution */, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    uint16_t last = 0;
    while (!s.stop) {
        LARGE_INTEGER t;
        t.QuadPart = -10000;    // one millisecond
        SetWaitableTimer(timer, &t, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(timer, 20);
        const Micros now = now_us();
        Input in;
        in.pad = s.quiet ? 0 : s.person->at(now);
        if (sMinigames) {
            CoopPad pads[COOP_MAX_PLAYERS];
            players(hw_frame, pads);
            const CoopPad &own = pads[sPlace];
            in.pad = own.buttons;
            if (own.touch_x >= 0) in.touch = 1, in.x = (uint8_t) own.touch_x, in.y = (uint8_t) own.touch_y;
        }
        s.session->pump(now);
        s.session->input(in, now_us());
        if (in.pad != last && sLogOn) {
            char line[80];
            snprintf(line, sizeof line, "P %lld %x", now_us(), in.pad);
            s.presses.push_back(line);
        }
        last = in.pad;
        SetEvent(s.wake);
    }
    CloseHandle(timer);
    return 0;
}

int main(int argc, char **argv) {
    const int console = group_main(argc, argv);
    if (console >= 0) return console;
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_install_crash_reports();
    hw_fixed_clock = 1;
    snd_muted = 1;
    hw_no_draw = 0;
    Config c;
    GameHooks hooks;
    BadNetSettings bad;
    std::vector<int> peers;
    double seconds = 60, hitch_at = -1, leave_at = 0;
    int port = 0, hitch_ms = 0;
    bool wild = false, early_back = true;
    std::string log_file, state_file;
    c.outside = true;
    c.setup.delay = 0;
    for (int i = 2; i < argc; i++) {
        const std::string a = argv[i];
        auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--place") c.local = atoi(next());
        else if (a == "--players") c.players = atoi(next());
        else if (a == "--port") port = atoi(next());
        else if (a == "--peer") peers.push_back(atoi(next()));
        else if (a == "--seconds") seconds = atof(next());
        else if (a == "--bad") sscanf(next(), "%lf,%lf,%lf,%lf,%lf,%lf", &bad.delay_ms, &bad.jitter_ms, &bad.loss, &bad.burst, &bad.copies, &bad.late);
        else if (a == "--breaks") sscanf(next(), "%lf,%lf", &bad.break_every_s, &bad.break_ms);
        else if (a == "--keys") read_keys(next());
        else if (a == "--level") for (int k = 0; k < 3; k++) hw_level_override[k] = atoi(next());
        else if (a == "--driver") sDriver = atoi(next());
        else if (a == "--random") wild = true;
        else if (a == "--no-early") c.early = false;
        else if (a == "--no-early-back") early_back = false;
        else if (a == "--delay") c.setup.delay = atoi(next());
        else if (a == "--show") hooks.show = atoi(next());
        else if (a == "--break-at") sBreakAt = atoi(next());
        else if (a == "--break-hidden") sBreakHidden = true;
        else if (a == "--hitch") sscanf(next(), "%lf,%d", &hitch_at, &hitch_ms);
        else if (a == "--log") log_file = next(), sLogOn = true;
        else if (a == "--state") state_file = next();
        else if (a == "--versus") sVersus = true;
        else if (a == "--same-view") sSameView = true;
        else if (a == "--minigames") sMinigames = true, sGame = atoi(next());
        else if (a == "--tour") sTour = 1;
        else if (a == "--results") sWanted = atoi(next());
        else if (a == "--leave-at") leave_at = atof(next());
        else if (a == "--seed") sSeed = (uint32_t) atoi(next());
        else if (a == "--no-draw") sDraw = false;
        else return printf("unknown option %s\n", a.c_str()), 1;
    }
    sPlace = sView = c.local;
    sPlayers = c.players;
    sRom = read_file(argv[1]);
    if (sRom.empty()) return printf("cannot read the ROM\n"), 1;
    timeBeginPeriod(1);
    net_ahead_versus(sVersus || sMinigames);
    if (peers.empty()) {                 // no --peer: only the start, to check that it works
        const bool ok = prepare(nullptr, c.setup);
        printf("start %s at step %u, %s\n", ok ? "ok" : "FAILED", hw_frame, hw_state_json());
        return 0;
    }

    Shared s;
    bad.seed = 100 + (uint64_t) c.local;
    if (!s.hub.open((uint16_t) port)) return printf("no socket\n"), 1;
    s.hub.bad.set = bad;
    uint8_t key[32];
    memset(key, 7, sizeof key);
    s.hub.room(key, c.local);
    for (int k = 0, place = 0; k < (int) peers.size(); k++, place++) {
        if (place == c.local) place++;
        Address a;
        Address::parse(("127.0.0.1:" + std::to_string(peers[(size_t) k])).c_str(), &a);
        s.hub.add_address(place, a);
    }
    c.name = "Player " + std::to_string(c.local + 1);
    c.build = 1;
    c.lost_after = 20000;
    net_ahead_versus(sVersus || sMinigames);
    CoreGame game;
    Session session(game, s.hub, c);
    session.prepare = prepare;
    hooks.run = run;
    hooks.before = before;
    hooks.after = after;
    NetAhead ahead(session, hooks);
    ahead.early_back = early_back;
    sAhead = &ahead;
    Person person(500 + (uint64_t) c.local, wild);
    s.session = &session;
    s.person = &person;
    s.wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE thread = CreateThread(nullptr, 0, net_thread, &s, 0, nullptr);

    Micros start = 0;
    bool hitched = false;
    const Micros give_up = now_us() + (Micros) ((seconds + 90) * 1e6);
    State old = State::Meeting;
    Step last = -1;                    // everybody stops exactly after this step
    for (;;) {
        const Micros t0 = now_us();
        const int did = ahead.work(t0);
        if (did) {
            note("W %lld %lld %d", t0, now_us(), did);
        } else WaitForSingleObject(s.wake, 5);
        const Status st = session.status();
        if (st.differences) sBreakAt = -1;
        if (st.state != old) {
            printf("[P%d] %s\n", c.local + 1, st.state == State::Playing ? "playing" : st.state == State::Ended ? st.message.c_str() : "...");
            old = st.state;
            if (st.state == State::Playing) start = t0, last = (Step) (seconds * 60);
        }
        if (st.state == State::Ended || t0 > give_up) break;
        if (start && !hitched && hitch_ms && t0 - start > (Micros) (hitch_at * 1e6)) hitched = true, Sleep((DWORD) hitch_ms);
        if (start && t0 - start > (Micros) ((seconds - 3) * 1e6)) s.quiet = true;
        if (sStopAt) last = sStopAt;
        if (start && st.solid >= last) break;
        if (start && leave_at > 0 && t0 - start > (Micros) (leave_at * 1e6)) {
            leave_at = 0;
            session.leave("The player left the game.", t0);
            printf("[P%d] leaves\n", c.local + 1);
        }
    }
    if (sMinigames) printf("[P%d] now scene %03x ranks %d %d %d %d points %d %d %d %d\n", c.local + 1, sLook[0], sLook[3], sLook[4], sLook[5], sLook[6], sLook[7], sLook[8], sLook[9], sLook[10]);
    // Both must be at the same step to compare every byte
    const Status st = session.status();
    printf("[P%d] steps %d, ping %.1f ms, loss %.1f%%, ahead %+.2f steps, delay %d, up to %d back, way: %s\n", c.local + 1, st.solid + 1,
           st.peer[c.local ? 0 : 1].ping_ms, st.peer[c.local ? 0 : 1].loss * 100, st.peer[c.local ? 0 : 1].ahead, st.delay, st.back,
           s.hub.way(c.local ? 0 : 1).c_str());
    AheadStats as;
    ahead_get_stats(&as);
    StateStats ss;
    state_get_stats(&ss);
    printf("[P%d] stalls %d, different %d, repaired %d, early inputs %u (right %u), went back %u times, %u steps again, too old %u, step %.0f us, save %.0f us, load %.0f us\n",
           c.local + 1, st.stalls, st.differences, st.repairs, st.lines.promises, st.lines.promises_kept, as.corrections, as.steps_again, as.too_old, as.run_us, ss.save_us, ss.load_us);
    for (auto &l : session.take_log()) printf("[P%d]   %s\n", c.local + 1, l.c_str());
    // Go to exactly `last`
    if (ahead.started() && last > 0 && st.solid >= last) {
        const uint32_t at = ahead.first() + (uint32_t) last;
        ahead.stop();
        const int r = state_load(at);
        printf("[P%d] final state after step %d: %s, checksum %08x, complete %016llx\n", c.local + 1, last, r ? "GONE" : "ok", net_ahead_checksum(), state_hash());
        if (!state_file.empty() && !r) {
            std::vector<uint8_t> b(state_export(nullptr, 0));
            const size_t n = state_export(b.data(), b.size());
            if (FILE *f = fopen(state_file.c_str(), "wb")) fwrite(b.data(), 1, n, f), fclose(f);
            // Which address a page has and what is there, for net_state_diff.py
            if (FILE *f = fopen((state_file + ".pages").c_str(), "w")) {
                for (int i = 0; uint32_t at = state_page_address(i); i++) fprintf(f, "%x\n", at);
                fclose(f);
            }
        }
    }
    // Stay reachable until the other one has everything, too
    const Micros until = now_us() + 1500000;
    while (now_us() < until) Sleep(5);
    s.stop = true;
    WaitForSingleObject(thread, 1000);
    if (sLogOn)
        if (FILE *f = fopen(log_file.c_str(), "w")) {
            fprintf(f, "I place %d driver %d first %u ping %f show %d\n", c.local, sDriver, ahead.first(), st.peer[c.local ? 0 : 1].ping_ms, hooks.show);
            for (auto &l : sLines) fprintf(f, "%s\n", l.c_str());
            for (auto &l : s.presses) fprintf(f, "%s\n", l.c_str());
            fclose(f);
        }
    TerminateProcess(GetCurrentProcess(), 0);
}
