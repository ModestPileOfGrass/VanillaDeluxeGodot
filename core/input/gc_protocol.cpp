#include "gc_protocol.h"
#include <string.h>

namespace gc {
namespace {

// GUESS: limits chosen from typical controllers, not measured on a set of real ones.
const int CENTRE_RANGE = 40;    // a resting stick is within this distance of 128
const int TRIGGER_REST = 80;    // a resting trigger is below this
const int JITTER = 3;           // how much a resting axis may move
const int CALM_REPORTS = 6;     // reports in a row that must agree (6 to 48 ms, depending on the adapter)

int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

bool rests_near_middle(const uint8_t *raw) {
    for (int i = STICK_X; i <= C_Y; i++) {
        const int d = raw[i] - 128;
        if (d > CENTRE_RANGE || d < -CENTRE_RANGE) return false;
    }
    return raw[TRIGGER_L] < TRIGGER_REST && raw[TRIGGER_R] < TRIGGER_REST;
}

}  // namespace

void Neutral::forget() {
    *this = Neutral();
}

void Neutral::see(const uint8_t raw[AXES]) {
    if (measured_) return;
    if (!rests_near_middle(raw)) {
        calm_ = 0;
        return;
    }
    bool still = calm_ > 0;
    for (int i = 0; i < AXES && still; i++) {
        const int d = raw[i] - first_[i];
        still = d <= JITTER && d >= -JITTER;
    }
    if (!still) {
        memcpy(first_, raw, sizeof first_);
        calm_ = 1;
        return;
    }
    if (++calm_ < CALM_REPORTS) return;
    memcpy(value_, raw, sizeof value_);
    measured_ = true;
}

bool decode(const uint8_t *report, int size, Neutral neutral[4], Pad out[4]) {
    if (size < REPORT_SIZE || report[0] != REPORT_ID) return false;
    for (int port = 0; port < 4; port++) {
        const uint8_t *r = report + 1 + port * 9;
        Pad &pad = out[port];
        memset(&pad, 0, sizeof pad);
        pad.type = (r[0] & 0x10) ? 1 : (r[0] & 0x20) ? 2 : 0;
        if (!pad.type) {
            neutral[port].forget();
            continue;
        }
        pad.motor_power = (r[0] >> 2) & 1;
        pad.buttons = (uint16_t) (r[1] | (r[2] & 0x0f) << 8);
        const uint8_t *raw = r + 3;
        neutral[port].see(raw);
        for (int i = STICK_X; i <= C_Y; i++) pad.axis[i] = (int16_t) clamp(raw[i] - neutral[port].value(i), -128, 127);
        for (int i = TRIGGER_L; i <= TRIGGER_R; i++) pad.axis[i] = (int16_t) clamp(raw[i] - neutral[port].value(i), 0, 255);
    }
    return true;
}

}  // namespace gc
