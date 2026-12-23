// Command line test of the sound driver (core/hw/snd*.cpp). It never opens an audio device.
//
//   snd_test check                                    small checks that need no ROM
//   snd_test list   <rom>                             what the sound archives hold
//   snd_test render <rom> <what> <seconds> <out.wav>  what: a sequence number, or archive:index for an effect
//   snd_test trace  <image> <script> <out> [audio]    replays driver steps and command lists and writes the state after
//                                                     each step, for a comparison with the original driver
//
// Build (from core): clang++ --target=i686-pc-windows-msvc -std=c++17 -O2 hw/snd.cpp hw/snd_spu.cpp tests/snd_test.cpp
//                    -o build/snd_test.exe -Xlinker /base:0x10000000 -Xlinker /dynamicbase:no
#include "../hw/snd_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef std::vector<uint8_t> Bytes;

static Bytes read_file(const char *path) {
    Bytes b;
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    b.resize(ftell(f));
    fseek(f, 0, SEEK_SET);
    if (fread(b.data(), 1, b.size(), f) != b.size()) exit(2);
    fclose(f);
    return b;
}

static uint16_t u16(const uint8_t *p) { return (uint16_t) (p[0] | p[1] << 8); }
static uint32_t u32(const uint8_t *p) { return u16(p) | (uint32_t) u16(p + 2) << 16; }

struct Command {
    const Command *next;
    uint32_t id, arg[4];
};

// Same layout as SNDSharedWork in the game's code.
struct Work {
    uint32_t finishedTag, playerStatus;
    uint16_t channelStatus, captureStatus;
    uint8_t pad[0x14];
    struct { int16_t variable[16]; uint32_t ticks; } player[16];
    int16_t global[16];
};
static Work gWork;

static uint32_t addr(const void *p) { return (uint32_t) (uintptr_t) p; }

static void send(uint32_t id, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0) {
    static Command ring[8];
    static int n;
    Command *cmd = &ring[n++ & 7];
    *cmd = {nullptr, id, {a, b, c, d}};
    snd_command_list(cmd);
}

static void begin(void) {
    snd_reset();
    memset(&gWork, 0, sizeof gWork);
    for (auto &p : gWork.player)
        for (int16_t &v : p.variable) v = -1;
    send(0x1d, addr(&gWork));
    snd_command_list(nullptr);
}

// ---------------------------------------------------------------- sound archive

struct Archive {
    const uint8_t *d;
    const uint8_t *table(int kind) const {
        const uint8_t *info = d + u32(d + 0x18);
        return info + u32(info + 8 + kind * 4);
    }
    int count(int kind) const { return (int) u32(table(kind)); }
    const uint8_t *info(int kind, int n) const {
        const uint8_t *t = table(kind);
        if (n < 0 || n >= (int) u32(t)) return nullptr;
        uint32_t o = u32(t + 4 + n * 4);
        return o ? d + u32(d + 0x18) + o : nullptr;
    }
    const uint8_t *file(int n, uint32_t *size = nullptr) const {
        const uint8_t *e = d + u32(d + 0x20) + 12 + n * 16;
        if (size) *size = u32(e + 4);
        return d + u32(e);
    }
};

static std::vector<Archive> find_archives(const Bytes &rom) {
    std::vector<Archive> out;
    for (size_t i = 0; i + 16 < rom.size(); i += 4)
        if (!memcmp(&rom[i], "SDAT\xff\xfe", 6)) out.push_back({&rom[i]});
    return out;
}

static uint8_t *copy_file(const Archive &a, int n) {
    uint32_t size;
    const uint8_t *p = a.file(n, &size);
    uint8_t *m = (uint8_t *) calloc(1, size + 32);
    memcpy(m, p, size);
    return m;
}

struct Song {
    const uint8_t *data, *bank;
    uint32_t offset;
    int volume, channelPriority;
};

static bool load_song(const Archive &a, const char *what, Song *s) {
    const uint8_t *file, *settings;
    if (const char *colon = strchr(what, ':')) {
        const uint8_t *i = a.info(1, atoi(what));
        int index = atoi(colon + 1);
        if (!i) return false;
        file = copy_file(a, u16(i));
        if (index >= (int) u32(file + 0x1c)) return false;
        const uint8_t *e = file + 0x20 + index * 12;
        s->offset = u32(e);
        if (s->offset == 0xffffffff) return false;
        settings = e + 4;
    } else {
        const uint8_t *i = a.info(0, atoi(what));
        if (!i) return false;
        file = copy_file(a, u16(i));
        s->offset = 0;
        settings = i + 4;
    }
    s->data = file + u32(file + 0x18);
    s->volume = settings[2];
    s->channelPriority = settings[3];
    const uint8_t *b = a.info(2, u16(settings));
    if (!b) return false;
    uint8_t *bank = copy_file(a, u16(b));
    for (int k = 0; k < 4; k++) {
        int n = u16(b + 4 + k * 2);
        const uint8_t *w = n == 0xffff ? nullptr : a.info(3, n);
        uint32_t arc = w ? addr(copy_file(a, u16(w))) : 0;
        memcpy(bank + 0x18 + k * 8, &arc, 4);
    }
    s->bank = bank;
    return true;
}

static void write_wav(const char *path, const std::vector<int16_t> &pcm) {
    FILE *f = fopen(path, "wb");
    if (!f) exit(2);
    uint32_t bytes = (uint32_t) pcm.size() * 2, rate = 32728;
    uint32_t head[11] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001,
                         rate,       rate * 4,   0x00100004, 0x61746164, bytes};
    fwrite(head, 1, 44, f);
    fwrite(pcm.data(), 1, bytes, f);
    fclose(f);
}

static int render(const char *romPath, const char *what, double seconds, const char *out) {
    Bytes rom = read_file(romPath);
    std::vector<Archive> all = find_archives(rom);
    Archive *best = nullptr;
    for (Archive &a : all)
        if (!best || a.count(0) > best->count(0)) best = &a;
    Song s;
    if (!best || !load_song(*best, what, &s)) {
        fprintf(stderr, "no such sound\n");
        return 1;
    }
    begin();
    // The first CPU turns the volume of the archive into 1/10 dB with a gentler curve than the driver's own.
    int db = s.volume ? (int) floor(200.0 * log10(s.volume / 127.0) + 0.5) : -723;
    send(2, 0, addr(s.data), s.offset, addr(s.bank));
    send(6, 0, 4, s.channelPriority, 1);
    send(6, 0, 6, (uint32_t) db, 2);
    send(3, 0);
    std::vector<int16_t> pcm;
    int ticks = (int) (seconds * 33513982.0 / SND_BUS_PER_TICK), peak = 0;
    for (int t = 0; t < ticks; t++) {
        snd_tick();
        int n = snd_ready();
        size_t at = pcm.size();
        pcm.resize(at + n * 2);
        snd_mix(&pcm[at], n);
        if (!gWork.playerStatus && !gWork.channelStatus) break;
    }
    for (int16_t v : pcm) peak = abs(v) > peak ? abs(v) : peak;
    write_wav(out, pcm);
    printf("%s: %.2f s, peak %d, sequence ticks %u\n", what, pcm.size() / 2 / 32728.5, peak, gWork.player[0].ticks);
    return 0;
}

static int list(const char *romPath) {
    Bytes rom = read_file(romPath);
    for (Archive &a : find_archives(rom)) {
        printf("archive: %d sequences, %d effect archives, %d banks, %d wave archives, %d streams\n", a.count(0),
               a.count(1), a.count(2), a.count(3), a.count(7));
        for (int i = 0; i < a.count(0); i++)
            if (const uint8_t *e = a.info(0, i))
                printf("  sequence %d: bank %d volume %d priority %d player %d\n", i, u16(e + 4), e[6], e[7], e[9]);
        for (int i = 0; i < a.count(1); i++)
            if (const uint8_t *e = a.info(1, i)) printf("  effects %d: %u\n", i, u32(a.file(u16(e)) + 0x1c));
    }
    return 0;
}

// ---------------------------------------------------------------- comparison with the original driver

// The game's default output effect (SurroundProc in stream_main_and_output_effects.c), so that recorded audio can be
// compared too. Each alarm hands over one half of the two capture buffers.
static struct { int16_t *left, *right; int samples, half; int tail[2]; } gSurround;

static int16_t clip(int v) { return (int16_t) (v < -32768 ? -32768 : v > 32767 ? 32767 : v); }

static void on_surround_alarm(uint32_t) {
    auto &g = gSurround;
    int16_t *l = g.left + g.half * g.samples, *r = g.right + g.half * g.samples;
    int next[2] = {clip(l[g.samples - 2] - r[g.samples - 2]), clip(l[g.samples - 1] - r[g.samples - 1])};
    for (int i = g.samples - 1; i >= 0; i--) {
        int side = i >= 2 ? l[i - 2] - r[i - 2] : g.tail[i];
        l[i] = clip(l[i] + side);
        r[i] = clip(r[i] - side);
    }
    g.tail[0] = next[0], g.tail[1] = next[1];
    g.half ^= 1;
}

// image: memory from 0x02000000 on. script: words, see below.
static int trace(const char *imagePath, const char *scriptPath, const char *outPath, const char *audioPath) {
#ifdef _WIN32
    Bytes image = read_file(imagePath), script = read_file(scriptPath);
    void *mem = VirtualAlloc((void *) 0x02000000, image.size(), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (addr(mem) != 0x02000000) {
        fprintf(stderr, "address 0x02000000 is taken\n");
        return 3;
    }
    memcpy(mem, image.data(), image.size());
    FILE *f = fopen(outPath, "wb");
    if (!f) return 2;
    FILE *audio = audioPath ? fopen(audioPath, "wb") : nullptr;
    snd_reset();
    uint32_t work = 0;
    for (size_t i = 0; i + 4 <= script.size(); i += 4) {
        uint32_t op = u32(&script[i]);
        if (op == 0 || op == 1) {  // 0 driver step, 1 wake up between steps
            if (op == 0) snd_tick();
            else snd_command_list(nullptr);
            static uint8_t state[SND_DUMP_SIZE];
            snd_dump_state(state);
            fwrite(state, 1, sizeof state, f);
            fwrite((void *) (uintptr_t) work, 1, 0x280, f);
            while (audio && snd_ready() > 0) {
                int16_t pcm[2];
                snd_mix(pcm, 1);
                fwrite(pcm, 4, 1, audio);
            }
        } else if (op == 2) {  // address of the work area follows
            work = u32(&script[i += 4]);
        } else if (op == 3) {  // random number follows
            snd_set_start(u32(&script[i += 4]), 0);
        } else if (op == 4) {  // the surround effect: left buffer, right buffer, samples in a half
            const uint8_t *a = &script[i + 4];
            i += 12;
            gSurround = {(int16_t *) (uintptr_t) u32(a), (int16_t *) (uintptr_t) u32(a + 4), (int) u32(a + 8), 0, {0, 0}};
            snd_alarm_callback = on_surround_alarm;
        } else {  // address of a command list
            snd_command_list((const void *) (uintptr_t) op);
        }
    }
    if (audio) fclose(audio);
    fclose(f);
    return 0;
#else
    (void) imagePath, (void) scriptPath, (void) outPath, (void) audioPath;
    return 3;
#endif
}

// ---------------------------------------------------------------- checks without a ROM

static int gFailed;
static void check_that(const char *what, bool ok) {
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    gFailed += !ok;
}

// A bank with one square wave instrument: root key 60, fastest attack, full sustain, fast release.
static uint8_t gBank[0x60];
static void make_bank(void) {
    memset(gBank, 0, sizeof gBank);
    gBank[0x38] = 1;
    uint32_t entry = 0x40u << 8 | 2;
    memcpy(gBank + 0x3c, &entry, 4);
    const uint8_t inst[10] = {3, 0, 0, 0, 60, 127, 127, 127, 127, 64};
    memcpy(gBank + 0x40, inst, 10);
}

static void play(const Bytes &seq, int from = 0) {
    begin();
    make_bank();
    send(0, 0, addr(seq.data() + from), 0, addr(gBank));
}

static void drop_output(void) {
    int16_t skip[2 * 256];
    while (snd_ready() > 0) snd_mix(skip, snd_ready() < 256 ? snd_ready() : 256);
}

static int gAlarms;
static uint32_t gAlarmData;
static void on_alarm(uint32_t data) {
    gAlarms++;
    gAlarmData = data;
}

static void check_frames(void) {
    int total = 0;
    bool range = true;
    snd_reset();
    for (int i = 0; i < 10000; i++) {
        int n = snd_ticks_this_frame();
        range = range && (n == 3 || n == 4);
        total += n;
    }
    check_that("3 or 4 steps in a picture", range);
    check_that("steps keep pace with the picture", total == (int) (10000ull * SND_BUS_PER_FRAME / SND_BUS_PER_TICK));
}

static void check_sequence(void) {
    // tempo 120: 48 ticks per quarter note, 2 quarters per second. 240 / 120 = one tick in two steps.
    Bytes timing = {0xb0, 2, 5, 0, 0x80, 10, 0xb0, 2, 7, 0, 0xb1, 2, 1, 0, 0x80, 10, 0xff};
    int16_t *var = gWork.player[0].variable;
    play(timing);
    snd_tick();
    check_that("first tick runs at once", var[2] == 5 && (gWork.playerStatus & 1));
    check_that("other variables start at -1", var[3] == -1);
    int n = 1;
    while (var[2] == 5 && n < 100) snd_tick(), n++;
    check_that("wait of 10 ticks takes 20 steps", n == 21 && var[2] == 8);
    while (gWork.playerStatus && n < 100) snd_tick(), n++;
    check_that("end of the track ends the player", n == 41);

    Bytes flow = {0xb0, 0,    0, 0,             // 0  variable 0 = 0
                  0xd4, 3,                      // 4  loop 3 times
                  0xb1, 0,    1, 0,             // 6    variable 0 += 1
                  0xfc,                         // 10 end of loop
                  0x95, 27,   0, 0,             // 11 call 27
                  0xb8, 0,    3, 0,             // 15 condition: variable 0 == 3
                  0xa2, 0xb0, 1, 9, 0,          // 19 if so, variable 1 = 9
                  0x80, 100,  0xff,             // 24 wait, end
                  0xb0, 3,    4, 0,             // 27 variable 3 = 4
                  0xa1, 0xb0, 4, 3,             // 31 variable 4 = variable 3
                  0xfd};                        // 35 return
    play(flow);
    snd_tick();
    check_that("loop runs 3 times", var[0] == 3);
    check_that("call and return", var[3] == 4);
    check_that("variable prefix", var[4] == 4);
    check_that("condition prefix", var[1] == 9);
}

static void check_pitch(void) {
    Bytes seq = {60, 127, 48, 72, 127, 48, 0xff};
    play(seq);
    for (int i = 0; i < 3; i++) snd_tick();
    int ch = 0;
    for (int i = 0; i < 16; i++)
        if (spu_regs(i)->cnt & SPU_BUSY) ch = i;
    check_that("square wave uses channels 8 to 13", ch >= 8 && ch < 14);
    check_that("middle C timer", spu_regs(ch)->tmr == 0x10000 - (0x1f46 & 0xfffc));
    drop_output();
    static int16_t out[2 * 4096];
    int got = 0;
    while (got < 4096) {
        snd_tick();
        int n = snd_ready();
        if (n > 4096 - got) n = 4096 - got;
        snd_mix(out + got * 2, n);
        got += n;
    }
    int rises = 0;
    for (int i = 1; i < got; i++) rises += out[i * 2] > 0 && out[i * 2 - 2] < 0;
    check_that("middle C sounds at 261.6 Hz", rises == 32 || rises == 33);  // 4096 / 32728.5 * 261.6 = 32.7
    int low = 0x10000;
    for (int i = 0; i < 90; i++) {
        snd_tick();
        for (int k = 8; k < 14; k++)
            if ((spu_regs(k)->cnt & SPU_BUSY) && 0x10000 - spu_regs(k)->tmr < low) low = 0x10000 - spu_regs(k)->tmr;
    }
    check_that("one octave up halves the timer", low == ((0x1f46 / 2) & 0xfffc));
}

static void check_alarms(void) {
    begin();
    gAlarms = 0;
    snd_alarm_callback = on_alarm;
    send(0x12, 2, 8192 + 256, 8192, 0x5a);
    send(0x0c, 0, 0, 4, 0);
    snd_command_list(nullptr);
    for (int i = 0; i < 3; i++) snd_tick();
    check_that("alarm waits", gAlarms == 0);
    snd_tick();
    check_that("alarm rings with number and id", gAlarms == 1 && gAlarmData == 0x5a02);
    for (int i = 0; i < 30; i++) snd_tick();
    check_that("alarm repeats", gAlarms == 1 + (34 * 2728 - 8448) / 8192);
    send(0x0d, 0, 0, 4, 0);
    snd_command_list(nullptr);
    int before = gAlarms;
    for (int i = 0; i < 30; i++) snd_tick();
    check_that("alarm stops", gAlarms == before);
    snd_alarm_callback = nullptr;
}

// The game's surround set up without its effect: record the mixer and play the buffer through channels 1 and 3.
static void check_capture(void) {
    enum { STEPS = 40, WORDS = 256 };
    static uint32_t left[WORDS], right[WORDS];
    static int16_t direct[2 * 8192], delayed[2 * 8192];
    Bytes seq = {60, 127, 48, 67, 100, 48, 0xff};
    for (int pass = 0; pass < 2; pass++) {
        play(seq);
        if (pass) {
            send(0x0e, 1 | 512 << 16, addr(left), 127u << 24 | WORDS, 1u << 26 | 1u << 24);
            send(0x11, addr(left), WORDS, 1u << 29);
            send(0x0e, 3 | 512 << 16, addr(right), 127u << 24 | WORDS, 1u << 26 | 1u << 24 | 127u << 16);
            send(0x11, addr(right), WORDS, 1u << 31 | 1u << 29);
            send(0x19, 1, 2, 1, 1);
            send(0x0c, 10, 3, 0, 0);
        }
        for (int i = 0; i < STEPS; i++) snd_tick();
        int n = snd_ready();
        snd_mix(pass ? delayed : direct, n);
    }
    // The units start between two output frames, so an edge of the wave may land one frame to the side.
    int shift = 0, best = 2500;
    for (int d = 400; d < 600; d++) {
        int bad = 0;
        for (int i = 1500; i < 4000; i++) bad += abs(delayed[(i + d) * 2] - direct[i * 2]) > 1;
        if (bad < best) best = bad, shift = d;
    }
    printf("      playback is %d frames behind, the buffer holds %d, %d of 2500 differ\n", shift, WORDS * 2, best);
    check_that("recorded sound comes back one buffer later", best < 125 && shift >= WORDS * 2 && shift < WORDS * 2 + 8);
}

// Loudness of music and effects. The same notes once as an effect and once behind the head of a sequence file (music).
static void check_levels(void) {
    enum { STEPS = 40 };
    static int16_t out[2][5][2 * 8192];
    int n = 0;
    Bytes notes = {60, 127, 48, 67, 100, 48, 0xff}, file(0x1c, 0);
    memcpy(file.data(), "SSEQ", 4);
    file.insert(file.end(), notes.begin(), notes.end());
    const int levels[5][2] = {{256, 256}, {0, 256}, {256, 0}, {128, 256}, {256, 128}};  // effects, music
    for (int music = 0; music < 2; music++)
        for (int k = 0; k < 5; k++) {
            snd_gain[1] = levels[k][0], snd_gain[2] = levels[k][1];
            play(music ? file : notes, music ? 0x1c : 0);
            for (int i = 0; i < STEPS; i++) snd_tick();
            n = snd_ready();
            snd_mix(out[music][k], n);
        }
    snd_gain[1] = snd_gain[2] = 256;
    const size_t size = n * 4;
    static const int16_t silent[2 * 8192] = {};
    check_that("an effect and music sound the same at full level", memcmp(out[0][0], out[1][0], size) == 0 && memcmp(out[0][0], silent, size) != 0);
    check_that("effects off silences the effect only", memcmp(out[0][1], silent, size) == 0 && memcmp(out[1][1], out[1][0], size) == 0);
    check_that("music off silences the music only", memcmp(out[1][2], silent, size) == 0 && memcmp(out[0][2], out[0][0], size) == 0);
    bool half = true;
    for (int i = 0; i < n * 2; i++) half &= abs(out[0][3][i] * 2 - out[0][0][i]) <= 2 && abs(out[1][4][i] * 2 - out[1][0][i]) <= 2;
    check_that("half the level is half the wave", half);
}

static int check(void) {
    check_frames();
    check_sequence();
    check_pitch();
    check_alarms();
    check_capture();
    check_levels();
    if (gFailed) printf("%d failed\n", gFailed);
    else printf("all passed\n");
    return gFailed != 0;
}

int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "check";
    if (mode == "check") return check();
    if (mode == "list" && argc == 3) return list(argv[2]);
    if (mode == "render" && argc == 6) return render(argv[2], argv[3], atof(argv[4]), argv[5]);
    if (mode == "trace" && argc >= 5) return trace(argv[2], argv[3], argv[4], argc > 5 ? argv[5] : nullptr);
    fprintf(stderr, "see the head of snd_test.cpp\n");
    return 2;
}
