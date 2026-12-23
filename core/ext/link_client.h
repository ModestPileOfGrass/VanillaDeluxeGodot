// The display's side of the link: starts the core process, asks for steps, reads the results.
// One game at a time. Everything here is called from the engine's main thread.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "link.h"

// Starts a new core process with this ROM. A running one is ended first, so every game starts from fresh memory.
// program, log: UTF-16 paths. save may be NULL. Returns false and fills link_error().
bool link_start(const wchar_t *program, const wchar_t *log, const uint8_t *rom, size_t rom_size, const uint8_t *save,
                size_t save_size, uint32_t muted);
void link_stop(void);

bool link_running(void);        // false after an error, too
const char *link_error(void);   // plain English, "" = none

// THIS IS THE HAND-OVER CALL of the display side: sends the input, waits for the finished step.
// The other end is host_step() in host/host_step.cpp. link_begin and link_finish are its two halves, for a caller that
// wants to do something else while the core works.
struct LinkWish {
    uint32_t want;       // LINK_PICTURES ..
    int32_t wide_width;
    uint32_t muted;  // LinkCommand.muted
};
bool link_step(const LinkInput *input, const LinkWish *wish, int count);
void link_begin(const LinkInput *input, const LinkWish *wish, int count);
bool link_finish(void);

// The newest finished step, NULL before the first. Stays valid until the next call. While the game runs on its own clock:
// the one that link_moment() (link_show.h) chose.
const LinkFrame *link_frame(void);
// Online play, see core/net/net_api.h. A command waits for its answer (0 = ok), the status is only read.
bool link_net(const char *line, int *result);
const char *link_net_status(void);
bool link_command(uint32_t type, const int32_t *arg, int args, const LinkWish *wish);  // waits for the answer
void link_pin(const LinkFrame *frame);  // what link_frame() returns, NULL = the newest
void *link_request_event(void);
bool link_alive(void);  // looks at the process: false (with link_error) when the game has ended
LinkMemory *link_memory(void);       // NULL when no core was started
bool link_query(uint32_t what, const int32_t *arg, int args);  // the answer is in link_memory()->reply
int link_take_audio(int16_t (*out)[2], int frames);            // frames < 0: all there is, at most LINK_AUDIO

struct LinkTiming {      // microseconds, over the last steps
    float step, step_max;          // the game's work
    float exchange, exchange_max;  // what the hand-over adds on top
    uint32_t count;
};
LinkTiming link_timing(bool restart);
