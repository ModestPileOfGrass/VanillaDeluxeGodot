// Reads the controllers on a thread of its own, about 1000 times per second, and tells the game about every change at
// once, with the time it was read. Drawing does not have to come first: a press reaches the game within a millisecond.
//
//   GameCube adapter   every report, the moment it arrives (up to 1000 per second, gc_adapter.h)
//   Xbox controllers   XInput, once per millisecond. The controller itself sends 125 to 1000 reports per second
//   keyboard           once per millisecond, only while a window of this program is in front
//   everything else    (PlayStation, Switch, other pads) the engine reads them once per drawn frame; set_other()
//
// The rules for "pressed" are those of scripts/core/core_device.gd.
#pragma once
#include <stdint.h>
#include "gc_adapter.h"

namespace fast {

enum Kind { KEYBOARD = 0, ADAPTER = 1, XPAD = 2 };
enum { ACTIONS = 12, SLOTS = 2, MAX_DEVICES = 16, DEVICE_NUMBERS = 4 + ACTIONS * SLOTS };

// A binding as a number: 0 = nothing, 1000 + n = button n, 2000 + n = axis n plus, 3000 + n = axis n minus,
// 1000000 + k = key k (the engine's number of a physical key).
struct Device {
    int32_t kind, index;    // index: adapter port or XInput number, 0..3
    int32_t player;         // 0 = everybody, 1..4
    int32_t deadzone;       // thousandths
    int32_t binding[ACTIONS][SLOTS];  // in the order of the DS buttons, PADB_*
};
static_assert(sizeof(Device) == DEVICE_NUMBERS * 4, "numbers from the engine are copied as they are");

struct State {              // of one controller, for the rules
    uint32_t buttons;       // bit n = button n
    float axis[6];          // sticks -1..1 with y down, triggers 0..1
};
uint32_t actions_of(const Device &d, const State &s);   // PADB_* bits. Keyboard: not used
State state_of(const gc::Pad &p);
int virtual_key(int engine_key);                        // Windows key for an engine key, 0 = unknown

// send is called from the reading thread for every change: buttons of the 4 players, where each touches (x < 0: none), time (QueryPerformanceCounter).
typedef void (*Send)(const uint32_t pad[4], const int16_t pen[4][2], int64_t time);
void start(Send send);
void stop(void);
bool running(void);
void set_devices(const Device *list, int count);
// Buttons of the devices that only the engine can read, and where the 4 players touch (x < 0: none).
void set_other(const uint32_t pad[4], const int16_t pen[4][2]);
void set_focused(bool on);          // keyboard and Xbox controllers count only while this is true
void on_adapter(const gc::Pad pads[4]);  // listener for gc::Service
int xpad_index(void);               // the only connected XInput controller, -1 = none or more than one
struct Stats { int looks_per_second; uint32_t changes; };
Stats stats(void);

}  // namespace fast
