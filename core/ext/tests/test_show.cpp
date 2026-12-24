// The game on its own clock, in real time, without the engine: starts the real core program, presses A at random moments
// from one thread and looks for pictures from another one, as a display with 60, 144, 240 or 1000 frames per second would.
// Prints how old the newest press was when a frame first had it, and how even the shown motion is.
//
//   test_show NSMB_CORE.exe ROM [seconds per line]
//
// Real time: the numbers mean something only when the PC has nothing else to do. It prints how late its own timer was.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "../link_os.h"
#include "../link_show.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

static volatile bool pressing, stopping;
static volatile LONG presses;

static void wait_until(int64_t t) {
    static thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    const int64_t rate = link_clock_rate();
    for (int64_t left; (left = t - link_now()) > 0;) {
        if (left < rate / 2000) {
            YieldProcessor();
            continue;
        }
        LARGE_INTEGER due;
        due.QuadPart = -((left - rate / 2500) * 10000000 / rate) - 1;
        SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(timer, 100);
    }
}

static const int16_t NO_PENS[4][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};
static DWORD WINAPI presser(void *) {
    const int64_t rate = link_clock_rate();
    bool down = false;
    while (!stopping) {
        const double wait = down ? 0.05 + rand() / (double) RAND_MAX * 0.03 : 0.12 + rand() / (double) RAND_MAX * 0.1;
        wait_until(link_now() + (int64_t) (wait * rate));
        if (!pressing && !down) continue;
        down = !down;
        const uint32_t pad[4] = {down ? 1u : 0u, 0, 0, 0};
        link_input(pad, NO_PENS, link_now());
        if (down) InterlockedIncrement(&presses);
    }
    return 0;
}

static LinkWish wish = {0, 0, true};
static void steps(int n, uint32_t pad = 0) {
    LinkInput in = {};
    in.pad[0] = pad;
    memset(in.pen, 0xff, sizeof in.pen);
    for (int i = 0; i < n; i++)
        if (!link_step(&in, &wish, 1)) printf("%s\n", link_error()), exit(1);
}
static bool scene(const char *name) {
    const LinkFrame *f = link_frame();
    char want[40];
    snprintf(want, sizeof want, "\"scene\":\"%s\"", name);
    return f && strstr(f->state, want);
}

static double median(std::vector<double> &v, double at = 0.5) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[(size_t) ((double) (v.size() - 1) * at)];
}

int main(int argc, char **argv) {
    if (argc < 3) return printf("test_show NSMB_CORE.exe ROM [seconds]\n"), 1;
    const double seconds = argc > 3 ? atof(argv[3]) : 5;
    std::vector<uint8_t> rom;
    if (FILE *f = fopen(argv[2], "rb")) {
        fseek(f, 0, SEEK_END);
        rom.resize((size_t) ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(rom.data(), 1, rom.size(), f) != rom.size()) rom.clear();
        fclose(f);
    }
    wchar_t program[1024], log[1024];
    MultiByteToWideChar(CP_ACP, 0, argv[1], -1, program, 1024);
    swprintf(log, 1024, L"%ls.log", program);
    if (rom.empty() || !link_start(program, log, rom.data(), rom.size(), nullptr, 0, true)) return printf("not started: %s\n", link_error()), 1;
    steps(300), steps(6, 1), steps(124), steps(6, 1);
    for (int i = 0; i < 60 && !scene("map"); i++) steps(50);
    steps(340), steps(10, 16), steps(120), steps(6, 1);
    for (int i = 0; i < 60 && !scene("level"); i++) steps(10);
    steps(120);
    if (!scene("level")) return printf("the level was not reached\n"), 1;

    const int64_t rate = link_clock_rate();
    HANDLE thread = CreateThread(nullptr, 0, presser, nullptr, 0, nullptr);
    SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
    static const char *const NAME[] = {"blend", "DS timing", "run-ahead", "run-ahead + 1"};
    int failed = 0;
    for (int show = 0; show < 4; show++)
        for (int fps : {60, 144, 240, 1000}) {
            if (!link_run(LINK_RUN_ON, show, &wish)) return printf("LINK_RUN: %s\n", link_error()), 1;
            const int64_t frame = rate / fps, start = link_now() + rate / 5, end = start + (int64_t) (seconds * (double) rate);
            std::vector<double> age, late, look;
            uint32_t last_step = 0, last_version = 0, skipped = 0, missing = 0, backwards = 0, early = 0;
            double last_share = 0;
            int64_t next = start;
            for (; next < end; next += frame) {
                wait_until(next);
                pressing = true;
                const int64_t now = link_now();
                late.push_back((double) (now - next) * 1000 / (double) rate);
                LinkMoment m;
                if (!link_moment(now, &m)) {
                    if (!link_running()) return printf("%s\n", link_error()), 1;
                    missing++;
                    continue;
                }
                look.push_back((double) (link_now() - now) * 1e6 / (double) rate);
                if (m.press_time > start) age.push_back((double) (now - m.press_time) * 1000 / (double) rate);
                const AheadPicture &p = m.frame->ahead;
                if (now >= p.to || now < p.from) early++;  // the picture of this moment was not there
                if (last_step && p.step > last_step + 1) skipped += p.step - last_step - 1;
                if (p.step < last_step || (p.step == last_step && p.version == last_version && m.share < last_share)) backwards++;
                last_step = p.step, last_version = p.version, last_share = m.share;
            }
            pressing = false;
            if (backwards) failed++;
            printf("%-14s %4d fps  press to frame: median %6.2f  90%% %6.2f  most %6.2f ms (%zu changes)   frames without their picture %u of %zu, "
                   "steps skipped %u, backwards %u   looking takes %.1f us, own timer late: median %.2f, 99%% %.2f ms\n",
                   NAME[show], fps, median(age), median(age, 0.9), median(age, 1), age.size(), early + missing, late.size(), skipped, backwards, median(look), median(late),
                   median(late, 0.99));
            fflush(stdout);
        }
    stopping = true;
    WaitForSingleObject(thread, 2000);
    link_stop();
    return failed ? 1 : 0;
}
