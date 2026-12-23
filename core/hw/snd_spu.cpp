// The DS sound hardware: 16 channels, mixer and two capture units.
//
// Written from public documentation (GBATEK, "DS Sound"). It only moves when snd_tick lets it run, so its output and
// its busy bits depend on nothing but the commands and the number of driver steps.
#include "snd_internal.h"
#include <string.h>

enum { FMT_PCM8, FMT_PCM16, FMT_ADPCM, FMT_PSG };
enum { RING = 8192 };  // finished frames waiting for snd_mix, a quarter of a second

static const int16_t kAdpcmStep[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};
static const int8_t kAdpcmIndex[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

struct Channel {
    SpuRegs r;
    bool run;         // produces samples; stays set for one sample after the busy bit has gone
    uint32_t count;   // the 16 bit timer, counts up and reloads from r.tmr
    int32_t pos;      // sample number, negative during the start delay
    int32_t total;    // samples until the end
    int32_t loop;     // sample the loop goes back to
    int16_t out;      // current output
    uint32_t queue[8];  // words fetched ahead
    int queueRead, queueCount;
    uint32_t next, words;  // next word to fetch, words in the whole sound
    uint32_t word;    // word being played
    int left;         // samples left in it
    int32_t value, loopValue;  // ADPCM decoder, and its state at the loop start
    int32_t index, loopIndex;
    uint16_t noise;
    uint8_t kind;     // index in snd_gain
};

struct Capture {
    uint8_t cnt;
    uint8_t *dest;
    uint32_t bytes, pos, count;
    uint8_t block[16];
};

static Channel sCh[16];
static Capture sCap[2];
static int sOutLeft, sOutRight, sMasterVolume;
static bool sMute1, sMute3;  // channels 1 and 3 kept out of the mixer
static uint32_t sToFrame;    // cycles until the next output frame
static int16_t sRing[RING][2], sLast[2];
static uint32_t sRingWrite, sRingRead;

int snd_output_10bit = 0;

// The game sends all sound through its output effect: the capture units record the mixer into a buffer, a thread of the
// game changes it there, and channels 1 and 3 play it 1024 frames later. That is 31 ms of delay. When this is on, the
// same effect is applied to the mixer here and heard at once. Everything the game sees stays as it is.
int snd_direct = 1;
int snd_gain[3] = {256, 256, 256};
const int *snd_effect_type = nullptr;  // the game's choice: 0 stereo, 1 surround, 2 headphones, 3 mono
static struct { int32_t old[24][2]; int at; } sEffect;
static int sAlways;  // see spu_always_effect

// ---------------------------------------------------------------- channels

// A channel holds 8 words and refills 4 at a time. Reading ahead matters for the surround effect: channels 1 and 3
// play the same buffer the capture units are writing to, and must read each part before it is overwritten.
// GUESS: the size of the queue is not in the public documentation. The game's own timing (its alarm waits 16 samples
// longer than half a buffer) fits blocks of 4 words.
static void fetch(Channel &c) {
    while (c.queueCount <= 4) {
        for (int i = 0; i < 4; i++) {
            uint32_t w = 0;
            if (c.next < c.words) {
                if (SND_READABLE(c.r.sad + c.next * 4, 4)) memcpy(&w, (const uint8_t *) (uintptr_t) c.r.sad + c.next * 4, 4);
                c.next++;
                if (c.next == c.words && ((c.r.cnt >> 27) & 3) != 2) {
                    c.next = c.r.pnt;
                    if (((c.r.cnt >> 29) & 3) == FMT_ADPCM && c.next == 0) c.next = 1;
                }
            }
            c.queue[(c.queueRead + c.queueCount++) & 7] = w;
        }
    }
}

static uint32_t pop(Channel &c) {
    uint32_t w = c.queue[c.queueRead];
    c.queueRead = (c.queueRead + 1) & 7;
    c.queueCount--;
    fetch(c);
    return w;
}

static void start(Channel &c) {
    int format = (c.r.cnt >> 29) & 3;
    c.run = true;
    c.count = c.r.tmr;
    c.out = 0;
    if (format == FMT_PSG) {
        c.pos = -1;  // sound starts after 1 sample
        c.noise = 0x7fff;
        return;
    }
    c.words = c.r.pnt + c.r.len;
    if (c.words < 4 || c.r.sad == 0) {  // hardware quirk: stays busy for ever and is silent
        c.run = false;
        return;
    }
    c.next = 0;
    c.queueRead = c.queueCount = 0;
    c.left = 0;
    fetch(c);
    if (format == FMT_ADPCM) {
        uint32_t head = pop(c);
        c.value = c.loopValue = (int16_t) head;
        c.index = (head >> 16) & 0x7f;
        if (c.index > 88) c.index = 88;
        c.loopIndex = c.index;
        c.pos = -11;
        c.total = (c.words - 1) * 8;
        c.loop = c.r.pnt ? (c.r.pnt - 1) * 8 : 0;
    } else {
        c.pos = -3;
        c.total = c.words * (format == FMT_PCM16 ? 2 : 4);
        c.loop = c.r.pnt * (format == FMT_PCM16 ? 2 : 4);
    }
}

// The timer of a channel ran over: next sample.
static void next_sample(Channel &c, int number) {
    int format = (c.r.cnt >> 29) & 3;
    if (++c.pos < 0) return;
    if (format == FMT_PSG) {
        if (number >= 14) {
            bool carry = c.noise & 1;
            c.noise >>= 1;
            if (carry) c.noise ^= 0x6000;
            c.out = carry ? -0x7fff : 0x7fff;
        } else if (number >= 8) {
            int duty = (c.r.cnt >> 24) & 7;
            c.out = duty != 7 && (c.pos & 7) >= 7 - duty ? 0x7fff : -0x7fff;
        }
        return;
    }
    bool oneShot = ((c.r.cnt >> 27) & 3) == 2;
    if (c.pos >= c.total) {
        if (oneShot) {
            c.run = false;
            if (!(c.r.cnt & SPU_HOLD)) c.out = 0;
            return;
        }
        c.pos = c.loop;
        c.value = c.loopValue;
        c.index = c.loopIndex;
    }
    if (c.left == 0) {
        c.word = pop(c);
        c.left = format == FMT_PCM8 ? 4 : format == FMT_PCM16 ? 2 : 8;
    }
    c.left--;
    if (format == FMT_PCM8) {
        c.out = (int16_t) ((c.word & 0xff) << 8);
        c.word >>= 8;
    } else if (format == FMT_PCM16) {
        c.out = (int16_t) c.word;
        c.word >>= 16;
    } else {
        if (c.pos == c.loop) {
            c.loopValue = c.value;
            c.loopIndex = c.index;
        }
        int code = c.word & 15, step = kAdpcmStep[c.index];
        c.word >>= 4;
        int diff = step >> 3;
        if (code & 1) diff += step >> 2;
        if (code & 2) diff += step >> 1;
        if (code & 4) diff += step;
        if (code & 8) {
            c.value -= diff;
            if (c.value < -0x7fff) c.value = -0x7fff;
        } else {
            c.value += diff;
            if (c.value > 0x7fff) c.value = 0x7fff;
        }
        c.index += kAdpcmIndex[code & 7];
        if (c.index < 0) c.index = 0;
        if (c.index > 88) c.index = 88;
        c.out = (int16_t) c.value;
    }
    if (oneShot && c.pos == c.total - 1) c.r.cnt &= ~SPU_BUSY;  // goes at the begin of the last sample
}

static void run_channels(uint32_t cycles) {
    for (int i = 0; i < 16; i++) {
        Channel &c = sCh[i];
        if (!c.run) continue;
        c.count += cycles;
        while (c.count >= 0x10000 && c.run) {
            c.count = c.count - 0x10000 + c.r.tmr;
            next_sample(c, i);
        }
    }
}

const SpuRegs *spu_regs(int ch) { return &sCh[ch].r; }

bool spu_busy_after(int ch, uint32_t cycles) {
    const Channel &c = sCh[ch];
    if (!(c.r.cnt & SPU_BUSY)) return false;
    if (!c.run || ((c.r.cnt >> 29) & 3) == FMT_PSG || ((c.r.cnt >> 27) & 3) != 2) return true;
    uint64_t left = 0x10000 - c.count + (uint64_t) (c.total - 2 - c.pos) * (0x10000 - c.r.tmr);
    return left > cycles;
}

void spu_set_cnt(int ch, uint32_t value) {
    Channel &c = sCh[ch];
    uint32_t old = c.r.cnt;
    c.r.cnt = value;
    if ((value & ~old) & SPU_BUSY) {
        start(c);
    } else if ((old & ~value) & SPU_BUSY) {
        c.run = false;
        if (!(value & SPU_HOLD)) c.out = 0;
    }
}

void spu_set_timer(int ch, uint16_t reload) { sCh[ch].r.tmr = reload; }

void spu_set_kind(int ch, int kind) { sCh[ch].kind = (uint8_t) kind; }

void spu_set_source(int ch, uint32_t address, uint16_t loopStart, uint32_t length) {
    sCh[ch].r.sad = address;
    sCh[ch].r.pnt = loopStart;
    sCh[ch].r.len = length;
}

// ---------------------------------------------------------------- mixer

static inline int scale(int v) { return v == 127 ? 128 : v; }

struct Stereo { int32_t l, r; };  // 8 bits of fraction

static Stereo channel_output(const Channel &c) {
    Stereo s = {0, 0};
    if (c.out == 0) return s;
    static const uint8_t shift[4] = {0, 1, 2, 4};
    int pan = scale((c.r.cnt >> 16) & 127);
    int64_t v = (int64_t) ((c.out * 16) >> shift[(c.r.cnt >> 8) & 3]) * scale(c.r.cnt & 127);
    const int gain = snd_gain[c.kind];
    if (gain != 256) v = v * gain / 256;
    s.l = (int32_t) ((v * (128 - pan)) >> 10);
    s.r = (int32_t) ((v * pan) >> 10);
    return s;
}

static Stereo mix_channels(void) {
    Stereo sum = {0, 0};
    for (int i = 0; i < 16; i++) {
        if ((i == 1 && sMute1) || (i == 3 && sMute3)) continue;
        Stereo s = channel_output(sCh[i]);
        sum.l += s.l;
        sum.r += s.r;
    }
    return sum;
}

static int16_t to_sample(int32_t v) {
    int32_t s = (int32_t) (((int64_t) v * scale(sMasterVolume)) >> 15);
    if (snd_output_10bit) s &= ~63;
    if (s < -0x8000) s = -0x8000;
    if (s > 0x7fff) s = snd_output_10bit ? 0x7fc0 : 0x7fff;
    return (int16_t) s;
}

static int32_t whole(int32_t v) {  // what a capture unit would store
    v = v > 0x7fff00 ? 0x7fff00 : v < -0x800000 ? -0x800000 : v;
    return (v >> 8) + (v < 0 && (v & 0x80));
}

static int32_t clip16(int32_t v) { return v < -0x8000 ? -0x8000 : v > 0x7fff ? 0x7fff : v; }

// SurroundProc, HeadphoneProc and MonoProc of the game for one frame.
static Stereo apply_effect(int type, Stereo in) {
    const int32_t l = whole(in.l), r = whole(in.r);
    int32_t x = l, y = r;
    if (type == 1) {
        const int32_t *old = sEffect.old[sEffect.at];
        x = clip16(l + old[0]);
        y = clip16(r - old[0]);
        sEffect.old[sEffect.at][0] = clip16(l - r);
        sEffect.at = (sEffect.at + 1) % 2;
    } else if (type == 2) {
        int32_t *old = sEffect.old[sEffect.at];
        const int32_t a = l + old[0], b = r + old[1];
        x = clip16(a);
        y = clip16(b);
        old[0] = (b + 1) >> 2;
        old[1] = (a + 1) >> 2;
        sEffect.at = (sEffect.at + 1) % 24;
    } else if (type == 3) {
        x = y = (l + r + 1) >> 1;
    }
    return {x * 256, y * 256};
}

static void output_frame(void) {
    static int lastType;
    const int type = snd_effect_type ? *snd_effect_type : 0;
    if (type != lastType) memset(&sEffect, 0, sizeof sEffect), lastType = type;
    Stereo mix = {0, 0};
    if (sOutLeft == 0 || sOutRight == 0) mix = mix_channels();
    Stereo one = channel_output(sCh[1]), three = channel_output(sCh[3]);
    const bool effect = sOutLeft == 1 && sOutRight == 2 && (sCap[0].cnt & 0x80);
    if (sAlways || (snd_direct && snd_effect_type && effect)) {
        mix = apply_effect(type, mix_channels());
        one = {mix.l, 0};
        three = {0, mix.r};
    }
    int32_t l = sOutLeft == 0 ? mix.l : (sOutLeft & 1 ? one.l : 0) + (sOutLeft & 2 ? three.l : 0);
    int32_t r = sOutRight == 0 ? mix.r : (sOutRight & 1 ? one.r : 0) + (sOutRight & 2 ? three.r : 0);
    if (sRingWrite - sRingRead == RING) sRingRead++;  // nobody listens: drop the oldest
    int16_t *out = sRing[sRingWrite++ % RING];
    out[0] = to_sample(l);
    out[1] = to_sample(r);
}

void spu_set_output(int left, int right, int ch1NotToMixer, int ch3NotToMixer) {
    sOutLeft = left & 3;
    sOutRight = right & 3;
    sMute1 = ch1NotToMixer & 1;
    sMute3 = ch3NotToMixer & 1;
}

void spu_set_master_volume(int volume) { sMasterVolume = volume & 127; }

// ---------------------------------------------------------------- capture
// Unit 0 records the left mixer with the timer of channel 1, unit 1 the right mixer with the timer of channel 3.
// Recording a single channel and adding channels to each other (bits 0 and 1 of the control register) are not here:
// the game never asks for them.

static void capture_sample(Capture &c, int32_t v) {
    if (v > 0x7fff00) v = 0x7fff00;
    if (v < -0x800000) v = -0x800000;
    if (c.cnt & 8) {
        int32_t s = v >> 16;
        if (v < 0 && (v & 0x8000)) s++;  // the documented rounding: towards zero when the first cut bit is set
        c.block[c.pos & 15] = (uint8_t) s;
        c.pos++;
    } else {
        int32_t s = v >> 8;
        if (v < 0 && (v & 0x80)) s++;
        c.block[c.pos & 15] = (uint8_t) s;
        c.block[(c.pos & 15) + 1] = (uint8_t) (s >> 8);
        c.pos += 2;
    }
    if ((c.pos & 15) == 0 || c.pos == c.bytes) {  // memory is written in blocks of 4 words
        uint32_t from = (c.pos - 1) & ~15u;
        if (c.dest) memcpy(c.dest + from, c.block, c.pos - from);
        if (c.pos == c.bytes) {
            c.pos = 0;
            if (c.cnt & 4) c.cnt &= 0x7f;
        }
    }
}

void spu_capture_setup(int unit, uint8_t cnt, uint32_t address, uint16_t words) {
    Capture &c = sCap[unit & 1];
    c.cnt = cnt & 0x0f;
    c.dest = (uint8_t *) (uintptr_t) address;
    c.bytes = (words ? words : 1) * 4;
}

void spu_capture_start(uint32_t mask) {
    for (int i = 0; i < 2; i++) {
        if (!(mask & (1u << i)) || (sCap[i].cnt & 0x80)) continue;
        sCap[i].cnt |= 0x80;
        sCap[i].pos = 0;
        sCap[i].count = sCh[i * 2 + 1].r.tmr;
    }
}

void spu_capture_stop(int unit) { sCap[unit].cnt = 0; }

int spu_capture_busy(int unit) { return sCap[unit].cnt >> 7; }

// ---------------------------------------------------------------- time

void spu_run(uint32_t cycles) {
    while (cycles) {
        uint32_t step = cycles < sToFrame ? cycles : sToFrame;
        for (Capture &c : sCap)
            if ((c.cnt & 0x80) && 0x10000 - c.count < step) step = 0x10000 - c.count;
        run_channels(step);
        cycles -= step;
        sToFrame -= step;
        bool mixed = false;
        Stereo mix = {0, 0};
        for (int i = 0; i < 2; i++) {
            Capture &c = sCap[i];
            if (!(c.cnt & 0x80)) continue;
            c.count += step;
            if (c.count < 0x10000) continue;
            c.count = sCh[i * 2 + 1].r.tmr;
            if (!mixed) mix = mix_channels();
            mixed = true;
            capture_sample(c, i ? mix.r : mix.l);
        }
        if (sToFrame == 0) {
            sToFrame = SPU_FRAME_CYCLES;
            output_frame();
        }
    }
}

void spu_reset(void) {
    memset(sCh, 0, sizeof sCh);
    memset(sCap, 0, sizeof sCap);
    memset(sLast, 0, sizeof sLast);
    sOutLeft = sOutRight = 0;
    sMute1 = sMute3 = false;
    sMasterVolume = 127;
    sToFrame = SPU_FRAME_CYCLES;
    sRingWrite = sRingRead = 0;
}

void spu_always_effect(int on) { sAlways = on; }

struct SpuState { Channel ch[16]; int volume; uint32_t toFrame; };

int spu_copy_state(void *out) {
    const SpuState s = {{}, sMasterVolume, sToFrame};
    memcpy(out, &s, sizeof s);
    memcpy((void *) ((SpuState *) out)->ch, (const void *) sCh, sizeof sCh);
    return (int) sizeof s;
}

int spu_take_state(const void *in) {
    const SpuState *s = (const SpuState *) in;
    memcpy((void *) sCh, (const void *) s->ch, sizeof sCh);
    sMasterVolume = s->volume;
    sToFrame = s->toFrame;
    return (int) sizeof *s;
}

int snd_ready(void) { return (int) (sRingWrite - sRingRead); }

void snd_mix(int16_t *stereo, int frames) {
    for (int i = 0; i < frames; i++) {
        if (sRingRead != sRingWrite) memcpy(sLast, sRing[sRingRead++ % RING], sizeof sLast);
        stereo[i * 2] = snd_muted ? 0 : sLast[0];  // when it runs dry the last value stays, that makes no click
        stereo[i * 2 + 1] = snd_muted ? 0 : sLast[1];
    }
}
