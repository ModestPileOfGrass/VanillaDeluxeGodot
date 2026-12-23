// Turns a stream of button readings (about 1000 per second) into one input per step, without losing short presses.
//
// The first change of a button after a step decides what that button is in the next step. Later changes of the same button
// have to wait for the step after it. So a change can be told to the other players the moment it happens, together with
// the step it counts for, and it is never taken back. A press and release within one step still counts as pressed.
#pragma once
#include "net_types.h"

namespace net {

class Latch {
public:
    // A new reading. true = the input of the next step became a different one: worth telling the others now.
    bool read(const Input &now) {
        live_ = now;
        return apply();
    }
    // The step takes place: returns its input.
    Input commit() {
        done_ = next_;
        fixed_ = 0;
        apply();
        return done_;
    }
    const Input &next() const { return next_; }  // what the next step gets if nothing else changes
    uint16_t fixed() const { return fixed_; }    // buttons that are certain in next(), bit 15 = the pen
    void reset() { *this = Latch(); }

private:
    enum : uint16_t { PEN = 0x8000 };
    static uint16_t bits(const Input &i) { return (uint16_t) ((i.pad & 0x7fff) | (i.touch ? PEN : 0)); }
    bool apply() {
        const Input before = next_;
        const uint16_t was = bits(done_), is = bits(live_);
        const uint16_t open = (uint16_t) ~fixed_;
        const uint16_t changed = (uint16_t) ((was ^ is) & open);
        const bool pen_was_fixed = fixed_ & PEN;
        fixed_ |= changed;
        const uint16_t value = (uint16_t) ((bits(next_) & (fixed_ & ~changed)) | (is & changed) | (was & ~fixed_));
        next_.pad = value & 0x7fff;
        next_.touch = value & PEN ? 1 : 0;
        if (!next_.touch) next_.x = next_.y = 0;
        else if (!pen_was_fixed && live_.touch) next_.x = live_.x, next_.y = live_.y;  // the place may move while it is down
        return next_ != before;
    }
    Input done_, next_, live_;
    uint16_t fixed_ = 0;
};

}  // namespace net
