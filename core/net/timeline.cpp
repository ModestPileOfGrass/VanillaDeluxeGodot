// See timeline.h
#include "timeline.h"

namespace net {

void Timeline::begin(int players, int local) {
    players_ = players;
    local_ = local;
    for (auto &t : track_) t = Track();
    ran_ = solid_ = shown_ = -1;
    redo_ = -1;
    stats = TimelineStats();
    events.clear();
}

bool Timeline::put(int player, Step s, const Input &in) {
    Track &t = track_[player];
    if (s < 0) return true;
    if (s <= t.known) return t.log[(size_t) s] == in;
    if (s != t.known + 1 || (t.gone >= 0 && s >= t.gone)) return true;  // the sender repeats all from known + 1 on: nothing is lost
    if (t.promised == s) {
        stats.promises_kept += t.promise == in;
        stats.promises_broken += t.promise != in;
        t.promised = -1;
    }
    t.known = s;
    t.log.push_back(in);
    if (outside) events.push_back({s, (uint8_t) player, true, in});
    return true;
}

void Timeline::promise(int player, Step s, const Input &in) {
    Track &t = track_[player];
    if (s <= t.known || s < t.promised || s > t.known + 64 || t.gone >= 0) return;
    if (t.promised != s) stats.promises++;
    if (outside && (t.promised != s || t.promise != in)) events.push_back({s, (uint8_t) player, false, in});
    t.promised = s;
    t.promise = in;
}

Step Timeline::known_all() const {
    Step k = 0x7fffffff;
    for (int p = 0; p < players_; p++)
        if ((track_[p].gone < 0 || track_[p].known + 1 < track_[p].gone) && track_[p].known < k) k = track_[p].known;
    return k;
}

void Timeline::leave(int player, Step from) {
    Track &t = track_[player];
    if (t.gone >= 0) return;
    t.gone = from;
    t.promised = -1;
}

Step Timeline::first_wrong(int *player) const {
    Step first = redo_ >= 0 && redo_ <= ran_ ? redo_ : 0x7fffffff;
    *player = -1;
    for (int p = 0; p < players_; p++) {
        const Track &t = track_[p];
        for (Step k = solid_ + 1; k <= ran_ && k < first; k++) {
            const Input &u = used_[k & 63][p];
            bool wrong = false;
            if (t.gone >= 0 && k >= t.gone) wrong = u != Input();
            else if (k <= t.known) wrong = u != t.log[(size_t) k];
            else if (k == t.promised) wrong = u != t.promise;
            if (wrong) {
                first = k;
                *player = p;
            }
        }
    }
    return first;
}

bool Timeline::plan(Step target, Plan *o) {
    int who;
    settle();
    const Step wrong = first_wrong(&who);
    *o = Plan();
    o->back = wrong <= ran_;
    o->from = o->back ? wrong : ran_ + 1;
    o->to = target > ran_ || !o->back ? target : ran_;
    o->shown = shown_;
    const int room = (int) (sizeof o->in / sizeof o->in[0]);
    if (o->to >= o->from + room) o->to = o->from + room - 1;
    if (o->to < o->from) return false;
    if (o->back) {
        stats.back++;
        if (who >= 0) stats.back_for[who]++;
        const int depth = ran_ - wrong + 1;
        stats.depth[depth < room ? depth : room - 1]++;
        redo_ = -1;
    }
    for (int p = 0; p < players_; p++) {
        const Track &t = track_[p];
        Input now;
        Step k = t.known + 1;
        if (k > o->from) k = o->from;
        if (k > t.known && t.known >= 0) now = t.log[(size_t) t.known];
        for (; k <= o->to; k++) {
            if (t.gone >= 0 && k >= t.gone) now = Input();
            else if (k <= t.known) now = t.log[(size_t) k];
            else if (k < o->from) now = used_[k & 63][p];
            else if (k == t.promised) now = t.promise;
            // else: still the same
            if (k >= o->from) o->in[k - o->from][p] = now;
        }
    }
    return true;
}

void Timeline::run(Game &game, Plan *plan) {
    if (plan->back && !game.load(plan->from)) {
        plan->failed = true;
        return;
    }
    for (Step k = plan->from; k <= plan->to; k++) {
        if (k != plan->from || !plan->back) game.save(k);
        game.run(k, plan->in[k - plan->from], k <= plan->shown);
        plan->sum[k - plan->from] = game.checksum();
    }
}

void Timeline::done(const Plan &plan) {
    if (plan.failed) return;
    for (Step k = plan.from; k <= plan.to; k++) {
        for (int p = 0; p < MAX_PLAYERS; p++) used_[k & 63][p] = plan.in[k - plan.from][p];
        sum_[k & (RING - 1)] = plan.sum[k - plan.from];
        if (k <= shown_) stats.again++;
        else stats.steps++;
    }
    ran_ = plan.to;
    if (ran_ > shown_) shown_ = ran_;
    if (plan.from <= solid_) solid_ = plan.from - 1;
    settle();
}

void Timeline::settle() {
    if (outside) return;
    for (; solid_ < ran_; solid_++) {
        const Step k = solid_ + 1;
        for (int p = 0; p < players_; p++) {
            const Track &t = track_[p];
            if (t.gone >= 0 && k >= t.gone) {
                if (used_[k & 63][p] != Input()) return;
            } else if (k > t.known || used_[k & 63][p] != t.log[(size_t) k]) return;
        }
    }
}

void Timeline::redo(Step from) {
    if (redo_ < 0 || from < redo_) redo_ = from;
    if (from <= solid_) solid_ = from - 1;
}

void Timeline::restart() {
    ran_ = solid_ = -1;
    redo_ = -1;
}

}  // namespace net
