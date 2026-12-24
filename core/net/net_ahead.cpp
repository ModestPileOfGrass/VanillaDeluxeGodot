// See net_ahead.h
#include "net_ahead.h"
#include <math.h>
#include <stdlib.h>
#include "ahead.h"
#include "coop.h"
#include "platform.h"
#include "state.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace net {

namespace {
// The scheduler counts in the units of the PC's clock
int64_t counts(Micros us) {
    static LARGE_INTEGER rate;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    return us / 1000000 * rate.QuadPart + us % 1000000 * rate.QuadPart / 1000000;
}
GameHooks sHooks;                        // the scheduler has no room for a pointer of ours
uint32_t sSums[AHEAD_RING];

void run_step(uint32_t, const AheadInput *a) {
    Input in[MAX_PLAYERS];
    for (int p = 0; p < MAX_PLAYERS; p++) in[p].pad = (uint16_t) (a->pad[p] & 0x7fff);
    if (a->touch_x >= 0) in[0].touch = 1, in[0].x = (uint8_t) a->touch_x, in[0].y = (uint8_t) a->touch_y;
    for (int p = 1; p < MAX_PLAYERS; p++)
        if (a->more[p - 1].x >= 0) in[p].touch = 1, in[p].x = (uint8_t) a->more[p - 1].x, in[p].y = (uint8_t) a->more[p - 1].y;
    if (sHooks.run) sHooks.run(in);
    else hw_step(in[0].pad, a->touch_x, a->touch_y);
}
void after_step(uint32_t step, int shown) {
    sSums[step % AHEAD_RING] = net_ahead_checksum();
    if (sHooks.after) sHooks.after(step, shown);
}
}  // namespace

static bool sVersus;
void net_ahead_versus(bool on) { sVersus = on; }
uint32_t net_ahead_checksum() {
    if (!sVersus) return state_checksum();
    const uint64_t h = coop_hash();
    return (uint32_t) (h ^ h >> 32);
}

void NetAhead::feed(const Event &e) {
    for (int k = 0; k < hooks_.seats[e.player]; k++) {
        const Hand &h = e.in.of(k);
        AheadStamp s = {};
        s.step = first_ + (uint32_t) e.step;
        s.player = (uint32_t) (hooks_.first(e.player) + k);
        s.pad = s.held = h.pad;
        s.touch_x = h.touch ? h.x : (int16_t) -1;
        s.touch_y = h.touch ? h.y : (int16_t) -1;
        s.pen = h.touch;
        ahead_partner(&s);
        if (e.real) ahead_partner_done(s.player, s.step);
    }
}

int NetAhead::work(Micros now) {
    Outside o;
    session_.take(&o);
    if (!o.playing) return 0;
    if (!started_) {
        sHooks = hooks_;
        AheadConfig c = {};
        c.rate = counts(1000000);
        c.steps_per_second = 1e6 / o.period;
        c.show = hooks_.show;
        c.back = o.back;
        c.remote = (1u << hooks_.first(o.players)) - 1;
        c.run = run_step;
        c.before = hooks_.before;
        c.after = after_step;
        first_ = hw_frame - (uint32_t) told_;      // after a rebuild the game is already at step told_
        if (ahead_start(&c, counts(o.at + (Micros) ((told_ + 1 - o.clock) * o.period)))) return 0;
        started_ = true;
        o.events.clear();
        for (int p = 0; p < o.players; p++) {
            Event e;
            for (e.step = told_ + 1, e.player = (uint8_t) p, e.real = true; session_.real_input(p, e.step, &e.in); e.step++) o.events.push_back(e);
        }
    }
    for (int p = 0; p < o.players; p++)
        if (o.gone[p] >= 0) {
            feed({o.gone[p], (uint8_t) p, false, Input()});
            for (int k = 0; k < hooks_.seats[p]; k++) ahead_partner_done((uint32_t) (hooks_.first(p) + k), first_ + (uint32_t) told_ + 0x40000000);
        }
    // Follow the session's clock
    const Step next = (Step) floor(o.clock) + 1;
    const int64_t due = counts(o.at + (Micros) ((next - o.clock) * o.period / o.rate));
    const int64_t off = due - ahead_step_time(first_ + (uint32_t) next);
    if (llabs(off) > counts(20)) ahead_shift_clock(off);

    if (o.rebuild || o.redo >= 0) {
        if (!o.rebuild) {
            // First a description of the different game, for the report
            static char text[32768];
            if (state_load(first_ + (uint32_t) o.redo) == 0) session_.different(o.redo, text, state_describe(text, sizeof text));
        }
        if (o.redo >= 0 && o.redo <= told_) told_ = o.redo - 1;
        // Back to the last step that was equal, and on from there with a fresh scheduler
        if (o.rebuild || state_load(first_ + (uint32_t) told_) != 0) rebuild();
        else {
            ahead_stop();
            started_ = false;
        }
        return AHEAD_DID_RUN;
    }
    if (early_back) {
        for (auto &e : o.events) feed(e);
    } else {
        wait_.insert(wait_.end(), o.events.begin(), o.events.end());
        const uint32_t d = ahead_due_step(counts(now));
        for (auto &e : wait_)
            if (d != wait_due_) feed(e);
        if (d != wait_due_) wait_.clear();
        wait_due_ = d;
    }
    ahead_keep_from(first_ + (uint32_t) o.keep - 1);     // the save before step `keep` runs
    const int did = ahead_work(counts(now));
    if (did & (AHEAD_NEW_FINAL | AHEAD_DID_RUN)) {
        const uint32_t live = ahead_live_step(), d = ahead_due_step(counts(now));
        session_.ran((Step) ((int32_t) (live - d) < 0 ? live - first_ : d - first_));
        while ((int32_t) (ahead_final_step() - (first_ + (uint32_t) told_ + 1)) >= 0) {
            told_++;
            session_.final(told_, sSums[(first_ + (uint32_t) told_) % AHEAD_RING]);
        }
    }
    return did;
}

// The game's own restarts (minigames) are done by ahead.cpp after a final step, which is the same one on every PC. The saves
// from before are gone then, so a repair that has to go back behind a restart ends up here.
// The game starts again and runs all known inputs. Slow, but it needs nothing from the old memory.
bool NetAhead::rebuild() {
    ahead_stop();
    state_close();
    if (!session_.prepare || !session_.prepare(session_.prepare_user, session_.setup())) return false;
    // told_ is the last step that was final here
    const int draw = hw_no_draw;
    hw_no_draw = 1;
    for (Step s = 0; s <= told_; s++) {
        Input in[MAX_PLAYERS], pc;
        for (int p = 0; p < MAX_PLAYERS; p++)
            if (session_.real_input(p, s, &pc))
                for (int k = 0; k < hooks_.seats[p] && hooks_.first(p) + k < MAX_PLAYERS; k++) (Hand &) in[hooks_.first(p) + k] = pc.of(k);
        if (hooks_.run) hooks_.run(in);
        else hw_step(in[0].pad, in[0].touch ? in[0].x : -1, in[0].y);
    }
    hw_no_draw = draw;
    started_ = false;    // the next work() starts the scheduler here
    return true;
}

void NetAhead::stop() {
    if (!started_) return;
    ahead_stop();
    started_ = false;
}

}  // namespace net
