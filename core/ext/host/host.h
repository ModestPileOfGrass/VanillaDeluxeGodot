// Inside the core process (nsmb_core.exe).
#pragma once
#include "../link.h"

extern LinkMemory *host_link;

// ---------------------------------------------------------------- host_step.cpp: one step of the game, and nothing else
// Called by the loop in core_host.cpp. Returns 0 = ok.
int host_boot(const uint8_t *rom, uint32_t rom_size, const LinkCommand *c);
int host_step(const LinkCommand *c);

// ---------------------------------------------------------------- host_lists.cpp: lists as named arrays
void host_lists_want(const LinkCommand *c);        // before the step: switches the extra work on and off
void host_lists_pack(LinkFrame *f, uint32_t want);  // after the step
int host_query(const LinkCommand *c);

// One array of the frame. Returns where to write, NULL when it does not fit (then blob_full is set).
void *host_array(LinkFrame *f, const char *name, uint32_t type, uint32_t count);
