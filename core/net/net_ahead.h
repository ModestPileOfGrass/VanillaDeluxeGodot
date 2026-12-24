// Connects a session with the scheduler of the real game (core/platform/ahead.h): there is one scheduler for the preview
// of the own buttons, for the guesses about the partner and for the corrections.
//
// The session decides which step every button counts for and when a step is due. All players, the own one too, are given to
// the scheduler as "buttons from elsewhere", so there is one authority and no race between two threads.
#pragma once
#include "session.h"

namespace net {

struct GameHooks {
    // Runs the game's next step with everybody's buttons, in[player]. NULL = hw_step with the buttons of player 1.
    void (*run)(const Input in[MAX_PLAYERS]) = nullptr;
    void (*before)(uint32_t step, int shown) = nullptr;      // see AheadConfig
    void (*after)(uint32_t step, int shown) = nullptr;
    int show = 2;
    int seats[MAX_PLAYERS] = {1, 1, 1, 1};     // players at each PC: Config::seats. The game counts them one after the other
    int first(int pc) const { int n = 0; for (int i = 0; i < pc; i++) n += seats[i]; return n; }
};

// The number that must be equal on all PCs after every step. Mario vs. Luigi has its own, because every PC shows another
// player's view there.
uint32_t net_ahead_checksum();
void net_ahead_versus(bool on);

class NetAhead {
public:
    NetAhead(Session &session, const GameHooks &hooks) : session_(session), hooks_(hooks) {}
    ~NetAhead() { stop(); }
    // Game thread, in a loop. Returns AHEAD_DID_* bits, 0 = nothing to do now.
    int work(Micros now);
    void stop();
    void show(void (*before)(uint32_t, int), void (*after)(uint32_t, int)) { hooks_.before = before, hooks_.after = after; }
    bool started() const { return started_; }
    uint32_t first() const { return first_; }        // number of the scheduler's step that is step 0 of the session
    bool early_back = true;                          // false: early inputs of others wait for the next step (tests)

private:
    bool rebuild();
    void feed(const Event &e);
    Session &session_;
    GameHooks hooks_;
    bool started_ = false;
    uint32_t first_ = 0;
    Step told_ = -1;                                 // final steps told to the session
    std::vector<Event> wait_;
    uint32_t wait_due_ = 0;
};

}  // namespace net
