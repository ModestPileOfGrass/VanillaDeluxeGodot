// Proves that a saved game comes back exactly. Runs core_test with extra work around every step:
//
//   state_test ROM [options of core_test] [--ahead N] [--deep N] [--seed N] [--verify EVERY] [--plain]
//              [--write-hashes FILE] [--same-as FILE] [--exchange EVERY]
//
// Before every official step the game is saved, runs 0..N steps ahead (--ahead, default 2) with changing buttons, and is
// loaded again. --deep N: now and then N steps ahead instead (default 10), with loads of saves in between, like online
// play that goes back. Then the official step runs. The trace of core_test must still equal the original.
//   --verify EVERY   compares all memory and stacks before and after, every so many steps (default 1, 0 = never)
//   --plain          no saves and no extra steps
//   --write-hashes, --same-as   numbers for all memory pages and stacks every 16 pictures. Write them with --plain, then
//                    compare a run that goes ahead: both games must be equal in memory, too
//   --again N        runs 1..N steps twice from the same save and compares everything at the end
//   --poison         puts random bytes below the stack pointers of all threads before every step: the game must not notice.
//                    So bytes in the gaps of stack frames that differ after going back are leftovers without a meaning
//   --exchange EVERY turns the game into bytes, plays something else and takes the bytes back
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include "host_fiber.h"
#include "platform.h"
#include "state.h"

static int sAhead = 2, sDeep = 10, sVerify = 1, sPlain, sExchange, sAgain, sPoison;
static FILE *sWriteHashes, *sReadHashes;
static unsigned sRandom = 12345;
static unsigned random_number(unsigned n) {
    sRandom = sRandom * 1664525 + 1013904223;
    return (sRandom >> 8) % n;
}

static double ms_now(void) {
    static LARGE_INTEGER rate;
    LARGE_INTEGER t;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t);
    return t.QuadPart * 1000.0 / rate.QuadPart;
}
struct Times {
    std::vector<double> v;
    void add(double x) { v.push_back(x); }
    void print(const char *name, const char *unit) {
        if (v.empty()) return;
        std::sort(v.begin(), v.end());
        double sum = 0;
        for (double x : v) sum += x;
        printf("  %-22s best 10%% %7.1f  median %7.1f  average %7.1f  99%% %7.1f  most %8.1f %s\n", name, v[v.size() / 10], v[v.size() / 2], sum / v.size(),
               v[v.size() * 99 / 100], v.back(), unit);
    }
};
static Times tSave, tLoad, tStep, tPreview, tChanged, tWarm, tSum, tExport, tImport, tBytes;
static int sOfficial, sPreviews, sLoads, sBad, sVerified;
static uint32_t sFaults;
static volatile uint32_t sSum;
static int sLeftovers, sLeftoverBytes;
static int sCompared, sDifferent;

static void check(const void *before, const char *what) {
    static char text[4000];
    sVerified++;
    const int bytes = state_compare(before, text, sizeof text);
    if (!bytes) return;
    if (sBad++ < 10) printf("picture %u: %d bytes differ after %s: %s\n", hw_frame, bytes, what, text);
}

static void ahead(uint32_t pad, int x, int y, int depth, bool wander, uint32_t here) {
    for (int i = 0; i < depth; i++) {
        uint32_t p = pad;
        switch (random_number(4)) {
            case 0: break;                                       // what really comes
            case 1: p ^= 1u << random_number(12); break;         // one button pressed or let go
            case 2: p = random_number(0x1000); break;
            case 3: p = PADB_RIGHT | PADB_Y | (random_number(2) ? PADB_A : 0); break;
        }
        if ((p & 0x30c) == 0x30c) p &= ~PADB_SELECT;  // L+R+START+SELECT is a reset of the console
        const bool touch = random_number(16) == 0;
        const double t = ms_now();
        hw_step(p, touch ? (int) random_number(256) : x, touch ? (int) random_number(192) : y);
        tPreview.add((ms_now() - t) * 1000);
        sPreviews++;
        if (!wander) continue;
        state_save();
        if (random_number(3) == 0) {  // back to any save on the way, and on from there
            state_load(here + random_number(state_newest() - here + 1));
            sLoads++;
        }
    }
}

// The sound queue is a part of the state, so every way to play must empty it in the same way.
static void drain(void) {
    int16_t rest[1024 * 2];
    for (int n; (n = snd_ready()) > 0;) snd_mix(rest, n > 1024 ? 1024 : n);
}

// Hashes of all pages every 16 pictures, to compare this game with one that never went ahead
static void hashes(void) {
    if (!sWriteHashes && !sReadHashes) return;
    if (hw_frame % 16) return;
    std::vector<uint32_t> now(state_page_hashes(nullptr, 0)), was(now.size());
    state_page_hashes(now.data(), (int) now.size());
    if (sWriteHashes) {
        fwrite(now.data(), 4, now.size(), sWriteHashes);
        return;
    }
    if (fread(was.data(), 4, was.size(), sReadHashes) != was.size()) return;
    sCompared++;
    int n = 0;
    char name[200];
    std::string text;
    for (size_t i = 0; i < now.size(); i++) {
        if (now[i] == was[i]) continue;
        if (n++ < 4) {
            host_name_of((const void *) (UINT_PTR) state_page_address((int) i), name, sizeof name);
            text += std::string(" ") + name;
        }
    }
    if (n && sDifferent++ < 10) printf("picture %u: %d pages differ from the plain game:%s\n", hw_frame, n, text.c_str());
}

// Sends the game through bytes and back, as online play does for repair and joining
static void exchange(void) {
    if (!sExchange || hw_frame % sExchange) return;
    static std::vector<uint8_t> bytes;
    bytes.resize(state_export(nullptr, 0));
    double t = ms_now();
    const size_t size = state_export(bytes.data(), bytes.size());
    tExport.add((ms_now() - t) * 1000);
    tBytes.add(size / 1024.0);
    void *before = state_copy();
    for (int i = 0; i < 5; i++) hw_step(random_number(0x100), -1, -1);  // another game
    t = ms_now();
    const int error = state_import(bytes.data(), size);
    tImport.add((ms_now() - t) * 1000);
    if (error) printf("picture %u: import failed, %d\n", hw_frame, error), sBad++;
    check(before, "bytes and back");
    state_copy_free(before);
    bytes[size / 2] ^= 1;
    if (state_import(bytes.data(), size) != 1) printf("damaged bytes were taken\n"), sBad++;
}

// Runs N steps twice from the same save with the same buttons: everything must be equal at the end, stacks too
static void twice(uint32_t pad, int x, int y) {
    if (!sAgain) return;
    const uint32_t here = state_save();
    uint32_t pads[32];
    const int n = 1 + (int) random_number((unsigned) sAgain);
    for (int i = 0; i < n; i++) pads[i] = random_number(3) ? pad : random_number(0x1000) & ~4u;
    for (int i = 0; i < n; i++) hw_step(pads[i], x, y);
    void *first = state_copy();
    state_load(here);
    ahead(pad, x, y, (int) random_number(4), false, here);  // leaves other leftovers on the stacks
    state_load(here);
    for (int i = 0; i < n; i++) hw_step(pads[i], x, y);
    check(first, "the same steps again");
    // Bytes in the frames of the stacks that differ: are they leftovers, or does the game use them? Play on with both.
    int leftovers = 0;
    state_stack_leftovers(first, &leftovers, 0);
    if (leftovers) {
        sLeftovers++, sLeftoverBytes += leftovers;
        const uint32_t there = state_save();
        uint32_t more[40];
        for (uint32_t &p : more) p = random_number(3) ? pad : random_number(0x1000) & ~4u;
        for (uint32_t p : more) hw_step(p, x, y);
        void *plain = state_copy();
        state_load(there);
        state_stack_leftovers(first, &leftovers, 1);
        for (uint32_t p : more) hw_step(p, x, y);
        check(plain, "exchanging the leftovers on the stacks");
        state_copy_free(plain);
    }
    state_copy_free(first);
    state_load(here);
}

static void test_step(uint32_t pad, int x, int y) {
    if (!state_is_open()) state_open(12);
    const uint32_t old = state_oldest();
    if (state_restart()) {  // on the way to a minigame: nothing from before may come back
        const bool gone = !state_newest() && (!old || (!state_has(old) && state_load(old) == 1));
        printf("picture %u: reset of the console by the game, old saves are %s\n", hw_frame, gone ? "gone" : "STILL THERE");
        if (!gone) sBad++;
    }
    if (sPoison) host_fibers_poison(hw_frame + 1);
    if (sPlain) {
        const double t = ms_now();
        hw_step(pad, x, y);
        tStep.add((ms_now() - t) * 1000);
        sOfficial++;
        drain();
        sSum += state_checksum();  // it has a buffer in the memory that is compared
        hashes();
        return;
    }
    exchange();
    twice(pad, x, y);
    const uint32_t here = state_save();
    StateStats s;
    state_get_stats(&s);
    tSave.add(s.save_us);
    tChanged.add(s.changed);
    tWarm.add(s.warm);
    const bool verify = sVerify && sOfficial % sVerify == 0;
    void *before = verify ? state_copy() : nullptr;
    const bool deep = sDeep && random_number(20) == 0;
    ahead(pad, x, y, deep ? sDeep : (int) random_number((unsigned) sAhead + 1), deep, here);
    if (state_load(here)) printf("picture %u: cannot load\n", hw_frame), sBad++;
    state_get_stats(&s);
    tLoad.add(s.load_us);
    if (verify) {
        check(before, "going back");
        state_copy_free(before);
    }
    const double t = ms_now();
    hw_step(pad, x, y);
    tStep.add((ms_now() - t) * 1000);
    sOfficial++;
    state_get_stats(&s);
    sFaults = s.faults;
    drain();
    const double t2 = ms_now();
    sSum += state_checksum();
    tSum.add((ms_now() - t2) * 1000);
    hashes();
}

static int test_boot(const uint8_t *rom, uint32_t size) {
    state_close();
    return hw_boot(rom, size);
}

static void report(void) {
    StateStats s;
    state_get_stats(&s);
    printf("%d official steps, %d steps ahead, %d loads in between; %d tracked pages, %.1f MB held, stacks %u bytes, %u first writes caught\n",
           sOfficial, sPreviews, sLoads, s.pages, s.held_bytes / 1048576.0, (unsigned) s.stack_bytes, sFaults);
    tSave.print("save", "us");
    tLoad.print("load", "us");
    tStep.print("official step", "us");
    tPreview.print("step ahead", "us");
    tChanged.print("pages changed", "");
    tWarm.print("pages compared", "");
    tSum.print("checksum", "us");
    tExport.print("to bytes", "us");
    tImport.print("from bytes", "us");
    tBytes.print("size", "KB");
    printf("memory after going back: %d checks, %d bad\n", sVerified, sBad);
    if (sLeftovers) printf("leftovers on the stacks: %d times, %d bytes, exchanged and played on\n", sLeftovers, sLeftoverBytes);
    if (sReadHashes) printf("memory compared with a game that never went ahead: %d times, %d different\n", sCompared, sDifferent);
}

static void test_shutdown(void) {
    report();
    state_close();
    hw_shutdown();
}

#define hw_step test_step
#define hw_boot test_boot
#define hw_shutdown test_shutdown
#define main core_test_main
#include "core_test.cpp"
#undef main

int main(int argc, char **argv) {
    std::vector<char *> rest;
    for (int i = 0; i < argc; i++) {
        const std::string a = argv[i];
        auto number = [&] { return i + 1 < argc ? atoi(argv[++i]) : 0; };
        if (a == "--ahead") sAhead = number();
        else if (a == "--deep") sDeep = number();
        else if (a == "--seed") sRandom = (unsigned) number();
        else if (a == "--verify") sVerify = number();
        else if (a == "--plain") sPlain = 1;
        else if (a == "--exchange") sExchange = number();
        else if (a == "--poison") sPoison = 1;
        else if (a == "--again") sAgain = std::min(number(), 14);
        else if (a == "--write-hashes" && i + 1 < argc) sWriteHashes = fopen(argv[++i], "wb");
        else if (a == "--same-as" && i + 1 < argc) sReadHashes = fopen(argv[++i], "rb");
        else rest.push_back(argv[i]);
    }
    const int result = core_test_main((int) rest.size(), rest.data());
    return result ? result : sBad || sDifferent ? 6 : 0;
}
