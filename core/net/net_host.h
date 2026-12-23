// Online play inside the core process: connects net_api.h with the link to the display (core/ext/link.h).
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { NET_STATUS_SIZE = 16384 };
// Where the status text goes about 10 times per second: into the slot number % 2, then the number goes up.
// event: set when the game thread has something to do.
void net_host_open(char (*status)[NET_STATUS_SIZE], volatile uint32_t *number, void *event);
int net_host_command(const char *line);        // a command of net_api.h, on the game thread between two pieces of work
void net_host_close(void);
int net_host_own_character(void);              // the own place in the running game: 0, 1 ...

#ifdef __cplusplus
}
#endif
