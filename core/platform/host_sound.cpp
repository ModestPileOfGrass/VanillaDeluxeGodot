// See host_sound.h.
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "../hw/snd_internal.h"
#include "host_sound.h"

extern "C" int sound_owner(const void *record);

#ifdef __wasm__  // no PE header: the program's data lies between these two symbols of wasm-ld
extern "C" const uint8_t __global_base[], __heap_base[];
#else
// What the second driver plays lies in the game's memory, which is part of this program's image.
extern "C" const uint8_t __ImageBase[];
#endif
#ifdef SND_FILL  // see hw/snd.cpp
static uint32_t sLateReads;
extern "C" uint32_t sound_late_reads(void) { return sLateReads; }
#endif
static bool in_image(uint32_t address, uint32_t size) {
    static uint32_t from, to;
    if (!to) {
#ifdef __wasm__
        from = (uint32_t) (uintptr_t) __global_base;
        to = (uint32_t) (uintptr_t) __heap_base;
    }
#else
        from = (uint32_t) (uintptr_t) __ImageBase;
        to = from + *(const uint32_t *) (__ImageBase + *(const uint32_t *) (__ImageBase + 0x3c) + 0x50);  // SizeOfImage
    }
#endif
    if (address < from || address >= to || size > to - address) return false;
#ifdef SND_FILL
    if (address >= from + 4 && *(const uint32_t *) (address & ~3u) == 0xcdcdcdcdu && sLateReads++ == 0) host_print_stack("read of freed sound data");
#endif
    return true;
}
#undef SND_READABLE
#undef SND_SECOND
#define SND_READABLE(address, size) in_image((uint32_t) (uintptr_t) (address), (uint32_t) (size))
#define SND_SECOND 1

namespace show {  // the second driver and its hardware. Its variables are not in the game's saves (it is no sys_ file)
#include "../hw/snd_spu.cpp"
#include "../hw/snd.cpp"
}

namespace {

enum { STEPS = 128, COMMANDS = 192, SOUNDS = 128, NEAR = 8, LATE = 20 };
const uint32_t NONE = 0xffffffff;

struct Told {
    int16_t id;
    uint8_t pass, owner;    // owner: who caused the command
    int16_t sound;          // number in sSound, -1 = not about one sound
    uint32_t arg[4];
};
struct Log {
    uint32_t step = NONE;
    bool again = false;     // ran again after it was heard
    int passes = 0, count = 0;
    int16_t sound[16];      // which sound each of the game's players plays after this step
    Told told[COMMANDS];
};
struct Sound {
    bool used, real, heard, over;  // real: happens in the newest version of the steps
    uint32_t step, key;
    int owner, player;      // player of the second driver, -1 = none yet
    uint32_t begun;         // step at which it was heard
    bool ends;              // its end is known:
    uint32_t end;           // at this step, so that it is as long as in the game
};

Log sLog[STEPS];
Sound sSound[SOUNDS];
Log *sNow;                  // the step that runs
uint32_t sHeard, sFinal;    // newest step of each kind that was played
int sOwn = -1, sNext;
bool sOn;
show::Work sShared;
SoundShowStats sStats;

Log &log_of(uint32_t step) { return sLog[step % STEPS]; }

int new_sound(uint32_t step, uint32_t key, int owner) {
    for (int i = 0; i < SOUNDS; i++) {
        const int n = (sNext + i) % SOUNDS;
        Sound &s = sSound[n];
        if (s.used && s.player >= 0 && show::sPlayer[s.player].active) continue;
        if (s.used && (int32_t) (step - s.step) < STEPS / 2 && i < SOUNDS - 1) continue;
        sNext = n + 1;
        s = {true, true, false, false, step, key, owner, -1, 0, false, 0};
        return n;
    }
    return -1;
}

// A sound starts in this version of the step. Is it one that we know from an earlier version?
int same_sound(uint32_t step, uint32_t key, int owner) {
    int best = -1, far = NEAR + 1;
    for (int i = 0; i < SOUNDS; i++) {
        const Sound &s = sSound[i];
        const int d = abs((int32_t) (s.step - step));
        if (s.used && !s.real && s.key == key && s.owner == owner && d < far) best = i, far = d;
    }
    if (best >= 0) sSound[best].step = step, sSound[best].real = true;
    return best;
}

void on_command(const SndCommand *c) {
    if (!sNow) return;
    if (c->id < 0) {
        sNow->passes++;
        return;
    }
    switch (c->id) {  // the detour of the output effect has no place here
        case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13: case 0x19: case 0x1d: return;
    }
    // Data that goes away: the second driver plays later than the game, but it must not read it any more either.
    if (c->id >= 0x1e && c->id <= 0x20) {
        const show::Command gone = {nullptr, (uint32_t) c->id, {c->arg[0], c->arg[1], c->arg[2], c->arg[3]}};
        show::run_command(gone);
        for (int i = 0; i < 16; i++) {  // and nothing that was just about to start, or fades out without a voice
            show::Voice &v = show::sVoice[i];
            const uint32_t from = c->arg[0], to = c->arg[1], playing = show::spu_regs(i)->sad;
            if (v.type == show::TYPE_PCM && v.source >= from && v.source <= to) v.sync &= (uint8_t) ~show::SYNC_START;
            if (playing >= from && playing <= to) show::chan_stop(i, 0);
        }
    }
    if (sNow->count == COMMANDS) return;
    Told &t = sNow->told[sNow->count++];
    t.id = (int16_t) c->id;
    t.pass = (uint8_t) sNow->passes;
    t.owner = (uint8_t) sound_owner(c->record);
    t.sound = -1;
    memcpy(t.arg, c->arg, sizeof t.arg);
    if (c->id > 0x0a) return;
    const int player = (c->id == 7 ? c->arg[0] & 0xffffff : c->arg[0]) & 15;
    if (c->id == 0 || c->id == 2) {
        const uint32_t key = c->arg[1] + c->arg[2] * 31 + c->arg[3] * 7;
        int n = same_sound(sNow->step, key, t.owner);
        if (n < 0) n = new_sound(sNow->step, key, t.owner);
        sNow->sound[player] = (int16_t) n;
    }
    t.sound = sNow->sound[player];
}

int free_player(void) {
    int oldest = 0;
    for (int i = 0; i < 16; i++) {
        if (!show::sPlayer[i].active) return i;
        const auto age = [](int p) {
            for (const Sound &s : sSound)
                if (s.used && s.player == p) return s.real ? s.step : s.step - 0x10000;
            return 0u;
        };
        if ((int32_t) (age(i) - age(oldest)) < 0) oldest = i;
    }
    show::seq_stop(oldest);
    return oldest;
}

// Did the game free the sequence or the bank of a sound after the step that started it?
bool gone_since(const Told &t, uint32_t made) {
    for (uint32_t k = made; k != made + STEPS / 2; k++) {
        const Log &l = log_of(k);
        if (l.step != k) continue;
        for (int i = k == made ? (int) (&t - l.told) + 1 : 0; i < l.count; i++) {
            const Told &o = l.told[i];
            if (o.id != 0x1e && o.id != 0x1f) continue;
            const uint32_t at = o.id == 0x1e ? t.arg[1] + t.arg[2] : t.arg[3];
            if (at >= o.arg[0] && at <= o.arg[1]) return true;
        }
    }
    return false;
}

void play(const Told &t, uint32_t made, uint32_t step) {  // made: step of the game with this command, step: now
    show::Command c = {nullptr, (uint32_t) t.id, {t.arg[0], t.arg[1], t.arg[2], t.arg[3]}};
    if (t.id <= 0x0a) {
        if (t.sound < 0) return;
        Sound &s = sSound[t.sound];
        if (t.id == 0 || t.id == 2) {
            if (s.heard) return;
            if (gone_since(t, made)) {  // it would play what has been freed since then
                s.heard = s.over = true;
                return;
            }
            const int p = free_player();
            for (Sound &o : sSound)
                if (o.player == p) o.player = -1;
            s.player = p;
            s.heard = true;
            s.begun = step;
            sStats.started++;
            if (sound_show_heard) sound_show_heard(step, s.step, s.key, s.owner);
        }
        if (s.player < 0) return;
        if (t.id == 1) {
            s.over = true;
            const uint32_t end = made + (s.begun - s.step);
            if ((int32_t) (end - step) > 0) {  // it began late, so it ends late
                s.ends = true;
                s.end = end;
                return;
            }
        }
        c.arg[0] = (c.arg[0] & 0xffffff00) | (uint32_t) s.player;
    }
    show::run_command(c);
}

bool own_sound(const Told &t) { return t.sound >= 0 && sSound[t.sound].owner == sOwn + 1; }

}  // namespace

extern "C" {

void (*sound_show_heard)(uint32_t, uint32_t, uint32_t, int);
void (*sound_show_ended)(uint32_t, uint32_t, uint32_t, int);

void sound_show_own(int player) { sOwn = player; }

void sound_levels(int music, int effects) {
    const int part[3] = {256, (effects * 256 + 5) / 10, (music * 256 + 5) / 10};
    for (int i = 1; i < 3; i++) snd_gain[i] = show::snd_gain[i] = part[i];
}

void sound_show_start(void) {
    static uint8_t state[SND_STATE_SIZE];
    snd_copy_state(state);
    show::snd_reset();
    show::snd_take_state(state);
    show::snd_effect_type = snd_effect_type;
    show::spu_set_output(1, 2, 1, 1);
    show::spu_always_effect(1);
    if (show::sWork) sShared = *show::sWork;
    show::sWork = &sShared;
    for (Log &l : sLog) l.step = NONE;
    memset(sSound, 0, sizeof sSound);
    memset(&sStats, 0, sizeof sStats);
    sHeard = sFinal = hw_frame;
    Log &l = log_of(hw_frame);
    l.step = hw_frame;
    l.passes = l.count = 0;
    l.again = false;
    for (int p = 0; p < 16; p++) {
        l.sound[p] = -1;
        if (!show::sPlayer[p].active) continue;
        const int n = new_sound(hw_frame, 0, 0);
        sSound[n].player = p;
        sSound[n].heard = true;
        sSound[n].begun = hw_frame;
        l.sound[p] = (int16_t) n;
    }
    snd_command_hook = on_command;
    sOn = true;
}

void sound_show_stop(void) {
    snd_command_hook = nullptr;
    sNow = nullptr;
    sOn = false;
}

void sound_log_begin(uint32_t step) {
    if (!sOn) return;
    snd_command_hook = on_command;  // the pointer goes back with the game's saves
    Log &l = log_of(step);
    if (l.step == step)
        for (Sound &s : sSound)  // this step and all later ones are open again
            if (s.used && (int32_t) (s.step - step) >= 0) s.real = false;
    const Log &before = log_of(step - 1);
    for (int p = 0; p < 16; p++) l.sound[p] = before.step == step - 1 ? before.sound[p] : -1;
    l.step = step;
    l.again = (int32_t) (sHeard - step) >= 0;
    l.passes = l.count = 0;
    sNow = &l;
}

void sound_log_end(void) { sNow = nullptr; }

int sound_show(uint32_t step, uint32_t final, int16_t *stereo, int max_frames) {
    if (!sOn) return 0;
    if ((int32_t) (final - step) > 0) final = step;
    const Log &now = log_of(step);
    const int passes = now.step == step ? now.passes : 3;
    // Corrected steps: own sounds that nobody has heard yet. Rare, the own buttons are never guessed.
    for (uint32_t k = step - LATE; k != step; k++) {
        Log &l = log_of(k);
        if (l.step != k || !l.again) continue;
        l.again = false;
        for (int i = 0; i < l.count; i++) {
            const Told &t = l.told[i];
            if (!own_sound(t) || sSound[t.sound].heard || (t.id != 0 && t.id != 2)) continue;
            sStats.late++;
            const int16_t sound = t.sound;
            for (int j = i; j < l.count; j++)
                if (l.told[j].sound == sound) play(l.told[j], k, step);
        }
    }
    const uint32_t from = sFinal + 1;
    for (int pass = 0; pass < passes; pass++) {
        show::run_hardware(SND_TICK_CYCLES);
        show::voices_write();
        for (Sound &o : sSound)
            if (pass == 0 && o.used && o.ends && (int32_t) (step - o.end) >= 0) {
                o.ends = false;
                if (o.player >= 0) show::seq_stop(o.player);
            }
        for (uint32_t k = from; (int32_t) (final - k) >= 0; k++) {  // certain now
            const Log &l = log_of(k);
            if (l.step != k) continue;
            for (int i = 0; i < l.count; i++) {
                const Told &t = l.told[i];
                if ((k == step ? t.pass : 0) != pass || t.id > 0x0a || (own_sound(t) && t.id != 1)) continue;
                if (k != step && (t.id == 0 || t.id == 2)) sStats.waited++;
                play(t, k, step);
            }
        }
        for (int i = 0; now.step == step && i < now.count; i++) {
            const Told &t = now.told[i];
            if (t.pass != pass) continue;
            // What belongs to no sound, own sounds, and the end of an own sound when the own player causes it. The end of
            // any other sound waits like its beginning did, so it keeps its full length.
            if (t.id > 0x0a || (own_sound(t) && (t.id != 1 || t.owner == sOwn + 1))) play(t, step, step);
        }
        show::players_step(true);
        show::voices_step(true);
        show::update_status();
        show::next_random();
    }
    if ((int32_t) (final - sFinal) > 0) sFinal = final;
    sHeard = step;
    for (Sound &s : sSound)
        if (s.used && s.heard && s.player >= 0 && !show::sPlayer[s.player].active) {
            s.player = -1;
            if (sound_show_ended) sound_show_ended(step, s.step, s.key, s.over);
        }
    // Sounds that did not happen after all: they end by themselves. One that never ends is let go after 2 seconds.
    for (Sound &s : sSound) {
        if (!s.used || s.real || s.player < 0 || (int32_t) (sFinal - s.step) < NEAR) continue;
        if (!s.over && s.heard) s.over = true, sStats.unreal++;
        if ((int32_t) (step - s.step) > 120 && show::sPlayer[s.player].active) show::seq_stop(s.player);
    }
    int n = show::snd_ready();
    if (n > max_frames) n = max_frames;
    show::snd_mix(stereo, n);
    return n;
}

void sound_show_stats(SoundShowStats *out) { *out = sStats; }

}  // extern "C"
