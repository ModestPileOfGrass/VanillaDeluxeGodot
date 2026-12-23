// Plays a recording through the scheduler (platform/ahead.cpp) with a made-up clock and compares with the original.
//
//   ahead_test ROM [options of core_test] [--show N] [--partner DELAY] [--seed N] [--rate FPS]
//              [--plain --write-hashes FILE] [--same-as FILE]
//
// Every change of the buttons in the recording comes at a random moment inside its step, and now and then wrong buttons
// are given for a step and taken back a moment later. So steps run ahead with the wrong buttons and must be corrected,
// others were right and become real without running again. core_test compares the steps that became real with the original.
//   --partner N    player 1 is a partner whose buttons arrive N steps late, in the middle of a step's time
//   --cost US, --cost-shown US   a slow PC: how long a step takes on the made-up clock, and one that makes a picture
//   --rate FPS     also displays FPS pictures per second and checks where every object is shown: it must be on the line
//                  between its places in two real steps. Reports the evenness of the motion
//   --plain        runs the game directly, step by step, as a reference
//   --write-hashes FILE, --same-as FILE   compares all memory and stacks with the plain game, every 16 steps
//   --events       lists the largest corrections on the screen
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <map>
#include <math.h>
#include <string>
#include <vector>
#include "ahead.h"
#include "platform.h"
#include "state.h"

static const int64_t RATE = 10000000;  // counts of the made-up clock per second
static int sShow = 2, sPartner, sFps, sEvents;
static double sCostShown = 0;          // the same for a step with a picture, 0 = like the others
static bool sRanShown;
static double sBehindMost = 0;         // how far the game was behind its clock at most, steps
static double sCost = 0;               // microseconds the made-up clock moves on for each run of a step, 0 = none
static FILE *sReadHashes, *sWriteHashes;
static int sPlain;
static unsigned sRandom = 4711;
static unsigned random_number(unsigned n) {
    sRandom = sRandom * 1664525 + 1013904223;
    return (sRandom >> 8) % n;
}

// ---------------------------------------------------------------- what a step looked like when it ran last
enum { VALUES = 64, OBJECTS = 256, KEEP = 64 };
struct Place { uint32_t id; int x, y, z; };
struct Seen {
    uint32_t frame;
    int turn, scene, has_player, values[VALUES];
    std::vector<StateObject> objects;
    std::vector<uint8_t> player[2];
    std::vector<Place> places;
    unsigned sum;
};
static Seen sSeen[KEEP];
static Seen *sNow = &sSeen[0];

static void after_step(uint32_t step, int shown) {
    sRanShown = shown != 0;
    Seen &s = sSeen[step % KEEP];
    s.frame = hw_frame;
    s.turn = state_turn();
    s.scene = state_scene();
    s.has_player = state_read(s.values);
    s.objects.resize(OBJECTS);
    s.objects.resize((size_t) state_objects(s.objects.data(), OBJECTS));
    for (int i = 0; i < 2; i++) {
        unsigned size;
        const uint8_t *p = (const uint8_t *) state_player_memory(i, &size);
        s.player[i].assign(p, p ? p + size : p);
    }
    s.places.resize(OBJECTS);
    s.places.resize((size_t) state_poses((uint32_t *) s.places.data(), OBJECTS));
}

// core_test reads the game through these, so that it sees the step it asked for and not the previews.
static int seen_turn(void) { return state_is_open() ? sNow->turn : state_turn(); }
static int seen_scene(void) { return state_is_open() ? sNow->scene : state_scene(); }
static int seen_read(int *v) {
    memcpy(v, sNow->values, sizeof sNow->values);
    return sNow->has_player;
}
static int seen_objects(StateObject *out, int max) {
    const int n = std::min(max, (int) sNow->objects.size());
    std::copy(sNow->objects.begin(), sNow->objects.begin() + n, out);
    return n;
}
static const void *seen_player(int slot, unsigned *size) {
    *size = (unsigned) sNow->player[slot].size();
    return sNow->player[slot].empty() ? nullptr : sNow->player[slot].data();
}


// ---------------------------------------------------------------- display
struct Shown { double time; uint32_t step; float share; std::vector<Place> places; };  // step: the real step it is just past
static double sNextPicture;
static std::vector<Shown> sShown;       // waiting until both real steps are known
static std::map<uint32_t, std::vector<Place>> sReal;
static double sWorst;
static int sDrawnPictures, sOff, sPlaces, sMissing;
static std::vector<double> sDeviation;
static std::map<uint32_t, std::vector<std::pair<double, double>>> sPath;  // object -> (time, x) for the evenness

static const Place *place_of(const std::vector<Place> &v, uint32_t id) {
    for (const Place &p : v)
        if (p.id == id) return &p;
    return nullptr;
}

static void draw(int64_t now) {
    const uint32_t step = ahead_shown_step(now);
    const AheadPicture *p = ahead_picture(step);
    if (!p) {
        sMissing++;
        return;
    }
    static AheadView view;
    AheadSteer steer[AHEAD_STEER];
    int count = 0;
    const double share = ahead_view(&view, p, now, RATE / sFps, RATE, steer, &count);
    // The picture of step k goes from the state after k - 2 to the state after k - 1
    const Seen &a = sSeen[(step - 2) % KEEP], &b = sSeen[(step - 1) % KEEP];
    Shown s;
    s.time = (double) now / RATE;
    s.step = step - 2;
    s.share = (float) share;
    for (const Place &q : b.places) {
        const Place *o = place_of(a.places, q.id);
        if (!o) o = &q;
        if (abs(q.x - o->x) > 48 * 4096 || abs(q.y - o->y) > 48 * 4096) o = &q;
        Place r = {q.id, o->x + (int) ((q.x - o->x) * (double) share), o->y + (int) ((q.y - o->y) * (double) share), 0};
        for (int i = 0; i < count; i++)
            if (steer[i].id == q.id) r.x += steer[i].x, r.y += steer[i].y;
        s.places.push_back(r);
    }
    sShown.push_back(std::move(s));
    sDrawnPictures++;
}

static double off_line(const Place &p, const Place &a, const Place &b) {  // distance to the line from a to b, pixels
    const double dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy;
    double t = l > 0 ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / l : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy)) / 4096;
}

struct Event { double off; uint32_t step, id; int kind; };
static std::vector<Event> sEvent;
static uint32_t sPlayerId;

static void judge(uint32_t final_step) {
    size_t used = 0;
    for (; used < sShown.size() && sShown[used].step + 1 <= final_step; used++) {
        const Shown &s = sShown[used];
        const std::vector<Place> &a = sReal[s.step], &b = sReal[s.step + 1];
        for (const Place &p : s.places) {
            const Place *x = place_of(a, p.id), *y = place_of(b, p.id);
            if (!y) continue;  // a thing that never came to be, for a moment
            if (!x || abs(x->x - y->x) > 48 * 4096 || abs(x->y - y->y) > 48 * 4096) x = y;
            const double off = off_line(p, *x, *y);
            sPlaces++;
            sDeviation.push_back(off);
            if (off > 0.02) {
                sOff++;
                sEvent.push_back({off, s.step, p.id, 0});
            }
            sWorst = std::max(sWorst, off);
            if (sPath.count(p.id) || sPath.size() < 400) sPath[p.id].push_back({s.time, p.x / 4096.0});
        }
    }
    sShown.erase(sShown.begin(), sShown.begin() + (ptrdiff_t) used);
    while (!sReal.empty() && sReal.begin()->first + 8 < final_step) sReal.erase(sReal.begin());
}

// ---------------------------------------------------------------- one step of core_test
static int64_t sTime;                 // now
static uint32_t sStampSent;
static uint32_t sPadBefore;
static std::vector<int16_t> sSoundOut;
static int sCompared, sDifferent, sWrongInput;
static bool sPenBefore;

static void work(void) {
    for (int i = 0; i < 200; i++) {
        sRanShown = false;
        const int did = ahead_work(sTime);
        if (!did) return;
        if (did & AHEAD_DID_RUN) sTime += (int64_t) ((sRanShown && sCostShown > 0 ? sCostShown : sCost) * RATE / 1e6);
        sBehindMost = std::max(sBehindMost, (double) (int32_t) (ahead_due_step(sTime) - ahead_live_step()));
    }
    printf("the scheduler does not come to an end at step %u\n", ahead_live_step());
    exit(7);
}

static void go_to(int64_t t) {
    while (sFps && sNextPicture <= (double) t) {
        if ((double) sTime < sNextPicture) sTime = (int64_t) sNextPicture;
        work();
        draw(sTime);
        sNextPicture += (double) RATE / sFps;
    }
    if (sTime < t) sTime = t;
    work();
}

static void hashes(uint32_t step) {
    if (step % 16 || !(sReadHashes || sWriteHashes)) return;
    std::vector<uint32_t> now((size_t) state_page_hashes(nullptr, 0)), was(now.size());
    state_page_hashes(now.data(), (int) now.size());
    if (sWriteHashes) {
        fwrite(now.data(), 4, now.size(), sWriteHashes);
        return;
    }
    if (fread(was.data(), 4, was.size(), sReadHashes) != was.size()) return;
    sCompared++;
    int n = 0;
    std::string text;
    char name[200];
    for (size_t i = 0; i < now.size(); i++) {
        if (now[i] == was[i]) continue;
        if (n++ > 3) continue;
        host_name_of((const void *) (UINT_PTR) state_page_address((int) i), name, sizeof name);
        text += std::string(" ") + name;
    }
    if (n && sDifferent++ < 5) printf("step %u: %d pages differ from the plain game:%s\n", step, n, text.c_str());
}

static void plain_step(uint32_t pad, int x, int y) {
    if (!state_is_open()) state_open(4);
    if (state_restart()) printf("reset of the console by the game before step %u\n", hw_frame + 1);
    hw_step(pad, x, y);
    int16_t sound[1024 * 2];
    for (int n; (n = std::min(snd_ready(), 1024)) > 0;) {
        snd_mix(sound, n);
        sSoundOut.insert(sSoundOut.end(), sound, sound + n * 2);
    }
    after_step(hw_frame, 1);
    sNow = &sSeen[hw_frame % KEEP];
    hashes(hw_frame);
}

static void test_step(uint32_t pad, int x, int y) {
    if (sPlain) return plain_step(pad, x, y);
    if (!state_is_open()) {
        AheadConfig c = {};
        c.rate = RATE;
        c.show = sShow;
        c.after = after_step;
        c.local = sPartner ? 2 : 1;
        c.remote = sPartner ? 1 : 0;
        c.back = sPartner ? sPartner + 3 : 0;
        sTime = RATE;
        sNextPicture = (double) sTime;
        if (ahead_start(&c, sTime + RATE / 60)) printf("cannot start\n"), exit(7);
        after_step(hw_frame, 0);
        sReal[hw_frame] = sSeen[hw_frame % KEEP].places;
    }
    const uint32_t step = sNow->frame + 1;
    const int64_t due = ahead_step_time(step), before = ahead_step_time(step - 1);
    const int64_t span = due - before;
    if (!sPartner) {
        // Something wrong first: other buttons for this step or the next one, taken back a moment later
        uint32_t at = 0;
        static bool pen;  // ahead_input() has no touch point: leave the steps with one alone
        const bool touch = pen || x >= 0;
        pen = x >= 0;
        if (random_number(4) == 0 && !touch) {
            at = step + random_number(2);
            const uint32_t wrong = sPadBefore ^ (1u << random_number(12)) ^ (1u << random_number(12));
            go_to(before + 1 + (int64_t) random_number((unsigned) (span / 3)));
            ahead_input(at, 0, wrong & 0x30c ? wrong & ~4u : wrong, 0);
            go_to(before + span / 3 + 1 + (int64_t) random_number((unsigned) (span / 3)));
            ahead_input(at, 0, sPadBefore, 0);
        }
        // Then the real change, anywhere in the rest of the step
        const int64_t left = due - (sTime > before ? sTime : before);
        go_to(due - left + 1 + (int64_t) random_number((unsigned) (left > 2 ? left - 2 : 1)));
        ahead_stamp(0, pad, x, y, sTime);
        if (at == step + 1) work(), ahead_input(at, 0, pad, 0);  // the guess for the next step, as if nobody had touched it
        AheadStamp s;
        while (ahead_next_stamp(sStampSent, &s)) {
            sStampSent = s.number;
            if (s.step != step) printf("step %u: a press was stamped for step %u\n", step, s.step), sWrongInput++;
        }
    } else {
        // The clock is N steps further when the partner's buttons for this step arrive, at any moment inside a step
        const int64_t then = ahead_step_time(step + (uint32_t) sPartner), length = ahead_step_time(step + (uint32_t) sPartner + 1) - then;
        go_to(then + 1 + (int64_t) random_number((unsigned) (length - 2)));
        const AheadStamp change = {0, step, 0, 0, pad, pad, (int16_t) x, (int16_t) y, x >= 0};
        if (pad != sPadBefore || x >= 0 || sPenBefore) ahead_partner(&change);
        sPenBefore = x >= 0;
        ahead_partner_done(0, step);
        work();
    }
    if (!sPartner) go_to(due);
    sPadBefore = pad;
    const uint32_t final_step = ahead_final_step();
    static uint32_t judged;
    for (uint32_t k = judged + 1; k <= final_step; k++) sReal[k] = sSeen[k % KEEP].places;
    judged = final_step;
    if (sFps) judge(final_step);
    if (final_step != step) printf("step %u: only %u is final\n", step, final_step), sWrongInput++;
    int16_t sound[4096 * 2];
    for (int n; (n = ahead_take_sound(sound, 4096)) > 0;) sSoundOut.insert(sSoundOut.end(), sound, sound + n * 2);
    sNow = &sSeen[step % KEEP];
    if (sNow->objects.size() && !sPlayerId)
        for (const StateObject &o : sNow->objects)
            if (o.kind == 21) sPlayerId = (uint32_t) o.id;
    if (step % 16 == 0 && sReadHashes) {
        ahead_settle();
        hashes(step);
    }
}

// core_test changes the game at scene borders (turn number, random numbers). The previews are made again after that.
static void changed(void) {
    if (sPlain) {
        after_step(hw_frame, 0);
        return;
    }
    const int64_t next = ahead_step_time(ahead_final_step() + 1);
    after_step(hw_frame, 0);
    ahead_restart(next);
}
static void set_turn(int turn) {
    if (!state_is_open()) return state_set_turn(turn);
    if (!sPlain) ahead_settle();
    state_set_turn(turn);
    changed();
}
static void set_random(uint32_t a, uint32_t b) {
    if (!state_is_open()) return state_set_level_random(a, b);
    if (!sPlain) ahead_settle();
    state_set_level_random(a, b);
    changed();
}

static void report(void) {
    AheadStats s;
    ahead_get_stats(&s);
    printf("show %d: %u real steps, %u runs, %u corrections, %u steps run again, %u late, %u too old; %d wrong stamps\n", sShow,
           s.steps, s.runs, s.corrections, s.steps_again, s.late, s.too_old, sWrongInput);
    if (sCost > 0) printf("  slow PC: %.0f us for a step, %.0f with a picture; at most %.0f steps behind the clock\n", sCost, sCostShown > 0 ? sCostShown : sCost, sBehindMost);
    if (s.restarts) printf("  %u resets of the console by the game\n", s.restarts);
    printf("  a step takes %.0f us, a press is in the picture after %.0f us of work\n", s.run_us, s.react_us);
    uint64_t h = 1469598103934665603ull;
    for (int16_t v : sSoundOut) h = (h ^ (uint16_t) v) * 1099511628211ull;
    printf("  sound: %zu frames, sum %016llx\n", sSoundOut.size() / 2, (unsigned long long) h);
    if (sReadHashes) printf("  memory compared with the plain game: %d times, %d different\n", sCompared, sDifferent);
    if (sFps) {
        printf("  %d pictures at %d per second, %d without a finished step, %d places checked\n", sDrawnPictures, sFps, sMissing, sPlaces);
        std::sort(sDeviation.begin(), sDeviation.end());
        if (!sDeviation.empty())
            printf("  away from the line between two real steps: %d places (%.3f %%), 99.9%% within %.3f, most %.2f pixels\n", sOff,
                   100.0 * sOff / sPlaces, sDeviation[sDeviation.size() * 999 / 1000], sWorst);
        if (sEvents) {
            std::sort(sEvent.begin(), sEvent.end(), [](const Event &a, const Event &b) { return a.off > b.off; });
            for (size_t i = 0; i < sEvent.size() && i < 20; i++)
                printf("    step %u object %u%s: %.2f pixels\n", sEvent[i].step, sEvent[i].id, sEvent[i].id == sPlayerId ? " (player)" : sEvent[i].id == 0xffffffff ? " (camera)" : "", sEvent[i].off);
        }
    }
}

static int test_boot(const uint8_t *rom, uint32_t size) { return hw_boot(rom, size); }
static void test_shutdown(void) {
    report();
    if (!sPlain) ahead_stop();
    state_close();
    hw_shutdown();
}

#define hw_step test_step
#define hw_boot test_boot
#define hw_shutdown test_shutdown
#define state_turn seen_turn
#define state_scene seen_scene
#define state_read seen_read
#define state_objects seen_objects
#define state_player_memory seen_player
#define state_set_turn set_turn
#define state_set_level_random set_random
#define main core_test_main
#include "core_test.cpp"
#undef main

int main(int argc, char **argv) {
    std::vector<char *> rest;
    for (int i = 0; i < argc; i++) {
        const std::string a = argv[i];
        auto number = [&] { return i + 1 < argc ? atoi(argv[++i]) : 0; };
        if (a == "--show") sShow = number();
        else if (a == "--partner") sPartner = number();
        else if (a == "--seed") sRandom = (unsigned) number();
        else if (a == "--rate") sFps = number();
        else if (a == "--cost") sCost = number();
        else if (a == "--cost-shown") sCostShown = number();
        else if (a == "--events") sEvents = 1;
        else if (a == "--plain") sPlain = 1;
        else if (a == "--write-hashes" && i + 1 < argc) sWriteHashes = fopen(argv[++i], "wb");
        else if (a == "--same-as" && i + 1 < argc) sReadHashes = fopen(argv[++i], "rb");
        else rest.push_back(argv[i]);
    }
    const int result = core_test_main((int) rest.size(), rest.data());
    return result ? result : sWrongInput || sDifferent ? 6 : 0;
}
