// Sound of an online game when levels end: two players in the campaign lose level after level, and the partner's buttons
// arrive late. The driver that plays what is heard is behind the game, which has freed the sounds of the level by then.
//
//   sound_leave_test ROM SAVE SEED RETURNS [PING]     ends after so many returns from a level to the map
// Built with SND_FILL (hw/snd.cpp) freed sound data is filled with a pattern, and reading it later is counted.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include "../coop/coop.h"
#include "ahead.h"
#include "host_sound.h"
#include "platform.h"
#include "state.h"

static const int64_t RATE = 1000000;
static unsigned sSeed;
static double uniform(void) {
    sSeed = sSeed * 1664525 + 1013904223;
    return ((sSeed >> 8) + 0.5) / 16777216.0;
}
static std::vector<uint8_t> load(const char *path, size_t most) {
    std::vector<uint8_t> d(most);
    FILE *f = fopen(path, "rb");
    d.resize(f ? fread(d.data(), 1, most, f) : 0);
    if (f) fclose(f);
    return d;
}
static uint32_t sSteps, sReturns, sLevels;
static int sScene = -1, sAt;
static void run(uint32_t, const AheadInput *in) {
    CoopPad p[COOP_MAX_PLAYERS] = {{(uint16_t) in->pad[0], -1, -1}, {(uint16_t) in->pad[1], -1, -1}, {0, -1, -1}, {0, -1, -1}};
    coop_step(p);
    sSteps++;
}
// Runs into everything, jumps now and then, and starts the level again on the map
static uint32_t buttons(int player) {
    if (sScene != 3) return player == 0 && sAt > 100 && sAt % 40 < 4 ? PADB_A : 0;
    return PADB_RIGHT | PADB_Y | (uniform() < 0.3 ? PADB_A : 0);
}
extern "C" uint32_t sound_late_reads(void);
extern "C" uint32_t sound_no_late_reads(void) { return 0; }
#pragma comment(linker, "/alternatename:_sound_late_reads=_sound_no_late_reads")

int main(int argc, char **argv) {
    if (argc < 5) return printf("see the head of the file\n"), 2;
    host_install_crash_reports();
    hw_no_draw = 1, hw_fixed_clock = 1;
    const auto rom = load(argv[1], 64 << 20), save = load(argv[2], 0x2000);
    sSeed = (unsigned) atoi(argv[3]);
    const uint32_t returns = (uint32_t) atoi(argv[4]);
    const double ping = argc > 5 ? atof(argv[5]) : 160;
    if (hw_save_set(save.data(), (uint32_t) save.size()) || hw_boot(rom.data(), (uint32_t) rom.size())) return printf("cannot start\n"), 2;
    CoopSession session = {COOP_CAMPAIGN, 2, 0, COOP_START_MAP, 1, 0, {}, {}};
    if (core_start(0, 0, CORE_START_CONTINUE) || coop_start(&session) || state_open(STATE_MAX_SAVES)) return printf("cannot start\n"), 2;
    AheadConfig c = {};
    c.rate = RATE, c.show = 2, c.back = 20, c.local = 1, c.remote = 2, c.run = run;
    sound_show_own(0);
    int64_t now = RATE;
    if (ahead_start(&c, now + RATE / 60)) return 2;
    struct Event { int64_t time; uint32_t step, pad; };
    std::vector<Event> way;
    double newest = 0;
    uint32_t sent = ahead_live_step();
    int64_t heard = 0;
    for (uint32_t first = sent; sReturns < returns && sent - first < 400000;) {
        now += 4000;
        const uint32_t due = ahead_due_step(now);
        for (; (int32_t) (due - sent) > 0; sent++) {  // a step is over: the partner's buttons for it go on their way
            newest = std::max(newest, now + (ping / 2 - 8 * log(uniform())) * 1000);
            way.push_back({(int64_t) newest, sent + 1, buttons(1)});
            ahead_stamp(0, buttons(0), -1, -1, now);
        }
        size_t n = 0;
        for (; n < way.size() && way[n].time <= now; n++) ahead_input(way[n].step, 1, way[n].pad, 1);
        way.erase(way.begin(), way.begin() + (int) n);
        for (int i = 0; i < 100 && ahead_work(now); i++) {}
        int16_t part[2048 * 2];
        for (int k; (k = ahead_take_sound(part, 2048)) > 0;) for (int i = 0; i < k * 2; i++) heard += abs(part[i]);
        if (state_scene() != sScene) {
            if (sScene == 3 && state_scene() == 9) sReturns++;
            sLevels += state_scene() == 3;
            sScene = state_scene();
            sAt = 0;
        }
        sAt++;
    }
    SoundShowStats s;
    sound_show_stats(&s);
    const uint32_t late = sound_late_reads();
    printf("seed %s: %u levels, %u returns, %u steps run, loudness %lld, %d sounds, %u reads of freed data\n", argv[3], sLevels, sReturns, sSteps, (long long) (heard / 1000000), s.started, late);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), sReturns < returns || late ? 1 : 0);
}
