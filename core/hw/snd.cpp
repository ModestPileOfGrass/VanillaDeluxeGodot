// The sound driver of the second CPU, rewritten for PC.
//
// The first CPU's half (archive, players, command queue) is original game code. It sends linked lists of commands and
// reads a shared work area. This file does what the driver on the second CPU did with them, in the same order and with
// the same integer maths, because game logic reads the results (Goombas hop on a sequence variable).
//
// Time
//   The original driver woke up every 64 * 2728 bus cycles. snd_tick is one such step: the hardware runs for that
//   long (alarms ring at their exact place inside it), then the driver does its work. Nothing else moves the sound,
//   so the result depends only on the commands and the number of steps.
//   One picture is 355 * 6 * 263 bus cycles, so 3.2086 steps fall into it: 3 or 4. snd_ticks_this_frame gives the
//   number for each picture. The game reads the sequence variables and sends its commands about 7 lines after the
//   vertical blank begins (UpdateSoundRequest is the last thing MainLoop does after its wait). That moment is taken as
//   the start of a picture, so the right order is: run the game until it waits again, then do this picture's steps.
//   Which picture gets the 4th step depends on when the second CPU started its timer. That differs from start to start
//   on a console too, here it is fixed.
//
// Register writes of a step reach the hardware at the begin of the next step, as in the original.
#include "snd_internal.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

int snd_muted = 0;
void (*snd_alarm_callback)(uint32_t data) = nullptr;
void (*snd_command_hook)(const SndCommand *command) = nullptr;

// ---------------------------------------------------------------- tables

enum { VOLUME_MIN = -723 };  // in 1/10 dB, silence

// These four lie behind each other in the original too. That matters for decibel().
static const struct {
    int16_t decibel[128];      // 1/10 dB for a volume of 0..127: 400 * log10(volume / 127)
    uint8_t dividerShift[4];   // the hardware's volume dividers: 1, 2, 4, 16
    uint8_t channelOrder[16];  // in which order free channels are looked for
    uint8_t fastAttack[20];
} kTable = {
    {
        -32768, -722, -721, -651, -601, -562, -530, -503, -480, -460, -442, -425, -410, -396, -383, -371,
        -360, -349, -339, -330, -321, -313, -305, -297, -289, -282, -276, -269, -263, -257, -251, -245,
        -239, -234, -229, -224, -219, -214, -210, -205, -201, -196, -192, -188, -184, -180, -176, -173,
        -169, -165, -162, -158, -155, -152, -149, -145, -142, -139, -136, -133, -130, -127, -125, -122,
        -119, -116, -114, -111, -109, -106, -103, -101, -99, -96, -94, -91, -89, -87, -85, -82,
        -80, -78, -76, -74, -72, -70, -68, -66, -64, -62, -60, -58, -56, -54, -52, -50,
        -49, -47, -45, -43, -42, -40, -38, -36, -35, -33, -31, -30, -28, -27, -25, -23,
        -22, -20, -19, -17, -16, -14, -13, -11, -10, -8, -7, -6, -4, -3, -1, 0,
    },
    {0, 1, 2, 4},
    {4, 5, 6, 7, 2, 0, 3, 1, 8, 9, 10, 11, 14, 12, 15, 13},
    {0, 1, 5, 14, 26, 38, 51, 63, 73, 84, 92, 100, 109, 116, 123, 127, 132, 137, 143, 0},
};
static const int8_t kQuarterSine[33] = {0,  6,  12, 19, 25,  31,  37,  43,  49,  54,  60,  65,  71,  76,  81,  85, 90,
                                        94, 98, 102, 106, 109, 112, 115, 117, 120, 122, 123, 125, 126, 126, 127, 127};

// A sequence that takes a volume from a variable can ask for more than 127. The original then reads past the end of its
// table: the tables behind it mostly mean full volume, and 255 (a variable of -1) finds a value that means silence.
static int decibel(uint8_t volume) {
    int16_t v = -7743;
    if (volume * 2u < sizeof kTable) memcpy(&v, (const uint8_t *) &kTable + volume * 2, 2);
    return v;
}

static uint16_t sPitch[768];       // 65536 * (2 ^ (i / 768) - 1)
static uint8_t sVolume[724];       // register volume for -723..0 tenths of dB, each range with its own divider

static int divider_of(int db) { return db < -240 ? 3 : db < -120 ? 2 : db < -60 ? 1 : 0; }

// The console had these two tables in ROM. They follow the formulas except for three entries of the second.
static void make_tables(void) {
    for (int i = 0; i < 768; i++) sPitch[i] = (uint16_t) floor(65536.0 * (pow(2.0, i / 768.0) - 1.0) + 0.5);
    for (int i = 0; i < 724; i++) {
        int db = i - 723;
        double v = floor(128.0 * (1 << kTable.dividerShift[divider_of(db)]) * pow(10.0, db / 200.0) + 0.5);
        sVolume[i] = (uint8_t) (v > 127 ? 127 : v);
    }
    sVolume[0] = 0;
    sVolume[602] = sVolume[662] = sVolume[722] = 126;
}

// ---------------------------------------------------------------- state
// Players and tracks keep the layout of the original: commands 6 and 7 write to them by offset.

struct Lfo {
    uint8_t target;  // 0 pitch, 1 volume, 2 pan
    uint8_t speed, depth, range;
    uint16_t delay, delayCount, phase;
};

struct Track;
struct Voice;
typedef void (*VoiceCallback)(Voice *v, int finished, Track *t);

enum { TYPE_PCM, TYPE_PSG, TYPE_NOISE };
enum { ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
enum { SYNC_START = 1, SYNC_STOP = 2, SYNC_TIMER = 4, SYNC_VOLUME = 8, SYNC_PAN = 16 };

struct WaveInfo {  // head of a wave, followed by its data
    uint8_t format, loop;
    uint16_t rate, timer, loopStart;
    uint32_t loopLength;
};

struct Voice {  // one per hardware channel
    /* 00 */ uint8_t number, type, envStatus;
    /* 03 */ uint8_t active : 1, start : 1, autoSweep : 1, sync : 5;
    /* 04 */ uint8_t panRange, rootKey;
    /* 06 */ int16_t extraVolume;  // set from outside the sequence, in 1/10 dB
    /* 08 */ uint8_t key, velocity;
    /* 0a */ int8_t instPan, trackPan;
    /* 0c */ int16_t trackVolume, trackPitch;
    /* 10 */ int32_t env;  // 1/1280 dB
    /* 14 */ int32_t sweepCount, sweepLength;
    /* 1c */ uint8_t attack, sustain;
    /* 1e */ uint16_t decay, release;
    /* 22 */ uint8_t priority, pan;
    /* 24 */ uint16_t volume, timer;
    /* 28 */ Lfo lfo;
    /* 32 */ int16_t sweepPitch;
    /* 34 */ int32_t length;
    /* 38 */ WaveInfo wave;
    /* 44 */ uint32_t source;  // address, or the duty of a square wave
    /* 48 */ VoiceCallback callback;
    /* 4c */ Track *owner;
    /* 50 */ Voice *next;
};

struct WaveArc;
struct Bank {
    uint8_t head[0x18];
    struct { WaveArc *arc; void *next; } link[4];
    uint32_t count, offset[];
};
struct WaveArc {
    uint8_t head[0x38];
    uint32_t count, offset[];
};

struct Player {
    /* 00 */ uint8_t active : 1, started : 1, paused : 1;
    /* 01 */ uint8_t number, pad[2], priority, volume;
    /* 06 */ int16_t extraVolume;
    /* 08 */ uint8_t track[16];  // numbers in sTrack, 0xff = none
    /* 18 */ uint16_t tempo, tempoRatio, tempoCount;
    /* 20 */ const Bank *bank;
};

struct Track {
    /* 00 */ uint8_t used : 1, noteWait : 1, muted : 1, tie : 1, waitForVoices : 1, porta : 1, condition : 1, limited : 1;
    /* 01 */ uint8_t panRange;
    /* 02 */ uint16_t program;
    /* 04 */ uint8_t volume, expression;
    /* 06 */ int8_t bend;
    /* 07 */ uint8_t bendRange;
    /* 08 */ int8_t pan, extraPan;
    /* 0a */ int16_t extraVolume, extraPitch;
    /* 0e */ uint8_t attack, decay, sustain, release;  // 0xff = from the instrument
    /* 12 */ uint8_t priority;
    /* 13 */ int8_t transpose;
    /* 14 */ uint8_t portaKey, portaTime;
    /* 16 */ int16_t sweepPitch;
    /* 18 */ uint8_t lfoTarget, lfoSpeed, lfoDepth, lfoRange;
    /* 1c */ uint16_t lfoDelay, channelMask;
    /* 20 */ int32_t wait;
    /* 24 */ const uint8_t *base, *cur;
    /* 2c */ const uint8_t *callStack[3];
    /* 38 */ uint8_t loopCount[3], depth;
    /* 3c */ Voice *voices;
};

struct Work {  // the shared work area, SNDSharedWork in the game's code
    uint32_t finishedTag, playerStatus;
    uint16_t channelStatus, captureStatus;
    uint8_t pad[0x14];
    struct { int16_t variable[16]; uint32_t ticks; } player[16];
    int16_t global[16];
};

struct Alarm {
    bool active;
    uint8_t id;
    uint32_t delay, period;  // in system ticks
    bool pending;
    uint64_t at;
    uint32_t data;
};

static_assert(sizeof(void *) == 4, "the core is 32 bit");
static_assert(sizeof(Voice) == 0x54 && offsetof(Voice, lfo) == 0x28 && offsetof(Voice, wave) == 0x38, "layout");
static_assert(sizeof(Player) == 0x24 && offsetof(Player, extraVolume) == 6 && offsetof(Player, tempoRatio) == 0x1a, "layout");
static_assert(sizeof(Track) == 0x40 && offsetof(Track, extraPan) == 9 && offsetof(Track, wait) == 0x20, "layout");
static_assert(sizeof(Work) == 0x280 && offsetof(Work, global) == 0x260, "layout");
static_assert(offsetof(Bank, count) == 0x38, "layout");

struct Command {
    const Command *next;
    uint32_t id, arg[4];
};

static Voice sVoice[16];
static Player sPlayer[16];
static Track sTrack[32];
static Alarm sAlarm[8];
static Work *sWork;
static uint32_t sLocked, sWeakLocked;  // channels taken away from sequences
static uint32_t sRandom;
static uint64_t sNow;  // timer cycles since the reset

static uint8_t sChanVolume[16], sChanPan[16];  // as asked for, before the two settings below
static int32_t sSurroundDecay;
static int sMasterPan;  // -1 = off

enum { QUEUE = 8 };
static const Command *sQueue[QUEUE];
static int sQueued;

static uint32_t sBusyLog;  // for snd_dump_state: channels busy when the step began (low half) and as the voices saw it
static uint32_t sFramePart;  // bus cycles since the last step at the begin of the picture

static uint32_t next_random(void) {
    sRandom = sRandom * 0x19660d + 0x3c6ef35f;
    return sRandom >> 16;
}

// ---------------------------------------------------------------- channel registers

// The surround effect lowers channels that are far to one side. Channels 1 and 3 play the processed sound.
static int side_volume(int volume, int pan) {
    int d = sSurroundDecay;
    if (pan < 24) return (((0x7fff - d) * 64 + d * (pan + 40)) * volume) >> 21;
    if (pan <= 104) return volume;
    return (((d + 0x7fff) * 64 - d * (pan - 40)) * volume) >> 21;
}

static int surround(int ch, int volume, int pan) {
    return sSurroundDecay > 0 && ch != 1 && ch != 3 ? side_volume(volume, pan) : volume;
}

static void chan_stop(int ch, int hold) {
    uint32_t cnt = spu_regs(ch)->cnt & ~SPU_BUSY;
    if (hold & 1) cnt |= SPU_HOLD;
    spu_set_cnt(ch, cnt);
}

static void chan_start(int ch) { spu_set_cnt(ch, spu_regs(ch)->cnt | SPU_BUSY); }

static uint32_t busy_mask(void) {
    uint32_t mask = 0;
    for (int i = 0; i < 16; i++) mask |= (spu_regs(i)->cnt >> 31) << i;
    return mask;
}

static void chan_timer(int ch, uint32_t timer) { spu_set_timer(ch, (uint16_t) (0x10000 - timer)); }

static void chan_volume(int ch, int volume, int divider) {
    uint32_t cnt = spu_regs(ch)->cnt;
    sChanVolume[ch] = volume;
    volume = surround(ch, volume, (cnt >> 16) & 0xff);
    spu_set_cnt(ch, (cnt & 0xffff0000) | (uint16_t) (volume | divider << 8));
}

static void chan_pan(int ch, int pan) {
    sChanPan[ch] = pan;
    if (sMasterPan >= 0) pan = sMasterPan;
    uint32_t cnt = (spu_regs(ch)->cnt & 0xff00ffff) | (pan & 0xff) << 16;
    if (sSurroundDecay > 0 && ch != 1 && ch != 3) cnt = (cnt & ~0xffu) | (surround(ch, sChanVolume[ch], pan) & 0xff);
    spu_set_cnt(ch, cnt);
}

// Settings common to the three kinds of sound. Leaves the channel stopped.
static void chan_setup(int ch, uint32_t mode, int volume, int divider, int timer, int pan) {
    sChanPan[ch] = pan;
    if (sMasterPan >= 0) pan = sMasterPan;
    sChanVolume[ch] = volume;
    volume = surround(ch, volume, pan);
    spu_set_cnt(ch, mode | pan << 16 | divider << 8 | volume);
    chan_timer(ch, timer);
}

static void chan_setup_pcm(int ch, uint32_t source, int format, int loop, int loopStart, uint32_t loopLength, int volume,
                           int divider, int timer, int pan) {
    chan_setup(ch, (uint32_t) format << 29 | loop << 27, volume, divider, timer, pan);
    spu_set_source(ch, source, (uint16_t) loopStart, loopLength);
}

static void set_surround_decay(int32_t decay) {
    sSurroundDecay = decay;
    for (int ch = 0; ch < 16; ch++) {
        if (ch == 1 || ch == 3) continue;
        // Quirk of the original: a decay of 0 goes through the formula too and takes 1 from channels at the sides.
        uint32_t cnt = spu_regs(ch)->cnt;
        spu_set_cnt(ch, (cnt & ~0xffu) | (side_volume(sChanVolume[ch], (cnt >> 16) & 0xff) & 0xff));
    }
}

static void set_master_pan(int pan) {
    sMasterPan = pan;
    for (int ch = 0; ch < 16; ch++)
        spu_set_cnt(ch, (spu_regs(ch)->cnt & 0xff00ffff) | (pan >= 0 ? pan & 0xff : sChanPan[ch]) << 16);
}

// ---------------------------------------------------------------- volume and pitch

// Register volume in the low byte, divider in the high byte.
static uint16_t volume_of(int db) {
    if (db < VOLUME_MIN) db = VOLUME_MIN;
    if (db > 0) db = 0;
    return (uint16_t) (sVolume[db + 723] | divider_of(db) << 8);
}

// pitch: 1/64 of a half tone
static uint16_t timer_of(int timer, int pitch) {
    int octave = 0, p = -pitch;
    while (p < 0) { octave--; p += 768; }
    while (p >= 768) { octave++; p -= 768; }
    uint64_t t = (uint64_t) (sPitch[p] + 0x10000u) * (uint32_t) timer;
    int shift = octave - 16;
    if (shift <= 0) {
        t = -shift < 64 ? t >> -shift : 0;
    } else if (shift < 32) {
        if (t & (~0ull << (32 - shift))) return 0xffff;
        t <<= shift;
    } else {
        return 0xffff;
    }
    return (uint16_t) (t < 0x10 ? 0x10 : t > 0xffff ? 0xffff : t);
}

static int sine(int phase) {
    if (phase < 32) return kQuarterSine[phase];
    if (phase < 64) return kQuarterSine[64 - phase];
    if (phase < 96) return -kQuarterSine[phase - 64];
    return -kQuarterSine[128 - phase];
}

static int lfo_value(Voice *v, bool step) {
    Lfo &l = v->lfo;
    int64_t value = 0;
    if (l.depth != 0 && l.delayCount >= l.delay) value = sine(l.phase >> 8) * l.depth * l.range;
    if (value) {
        if (l.target == 0 || l.target == 2) value *= 64;
        if (l.target == 1) value *= 60;
        value >>= 14;
    }
    if (step) {
        if (l.delayCount < l.delay) {
            l.delayCount++;
        } else {
            uint32_t next = l.phase + (l.speed << 6), high = next >> 8;
            while (high >= 128) high -= 128;
            l.phase = (uint16_t) ((next & 0xff) | high << 8);
        }
    }
    return (int) value;
}

static int sweep_value(Voice *v, bool step) {
    if (v->sweepPitch == 0 || v->sweepCount >= v->sweepLength) return 0;
    int value = (int) ((int64_t) v->sweepPitch * (v->sweepLength - v->sweepCount) / v->sweepLength);
    if (step && v->autoSweep) v->sweepCount++;
    return value;
}

static int envelope_value(Voice *v, bool step) {
    if (step) {
        switch (v->envStatus) {
            case ENV_ATTACK:
                v->env = -((-v->env * v->attack) >> 8);
                if (v->env == 0) v->envStatus = ENV_DECAY;
                break;
            case ENV_DECAY: {
                int32_t goal = decibel(v->sustain) * 128;
                v->env -= v->decay;
                if (v->env <= goal) {
                    v->env = goal;
                    v->envStatus = ENV_SUSTAIN;
                }
                break;
            }
            case ENV_RELEASE:
                v->env -= v->release;
                break;
        }
    }
    return v->env >> 7;
}

static uint16_t fall_rate(int v) {
    if (v == 127) return 0xffff;
    if (v == 126) return 0x3c00;
    if (v < 50) return (uint16_t) (v * 2 + 1);
    return (uint16_t) (0x1e00 / (126 - v));
}

static void set_attack(Voice *v, int a) {  // above 127 the index goes below 0, into the tables before, as above
    v->attack = a < 109 ? 255 - a : ((const uint8_t *) &kTable)[offsetof(decltype(kTable), fastAttack) + 127 - a];
}
static void set_decay(Voice *v, int d) { v->decay = fall_rate(d); }
static void set_sustain(Voice *v, int s) { v->sustain = s; }
static void set_release(Voice *v, int r) { v->release = fall_rate(r); }

// ---------------------------------------------------------------- voices

static void voice_free(Voice *v) {
    v->callback = nullptr;
    v->owner = nullptr;
}

static void voice_begin(Voice *v, int length) {
    v->env = VOLUME_MIN * 128;
    v->envStatus = ENV_ATTACK;
    v->length = length;
    v->lfo.phase = 0;
    v->lfo.delayCount = 0;
    v->start = 1;
    v->active = 1;
}

static void voice_init(Voice *v, VoiceCallback callback, Track *owner, int priority) {
    v->next = nullptr;
    v->callback = callback;
    v->owner = owner;
    v->length = 0;
    v->priority = priority;
    v->volume = 127;
    v->start = 0;
    v->autoSweep = 1;
    v->key = v->rootKey = 60;
    v->velocity = 127;
    v->instPan = v->trackPan = 0;
    v->trackVolume = v->extraVolume = v->trackPitch = 0;
    v->panRange = 127;
    v->sweepPitch = 0;
    v->sweepLength = v->sweepCount = 0;
    set_attack(v, 127);
    set_decay(v, 127);
    set_sustain(v, 127);
    set_release(v, 127);
    v->lfo.target = v->lfo.depth = 0;
    v->lfo.range = 1;
    v->lfo.speed = 16;
    v->lfo.delay = 0;
}

static int loudness(const Voice *v) { return ((v->volume & 0xff) << 4) >> kTable.dividerShift[v->volume >> 8]; }

// Takes the channel with the lowest priority, the quietest one among equals, if it does not outrank the new sound.
static Voice *voice_alloc(uint32_t mask, int priority, bool ignoreWeakLock, VoiceCallback callback, Track *owner) {
    mask &= ~sLocked;
    if (!ignoreWeakLock) mask &= ~sWeakLocked;
    Voice *best = nullptr;
    for (int i = 0; i < 16; i++) {
        if (!(mask & (1u << kTable.channelOrder[i]))) continue;
        Voice *v = &sVoice[kTable.channelOrder[i]];
        if (best) {
            if (v->priority > best->priority) continue;
            if (v->priority == best->priority && loudness(best) <= loudness(v)) continue;
        }
        best = v;
    }
    if (!best || priority < best->priority) return nullptr;
    if (best->callback) best->callback(best, 0, best->owner);
    best->sync = SYNC_STOP;
    best->active = 0;
    voice_init(best, callback, owner, priority);
    return best;
}

static void voice_ended(Voice *v) {
    if (v->callback) v->callback(v, 1, v->owner);
    else v->priority = 0;
    v->volume = 0;
    v->active = 0;
}

// Sends what the last step decided to the hardware.
static void voices_write(void) {
    for (int i = 0; i < 16; i++) {
        Voice *v = &sVoice[i];
        if (!v->sync) continue;
        if (v->sync & SYNC_STOP) chan_stop(i, 0);
        int volume = v->volume & 0xff, divider = v->volume >> 8;
        if (v->sync & SYNC_START) {
            if (v->type == TYPE_PCM) {
                chan_setup_pcm(i, v->source, v->wave.format, v->wave.loop ? 1 : 2, v->wave.loopStart, v->wave.loopLength,
                               volume, divider, v->timer, v->pan);
            } else if (v->type == TYPE_PSG) {
                chan_setup(i, 3u << 29 | v->source << 24, volume, divider, v->timer, v->pan);
            } else if (v->type == TYPE_NOISE) {
                chan_setup(i, 3u << 29, volume, divider, v->timer, v->pan);
            }
        } else {
            if (v->sync & SYNC_TIMER) chan_timer(i, v->timer);
            if (v->sync & SYNC_VOLUME) chan_volume(i, volume, divider);
            if (v->sync & SYNC_PAN) chan_pan(i, v->pan);
        }
    }
    for (int i = 0; i < 16; i++) {
        if (sVoice[i].sync & SYNC_START) chan_start(i);
        sVoice[i].sync = 0;
    }
}

// GUESS: the original looks at the busy bits some time after the step began, when it has done its other work. These are
// typical times measured with the reference tool (they vary with the load). They only decide whether a sample that ends
// in that moment frees its channel in this step or in the next.
enum { kLookDelay = 2000, kLookStep = 190 };

static void voices_step(bool step) {
    for (int i = 0; i < 16; i++) {
        Voice *v = &sVoice[i];
        if (!v->active) continue;
        if (v->start) {
            v->sync |= SYNC_START;
            v->start = 0;
        } else if (!spu_busy_after(i, kLookDelay + i * kLookStep)) {
            sBusyLog &= ~(0x10000u << i);
            voice_ended(v);
            continue;
        }
        int volume = decibel(v->velocity);
        int pitch = (v->key - v->rootKey) * 64;
        int pan = 0;
        volume += envelope_value(v, step);
        pitch += sweep_value(v, step);
        volume += v->trackVolume + v->extraVolume;
        pitch += v->trackPitch;
        int lfo = lfo_value(v, step);
        if (v->lfo.target == 0) pitch += lfo;
        else if (v->lfo.target == 1) volume += volume > -0x8000 ? lfo : 0;
        else if (v->lfo.target == 2) pan += lfo;
        pan += v->instPan;
        if (v->panRange != 127) pan = (pan * v->panRange + 64) >> 7;
        pan += v->trackPan;

        if (v->envStatus == ENV_RELEASE && volume <= VOLUME_MIN) {
            v->sync = SYNC_STOP;
            voice_ended(v);
            continue;
        }
        uint16_t level = volume_of(volume);
        uint16_t timer = timer_of(v->wave.timer, pitch);
        if (v->type == TYPE_PSG) timer &= 0xfffc;
        pan += 64;
        pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
        if (level != v->volume) {
            v->volume = level;
            v->sync |= SYNC_VOLUME;
        }
        if (timer != v->timer) {
            v->timer = timer;
            v->sync |= SYNC_TIMER;
        }
        if (pan != v->pan) {
            v->pan = pan;
            v->sync |= SYNC_PAN;
        }
    }
}

// Takes channels away from the sequences (they are then used by direct commands).
static void channels_stop(uint32_t mask, bool lock, bool weak) {
    for (int i = 0; i < 16; i++) {
        Voice *v = &sVoice[i];
        if (!(mask & (1u << i)) || (sLocked & (1u << i))) continue;
        if (v->callback) v->callback(v, 0, v->owner);
        chan_stop(i, 0);
        v->priority = 0;
        voice_free(v);
        v->sync = 0;
        v->active = 0;
    }
    if (lock) (weak ? sWeakLocked : sLocked) |= mask;
}

// ---------------------------------------------------------------- instruments

struct Instrument {
    uint8_t type, pad;
    uint16_t wave, arc;
    uint8_t rootKey, attack, decay, sustain, release, pan;
};
static_assert(sizeof(Instrument) == 12, "layout");

static bool find_instrument(const Bank *bank, int program, int key, Instrument *out) {
    if (!SND_READABLE(bank, sizeof *bank) || (uint32_t) program >= bank->count || !SND_READABLE(&bank->offset[program], 4)) return false;
    uint32_t entry = bank->offset[program];
    const uint8_t *p = (const uint8_t *) bank + (entry >> 8);
    int type = entry & 0xff;
    if (!SND_READABLE(p, 104)) return false;
    out->type = type;
    if (type >= 1 && type <= 5) {
        memcpy(&out->wave, p, 10);
        return true;
    }
    if (type == 0x10) {  // drum set: one entry for each key of a range
        if (key < p[0] || key > p[1]) return false;
        if (!SND_READABLE(p + 2 + (key - p[0]) * 12, 12)) return false;
        memcpy(out, p + 2 + (key - p[0]) * 12, 12);
        return true;
    }
    if (type == 0x11) {  // key split: up to 8 ranges, given by their last keys
        for (int i = 0; i < 8; i++) {
            if (key > p[i]) continue;
            memcpy(out, p + 8 + i * 12, 12);
            return true;
        }
    }
    return false;
}

static const WaveInfo *find_wave(const Bank *bank, int arcNumber, uint32_t wave) {
    if (arcNumber > 3) return nullptr;
    const WaveArc *arc = bank->link[arcNumber].arc;
    if (!arc || !SND_READABLE(arc, sizeof *arc) || wave >= arc->count || !SND_READABLE(&arc->offset[wave], 4)) return nullptr;
    uint32_t entry = arc->offset[wave];
    if (entry == 0) return nullptr;
    // An offset inside the archive, or the address of a wave that was loaded alone. The game's own code
    // (SND_GetWaveDataAddress) tells them apart in the same way, so its memory must lie above 0x02000000.
    return (const WaveInfo *) (entry < 0x2000000 ? (const uint8_t *) arc + entry : (const uint8_t *) (uintptr_t) entry);
}

static bool voice_note(Voice *v, int key, int velocity, int length, const Bank *bank, const Instrument *inst) {
    int release = inst->release;
    if (release == 0xff) {  // plays to its end
        length = -1;
        release = 0;
    }
    if (inst->type == 1 || inst->type == 4) {
        const WaveInfo *w = inst->type == 1 ? find_wave(bank, inst->arc, inst->wave)
                                            : (const WaveInfo *) (uintptr_t) (inst->wave | (uint32_t) inst->arc << 16);
        if (!w || !SND_READABLE(w, sizeof *w)) return false;
        v->type = TYPE_PCM;
        v->wave = *w;
        v->source = (uint32_t) (uintptr_t) (w + 1);
    } else if (inst->type == 2) {
        if (v->number < 8 || v->number > 13) return false;
        v->type = TYPE_PSG;
        v->source = inst->wave;
        v->wave.timer = 0x1f46;  // middle C with 8 samples in a wave
    } else if (inst->type == 3) {
        if (v->number < 14) return false;
        v->type = TYPE_NOISE;
        v->wave.timer = 0x1f46;
    } else {
        return false;
    }
    voice_begin(v, length);
    v->key = key;
    v->rootKey = inst->rootKey;
    v->velocity = velocity;
    set_attack(v, inst->attack);
    set_decay(v, inst->decay);
    set_sustain(v, inst->sustain);
    set_release(v, release);
    v->instPan = (int8_t) (inst->pan - 64);
    return true;
}

// ---------------------------------------------------------------- tracks

static Track *track_of(Player *p, int n) {
    if (n > 15 || p->track[n] == 0xff) return nullptr;
    return &sTrack[p->track[n]];
}

static int track_alloc(void) {
    for (int i = 0; i < 32; i++) {
        if (sTrack[i].used) continue;
        sTrack[i].used = 1;
        return i;
    }
    return -1;
}

static void track_init(Track *t) {
    t->base = t->cur = nullptr;
    t->noteWait = t->condition = 1;
    t->muted = t->tie = t->waitForVoices = t->porta = t->limited = 0;
    t->depth = 0;
    t->program = 0;
    t->priority = 64;
    t->volume = t->expression = 127;
    t->extraVolume = t->extraPitch = 0;
    t->pan = t->extraPan = 0;
    t->bend = 0;
    t->bendRange = 2;
    t->attack = t->decay = t->sustain = t->release = 0xff;
    t->panRange = 127;
    t->transpose = 0;
    t->portaKey = 60;
    t->portaTime = 0;
    t->sweepPitch = 0;
    t->channelMask = 0xffff;
    t->lfoTarget = t->lfoDepth = 0;
    t->lfoSpeed = 16;
    t->lfoRange = 1;
    t->lfoDelay = 0;
    t->wait = 0;
    t->voices = nullptr;
}

static int limit(int v, int low, int high) { return v < low ? low : v > high ? high : v; }

static void track_update_voices(Track *t, Player *p, bool endNotes) {
    int volume = decibel(p->volume) + decibel(t->volume) + decibel(t->expression);
    int extra = t->extraVolume + p->extraVolume;
    int pitch = t->extraPitch + ((t->bend * (t->bendRange << 6)) >> 7);
    int pan = t->pan;
    if (t->panRange != 127) pan = (pan * t->panRange + 64) >> 7;
    pan += t->extraPan;
    volume = limit(volume, -0x8000, 0x7fffffff);
    extra = limit(extra, -0x8000, 0x7fffffff);
    pan = limit(pan, -128, 127);
    for (Voice *v = t->voices; v; v = v->next) {
        v->extraVolume = (int16_t) extra;
        if (v->envStatus == ENV_RELEASE) continue;
        v->trackVolume = (int16_t) volume;
        v->trackPitch = (int16_t) pitch;
        v->trackPan = (int8_t) pan;
        v->panRange = t->panRange;
        v->lfo.target = t->lfoTarget;
        v->lfo.speed = t->lfoSpeed;
        v->lfo.depth = t->lfoDepth;
        v->lfo.range = t->lfoRange;
        v->lfo.delay = t->lfoDelay;
        if (v->length == 0 && endNotes) {
            v->priority = 1;
            v->envStatus = ENV_RELEASE;
        }
    }
}

// Lets the notes of a track fade out on their own. release < 0 keeps each note's own rate.
static void track_let_go(Track *t, Player *p, int release) {
    track_update_voices(t, p, false);
    for (Voice *v = t->voices; v; v = v->next) {
        if (v->active) {
            if (release >= 0) set_release(v, release & 0xff);
            v->priority = 1;
            v->envStatus = ENV_RELEASE;
        }
    }
    for (Voice *v = t->voices; v; v = v->next) voice_free(v);
    t->voices = nullptr;
}

static void player_close_track(Player *p, int n) {
    Track *t = track_of(p, n);
    if (!t) return;
    track_let_go(t, p, -1);
    t->used = 0;
    p->track[n] = 0xff;
}

static void player_stop(Player *p) {
    for (int i = 0; i < 16; i++) player_close_track(p, i);
    p->active = 0;
}

static void on_voice_lost(Voice *v, int finished, Track *t) {
    if (finished) {
        v->priority = 0;
        voice_free(v);
    }
    for (Voice **link = &t->voices; *link; link = &(*link)->next) {
        if (*link != v) continue;
        *link = v->next;
        break;
    }
}

static bool sMusic[16];
static void track_note(Track *t, Player *p, int key, int velocity, int length) {
    Voice *v = t->tie ? t->voices : nullptr;
    if (v) {
        v->key = key;
        v->velocity = velocity;
    } else {
        Instrument inst;
        if (!find_instrument(p->bank, t->program, key, &inst)) return;
        uint32_t mask;
        switch (inst.type) {
            case 1: case 4: mask = 0xffff; break;
            case 2: mask = 0x3f00; break;
            case 3: mask = 0xc000; break;
            default: return;
        }
        v = voice_alloc(mask & t->channelMask, p->priority + t->priority, t->limited, on_voice_lost, t);
        if (!v) return;
        if (!voice_note(v, key, velocity, t->tie ? -1 : length, p->bank, &inst)) {
            v->priority = 0;
            voice_free(v);
            return;
        }
        spu_set_kind(v->number, sMusic[p - sPlayer] ? 2 : 1);
        v->next = t->voices;
        t->voices = v;
    }
    if (t->attack != 0xff) set_attack(v, t->attack);
    if (t->decay != 0xff) set_decay(v, t->decay);
    if (t->sustain != 0xff) set_sustain(v, t->sustain);
    if (t->release != 0xff) set_release(v, t->release);
    v->sweepPitch = t->sweepPitch;
    if (t->porta) v->sweepPitch = (int16_t) (v->sweepPitch + (int16_t) ((t->portaKey - key) * 64));
    if (t->portaTime == 0) {
        v->sweepLength = length;
        v->autoSweep = 0;  // moves with the sequence, not with the driver steps
    } else {
        int distance = v->sweepPitch < 0 ? -v->sweepPitch : v->sweepPitch;
        v->sweepLength = (t->portaTime * t->portaTime * distance) >> 11;
    }
    v->sweepCount = 0;
}

// ---------------------------------------------------------------- sequence commands

static int16_t *variable_of(Player *p, int n) {
    if (!sWork || n >= 32) return nullptr;
    return n >= 16 ? &sWork->global[n - 16] : &sWork->player[p->number].variable[n];
}

static int read_u8(Track *t) { return SND_READABLE(t->cur, 1) ? *t->cur++ : 0xff; }  // 0xff ends the track
static int read_u16(Track *t) {
    if (!SND_READABLE(t->cur, 2)) return 0;
    int v = t->cur[0] | t->cur[1] << 8;
    t->cur += 2;
    return v;
}
static int read_u24(Track *t) {
    if (!SND_READABLE(t->cur, 3)) return 0;
    int v = t->cur[0] | t->cur[1] << 8 | t->cur[2] << 16;
    t->cur += 3;
    return v;
}
static int read_varlen(Track *t) {
    int v = 0, b;
    do {
        b = SND_READABLE(t->cur, 1) ? read_u8(t) : 0;
        v = v << 7 | (b & 127);
    } while (b & 128);
    return v;
}

enum ArgKind { ARG_U8, ARG_U16, ARG_VARLEN, ARG_RANDOM, ARG_VARIABLE };

static int read_arg(Track *t, Player *p, int kind) {
    switch (kind) {
        case ARG_U8: return read_u8(t);
        case ARG_U16: return read_u16(t);
        case ARG_VARLEN: return read_varlen(t);
        case ARG_RANDOM: {
            int low = (int16_t) read_u16(t), high = (int16_t) read_u16(t);
            return ((int32_t) ((uint32_t) (high - low + 1) * next_random()) >> 16) + low;
        }
        case ARG_VARIABLE: {
            int16_t *v = variable_of(p, read_u8(t));
            return v ? *v : 0;
        }
    }
    return 0;
}

static void variable_command(Track *t, int command, int16_t *v, int arg) {
    switch (command) {
        case 0xb0: *v = (int16_t) arg; break;
        case 0xb1: *v = (int16_t) (*v + arg); break;
        case 0xb2: *v = (int16_t) (*v - arg); break;
        case 0xb3: *v = (int16_t) (*v * arg); break;
        case 0xb4: if (arg) *v = (int16_t) (*v / arg); break;
        case 0xb5: {
            int n = (arg < 0 ? -arg : arg) & 0xff;  // the shifter takes the low byte
            if (arg >= 0) *v = (int16_t) (n < 32 ? (uint32_t) *v << n : 0);
            else *v = (int16_t) (*v >> (n < 32 ? n : 31));
            break;
        }
        case 0xb6: {
            bool negative = arg < 0;
            if (negative) arg = (int16_t) -arg;
            int r = (int32_t) (next_random() * (uint32_t) (arg + 1)) >> 16;
            *v = (int16_t) (negative ? -r : r);
            break;
        }
        case 0xb8: t->condition = *v == arg; break;
        case 0xb9: t->condition = *v >= arg; break;
        case 0xba: t->condition = *v > arg; break;
        case 0xbb: t->condition = *v <= arg; break;
        case 0xbc: t->condition = *v < arg; break;
        case 0xbd: t->condition = *v != arg; break;
    }
}

static void byte_command(Track *t, Player *p, int command, uint8_t arg) {
    switch (command) {
        case 0xc0: t->pan = (int8_t) (arg - 64); break;
        case 0xc1: t->volume = arg; break;
        case 0xc2: p->volume = arg; break;
        case 0xc3: t->transpose = (int8_t) arg; break;
        case 0xc4: t->bend = (int8_t) arg; break;
        case 0xc5: t->bendRange = arg; break;
        case 0xc6: t->priority = arg; break;
        case 0xc7: t->noteWait = arg & 1; break;
        case 0xc8:
            t->tie = arg & 1;
            track_let_go(t, p, -1);
            break;
        case 0xc9:
            t->portaKey = (uint8_t) (arg + t->transpose);
            t->porta = 1;
            break;
        case 0xca: t->lfoDepth = arg; break;
        case 0xcb: t->lfoSpeed = arg; break;
        case 0xcc: t->lfoTarget = arg; break;
        case 0xcd: t->lfoRange = arg; break;
        case 0xce: t->porta = arg & 1; break;
        case 0xcf: t->portaTime = arg; break;
        case 0xd0: t->attack = arg; break;
        case 0xd1: t->decay = arg; break;
        case 0xd2: t->sustain = arg; break;
        case 0xd3: t->release = arg; break;
        case 0xd4:  // loop start
            if (t->depth < 3) {
                t->callStack[t->depth] = t->cur;
                t->loopCount[t->depth++] = arg;
            }
            break;
        case 0xd5: t->expression = arg; break;
        case 0xd6: break;  // print a variable, only in the developers' build
    }
}

// Plays one sequence tick of a track. Returns false when the track has ended.
static bool track_step(Track *t, Player *p, bool play) {
    for (Voice *v = t->voices; v; v = v->next) {
        if (v->length > 0) v->length--;
        if (!v->autoSweep && v->sweepCount < v->sweepLength) v->sweepCount++;
    }
    if (t->waitForVoices) {
        if (t->voices) return true;
        t->waitForVoices = 0;
    }
    if (t->wait > 0 && --t->wait > 0) return true;

    int most = 5000;  // what was freed and overwritten could jump in a circle for ever
    while (t->wait == 0 && !t->waitForVoices) {
        if (SND_SECOND && --most < 0) return false;
        bool run = true;
        int forced = -1;  // kind of the last argument when a prefix changes it
        int command = read_u8(t);
        if (command == 0xa2) {
            command = read_u8(t);
            run = t->condition;
        }
        if (command == 0xa0) {
            command = read_u8(t);
            forced = ARG_RANDOM;
        }
        if (command == 0xa1) {
            command = read_u8(t);
            forced = ARG_VARIABLE;
        }
        if (command < 0x80) {
            int velocity = read_u8(t);
            int length = read_arg(t, p, forced >= 0 ? forced : ARG_VARLEN);
            if (!run) continue;
            int key = limit(command + t->transpose, 0, 127);
            if (!t->muted && play) track_note(t, p, key, velocity, length > 0 ? length : -1);
            t->portaKey = key;
            if (t->noteWait) {
                t->wait = length;
                if (length == 0) t->waitForVoices = 1;
            }
            continue;
        }
        switch (command & 0xf0) {
            case 0x80: {
                int arg = read_arg(t, p, forced >= 0 ? forced : ARG_VARLEN);
                if (!run) break;
                if (command == 0x80) t->wait = arg;
                if (command == 0x81 && arg < 0x10000) t->program = (uint16_t) arg;
                break;
            }
            case 0x90:
                if (command == 0x93) {  // open a track
                    int n = read_u8(t), offset = read_u24(t);
                    Track *other = run ? track_of(p, n) : nullptr;
                    if (other && other != t) {
                        track_let_go(other, p, -1);
                        other->base = t->base;
                        other->cur = other->base + offset;
                    }
                } else if (command == 0x94) {  // jump
                    int offset = read_u24(t);
                    if (run) t->cur = t->base + offset;
                } else if (command == 0x95) {  // call
                    int offset = read_u24(t);
                    if (run && t->depth < 3) {
                        t->callStack[t->depth++] = t->cur;
                        t->cur = t->base + offset;
                    }
                }
                break;
            case 0xb0: {
                int n = read_u8(t);
                int arg = (int16_t) read_arg(t, p, forced >= 0 ? forced : ARG_U16);
                int16_t *v = variable_of(p, n);
                if (run && v) variable_command(t, command, v, arg);
                break;
            }
            case 0xc0:
            case 0xd0: {
                uint8_t arg = (uint8_t) read_arg(t, p, forced >= 0 ? forced : ARG_U8);
                if (run) byte_command(t, p, command, arg);
                break;
            }
            case 0xe0: {
                int16_t arg = (int16_t) read_arg(t, p, forced >= 0 ? forced : ARG_U16);
                if (!run) break;
                if (command == 0xe0) t->lfoDelay = (uint16_t) arg;
                if (command == 0xe1) p->tempo = (uint16_t) arg;
                if (command == 0xe3) t->sweepPitch = arg;
                break;
            }
            case 0xf0:
                if (!run) break;
                if (command == 0xff) return false;
                if (t->depth == 0) break;
                if (command == 0xfd) {  // return
                    t->cur = t->callStack[--t->depth];
                } else if (command == 0xfc) {  // loop end, 0 = for ever
                    uint8_t *count = &t->loopCount[t->depth - 1];
                    if (*count == 1) {
                        t->depth--;
                    } else {
                        if (*count) --*count;
                        t->cur = t->callStack[t->depth - 1];
                    }
                }
                break;
        }
    }
    return true;
}

// ---------------------------------------------------------------- players

// One sequence tick (48 in a quarter note). Returns false when every track has ended.
static bool player_step(Player *p, bool play) {
    bool alive = false;
    for (int i = 0; i < 16; i++) {
        Track *t = track_of(p, i);
        if (!t || !t->cur) continue;
        if (track_step(t, p, play)) alive = true;
        else player_close_track(p, i);
    }
    return alive;
}

static void player_run(Player *p) {
    int due = 0, done = 0;
    while (p->tempoCount >= 240) {
        p->tempoCount -= 240;
        due++;
    }
    for (; done < due; done++) {
        if (player_step(p, true)) continue;
        player_stop(p);
        break;
    }
    if (sWork) sWork->player[p->number].ticks += done;
    p->tempoCount = (uint16_t) (p->tempoCount + ((p->tempo * p->tempoRatio) >> 8));
}

static void players_step(bool step) {
    uint32_t status = 0;
    for (int i = 0; i < 16; i++) {
        Player *p = &sPlayer[i];
        if (!p->active) continue;
        if (p->started) {
            if (step && !p->paused) player_run(p);
            for (int n = 0; n < 16; n++)
                if (Track *t = track_of(p, n)) track_update_voices(t, p, true);
        }
        if (p->active) status |= 1u << i;
    }
    if (sWork) sWork->playerStatus = status;
}

// Music is played from sequence files, effects from sequence archives. Both begin with their name; in a sequence file the
// notes always begin 0x1c bytes behind it.
static bool is_music(const uint8_t *data) { return SND_READABLE(data - 0x1c, 4) && memcmp(data - 0x1c, "SSEQ", 4) == 0; }

static void seq_prepare(int number, const uint8_t *data, uint32_t offset, const Bank *bank) {
    sMusic[number] = is_music(data);
    Player *p = &sPlayer[number];
    if (p->active) player_stop(p);
    p->paused = 0;
    p->bank = bank;
    p->tempo = 120;
    p->tempoRatio = 0x100;
    p->tempoCount = 240;
    p->volume = 127;
    p->extraVolume = 0;
    p->priority = 64;
    memset(p->track, 0xff, sizeof p->track);
    if (sWork) {
        sWork->player[p->number].ticks = 0;
        for (int16_t &v : sWork->player[p->number].variable) v = -1;
    }
    int n = track_alloc();
    if (n < 0) return;
    Track *t = &sTrack[n];
    track_init(t);
    t->base = data;
    t->cur = data + offset;
    p->track[0] = n;
    if (SND_READABLE(t->cur, 1) && *t->cur == 0xfe) {  // a list of the tracks the sequence will open
        t->cur++;
        uint32_t mask = (uint32_t) read_u16(t) >> 1;
        for (int i = 1; mask; i++, mask >>= 1) {
            if (!(mask & 1)) continue;
            n = track_alloc();
            if (n < 0) break;
            track_init(&sTrack[n]);
            p->track[i] = n;
        }
    }
    p->active = 1;
    p->started = 0;
    if (sWork) sWork->playerStatus |= 1u << number;
}

static void seq_stop(int number) {
    if (!sPlayer[number].active) return;
    player_stop(&sPlayer[number]);
    if (sWork) sWork->playerStatus &= ~(1u << number);
}

static void player_let_go(Player *p) {
    for (int i = 0; i < 16; i++)
        if (Track *t = track_of(p, i)) track_let_go(t, p, 127);
}

static void seq_pause(int number, uint32_t pause) {
    sPlayer[number].paused = pause & 1;
    if (pause) player_let_go(&sPlayer[number]);
}

static void seq_skip(int number, uint32_t ticks) {
    Player *p = &sPlayer[number];
    player_let_go(p);
    uint32_t done = 0;
    for (; done < ticks; done++) {
        if (player_step(p, false)) continue;
        player_stop(p);
        break;
    }
    if (sWork) sWork->player[p->number].ticks += done;
}

static void store(void *record, uint32_t offset, uint32_t value, int size) {
    uint8_t *to = (uint8_t *) record + offset;
    if (size == 1 || size == 2 || size == 4) memcpy(to, &value, size);
}

template <typename F> static void for_tracks(int number, uint32_t mask, F f) {
    for (int i = 0; i < 16; i++)
        if (mask & (1u << i))
            if (Track *t = track_of(&sPlayer[number], i)) f(t);
}

// ---------------------------------------------------------------- alarms

static void alarm_stop(int n) {
    Alarm *a = &sAlarm[n];
    if (!a->active) return;
    a->pending = false;
    a->id++;
    a->active = false;
}

static void alarm_start(int n) {
    Alarm *a = &sAlarm[n];
    a->at = sNow + (uint64_t) a->delay * SND_OS_TICK_CYCLES;
    a->data = n | a->id << 8;
    a->pending = true;
    a->active = true;
}

// Lets the hardware run and rings the alarms on the way. The handler belongs to the game and may send commands.
static void run_hardware(uint32_t cycles) {
    uint64_t end = sNow + cycles;
    for (;;) {
        Alarm *first = nullptr;
        for (Alarm &a : sAlarm)
            if (a.pending && a.at <= end && (!first || a.at < first->at)) first = &a;
        uint64_t to = first ? first->at : end;
        if (to > sNow) {
            spu_run((uint32_t) (to - sNow));
            sNow = to;
        }
        if (!first) return;
        if (first->period) first->at += (uint64_t) first->period * SND_OS_TICK_CYCLES;
        else first->pending = false;
        if (snd_alarm_callback) snd_alarm_callback(first->data);
    }
}

// ---------------------------------------------------------------- commands from the first CPU

static void update_status(void) {
    if (!sWork) return;
    // Written at the end of the original's work. What stops until then is left out, like in voices_step.
    uint16_t channels = 0;
    for (int i = 0; i < 16; i++) channels |= spu_busy_after(i, kLookDelay + 16 * kLookStep) << i;
    sWork->channelStatus = channels;
    sWork->captureStatus = (uint16_t) (spu_capture_busy(0) | spu_capture_busy(1) << 1);
}

static bool inside(const void *p, uint32_t from, uint32_t to) {
    uint32_t a = (uint32_t) (uintptr_t) p;
    return a >= from && a <= to;
}

static void run_command(const Command &c) {
    const uint32_t *a = c.arg;
#if defined(SND_FILL) && !SND_SECOND  // test builds: whoever reads what is about to go away finds this
    struct Fill {
        const Command &c;
        ~Fill() {
            if (c.id >= 0x1e && c.id <= 0x20 && c.arg[1] > c.arg[0]) memset((void *) (uintptr_t) c.arg[0], 0xcd, c.arg[1] - c.arg[0]);
        }
    } fill{c};
#endif
    switch (c.id) {
        case 0x00:  // start a sequence
        case 0x02:  // prepare a sequence
            seq_prepare(a[0], (const uint8_t *) (uintptr_t) a[1], a[2], (const Bank *) (uintptr_t) a[3]);
            if (c.id == 0) sPlayer[a[0]].started = 1;
            break;
        case 0x01: seq_stop(a[0]); break;
        case 0x03: sPlayer[a[0]].started = 1; break;
        case 0x04: seq_pause(a[0], a[1]); break;
        case 0x05: seq_skip(a[0], a[1]); break;
        case 0x06: store(&sPlayer[a[0]], a[1], a[2], a[3]); break;
        case 0x07: for_tracks(a[0] & 0xffffff, a[1], [&](Track *t) { store(t, a[2], a[3], a[0] >> 24); }); break;
        case 0x08:
            for_tracks(a[0], a[1], [&](Track *t) {
                if (a[2]) track_let_go(t, &sPlayer[a[0]], 127);
                t->muted = a[2] & 1;
            });
            break;
        case 0x09:
            for_tracks(a[0], a[1], [&](Track *t) {
                t->channelMask = (uint16_t) a[2];
                t->limited = 1;
            });
            break;
        case 0x0a: if (sWork) sWork->player[a[0]].variable[a[1]] = (int16_t) a[2]; break;
        case 0x0b: if (sWork) sWork->global[a[0]] = (int16_t) a[1]; break;
        case 0x0c:  // start channels, captures and alarms together
            for (int i = 0; i < 16; i++)
                if (a[0] & (1u << i)) chan_start(i);
            spu_capture_start(a[1]);
            for (int i = 0; i < 8; i++)
                if (a[2] & (1u << i)) alarm_start(i);
            update_status();
            break;
        case 0x0d:
            for (int i = 0; i < 8; i++)
                if (a[2] & (1u << i)) alarm_stop(i);
            for (int i = 0; i < 16; i++)
                if (a[0] & (1u << i)) chan_stop(i, a[3]);
            for (int i = 0; i < 2; i++)
                if (a[1] & (1u << i)) spu_capture_stop(i);
            update_status();
            break;
        case 0x0e:
            spu_set_kind(a[0] & 15, 0);
            chan_setup_pcm(a[0] & 15, a[1], (a[3] >> 24) & 3, (a[3] >> 26) & 3, a[3] & 0xffff, a[2] & 0x3fffff,
                           (a[2] >> 24) & 127, (a[2] >> 22) & 3, a[0] >> 16, (a[3] >> 16) & 127);
            break;
        case 0x0f:
            spu_set_kind(a[0] & 15, 0);
            chan_setup(a[0] & 15, 3u << 29 | a[3] << 24, a[1] & 127, (a[1] >> 8) & 3, (a[2] >> 8) & 0xffff, a[2] & 127);
            break;
        case 0x10:
            spu_set_kind(a[0] & 15, 0);
            chan_setup(a[0] & 15, 3u << 29, a[1] & 127, (a[1] >> 8) & 3, (a[2] >> 8) & 0xffff, a[2] & 127);
            break;
        case 0x11: {
            int format = (a[2] >> 30) & 1, loop = (a[2] >> 29) & 1, in = (a[2] >> 28) & 1, out = (a[2] >> 27) & 1;
            spu_capture_setup(a[2] >> 31, (uint8_t) (format << 3 | !loop << 2 | in << 1 | out), a[0], (uint16_t) a[1]);
            break;
        }
        case 0x12: {
            Alarm *al = &sAlarm[a[0] & 7];
            al->pending = al->active = false;
            al->delay = a[1];
            al->period = a[2];
            al->id = (uint8_t) a[3];
            break;
        }
        case 0x13:
            for (int i = 0; i < 16; i++)
                if (a[0] & (1u << i)) chan_timer(i, a[1]);
            break;
        case 0x14:
            for (int i = 0; i < 16; i++)
                if (a[0] & (1u << i)) chan_volume(i, a[1], a[2]);
            break;
        case 0x15:
            for (int i = 0; i < 16; i++)
                if (a[0] & (1u << i)) chan_pan(i, a[1]);
            break;
        case 0x16: set_surround_decay((int32_t) a[0]); break;
        case 0x17: spu_set_master_volume(a[0]); break;
        case 0x18: set_master_pan((int32_t) a[0]); break;
        case 0x19: spu_set_output(a[0], a[1], a[2], a[3]); break;
        case 0x1a: channels_stop(a[0], true, a[1] & 1); break;
        case 0x1b: (a[1] & 1 ? sWeakLocked : sLocked) &= ~a[0]; break;
        case 0x1c: channels_stop(a[0], false, false); break;
        case 0x1d: sWork = (Work *) (uintptr_t) a[0]; break;
        case 0x1e:  // sequence data is about to go away
            for (Player &p : sPlayer) {
                if (!p.active) continue;
                for (int i = 0; i < 16; i++) {
                    Track *t = track_of(&p, i);
                    if (!t || !inside(t->cur, a[0], a[1])) continue;
                    player_stop(&p);
                    break;
                }
            }
            break;
        case 0x1f:  // bank data is about to go away
            for (Player &p : sPlayer)
                if (p.active && inside(p.bank, a[0], a[1])) player_stop(&p);
            break;
        case 0x20:  // wave data is about to go away
            for (int i = 0; i < 16; i++) {
                Voice *v = &sVoice[i];
                if (!v->active || v->type != TYPE_PCM || v->source < a[0] || v->source > a[1]) continue;
                v->start = 0;
                chan_stop(i, 0);
            }
            break;
        // 0x21 copies the driver's private state out for a debugger. The game never sends it.
    }
}

static void run_commands(void) {
    for (int i = 0; i < sQueued; i++) {
        for (const Command *c = sQueue[i]; c;) {
            Command copy = *c;  // the sender may reuse the record
            if (snd_command_hook) {
                const SndCommand told = {(int32_t) copy.id, {copy.arg[0], copy.arg[1], copy.arg[2], copy.arg[3]}, c};
                snd_command_hook(&told);
            }
            run_command(copy);
            c = copy.next;
        }
        if (sWork) sWork->finishedTag++;
    }
    sQueued = 0;
}

// The body of the original driver's main loop. step is false when the first CPU woke it up between two steps.
static void driver_pass(bool step) {
    sBusyLog = busy_mask() * 0x10001u;
    voices_write();
    run_commands();
    players_step(step);
    voices_step(step);
    update_status();
    next_random();
}

// ---------------------------------------------------------------- interface

void snd_command_list(const void *list) {
    if (!list) {  // "do it now": the first CPU waits for an answer
        driver_pass(false);
        return;
    }
    sQueue[sQueued++] = (const Command *) list;
    // The game allows 8 lists on the way, then it waits for the next driver step, which cannot come here while it
    // waits. So the 8th list is served at once.
    if (sQueued == QUEUE) driver_pass(false);
}

void snd_tick(void) {
    run_hardware(SND_TICK_CYCLES);
    driver_pass(true);
    if (snd_command_hook) {
        const SndCommand end = {-1, {0, 0, 0, 0}, nullptr};
        snd_command_hook(&end);
    }
}

int snd_ticks_this_frame(void) {
    sFramePart += SND_BUS_PER_FRAME;
    int n = sFramePart / SND_BUS_PER_TICK;
    sFramePart %= SND_BUS_PER_TICK;
    return n;
}

void snd_reset(void) {
    make_tables();
    spu_reset();
    memset(sVoice, 0, sizeof sVoice);
    memset(sPlayer, 0, sizeof sPlayer);
    memset(sTrack, 0, sizeof sTrack);
    memset(sAlarm, 0, sizeof sAlarm);
    memset(sChanVolume, 0, sizeof sChanVolume);
    memset(sChanPan, 0, sizeof sChanPan);
    for (int i = 0; i < 16; i++) sVoice[i].number = sPlayer[i].number = i;
    sWork = nullptr;
    sLocked = sWeakLocked = 0;
    sRandom = 0x12345678;
    sNow = 0;
    sSurroundDecay = 0;
    sMasterPan = -1;
    sQueued = 0;
    sFramePart = sBusyLog = 0;
}

struct DriverState {
    Voice voice[16];
    Player player[16];
    Track track[32];
    uint8_t chanVolume[16], chanPan[16];
    uint32_t locked, weakLocked, random;
    int32_t surround, masterPan;
    bool music[16];
    Work *work;
    const Voice *voices;  // where the pointers in here belong to
    const Track *tracks;
};
static_assert(sizeof(DriverState) < SND_STATE_SIZE / 2, "room");

void snd_copy_state(void *out) {
    DriverState *s = (DriverState *) out;
    memcpy((void *) s->voice, (const void *) sVoice, sizeof sVoice);
    memcpy((void *) s->player, (const void *) sPlayer, sizeof sPlayer);
    memcpy((void *) s->track, (const void *) sTrack, sizeof sTrack);
    memcpy(s->chanVolume, sChanVolume, 16);
    memcpy(s->chanPan, sChanPan, 16);
    memcpy(s->music, sMusic, 16);
    s->locked = sLocked, s->weakLocked = sWeakLocked, s->random = sRandom;
    s->surround = sSurroundDecay, s->masterPan = sMasterPan;
    s->work = sWork;
    s->voices = sVoice, s->tracks = sTrack;
    spu_copy_state(s + 1);
}

void snd_take_state(const void *in) {
    const DriverState *s = (const DriverState *) in;
    memcpy((void *) sVoice, (const void *) s->voice, sizeof sVoice);
    memcpy((void *) sPlayer, (const void *) s->player, sizeof sPlayer);
    memcpy((void *) sTrack, (const void *) s->track, sizeof sTrack);
    memcpy(sChanVolume, s->chanVolume, 16);
    memcpy(sChanPan, s->chanPan, 16);
    memcpy(sMusic, s->music, 16);
    sLocked = s->locked, sWeakLocked = s->weakLocked, sRandom = s->random;
    sSurroundDecay = s->surround, sMasterPan = s->masterPan;
    sWork = s->work;
    for (Voice &v : sVoice) {
        if (v.callback) v.callback = on_voice_lost;
        if (v.owner) v.owner = sTrack + (v.owner - s->tracks);
        if (v.next) v.next = sVoice + (v.next - s->voices);
    }
    for (Track &t : sTrack)
        if (t.voices) t.voices = sVoice + (t.voices - s->voices);
    spu_take_state(s + 1);
}

void snd_set_start(uint32_t random, uint32_t cyclesSinceStep) {
    sRandom = random;
    sFramePart = cyclesSinceStep % SND_BUS_PER_TICK;
}

void snd_dump_state(uint8_t out[SND_DUMP_SIZE]) {
    auto put = [&](const void *p, size_t n) { memcpy(out, p, n); out += n; };
    for (int i = 0; i < 16; i++) put(spu_regs(i), 16);
    for (const Voice &v : sVoice) {
        uint8_t raw[sizeof v];
        memcpy(raw, &v, sizeof v);
        uint32_t link[3] = {v.callback != nullptr, v.owner ? (uint32_t) (v.owner - sTrack) + 1 : 0,
                            v.next ? (uint32_t) (v.next - sVoice) + 1 : 0};
        memcpy(raw + 0x48, link, 12);
        put(raw, sizeof raw);
    }
    put(sPlayer, sizeof sPlayer);
    for (const Track &t : sTrack) {
        uint8_t raw[sizeof t];
        memcpy(raw, &t, sizeof t);
        uint32_t link = t.voices ? (uint32_t) (t.voices - sVoice) + 1 : 0;
        memcpy(raw + 0x3c, &link, 4);
        put(raw, sizeof raw);
    }
    put(&sRandom, 4);
    put(&sBusyLog, 4);
}
