#include "fast_input.h"
#include <math.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>

namespace fast {
namespace {

const float SECTOR = 0.3827f;      // sin(22.5 degrees), see core_device.gd
const float TRIGGER_ON = 0.3f;
const float STICK_FULL = 100.0f, TRIGGER_FULL = 180.0f;
const DWORD LOOK_FOR_PADS_MS = 1500;  // asking for a controller that is not there takes long

SRWLOCK lock = SRWLOCK_INIT;       // guards everything below
struct Locked {
    Locked() { AcquireSRWLockExclusive(&lock); }
    ~Locked() { ReleaseSRWLockExclusive(&lock); }
};
Device device[MAX_DEVICES];
int devices;
uint32_t other[4];
int16_t pens[4][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};
gc::Pad adapter[4];
State xpad[4];
bool xpad_there[4];
bool focused = true;
Send send_to;
uint32_t last[4];
int16_t last_pens[4][2];
Stats counted;

HANDLE thread, wake;
volatile LONG stopping;

int64_t now(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

typedef DWORD(WINAPI *GetStateCall)(DWORD, XINPUT_STATE *);
GetStateCall get_state;

bool front(void) {  // is one of our windows in front? The keyboard belongs to that program only
    DWORD id = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &id);
    return id == GetCurrentProcessId();
}

float value_of(const State &s, int code) {
    const int kind = code / 1000, n = code % 1000;
    if (kind == 1) return n < 32 && (s.buttons >> n & 1) ? 1.0f : 0.0f;
    if ((kind == 2 || kind == 3) && n < 6) {
        const float v = kind == 2 ? s.axis[n] : -s.axis[n];
        return v > 0 ? v : 0;
    }
    return 0;
}

bool pressed(const Device &d, const State &s, int code) {
    if (code <= 0) return false;
    const int kind = code / 1000, n = code % 1000;
    if (kind == 1) return value_of(s, code) > 0.5f;
    if (n > 3) return value_of(s, code) >= TRIGGER_ON;
    // A stick direction needs the stick outside the deadzone and within 67.5 degrees of that direction.
    const float x = s.axis[n & ~1], y = s.axis[n | 1], length = sqrtf(x * x + y * y);
    return length >= (float) d.deadzone / 1000.0f && value_of(s, code) >= length * SECTOR;
}

uint32_t keyboard(const Device &d) {
    uint32_t bits = 0;
    for (int a = 0; a < ACTIONS; a++)
        for (int k = 0; k < SLOTS; k++) {
            const int vk = d.binding[a][k] > 1000000 ? virtual_key(d.binding[a][k] - 1000000) : 0;
            if (vk && (GetAsyncKeyState(vk) & 0x8000)) bits |= 1u << a;
        }
    return bits;
}

// Everything together. Called with the lock.
void evaluate(int64_t time) {
    uint32_t pad[4];
    memcpy(pad, other, sizeof pad);
    const bool keys = focused && front();
    for (int i = 0; i < devices; i++) {
        const Device &d = device[i];
        uint32_t bits = 0;
        if (d.kind == KEYBOARD) bits = keys ? keyboard(d) : 0;
        else if (d.kind == ADAPTER && adapter[d.index & 3].type) bits = actions_of(d, state_of(adapter[d.index & 3]));
        else if (d.kind == XPAD && focused && xpad_there[d.index & 3]) bits = actions_of(d, xpad[d.index & 3]);
        pad[d.player > 0 ? (d.player - 1) & 3 : 0] |= bits;
    }
    for (uint32_t &p : pad) {  // opposite directions cannot be pressed together on a DS
        if ((p & 0x30) == 0x30) p &= ~0x30u;
        if ((p & 0xc0) == 0xc0) p &= ~0xc0u;
    }
    if (!memcmp(pad, last, sizeof pad) && !memcmp(pens, last_pens, sizeof pens)) return;
    memcpy(last, pad, sizeof last);
    memcpy(last_pens, pens, sizeof pens);
    counted.changes++;
    if (send_to) send_to(pad, pens, time);
}

void read_xpads(void) {
    static DWORD next_look[4];
    for (DWORD i = 0; i < 4 && get_state; i++) {
        const DWORD t = GetTickCount();
        bool there;
        {
            Locked l;
            there = xpad_there[i];
        }
        if (!there && (int) (t - next_look[i]) < 0) continue;
        XINPUT_STATE x;
        const bool ok = get_state(i, &x) == ERROR_SUCCESS;
        if (!ok) next_look[i] = t + LOOK_FOR_PADS_MS + i * 100;
        State s = {};
        if (ok) {
            const WORD b = x.Gamepad.wButtons;
            static const WORD ORDER[15] = {XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_BACK, 0,
                XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_LEFT_SHOULDER,
                XINPUT_GAMEPAD_RIGHT_SHOULDER, XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT};
            for (int n = 0; n < 15; n++)
                if (b & ORDER[n]) s.buttons |= 1u << n;
            s.axis[0] = (float) x.Gamepad.sThumbLX / 32767.0f;
            s.axis[1] = (float) x.Gamepad.sThumbLY / -32767.0f;
            s.axis[2] = (float) x.Gamepad.sThumbRX / 32767.0f;
            s.axis[3] = (float) x.Gamepad.sThumbRY / -32767.0f;
            s.axis[4] = (float) x.Gamepad.bLeftTrigger / 255.0f;
            s.axis[5] = (float) x.Gamepad.bRightTrigger / 255.0f;
        }
        Locked l;
        xpad[i] = s;
        xpad_there[i] = ok;
    }
}

DWORD WINAPI reader(void *) {
    // Works a few microseconds per millisecond. The high priority only makes it wake up on time.
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    DWORD window = GetTickCount();
    int looks = 0;
    while (!stopping) {
        bool keys = false, pads = false;
        {
            Locked l;
            for (int i = 0; i < devices; i++) keys |= device[i].kind == KEYBOARD, pads |= device[i].kind == XPAD;
            if (!focused) keys = pads = false;
        }
        if (pads) read_xpads();
        {
            Locked l;
            evaluate(now());
        }
        looks++;
        const DWORD t = GetTickCount();
        if (t - window >= 1000) {
            Locked l;
            counted.looks_per_second = (int) (looks * 1000ull / (t - window));
            looks = 0;
            window = t;
        }
        if (keys || pads) {
            HANDLE list[2] = {wake, timer};
            LARGE_INTEGER due;
            due.QuadPart = -10000;  // 1 ms
            if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) WaitForMultipleObjects(2, list, FALSE, 10);
            else WaitForSingleObject(wake, 1);
        } else {
            WaitForSingleObject(wake, 20);  // only the adapter, which calls on_adapter by itself
        }
    }
    if (timer) CloseHandle(timer);
    return 0;
}

}  // namespace

uint32_t actions_of(const Device &d, const State &s) {
    uint32_t bits = 0;
    for (int a = 0; a < ACTIONS; a++)
        for (int k = 0; k < SLOTS; k++)
            if (pressed(d, s, d.binding[a][k])) bits |= 1u << a;
    return bits;
}

State state_of(const gc::Pad &p) {
    State s = {};
    s.buttons = p.buttons;
    for (int n = 0; n < 6; n++) {
        float v = (float) p.axis[n] / (n >= 4 ? TRIGGER_FULL : STICK_FULL);
        v = v > 1 ? 1 : v < (n >= 4 ? 0.0f : -1.0f) ? (n >= 4 ? 0.0f : -1.0f) : v;
        s.axis[n] = n < 4 && (n & 1) ? -v : v;  // y goes down
    }
    return s;
}

// The engine numbers a physical key by what it is on a US keyboard. Its place is the scan code, and Windows says which
// virtual key that is with the layout in use.
int virtual_key(int key) {
    static const uint8_t LETTER[26] = {0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                       0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};
    static const struct { int key; uint16_t scan; } OTHER[] = {
        {' ', 0x39}, {'\'', 0x28}, {',', 0x33}, {'-', 0x0c}, {'.', 0x34}, {'/', 0x35}, {';', 0x27}, {'=', 0x0d}, {'[', 0x1a},
        {'\\', 0x2b}, {']', 0x1b}, {'`', 0x29}};
    static const struct { int key, vk; } SPECIAL[] = {   // the engine's key numbers from 0x400000 on
        {0x400001, VK_ESCAPE}, {0x400002, VK_TAB}, {0x400004, VK_BACK}, {0x400005, VK_RETURN}, {0x400006, VK_RETURN},
        {0x400007, VK_INSERT}, {0x400008, VK_DELETE}, {0x40000d, VK_HOME}, {0x40000e, VK_END}, {0x40000f, VK_LEFT}, {0x400010, VK_UP},
        {0x400011, VK_RIGHT}, {0x400012, VK_DOWN}, {0x400013, VK_PRIOR}, {0x400014, VK_NEXT}, {0x400015, VK_SHIFT},
        {0x400016, VK_CONTROL}, {0x400018, VK_MENU}};
    if (key >= 'A' && key <= 'Z') return (int) MapVirtualKeyW(LETTER[key - 'A'], MAPVK_VSC_TO_VK);
    if (key >= '0' && key <= '9') return (int) MapVirtualKeyW(key == '0' ? 0x0b : (UINT) (key - '1' + 2), MAPVK_VSC_TO_VK);
    for (const auto &o : OTHER)
        if (o.key == key) return (int) MapVirtualKeyW(o.scan, MAPVK_VSC_TO_VK);
    for (const auto &o : SPECIAL)
        if (o.key == key) return o.vk;
    if (key >= 0x40001c && key <= 0x400033) return VK_F1 + key - 0x40001c;
    if (key >= 0x400086 && key <= 0x40008f) return VK_NUMPAD0 + key - 0x400086;
    return 0;
}

void start(Send send) {
    if (thread) return;
    if (!get_state) {
        HMODULE m = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (m) get_state = (GetStateCall) (void *) GetProcAddress(m, "XInputGetState");
    }
    {
        Locked l;
        send_to = send;
        memset(last, 0, sizeof last);
        memset(last_pens, 0xff, sizeof last_pens);
        counted = {};
    }
    stopping = 0;
    if (!wake) wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    thread = CreateThread(nullptr, 0, reader, nullptr, 0, nullptr);
}

void stop(void) {
    if (!thread) return;
    InterlockedExchange(&stopping, 1);
    SetEvent(wake);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    thread = nullptr;
    Locked l;
    send_to = nullptr;
}

bool running(void) { return thread != nullptr; }

void set_devices(const Device *list, int count) {
    {
        Locked l;
        devices = count > MAX_DEVICES ? (int) MAX_DEVICES : count;
        memcpy(device, list, sizeof(Device) * (size_t) devices);
    }
    if (wake) SetEvent(wake);
}

void set_other(const uint32_t pad[4], const int16_t pen[4][2]) {
    Locked l;
    memcpy(other, pad, sizeof other);
    memcpy(pens, pen, sizeof pens);
    if (thread) evaluate(now());
}

void set_focused(bool on) {
    Locked l;
    focused = on;
}

void on_adapter(const gc::Pad pads[4]) {
    const int64_t time = now();
    Locked l;
    memcpy(adapter, pads, sizeof adapter);
    if (thread) evaluate(time);
}

int xpad_index(void) {
    Locked l;
    int found = -1;
    for (int i = 0; i < 4; i++)
        if (xpad_there[i]) {
            if (found >= 0) return -1;
            found = i;
        }
    return found;
}

Stats stats(void) {
    Locked l;
    return counted;
}

}  // namespace fast
