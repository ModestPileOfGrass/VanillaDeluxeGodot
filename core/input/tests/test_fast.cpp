// Tests of the controller thread without any device: reports are given by hand.
#include <stdio.h>
#include <string.h>
#include "../fast_input.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static int failures;
#define CHECK(ok, what) ((ok) ? (void) 0 : (void) (failures++, printf("FAILED line %d: %s\n", __LINE__, what)))

static volatile LONG calls;
static uint32_t got[4];
static int64_t got_time;
static int16_t got_pen[4][2];
static void on_send(const uint32_t pad[4], const int16_t pen[4][2], int64_t time) {
    memcpy(got, pad, sizeof got);
    memcpy(got_pen, pen, sizeof got_pen);
    got_time = time;
    InterlockedIncrement(&calls);
}

static gc::Pad pads[4];
static void report(uint16_t buttons, int x = 0, int y = 0) {
    pads[0].type = 1;
    pads[0].buttons = buttons;
    pads[0].axis[gc::STICK_X] = (int16_t) x;
    pads[0].axis[gc::STICK_Y] = (int16_t) y;
    fast::on_adapter(pads);
}

int main() {
    enum { A = 1, B = 2, START = 8, RIGHT = 0x10, LEFT = 0x20, UP = 0x40, DOWN = 0x80, R = 0x100, L = 0x200, X = 0x400, Y = 0x800 };
    // The normal bindings of a GameCube port, see core_names.gd. Order: a b select start right left up down r l x y
    fast::Device d = {fast::ADAPTER, 0, 0, 350,
        {{1000, 0}, {1002, 0}, {1009, 0}, {1008, 0}, {1005, 2000}, {1004, 3000}, {1007, 3001}, {1006, 2001}, {2005, 1010}, {2004, 1011}, {1003, 0}, {1001, 0}}};
    fast::set_devices(&d, 1);
    fast::start(on_send);
    Sleep(30);
    CHECK(calls == 0, "nothing is sent while nothing is pressed");
    report(gc::A);
    CHECK(calls == 1 && got[0] == A && got[1] == 0, "A at once, for player 1");
    report(gc::A);
    CHECK(calls == 1, "the same buttons again are not sent");
    report(gc::B | gc::X);
    CHECK(got[0] == (B | Y), "B runs, X jumps");
    report(0, 80, 0);
    CHECK(got[0] == RIGHT, "stick right");
    report(0, 80, 20);
    CHECK(got[0] == RIGHT, "a slightly crooked push is only right");
    report(0, 60, 60);
    CHECK(got[0] == (RIGHT | UP), "diagonal, y goes up on the adapter");
    report(0, 20, 0);
    CHECK(got[0] == 0, "inside the deadzone");
    report(gc::LEFT | gc::RIGHT);
    CHECK(got[0] == 0, "left and right together are nothing");
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    report(gc::START);
    CHECK(got[0] == START && got_time >= t.QuadPart, "the time is the time of the report");
    const uint32_t other[4] = {X, L, 0, 0};
    const int16_t touch[4][2] = {{5, 6}, {-1, -1}, {7, 8}, {-1, -1}};
    fast::set_other(other, touch);
    CHECK(got[0] == (START | X) && got[1] == L, "buttons of other devices are added");
    CHECK(!memcmp(got_pen, touch, sizeof touch), "and the touch of every player");
    d.player = 3;
    fast::set_devices(&d, 1);
    Sleep(60);
    CHECK(got[0] == X && got[2] == START, "the port belongs to player 3 now");
    memset(pads, 0, sizeof pads);
    fast::on_adapter(pads);
    CHECK(got[2] == 0, "unplugged: everything is let go");
    CHECK(fast::virtual_key('A') == 'A' || fast::virtual_key('A') == 'Q', "letters go by their place");
    CHECK(fast::virtual_key(0x40000f) == VK_LEFT && fast::virtual_key(0x400015) == VK_SHIFT, "special keys");
    fast::Device pad = {fast::XPAD, 0, 0, 350, {{1001, 0}, {1000, 0}, {0, 0}, {0, 0}, {2000, 1014}}};
    fast::State s = {};
    s.buttons = 1u << 1;
    s.axis[0] = 1;
    CHECK(fast::actions_of(pad, s) == (A | RIGHT), "Xbox: right button is A, stick right");
    fast::stop();
    CHECK(!fast::running(), "stopped");
    printf(failures ? "%d failures\n" : "controller thread: all tests passed\n", failures);
    return failures != 0;
}
