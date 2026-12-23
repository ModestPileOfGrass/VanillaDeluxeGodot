// Inside the core process (nsmb_core.exe).
#pragma once
#include "../link.h"

extern LinkMemory *host_link;

// ---------------------------------------------------------------- host_step.cpp: one step of the game, and nothing else
// Called by the loop in core_host.cpp. Returns 0 = ok.
void host_sound(uint32_t muted);  // LinkCommand.muted
int host_boot(const uint8_t *rom, uint32_t rom_size, const LinkCommand *c);
int host_step(const LinkCommand *c);

// ---------------------------------------------------------------- host_lists.cpp: lists as named arrays
void host_lists_want(const LinkCommand *c);        // before the step: switches the extra work on and off
void host_lists_pack(LinkFrame *f, uint32_t want);  // after the step
int host_query(const LinkCommand *c);

// ---------------------------------------------------------------- host_ahead.cpp: LINK_RUN, the game on its own clock
extern "C" {
void host_play(const uint32_t *pad, int touch_x, int touch_y);  // one step with the buttons of everybody on this PC
bool host_ahead_running(void);
int host_ahead_command(const LinkCommand *c);
bool host_ahead_run(uint32_t request, void *event, void *display);  // works until this command comes. false: display is gone
void host_ahead_stop(void);                                         // before the game ends
}

// One array of the frame. Returns where to write, NULL when it does not fit (then blob_full is set).
void *host_array(LinkFrame *f, const char *name, uint32_t type, uint32_t count);
