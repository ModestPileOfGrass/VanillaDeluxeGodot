// The scheduler: decides which step of the game runs when, with which buttons, and when a step has to run again.
// It serves both the run-ahead (what you see is the step that is happening now) and online play (a partner's buttons
// arrive late, so steps are run with a guess and corrected). Nothing else may call hw_step() while it is running.
//
// Step k is due at its time: clock start + k / 60 s. At any moment
//   k <= final              all players' buttons are known, the step was run with them. It can never change again
//   final < k <= due        predicted: its time has come, but a partner's buttons for it are still missing
//   due < k <= due + show   preview: its time has not come. It runs with the buttons held right now
//   one more                prepared in idle time, so that the next picture is ready before it is needed
// In a game for one, final == due. Physics, random numbers, saves and sound of the due steps are exactly those of a game
// without previews: a step that ran as a preview with the right buttons simply becomes the real one, any other is run
// again from the saved state before it.
//
// Buttons that arrive (from this PC or from a partner, for any step that is not final, at any moment) are put into the
// table with ahead_input(). The next ahead_work() goes back to the first step that ran with other buttons and runs again
// up to now. That takes 1 to 3 ms, so it can happen in the middle of a step's time on the screen.
//
// What is on the screen: hw_step(k) makes the picture of the state after step k - 1, as the console did. So the
// picture of step k + 1 shows step k. During the time from due(N) to due(N + 1) the display moves from the picture of
// step N + show - 1 to the picture of step N + show:
//   show 0   blend of the last two pictures. Always one step late, no preview needed
//   show 1   timing of the console: a press is seen one step after the game used it
//   show 2   default. The state that the game reaches at this moment. A press is seen in the next displayed frame
//   show 3   everything one more step (16.7 ms) earlier than it happens, to make up for a slow screen. A press then also
//            corrects motion that was already shown, up to one step of it. Option, never the default
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    AHEAD_PLAYERS = 4,
    AHEAD_RING = 64,        // steps whose data is kept
    AHEAD_MAX_BACK = 24,    // most steps that can be corrected
    AHEAD_MAX_SHOW = 4,
    AHEAD_SOUND = 768,      // most sound frames of one step: 3 or 4 passes of the driver, 170.5 each
    AHEAD_STEER = 96,
};

// Buttons of one step. Players that nobody has are 0.
typedef struct AheadInput {
    uint32_t pad[AHEAD_PLAYERS];   // PADB_*
    int16_t touch_x, touch_y;      // player 1. touch_x < 0: no touch
    struct { int16_t x, y; } more[AHEAD_PLAYERS - 1];  // the same for players 2 to 4
} AheadInput;

// How far an object's place in the first version of a step was from its place in this version. See AheadPicture.
typedef struct AheadSteer {
    uint32_t id;            // Process id of the object (state_objects); AHEAD_CAMERA = the camera
    int32_t x, y, z;        // first place minus this place, 4096 = 1 pixel, y up like the game
} AheadSteer;
enum { AHEAD_CAMERA = 0xffffffffu };

typedef struct AheadConfig {
    int64_t rate;           // clock counts per second of all times here
    double steps_per_second;  // 60
    int show;               // 0..AHEAD_MAX_SHOW, see above. Can be changed at any time
    int back;               // how many steps can be corrected, 0..AHEAD_MAX_BACK. A game for one: 0
    uint32_t local;         // bit per player: whose buttons come from this PC
    uint32_t remote;        // bit per player: whose buttons arrive later
    int delay;              // steps between a local press and the step it counts for (online play), normally 0
    // Runs the game. NULL = hw_step with player 1's buttons.
    void (*run)(uint32_t step, const AheadInput *input);
    // Around every run. shown = 1: this step's picture and lists will be displayed. NULL = nothing to do.
    void (*before)(uint32_t step, int shown);
    void (*after)(uint32_t step, int shown);
} AheadConfig;

// ---------------------------------------------------------------- start and stop
int ahead_start(const AheadConfig *config, int64_t now);  // after hw_boot. The next step is due at `now`. 0 = ok
void ahead_stop(void);
void ahead_pause(int on, int64_t now);   // the time in between does not count
void ahead_set_show(int show);
void ahead_restart(int64_t now);         // the game was changed from outside (state_import): goes on from hw_frame
// Puts the game's memory to the last final step and throws the previews away (they are made again by the next
// ahead_work). Before state_export, state_checksum or anything else that reads the game itself. Returns that step.
uint32_t ahead_settle(void);
void ahead_shift_clock(int64_t counts);  // online play: later (+) or earlier (-), to stay level with the partner

// ---------------------------------------------------------------- buttons of this PC: stamped once, at once
// The controller thread calls ahead_stamp() for every change, about 1000 times per second at most. The change belongs to
// the first step that is not due yet (plus `delay`), and that never changes afterwards: the first change of a button
// after a step decides what the button is in the next step, a second change waits for the step after that. So neither a
// very short press nor a very short release is lost, and a change can be sent to a partner at once.
typedef struct AheadStamp {
    uint32_t number;        // 1, 2, 3 ...
    uint32_t step;          // counts from this step on
    int64_t time;           // when it was read
    uint32_t player;
    uint32_t held;          // buttons down now: for the steps after `step`
    uint32_t pad;           // buttons of `step`
    int16_t touch_x, touch_y;  // of `step`, touch_x < 0: none
    uint32_t pen;           // 1: the pen is still down after it
} AheadStamp;
// Any thread, one caller at a time per player. Returns the number, 0 = nothing changed.
uint32_t ahead_stamp(uint32_t player, uint32_t held, int touch_x, int touch_y, int64_t time);
// Any thread, for the network: the next change after number `after`. 1 = filled, 0 = there is none yet. Send it at once:
// the partner gives step, pad and held to ahead_partner().
int ahead_next_stamp(uint32_t after, AheadStamp *out);

// ---------------------------------------------------------------- buttons from elsewhere. Owner thread
// All buttons of one player for one step, for good. known = 0: an early change that arrived before the step was complete;
// it may be followed by others for the same step.
void ahead_input(uint32_t step, uint32_t player, uint32_t pad, int known);
// A partner's stamped change: sets `step` to pad and guesses `held` for the steps after it. The partner says with
// ahead_partner_done() that no more changes come for steps up to this one.
void ahead_partner(const AheadStamp *change);
void ahead_partner_done(uint32_t player, uint32_t step);

// ---------------------------------------------------------------- work. Owner thread
enum {
    AHEAD_DID_RUN = 1,      // something ran
    AHEAD_DID_CORRECT = 2,  // steps ran again
    AHEAD_NEW_PICTURE = 4,  // ahead_picture() has something new
    AHEAD_NEW_SOUND = 8,    // ahead_take_sound() has something new
    AHEAD_NEW_FINAL = 16,   // steps became final
};
// Does the most urgent piece of work and returns what it was, 0 = nothing to do now. Call it again until it returns 0.
int ahead_work(int64_t now);
int64_t ahead_next_time(void);           // when something is due without a new press. Sleep until then or until a press

// Online play: keep the saves from this step on although they are final, to repair a difference between two PCs
// (state_load, then ahead_restart). At most STATE_MAX_SAVES are kept, and none from before a reset of the console.
void ahead_keep_from(uint32_t step);

uint32_t ahead_due_step(int64_t now);    // newest step whose time has come
uint32_t ahead_final_step(void);
int ahead_to_go(void);                   // inside before() and after(): steps from this one to the next one that is shown
uint32_t ahead_live_step(void);          // where the game's memory is now (hw_frame)
int64_t ahead_step_time(uint32_t step);  // when it is due

// ---------------------------------------------------------------- what to display
// The picture (lists) of `step` with the previous one as its start belongs to the time from..to: at time T show
// prev + (now - prev) * (T - from) / (to - from), not beyond 1.
// When the same step is made again with other buttons, version goes up. The display takes the new picture at once. So that
// nothing jumps, it adds what is left of the difference to the places of the objects and lets it run out within two
// displayed frames (at most 8 ms). steer[] is there for that: the difference between the version it drew last and the new
// one is steer of the new version minus steer of the old one. AheadView below does all of this.
typedef struct AheadPicture {
    uint32_t step, version;
    int64_t from, to;
    int64_t input_time;     // newest press that can be seen in it (AheadStamp.time), 0 = none yet
    int steer_count;
    AheadSteer steer[AHEAD_STEER];
    uint32_t before_version;    // the same for the picture before this one
    int before_count;
    AheadSteer before[AHEAD_STEER];
} AheadPicture;
const AheadPicture *ahead_picture(uint32_t step);  // NULL = not made (yet)
uint32_t ahead_shown_step(int64_t time);           // which step's picture belongs to this moment

// ---------------------------------------------------------------- what leaves the game: only from steps that are due
// Sound of the due steps, in order, each step once. Returns frames (32728.5 Hz stereo).
int ahead_take_sound(int16_t *stereo, int max_frames);
// The save chip as of the last final step. Returns a number that goes up when the game saved.
uint32_t ahead_save_data(uint8_t out[0x2000]);
// Buttons a step ran with (its newest run). 0 = ok, 1 = not kept any more.
int ahead_used_input(uint32_t step, AheadInput *out);

// The display's side, for one place where pictures are drawn. Plain numbers, no calls into the game: the display may keep
// it in another process. Call ahead_view() once per drawn frame.
typedef struct AheadView {
    uint32_t step, version;      // drawn last
    double share;
    int64_t time;
    int steer_count;             // of the version drawn last
    AheadSteer steer[AHEAD_STEER];
    int rest_count;              // what is still left to run out, at rest_time
    AheadSteer rest[AHEAD_STEER];
    int64_t rest_time;
} AheadView;
// picture: the newest version of the step that belongs to `time` (or the newest there is, if that one is late).
// frame: time from one drawn frame to the next. rate: clock counts per second.
// Returns share (0..1): draw prev + (now - prev) * share, and add out[] (as many as *count) to the places of these objects.
double ahead_view(AheadView *view, const AheadPicture *picture, int64_t time, int64_t frame, int64_t rate, AheadSteer *out, int *count);

typedef struct AheadStats {
    uint32_t steps;         // due steps so far
    uint32_t runs;          // hw_step calls
    uint32_t corrections;   // times it went back
    uint32_t steps_again;   // steps run again
    uint32_t late;          // steps that were due before the game could run them
    uint32_t restarts;      // resets of the console by the game (minigames). Nothing can go back behind one
    uint32_t too_old;       // corrections for steps that were already final or gone: a bug, or a broken connection
    double run_us;          // average time of a step, recent
    double react_us;        // recent average: from the start of ahead_work with a new press to the finished picture
} AheadStats;
void ahead_get_stats(AheadStats *out);

#ifdef __cplusplus
}
#endif
