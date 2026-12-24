// One step of the game inside the core process: hand the input over, run it, publish the result.
//
// THIS IS THE HAND-OVER CALL of the core side. host_step() runs when the display asks for a step (link_step in
// link_client.cpp is the other end). Whoever changes when or how often the game steps, or runs previews and goes back,
// does it here. Nothing else calls hw_step().
#include <string.h>
#include "../../coop/group.h"
#include "../../platform/platform.h"
#include "../link_os.h"
#include "host.h"
#include "../../platform/host_sound.h"

static uint32_t steps;

void host_sound(uint32_t muted) {
    snd_muted = muted & 1;
    sound_levels(10 - (int) (muted >> 8 & 255), 10 - (int) (muted >> 16 & 255));
}

int host_boot(const uint8_t *rom, uint32_t rom_size, const LinkCommand *c) {
    host_sound(c->muted);
    if (host_link->save_size && hw_save_set(host_link->save, host_link->save_size) != 0) return 100;
    return hw_boot(rom, rom_size);
}

static LinkFrame *next_slot(uint32_t *slot) {
    uint32_t s = steps ? (host_link->newest + 1) % LINK_SLOTS : 0;
    if (s == host_link->reading) s = (s + 1) % LINK_SLOTS;  // 3 slots: one is newest, one may be read, one is free
    *slot = s;
    return &host_link->frame[s];
}

static void publish_sound(void) {
    int n = snd_ready();
    static int16_t part[1024][2];
    while (n > 0) {
        const int now = n < 1024 ? n : 1024;
        snd_mix(part[0], now);
        n -= now;
        for (int i = 0; i < now; i++) {
            const uint32_t at = host_link->audio_written;
            if (at - host_link->audio_taken >= LINK_AUDIO) return;  // nobody listens: let it go
            memcpy(host_link->audio[at % LINK_AUDIO], part[i], 4);
            host_link->audio_written = at + 1;
        }
    }
}

static void publish(LinkFrame *f, const LinkCommand *c) {
    f->input_number = c->input.number;
    f->time_input = c->input.time;
    f->top_is_main = hw_top_is_main != 0;
    f->have = c->want;
    if (c->want & LINK_PICTURES)
        for (int s = 0; s < 2; s++) memcpy(f->picture[s], hw_screen[s == 0 ? !hw_top_is_main : hw_top_is_main != 0], sizeof f->picture[s]);
    const char *state = hw_state_json();
    strncpy(f->state, state ? state : "{}", sizeof f->state - 1);
    uint32_t size = 0;
    const uint8_t *save = hw_save_get(&size);
    if (save && size == LINK_SAVE && !group_running() && f->save_writes != (uint32_t) hw_save_writes + 1) {
        memcpy(f->save, save, LINK_SAVE);
        f->save_writes = (uint32_t) hw_save_writes + 1;  // 0 = this slot has no save data yet
    }
    host_lists_pack(f, c->want);
}

int host_step(const LinkCommand *c) {
    int count = c->arg[0] < 1 ? 1 : c->arg[0];
    host_sound(c->muted);
    while (count--) {
        uint32_t slot;
        LinkFrame *f = next_slot(&slot);
        f->number = 0;
        f->time_begin = link_now();
        // Pictures cost half of the time. In Deluxe nobody looks at them.
        hw_no_draw = !(c->want & LINK_PICTURES);
        host_lists_want(c);
        host_play(&c->input);
        publish_sound();
        publish(f, c);
        f->time_end = link_now();
        f->number = ++steps;
        host_link->newest = slot;
    }
    return 0;
}
