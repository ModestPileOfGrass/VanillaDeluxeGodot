// Used by build.py while core/hw/snd.cpp is missing or with --stub snd: silent, but it takes the commands so that the
// game never waits for them.
#include "hw.h"
#include <string.h>
struct Command {
    const Command *next;
    uint32_t id, arg[4];
};
static uint32_t *sWork;
extern "C" {
int snd_muted;
void (*snd_alarm_callback)(uint32_t);
void snd_reset(void) { sWork = nullptr; }
void snd_command_list(const void *list) {
    if (!list) return;
    for (const Command *c = (const Command *) list; c; c = c->next)
        if (c->id == 29) sWork = (uint32_t *) (uintptr_t) c->arg[0];
    if (sWork) ++*sWork;
}
void snd_tick(void) {}
void snd_mix(int16_t *stereo, int frames) { memset(stereo, 0, frames * 4); }
int snd_ticks_this_frame(void) { return 3; }
int snd_ready(void) { return 0; }
}
