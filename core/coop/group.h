// Several consoles on one PC, one process each: the minigames with 2 to 4 players, and Mario vs. Luigi for two on one PC.
//
// In Mario vs. Luigi both consoles do the same work, so one core can stand for both. In the minigames every console also
// sends bytes that only it knows: its own result, its "ready", what its own board did. So each of them really runs.
// One process leads: it has the display, the scheduler and the network. The others follow it: they get the same saves,
// loads and steps through shared memory, in the same order. Within a step the consoles exchange their records as the DS
// did over wireless, but directly. Online every PC runs all consoles of the match, so still only buttons travel.
#pragma once
#include <stdint.h>
#include "coop.h"

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------- the leader
// Starts the game anew on all consoles of the session (mode COOP_MINIGAMES or COOP_VERSUS), session->view is the leader's own. The ROM is
// the one of the last hw_boot. pictures: one bit for each console besides the leader's that draws, too, -1 = all. Returns 0 = ok, else the reason below.
int group_start(const CoopSession *session, int pictures);
const char *group_error(void);
int group_leads(void);                  // 1 while followers run
void group_end(void);                   // ends the followers. The own game is not touched
// Gives the ROM as shared memory that already exists (an inheritable handle). Without it the leader makes a copy.
void group_rom(void *handle, uint32_t size);
// Both screens of another console after the last step, upper one first: [2][192][256], or NULL
const uint32_t *group_picture(int player);

// ---------------------------------------------------------------- every console, from coop_minigames.cpp
int group_running(void);                // 1 = this process is one of several consoles
void group_before_step(const CoopPad *pads);
void group_after_step(void);
// Hands the own record over and collects those of all consoles for this exchange, 64 bytes each. 1 = all are there.
// 0 = one of them did not exchange in this step: try again in the next one, as after a lost radio packet.
int group_exchange(const void *own, uint32_t size, uint8_t (*all)[64]);
uint64_t group_seat_hash(int player);     // of one of them
uint64_t group_hash(void);              // of all consoles, after a step. The same number on every PC of a match

// ---------------------------------------------------------------- a follower's main()
// Call first in main(). Returns -1 when this process is not a follower, else the exit code.
int group_main(int argc, char **argv);

// Implemented in coop_minigames.cpp
uint64_t coop_console_hash(void);       // of this console

#ifdef __cplusplus
}
#endif
