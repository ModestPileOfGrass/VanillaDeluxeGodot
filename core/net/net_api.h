// Online play for the host of the game (the core process, core/ext/host). Commands and answers are text, so the display and
// the online services (scripts/net) need no change here when something is added.
//
// Life of a game:
//   net_command("open")                       a socket and the network thread
//   net_command("name Luigi") ...             see the list below
//   net_status_json()                         as often as wanted: room, players, addresses, errors, the running game
//   net_playing() = 1                         from now on call net_work() instead of ahead_work(), and net_input() instead
//                                             of ahead_stamp(). Pictures and sound come from ahead.h as always
//
// Commands. Everybody:
//   open [PORT]            close
//   name TEXT              build TEXT (shown when versions differ)     rom HEX (SHA-1 of the game file)
//   stun HOST:PORT         a server that tells how this PC looks from outside. May be given more than once
//   relay-only 0|1         play only through the relay, never show the own address to the others
//   delay N                0..3 steps, host only. -1 = automatic (0)
//   leave
// Without a service (direct):
//   meet HOST:PORT         the meeting server for codes (core/net/relay)
//   host-code   join-code CODE        a room with a short code, needs a meeting server
//   host-direct   join-direct TEXT   answer TEXT      invitations as text, need no server at all
//   ready 0|1    settings TEXT (host)    start (host)
// With a service that has rooms of its own (YouGame ...):
//   room KEY PLACE         KEY: 64 hex digits, the same for everybody in the room. PLACE: 0 = host
//   peer PLACE ADDRESS ADDRESS ...     where that player may be reached; may be repeated
//   settings TEXT (host)   begin PLAYERS     everybody, when the service says that the game starts
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int net_command(const char *line);              // 0 = ok, 1 = not possible now, 2 = unknown. The reason is in the status
const char *net_status_json(void);              // valid until the next call

// Brings the game to its start: called on the game thread, the same on every PC. settings: text of the host. 0 = ok.
extern int (*net_prepare)(const char *settings);
// Runs one step with everybody's buttons. NULL = hw_step with player 1's.
extern void (*net_run)(const uint32_t pad[4], int touch_x, int touch_y);

int net_playing(void);                          // 1 = an online game is being started or is running
int net_work(void);                             // game thread, in a loop: AHEAD_DID_* bits, 0 = nothing to do now
// Any thread, about 1000 times per second or at every change: the own controller.
void net_input(uint32_t pad, int touch_x, int touch_y);
void net_wait(int ms);                          // game thread: sleeps until something arrived or was pressed

#ifdef __cplusplus
}
#endif
