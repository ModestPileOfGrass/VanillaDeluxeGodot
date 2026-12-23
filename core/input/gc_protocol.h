// GameCube controller adapter for Wii U: report format and neutral position. No USB code here, so it can be tested
// without any device.
//
// Written for this project from the documented protocol (USB id 057E:0337):
//   host sends 13                     the adapter starts sending reports
//   host sends 11 m1 m2 m3 m4         motor off (0) or on (1) for each port
//   adapter sends 37 bytes            21, then 9 bytes per port:
//     0  status: bit 4 wired, bit 5 wireless, bit 2 second USB plug present (power for the motors)
//     1  bits 0..7: A B X Y, left right down up
//     2  bits 0..3: Start Z R L (the clicks at the end of the triggers)
//     3..8  stick x y, C stick x y, trigger L R (raw, 0..255)
#pragma once
#include <stdint.h>

namespace gc {

enum { VENDOR = 0x057e, PRODUCT = 0x0337, REPORT_SIZE = 37, REPORT_ID = 0x21, CMD_START = 0x13, CMD_RUMBLE = 0x11 };

// Bits of Pad::buttons, in the order of the report.
enum Button : uint16_t {
    A = 1 << 0, B = 1 << 1, X = 1 << 2, Y = 1 << 3, LEFT = 1 << 4, RIGHT = 1 << 5, DOWN = 1 << 6, UP = 1 << 7,
    START = 1 << 8, Z = 1 << 9, R = 1 << 10, L = 1 << 11,
};
enum Axis { STICK_X, STICK_Y, C_X, C_Y, TRIGGER_L, TRIGGER_R, AXES };

struct Pad {
    uint8_t type;         // 0 = nothing plugged in, 1 = wired, 2 = wireless
    uint8_t motor_power;  // 1 when the second USB plug gives power for rumble
    uint16_t buttons;
    int16_t axis[AXES];   // sticks -128..127 (y up), triggers 0..255, all measured from the neutral position
};

// Learns where the sticks and triggers of one controller rest.
// The adapter sends raw positions, so the neutral point has to be measured when a controller is plugged in. A stick
// that is being held at that moment must not become the new centre: until the controller has rested near the middle for
// a few reports, the middle of the range is used instead.
class Neutral {
public:
    void forget();
    void see(const uint8_t raw[AXES]);  // one report
    bool measured() const { return measured_; }
    int value(int axis) const { return value_[axis]; }

private:
    uint8_t value_[AXES] = {128, 128, 128, 128, 0, 0};
    uint8_t first_[AXES] = {};
    int calm_ = 0;
    bool measured_ = false;
};

// Reads one report. Returns false and changes nothing if it is not a complete one.
bool decode(const uint8_t *report, int size, Neutral neutral[4], Pad out[4]);

}  // namespace gc
