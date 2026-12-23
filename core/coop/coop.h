// More than one player in one game: Mario vs. Luigi and the campaign together. See docs/COOP.md.
//
// One core simulates everything and shows the view of one player. A second view (split screen, or the other PC of an
// online game) is a second core that gets the same session and the same buttons at every step. Only CoopSession.view
// differs, and it changes nothing that the players can touch: coop_hash() is the same on all of them after each step.
//
//   hw_boot(rom, size)
//   coop_start(&session)            before the first step; without it the core is the original game
//   coop_step(pads)                 instead of hw_step(): the buttons of every player for this step
//
// The whole result depends on: the ROM, the save memory at coop_start, the session, and the pads of every step.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { COOP_MAX_PLAYERS = 4 };

typedef enum {
    COOP_OFF = 0,
    COOP_VERSUS = 1,    // Mario vs. Luigi over a direct link. Two players
    COOP_CAMPAIGN = 2,  // the normal game with several players
} CoopMode;

typedef enum {
    COOP_START_TITLE = 0,   // title screen, like the original
    COOP_START_VERSUS = 1,  // the character page of Mario vs. Luigi
    COOP_START_MAP = 2,     // the world map of the save slot
} CoopStart;

typedef struct CoopPad {
    uint16_t buttons;          // PADB_* of hw.h
    int16_t touch_x, touch_y;  // pixels on the lower screen, x = -1: not touching
} CoopPad;

typedef struct CoopSession {
    int32_t mode;      // CoopMode
    int32_t players;   // 1..2 now
    int32_t view;      // the player whose view this core shows, 0..players-1
    int32_t start;     // CoopStart
    uint32_t seed;     // for the random numbers that depend on the clock in the original. Same on all cores
    int32_t save_slot; // campaign: file 0..2
    uint16_t names[COOP_MAX_PLAYERS][12];  // UTF-16, at most 10 letters, 0 at the end. Empty: "Player 1" ...
} CoopSession;

int coop_start(const CoopSession *session);  // 0 = ok
void coop_step(const CoopPad *pads);         // pads: one per player of the session
int coop_view(void);
uint64_t coop_hash(void);                    // everything that must agree between the cores of a session
enum { COOP_HASH_PARTS = 6 };
uint64_t coop_hash_part(int part);           // to see where two cores differ, see coop_session.cpp
void coop_link_quality(int bars);            // 0..3 for the antenna picture of the original, -1 = none. Display only

// ---------------------------------------------------------------- for the hooks in the game and platform code
extern int coop_mode;       // CoopMode
extern int coop_players;
extern int coop_own;        // the view of this core
extern int coop_linked;     // the wireless link is replaced by the direct one
uint32_t coop_first_kind(void);  // scene after start-up. 4 = title
uint32_t coop_link_start(void);
uint32_t coop_link_share(const void *own_record);
uint32_t coop_link_stop(void);
int coop_link_bars(void);
int coop_link_is_child(void);     // connected and not the first player: the screens of the second console
uint32_t coop_seed(void);
void coop_link_opponent(void);    // the name on the result screen

#ifdef __cplusplus
}
#endif
