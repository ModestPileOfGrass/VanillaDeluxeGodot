// How a game against or with a partner far away is drawn. Display only: it reads finished steps and never touches the game.
//
// The game guesses the partner's buttons until they arrive, so steps newer than the last confirmed one can still change.
// Drawing the newest guess shows every correction. This view draws each thing at its own moment instead:
//
//   far from the own character   a little in the past, where every step is confirmed: nothing is ever corrected there
//   close enough to touch        the present, like the own character: what you see is what you hit
//   in between                   the delay changes slowly with the distance, so the motion only gets a bit faster or slower
//
// When a correction does change something that is drawn (a partner jumps close by), the thing does not pop to its new
// place. It goes back in time to where its new way begins and catches up: a jump starts on the ground, with the right pose,
// and is a little faster until it is level. It always moves along the real way.
//
// Results that a partner can still change (a defeat, a taken star, damage) are held back until the step is confirmed.
//
// Units: steps of the game as doubles (step 100.5 = in the middle between the states after 100 and 101), places in 1/4096
// pixel with y up, as the game has them. No calls into the game, so it can run in the display's process.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { ACTOR_MAX = 96, ACTOR_STEPS = 64 };

typedef struct ActorRecord {   // one object of the level after one step
    uint32_t id;               // Process id
    uint16_t kind;
    uint8_t slot;              // 0, or 1 + player
    uint8_t life;              // lifecycle of the process
    int32_t x, y, z;
    int16_t rot_x, rot_y;
    int16_t animation;         // of a player, else 0
    uint8_t power, facing;
    uint32_t state;            // of the running action: another number = another action
} ActorRecord;

typedef struct ActorResult {   // of one player after one step
    int32_t lives, coins, score, stars, power, hurt;   // hurt: 1 while damage or a defeat runs
} ActorResult;

typedef struct ActorStep {
    uint32_t step;
    int32_t count;
    ActorRecord actor[ACTOR_MAX];
    ActorResult result[2];
} ActorStep;

// Fills everything but `step` from the running game (sys_actors.cpp, core side). Returns count.
int actors_read(ActorStep *out);
int actors_solid(int32_t x, int32_t y);  // for tests: solid ground at this place

// ---------------------------------------------------------------- the view
typedef struct PartnerRules {
    double near_px, far_px;    // distance to the own character: present below near_px, fully in the past above far_px
    double catch_ms;           // time to catch up 5 steps after a correction (more or less for others). 0 = pop to the new place
    double speed;              // how much faster or slower than real a thing may run while its delay changes, 0.25 = 25 %
    double margin;             // steps further back than the confirmed step, against an uneven connection
    double reach_px;           // how far away a partner can still have something to do with a result
    int hold;                  // 1 = hold back results that are not confirmed
    double ring_px;            // width of a level that is a ring sideways, 0 = none
} PartnerRules;
void partner_rules(PartnerRules *out);  // the normal ones

enum {
    VIEW_OWN = 1,              // the own character
    VIEW_HELD = 2,             // the guess says that it is gone, but that is not certain: draw it, standing still
    VIEW_NEW = 4,              // drawn for the first time
};
typedef struct ViewActor {
    uint32_t id;
    uint32_t flags;
    double step;               // draw the pose of this moment: floor(step) and floor(step) + 1, blended by the fraction
    double x, y, z;            // the place, 1/4096 pixel, already blended
    double here[3];            // its place in the present picture: x - here[0] is how far to move what is drawn there. Equal to
                               // x, y, z when it is not in that picture
    const ActorRecord *from, *to;  // records of both steps. Valid until the next partner_put
} ViewActor;

typedef struct PartnerView PartnerView;
PartnerView *partner_new(void);
void partner_free(PartnerView *v);
void partner_clear(PartnerView *v);              // another scene, another match
void partner_set_rules(PartnerView *v, const PartnerRules *rules);
// Every run of every step, also the ones that replace an older version.
void partner_put(PartnerView *v, const ActorStep *step);
// Once per drawn frame. present: the moment that the own character shows. confirmed: newest step that cannot change any
// more. own: number of the own player. ms: time since the last drawn frame. Returns how many are in out (ACTOR_MAX + 32).
int partner_draw(PartnerView *v, double present, uint32_t confirmed, int own, double ms, ViewActor *out);
// Counters and own damage as they may be shown now (results that are held back look as before).
void partner_results(const PartnerView *v, ActorResult out[2]);
double partner_delay(const PartnerView *v, uint32_t id);  // steps behind the present, for tests

#ifdef __cplusplus
}
#endif
