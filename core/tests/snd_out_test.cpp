// Test of the way to the speakers (core/hw/snd_out.cpp) with a made-up clock and a made-up sound card. Opens no device.
//
//   snd_out_test            runs all cases, prints delay and gaps, fails when a limit is broken
//   snd_out_test silence NAME SECONDS   opens the device with NAME in its name and sends it nothing but zeros, to see the
//                           real delay and gaps of the Windows part. Never uses the default device
//   snd_out_test devices    lists the sound cards and the periods they offer (asks only, starts nothing)
//
// Build (from core): clang++ --target=x86_64-pc-windows-msvc -std=c++17 -O2 hw/snd_out.cpp hw/snd_out_win.cpp
//                    tests/snd_out_test.cpp -lole32 -o build/snd_out_test.exe
#include "../hw/snd_out.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <initguid.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>

static int failed;
static uint32_t dice = 1;
static double roll(void) { return ((dice = dice * 1664525u + 1013904223u) >> 8) / 16777216.0; }

struct Case {
    const char *name;
    double fps;        // steps per second really
    double frame;      // steps start at a drawn frame: up to this many ms late, evenly spread
    double wobble;     // ordinary unevenness in ms
    double late_part, late_ms;     // a part of the steps comes this much later
    double stall_every, stall_ms;  // seconds, a big stall. Afterwards at most 3 steps at once, the rest is dropped
    double period;     // sound card, ms
    int periods;       // how many it keeps
    double card;       // speed of its clock
    double max_delay, max_dry;     // limits: average ms (queue and card), gaps per minute
};

static const double RATE = 48000, SECONDS = 120;

// The sound is a slow ramp that tells its own number, so the delay can be read from the output.
static const int LAP = 32000;
static int16_t mark(uint32_t n) { return (int16_t) ((int) (n % LAP) - LAP / 2); }

static void run(const Case &c) {
    auto q = std::make_unique<SndOutQueue>();
    q->reset(RATE);
    dice = 7;
    std::vector<double> made;  // time each source frame was handed over
    const double piece = SND_OUT_RATE / 60;
    double owed = 0, step = 5, nextStall = c.stall_every > 0 ? c.stall_every * 1000 : 1e18;
    double delaySum = 0, delayMax = 0;
    long delays = 0;
    int dryAt10 = 0;
    std::vector<float> out(4096);
    const int block = (int) lround(c.period * RATE / 1000);
    double arrive = step;
    int burst = 0;
    for (double card = c.period; card < SECONDS * 1000; card += c.period / c.card) {
        while (arrive <= card) {
            for (int k = 0; k <= burst; k++) {
                owed += piece;
                const int n = (int) owed;
                owed -= n;
                int16_t frames[600][2];
                for (int i = 0; i < n; i++) frames[i][0] = frames[i][1] = mark((uint32_t) made.size()), made.push_back(arrive);
                q->push(frames, n);
            }
            burst = 0;
            step += 1000 / c.fps;
            double late = roll() * c.frame + roll() * c.wobble;
            if (roll() < c.late_part) late += c.late_ms;
            if (step > nextStall) {
                nextStall += c.stall_every * 1000;
                const int lost = (int) (c.stall_ms * c.fps / 1000);
                step += lost * 1000 / c.fps;
                burst = lost < 2 ? lost : 2;
            }
            arrive = std::max(arrive, step + late);
        }
        q->pull((float(*)[2]) out.data(), block);
        SndOutStats s;
        q->get_stats(&s);
        if (card < 10000) dryAt10 = (int) s.dry;
        // Heard when the pieces in front of it have been played
        const double heard = card + (c.periods - 1) * c.period;
        for (int i = 0; i < block; i += 16) {
            const double v = out[i * 2] * 32768.0 + LAP / 2;
            if (fabs((out[i * 2 + 2] - out[i * 2]) * 32768.0 - SND_OUT_RATE / RATE) > 0.2) continue;  // where the ramp starts again
            if (fabs(v - LAP / 2) < 40 || v < 200 || v > LAP - 200 || card < 10000) continue;
            const double lap = floor((made.size() - v) / LAP);
            const double at = v + lap * LAP;
            if (at < 0 || at >= (double) made.size()) continue;
            // The first frame of a piece should be heard at once, later ones that much later.
            const double t = heard + i * 1000 / RATE, inPiece = fmod(at, piece) * 1000 / SND_OUT_RATE;
            const double d = t - made[(size_t) at] - inPiece;
            if (d < -20 || d > 150) continue;
            delaySum += d, delays++;
            delayMax = std::max(delayMax, d);
        }
    }
    SndOutStats s;
    q->get_stats(&s);
    const double delay = delays ? delaySum / delays : 0, dry = (s.dry - dryAt10) / ((SECONDS - 10) / 60);
    const bool ok = delay <= c.max_delay && dry <= c.max_dry;
    failed += !ok;
    printf("%s  %-44s card %4.1f ms x%d: delay %5.1f ms (most %5.1f), gaps %4.1f per minute, left out %u, speed %+.3f %%\n", ok ? "ok  " : "FAIL",
           c.name, c.period, c.periods, delay, delayMax, dry, s.skipped, (s.speed - 1) * 100);
}

// How clean a tone comes out: power of the tone against everything else.
static void tone(double hz, double least) {
    auto q = std::make_unique<SndOutQueue>();
    q->reset(RATE);
    double phase = 0;
    std::vector<double> x;
    double owed = 0;
    for (int i = 0; i < 60 * 12; i++) {
        owed += SND_OUT_RATE / 60;
        int16_t frames[600][2];
        const int n = (int) owed;
        owed -= n;
        for (int k = 0; k < n; k++, phase += 2 * 3.14159265358979 * hz / SND_OUT_RATE) frames[k][0] = frames[k][1] = (int16_t) lround(16000 * sin(phase));
        q->push(frames, n);
        for (int k = 0; k < 5; k++) {
            float out[160][2];
            q->pull(out, 160);
            if (i > 60 * 8)
                for (auto &f : out) x.push_back(f[0]);
        }
    }
    // Best fitting sine over a tenth of a second: the speed is not exactly 1, so look for the frequency too.
    double best = 1e9, signal = 0;
    const size_t n = std::min<size_t>(x.size(), 4800);
    for (double f = hz * 0.9985; f < hz * 1.0015; f += hz * 0.00002) {
        double a = 0, b = 0, all = 0, ss = 0, cc = 0, sc = 0;
        const double w = 2 * 3.14159265358979 * f / RATE;
        for (size_t i = 0; i < n; i++) {
            const double si = sin(w * i), co = cos(w * i);
            a += x[i] * si, b += x[i] * co, all += x[i] * x[i];
            ss += si * si, cc += co * co, sc += si * co;
        }
        const double det = ss * cc - sc * sc, fit = (a * (a * cc - b * sc) + b * (b * ss - a * sc)) / det;
        if (all - fit < best) best = all - fit, signal = fit;
    }
    const double db = 10 * log10(signal / std::max(best, 1e-12)), level = 10 * log10(signal / n * 2 / (16000.0 / 32768 * 16000.0 / 32768));
    const bool ok = db >= least;
    failed += !ok;
    printf("%s  tone %5.0f Hz: %.0f dB above everything else, level %+.2f dB\n", ok ? "ok  " : "FAIL", hz, db, level);
}

template <typename T> static void drop(T *&p) {
    if (p) p->Release();
    p = nullptr;
}

static void devices(void) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator *all = nullptr;
    IMMDeviceCollection *found = nullptr;
    IMMDevice *normal = nullptr;
    LPWSTR normalId = nullptr;
    UINT count = 0;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **) &all);
    if (!all) return;
    if (SUCCEEDED(all->GetDefaultAudioEndpoint(eRender, eConsole, &normal))) normal->GetId(&normalId);
    all->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &found);
    if (found) found->GetCount(&count);
    for (UINT i = 0; i < count; i++) {
        IMMDevice *d = nullptr;
        IPropertyStore *p = nullptr;
        IAudioClient3 *c = nullptr;
        WAVEFORMATEX *f = nullptr;
        LPWSTR id = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);
        found->Item(i, &d);
        d->GetId(&id);
        d->OpenPropertyStore(STGM_READ, &p);
        p->GetValue(PKEY_Device_FriendlyName, &name);
        printf("%s%ls\n", normalId && !wcscmp(id, normalId) ? "* " : "  ", name.pwszVal);
        UINT32 usual, unit, least, most;
        REFERENCE_TIME a = 0, b = 0;
        if (SUCCEEDED(d->Activate(__uuidof(IAudioClient3), CLSCTX_ALL, nullptr, (void **) &c)) && SUCCEEDED(c->GetMixFormat(&f))) {
            c->GetDevicePeriod(&a, &b);
            printf("      %lu Hz, %u channels, usual period %.2f ms", f->nSamplesPerSec, f->nChannels, a / 1e4);
            if (SUCCEEDED(c->GetSharedModeEnginePeriod(f, &usual, &unit, &least, &most)))
                printf(", shared from %.2f to %.2f ms in steps of %.2f", least * 1e3 / f->nSamplesPerSec, most * 1e3 / f->nSamplesPerSec, unit * 1e3 / f->nSamplesPerSec);
            printf("\n");
        }
        CoTaskMemFree(f), CoTaskMemFree(id);
        PropVariantClear(&name);
        drop(c), drop(p), drop(d);
    }
}

static int silence(const char *name, double seconds) {
    wchar_t wide[128];
    MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 128);
    if (!wide[0] || snd_out_open(wide)) return printf("not opened\n"), 1;
    static const int16_t zeros[600][2] = {};
    LARGE_INTEGER rate, t;
    QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t);
    double begin = (double) t.QuadPart / rate.QuadPart;
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    double owed = 0, latest = 0;
    SndOutStats s = {}, first = {};
    for (int step = 0; step < seconds * 60; step++) {
        QueryPerformanceCounter(&t);
        double wait = begin + step / 60.0 - (double) t.QuadPart / rate.QuadPart;
        if (wait < -3 / 60.0) begin -= wait + 3 / 60.0, wait = -3 / 60.0;  // like the engine: at most 3 steps at once
        if (wait > 0) {
            LARGE_INTEGER due;
            due.QuadPart = (LONGLONG) (-wait * 1e7);
            SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
            WaitForSingleObject(timer, 1000);
        }
        QueryPerformanceCounter(&t);
        latest = std::max(latest, (double) t.QuadPart / rate.QuadPart - begin - step / 60.0);
        owed += SND_OUT_RATE / 60;
        snd_out_push(zeros, (int) owed);
        owed -= (int) owed;
        if (step == 120) snd_out_get_stats(&first);
    }
    snd_out_get_stats(&s);
    snd_out_close();
    printf("card %d Hz, period %.2f ms, opened %u times. delay: queue %.1f ms (aims at %.1f) + card %.1f ms. gaps %u, left out %u, speed %+.3f %%, latest step %.1f ms\n",
           s.rate, s.period_ms, s.opened, s.queue_ms, s.target_ms, s.device_ms, s.dry - first.dry, s.skipped, (s.speed - 1) * 100, latest * 1000);
    return s.opened == 0;
}

int main(int argc, char **argv) {
    if (argc > 3 && !strcmp(argv[1], "silence")) return silence(argv[2], atof(argv[3]));
    if (argc > 1 && !strcmp(argv[1], "devices")) return devices(), 0;
    static const Case cases[] = {
        //  name                                         fps    frame small late      stall      period n  clock    delay gaps
        {"V-Sync, quiet PC",                             60,    0,    0.5,  0, 0,     0, 0,      3,   2, 1.0,      9,    0},
        {"V-Sync, quiet PC",                             60,    0,    0.5,  0, 0,     0, 0,      10,  1, 1.0,      16,   0},
        {"V-Sync, monitor at 59.94, card 0.02 % fast",   59.94, 0,    0.5,  0, 0,     0, 0,      3,   2, 1.0002,   10,   0},
        {"V-Sync off, 240 pictures",                     60,    4.2,  0.5,  0, 0,     0, 0,      3,   2, 0.9998,   13,   0},
        {"V-Sync off, 60 pictures not in step",          60,    16.7, 0.5,  0, 0,     0, 0,      3,   2, 1.0,      26,   0},
        {"busy PC: 2 % of the steps 8 ms late",          60,    0,    2,    0.02, 8,  0, 0,      3,   2, 1.0,      19,   1.5},
        {"busy PC: 2 % of the steps 8 ms late",          60,    0,    2,    0.02, 8,  0, 0,      10,  1, 1.0,      26,   1.5},
        {"very busy: 5 % of the steps 20 ms late",       60,    0,    4,    0.05, 20, 0, 0,      10,  1, 1.0,      42,   2},
        {"a stall of 100 ms every 10 s",                 60,    0,    1,    0, 0,     10, 100,   3,   2, 1.0,      40,   7},
        {"a stall of 500 ms every 30 s",                 60,    0,    1,    0, 0,     30, 500,   10,  1, 1.0,      45,   3},
    };
    for (const Case &c : cases) run(c);
    tone(440, 70);
    tone(3000, 60);
    tone(9000, 50);
    printf(failed ? "%d failed\n" : "all passed\n", failed);
    return failed != 0;
}
