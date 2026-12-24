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
    COOP_MINIGAMES = 3, // the minigames for 2 to 4 consoles. Start it with group_start() of group.h
} CoopMode;

typedef enum {
    COOP_START_TITLE = 0,   // title screen, like the original
    COOP_START_VERSUS = 1,  // the character page of Mario vs. Luigi
    COOP_START_MAP = 2,     // the world map of the save slot
} CoopStart;

enum { COOP_CAMERA_SHARED = 0, COOP_CAMERA_OWN = 1 };
enum { COOP_CONTACT_FULL = 0, COOP_CONTACT_HEAD = 1, COOP_CONTACT_NONE = 2 };

// How the campaign is played together. Everything is part of the game's rules: the same on all cores.
typedef struct CoopRules {
    int32_t camera;         // COOP_CAMERA_SHARED: one picture for all. OWN: every core follows its player
    int32_t separate_lives; // 0 = one supply of lives and coins for all
    int32_t contact;        // 0 = bounce on the head and push, 1 = only the bounce, 2 = through each other. Never hurts
    int32_t map_player_one; // 1 = only player 1 moves on the map and in menus, 0 = everyone
    int32_t no_carry;       // 1 = players cannot pick each other up
    int32_t no_zoom;        // 1 = the shared camera never zooms out
    int32_t deluxe;         // 1 = the Deluxe mode with its power-ups, core/deluxe
} CoopRules;

typedef struct CoopPad {
    uint16_t buttons;          // PADB_* of hw.h
    int16_t touch_x, touch_y;  // pixels on the lower screen, x = -1: not touching
} CoopPad;

typedef struct CoopSession {
    int32_t mode;      // CoopMode
    int32_t players;   // 1..2, minigames 2..4
    int32_t view;      // the player whose view this core shows, 0..players-1
    int32_t start;     // CoopStart
    uint32_t seed;     // for the random numbers that depend on the clock in the original. Same on all cores
    int32_t save_slot; // campaign: file 0..2
    CoopRules rules;   // campaign. All 0 = the defaults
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
// coop_minigames.cpp
int coop_minigames(void);         // 1 while several consoles play the minigames
uint32_t coop_minigames_share(void *own_record);


// Campaign, coop_campaign.cpp and coop_player.cpp. All do nothing unless coop_mode is COOP_CAMPAIGN.
extern CoopRules coop_rules;
extern int coop_menu_player;      // whose buttons the pause menu follows
int coop_campaign(void);          // 1 while several play the campaign
uint32_t coop_buttons(uint32_t player);
int coop_touch(uint32_t player, void *record);  // fills the touch part of a SharedRecord
void coop_level_start(uint8_t *mask, uint8_t *first_character, uint8_t *second_character);
void coop_focus(void *process);   // before a thing of the level works: "the player" is the nearest one for it
void coop_unfocus(void);
int coop_rules_slots(void);       // number of players for rules that differ in Mario vs. Luigi: 1 in the campaign
int coop_limit_slots(int slot);   // bits of the players whose camera gets a limit that is set for this one
int coop_purse(int slot);         // whose lives, coins and score
int coop_others_play(int slot);   // 1 = another player is still in the level
void coop_view_center(int slot);
void coop_views_shared(void);
int coop_player_plays(void *player);    // alive and in control of the level's rules, not floating back
int coop_player_returns(void *player);  // floating back
int coop_player_carried(void *player);  // held up by another player
// Scenes with a boss are written for one player, often for the first one. The player who is in the scene: this one, or the
// other one when he is not in the level now.
void *coop_scene_player(void *player);
void *coop_near_player(void);           // the first player in the original, the nearest one in the campaign for several
int coop_scene_over(void *player);      // the scene is over: all who waited go on. 0 = not the campaign for several
void coop_let_out(int slot);            // what held him still has gone away
int coop_arms_up(void *player);         // holds another player over the head
// How the two stand to each other, for the picture: 6 numbers per player. 0 role (1 lifts or throws, 2 is held), 1 steps since he
// was picked up, 2 steps since the throw began or -1, 3 on the ground, 4 speed (4096 = 1 pixel per step), 5 ducks
enum { COOP_CARRY_NUMBERS = 6 };
int coop_carry_list(int32_t *out);      // returns the number of players, 0 = nobody carries
void *coop_player_object(int slot);
void coop_after_player(void *player);
int coop_falls_free(void *player);
void coop_travel(void *player);   // through a pipe or door to another place of the same level
int coop_contact(void *first, void *second);
uint32_t coop_bot(int player);     // buttons of a simple test player, coop_bot.cpp
uint32_t coop_bot_grab(int player, uint32_t seed);  // one who picks up and throws the other all the time
// held, nobody, clock: longest time in steps that a player was held still, that nobody played, that the level's clock stood
typedef struct CoopGrabCount { int32_t picked, released, walls, x, y, frame, held, nobody, clock; } CoopGrabCount;
uint32_t coop_bot_memory(void *memory);   // needs so many bytes, set to 0, before the first bot. Starts with nothing of the game
const CoopGrabCount *coop_bot_count(void);
void coop_bot_check(void);
int coop_bot_area(void);                // tests: number of the area in the level, -1 = none
int coop_bot_go(int area, int entry);  // tests: through a door to another area of the same level, by the game's own way
void coop_bot_power(int power);         // tests: what both wear when the next level starts

#ifdef __cplusplus
}
#endif
