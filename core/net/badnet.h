// A bad internet connection for tests: delay, jitter, loss (single and in bursts), copies, wrong order, short breaks.
#pragma once
#include <vector>
#include "net_types.h"

namespace net {

struct BadNetSettings {
    double delay_ms = 0;            // one way
    double jitter_ms = 0;           // extra, 0 .. 2 * jitter, average jitter. Overtaking happens by itself
    double loss = 0;                // 0..1, single packets
    double burst = 0;               // chance per packet that the next few packets get lost, too
    double copies = 0;              // chance that a packet arrives twice
    double late = 0;                // chance that a packet needs 30 ms more
    double break_every_s = 0;       // nothing arrives for break_ms, about every so many seconds
    double break_ms = 0;
    uint64_t seed = 1;
};

class BadNet {
public:
    struct Packet { Micros at; int to; std::vector<uint8_t> data; };
    explicit BadNet(const BadNetSettings &s = BadNetSettings()) : set(s), random_(s.seed) {}
    BadNetSettings set;
    int sent = 0, lost = 0;

    void put(int to, const uint8_t *data, int size, Micros now) {
        sent++;
        if (set.break_every_s > 0) {
            if (!next_break_) next_break_ = now + (Micros) (set.break_every_s * 1e6 * (0.5 + random_.unit()));
            if (now >= next_break_ + (Micros) (set.break_ms * 1000)) next_break_ = 0;
            else if (now >= next_break_) { lost++; return; }
        }
        if (burst_left_ > 0) { burst_left_--; lost++; return; }
        if (random_.unit() < set.burst) burst_left_ = 2 + (int) random_.below(5);
        if (random_.unit() < set.loss) { lost++; return; }
        for (int n = random_.unit() < set.copies ? 2 : 1; n > 0; n--) {
            double ms = set.delay_ms + set.jitter_ms * 2 * random_.unit();
            if (random_.unit() < set.late) ms += 30;
            waiting_.push_back({now + (Micros) (ms * 1000), to, std::vector<uint8_t>(data, data + size)});
        }
    }
    // The next packet that has arrived by now, earliest first
    bool take(Micros now, Packet *out) {
        size_t best = waiting_.size();
        for (size_t i = 0; i < waiting_.size(); i++)
            if (waiting_[i].at <= now && (best == waiting_.size() || waiting_[i].at < waiting_[best].at)) best = i;
        if (best == waiting_.size()) return false;
        *out = waiting_[best];
        waiting_.erase(waiting_.begin() + (long) best);
        return true;
    }

private:
    Random random_;
    std::vector<Packet> waiting_;
    int burst_left_ = 0;
    Micros next_break_ = 0;
};

}  // namespace net
