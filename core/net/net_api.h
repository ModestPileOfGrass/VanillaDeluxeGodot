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
//   upnp 0|1               asks the router to let this port through
//   test                   "Test my connection", the answer is in status().check
//   delay N                0..3 steps, host only. -1 = automatic (0)
//   leave
//   display 0|1            0 before the game begins: this PC still prepares its graphics, everybody waits. 1 = go
//   simulate MS JITTER LOSS   tests: a bad connection for everything this PC sends (one way)
//   pretend HEX               tests: another number of the game program
//   lab HOST:PORT             tests: made-up routers instead of the network (tests/net_lab.cpp), before stun
// Without a service (direct):
//   host-direct   join-direct TEXT   answer TEXT      the two texts that friends send each other (card.h)
//   ready 0|1    settings TEXT (host)    start (host)
//   seats N                   minigames: so many players sit at this PC, 1..3. The host gives them seats as long as there are some
//                             (four in all): room.members[].seats and room.own in the status say what it became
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
// For a display in another process: the network thread writes the status about 10 times per second into status[number % 2]
// and raises the number after it. event: set when the game thread has something to do (instead of net_wait).
void net_publish(char (*status)[16384], volatile uint32_t *number, void *event);
// Called around every step, see AheadConfig.before and after. Before the first net_work().
void net_show(void (*before)(uint32_t step, int shown), void (*after)(uint32_t step, int shown));
// Newest step of ahead.h (hw_frame) for which this player's real buttons are known. Everything after it is a guess.
uint32_t net_confirmed(int player);
int net_own_place(void);                        // of the running game: the first player on this PC
int net_own_seats(void);                        // how many players sit at this PC, 1..3. They have the places after each other
int net_players(void);                          // how many play it, all PCs together

// Brings the game to its start: called on the game thread, the same on every PC. settings: text of the host. 0 = ok.
extern int (*net_prepare)(const char *settings);
// Runs one step with everybody's buttons. NULL = hw_step with player 1's.
extern void (*net_run)(const uint32_t pad[4], const int touch_x[4], const int touch_y[4]);  // x < 0: no touch

int net_playing(void);                          // 1 = an online game is being started or is running
int net_work(void);                             // game thread, in a loop: AHEAD_DID_* bits, 0 = nothing to do now
// Any thread, about 1000 times per second or at every change: the own controller.
void net_input(uint32_t pad, int touch_x, int touch_y);
// The same for up to four players at this PC. The first net_own_seats() of them count. touch: x, y of each. x < 0: no touch
void net_inputs(const uint32_t pad[4], const int16_t touch[4][2]);
void net_wait(int ms);                          // game thread: sleeps until something arrived or was pressed

#ifdef __cplusplus
}
#endif
