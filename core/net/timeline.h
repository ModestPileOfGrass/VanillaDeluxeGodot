// The one place that decides which steps the game runs, and with which inputs.
//
// For every step and player there is a best known input: the real one, else a promise (an early input, see latch.h), else a
// guess: the same as before. The timeline remembers what each step really used. As soon as a better input differs from the used one, the game
// goes back to the first such step and runs again from there. It makes no difference whose input it was: the own newest
// button press while a step is already shown ahead, a promise that arrives in the middle of a step, or a late real input.
//
// The real game uses the scheduler of core/platform/ahead.h instead, which works the same way and also makes the pictures and
// the sound. This one is for the tests, and for spectators and repairs that need no pictures.
//
// Two threads: inputs come in on the network thread, plan() and run() belong to the game thread. The owner (Session)
// locks around everything except run().
#pragma once
#include <vector>
#include "net_types.h"

namespace net {

struct Plan {
    Step from = 0, to = -1;          // runs these steps, both included. to < from: nothing to do
    bool back = false;               // goes back to `from` first
    Step shown = -1;                 // steps up to here have been shown before
    Input in[MAX_BACK + 12][MAX_PLAYERS];
    uint32_t sum[MAX_BACK + 12];     // filled by run
    bool failed = false;
    int count() const { return to - from + 1; }
};

struct TimelineStats {
    uint32_t steps = 0;              // new steps shown
    uint32_t again = 0;              // steps that ran again
    uint32_t back = 0;               // times it went back
    uint32_t back_for[MAX_PLAYERS] = {};  // because of this player's input
    uint32_t depth[MAX_BACK + 12] = {};   // how many times it went back that many steps
    uint32_t promises = 0, promises_kept = 0, promises_broken = 0;
};

// For a scheduler outside (core/platform/ahead.h): every input as it becomes known.
struct Event {
    Step step;
    uint8_t player;
    bool real;                       // false = early: the step may still get more
    Input in;
};

class Timeline {
public:
    // true: somebody else runs the game. plan, run and done are not used, inputs come out as events and the other one
    // tells with ran_outside and final_outside how far it is.
    bool outside = false;
    std::vector<Event> events;
    void ran_outside(Step s) { ran_ = s; }
    void final_outside(Step s, uint32_t sum) {
        sum_[s & (RING - 1)] = sum;
        solid_ = s;
    }
    bool redo_wanted() const { return redo_ >= 0; }
    Step take_redo() { const Step r = redo_; redo_ = -1; return r; }

    void begin(int players, int local);

    // ---- inputs
    // The real input of the step after known(player). false = it contradicts one that was given before.
    bool put(int player, Step s, const Input &in);
    void promise(int player, Step s, const Input &in);
    Step known(int player) const { return track_[player].known; }
    Step known_all() const;
    // The player is gone: nothing pressed from this step on.
    void leave(int player, Step from);
    bool left(int player) const { return track_[player].gone >= 0; }
    Step gone(int player) const { return track_[player].gone; }
    Step promised(int player) const { return track_[player].promised; }

    // ---- the game
    Step ran() const { return ran_; }           // newest step of the game
    Step solid() const { return solid_; }       // up to here every step ran with everybody's real inputs
    // What to do so that the game is at `target` with the best known inputs.
    bool plan(Step target, Plan *out);
    static void run(Game &game, Plan *plan);    // without the lock
    void done(const Plan &plan);
    const Input &used(int player, Step s) const { return used_[s & 63][player]; }   // of the last 64 steps
    uint32_t sum(Step s) const { return sum_[s & (RING - 1)]; }
    // The next plan starts again at this step (repair after a difference between two PCs).
    void redo(Step from);
    void restart();                             // the game was started again: everything runs again from step 0
    // Moves solid() on. Also part of plan().
    void settle();

    TimelineStats stats;
    // Every real input since the start, for sending, replays, spectators and a restart.
    const std::vector<Input> &log(int player) const { return track_[player].log; }

private:
    struct Track {
        std::vector<Input> log;      // every real input since step 0
        Step known = -1;
        Step gone = -1;              // first step without this player, -1 = still here
        Step promised = -1;          // step of the newest promise, -1 = none
        Input promise;
    };
    Step first_wrong(int *player) const;
    Track track_[MAX_PLAYERS];
    Input used_[64][MAX_PLAYERS];
    uint32_t sum_[RING];
    int players_ = 0, local_ = 0;
    Step ran_ = -1, solid_ = -1, shown_ = -1, redo_ = -1;
};

}  // namespace net
