// Adapter tests with a simulated device. No USB call is made: usb_win.cpp is not even linked.
#include <stdio.h>
#include <string.h>
#include "../gc_adapter.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using namespace gc;

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failures++; } } while (0)

struct Report {
    uint8_t b[REPORT_SIZE] = {REPORT_ID};
    void port(int p, uint8_t status, uint8_t b1 = 0, uint8_t b2 = 0, uint8_t x = 128, uint8_t y = 128, uint8_t cx = 128,
              uint8_t cy = 128, uint8_t l = 30, uint8_t r = 30) {
        const uint8_t v[9] = {status, b1, b2, x, y, cx, cy, l, r};
        memcpy(b + 1 + p * 9, v, 9);
    }
};

static void test_decode() {
    Neutral n[4];
    Pad p[4];
    Report r;
    r.port(0, 0x14, 0x81, 0x09, 130, 125);
    r.port(2, 0x22, 0x10);
    CHECK(!decode(r.b, 36, n, p));  // too short
    Report wrong = r;
    wrong.b[0] = 0x22;
    CHECK(!decode(wrong.b, REPORT_SIZE, n, p));
    CHECK(decode(r.b, REPORT_SIZE, n, p));
    CHECK(p[0].type == 1 && p[0].motor_power == 1 && p[0].buttons == (A | UP | START | L));
    CHECK(p[1].type == 0);
    CHECK(p[2].type == 2 && p[2].motor_power == 0 && p[2].buttons == LEFT);
}

static void test_neutral() {
    Neutral n[4];
    Pad p[4];
    Report rest;
    rest.port(0, 0x10, 0, 0, 135, 120, 126, 131, 28, 41);
    for (int i = 0; i < 6; i++) decode(rest.b, REPORT_SIZE, n, p);
    CHECK(n[0].measured());
    for (int i = 0; i < AXES; i++) CHECK(p[0].axis[i] == 0);
    Report right;
    right.port(0, 0x10, 0, 0, 235, 20, 126, 131, 28, 241);
    decode(right.b, REPORT_SIZE, n, p);
    CHECK(p[0].axis[STICK_X] == 100 && p[0].axis[STICK_Y] == -100 && p[0].axis[TRIGGER_R] == 200 && p[0].axis[TRIGGER_L] == 0);

    // Unplugged, then plugged in with the stick held to the right: the held position must not become the centre.
    Report empty;
    decode(empty.b, REPORT_SIZE, n, p);
    CHECK(!n[0].measured() && p[0].type == 0);
    for (int i = 0; i < 50; i++) decode(right.b, REPORT_SIZE, n, p);
    CHECK(!n[0].measured() && p[0].axis[STICK_X] == 107);
    for (int i = 0; i < 6; i++) decode(rest.b, REPORT_SIZE, n, p);
    CHECK(n[0].measured() && p[0].axis[STICK_X] == 0);

    // A stick that is moving slowly through the middle is not at rest.
    Neutral moving;
    for (int i = 0; i < 20; i++) {
        const uint8_t raw[AXES] = {(uint8_t) (110 + i * 2), 128, 128, 128, 30, 30};
        moving.see(raw);
    }
    CHECK(!moving.measured());
}

// ---------------------------------------------------------------- the service, with a fake adapter
static CRITICAL_SECTION cs;
static struct Fake {
    bool plugged = true, busy = false, started = false, silent = false;
    int opens = 0, starts = 0, restarts = 0, open_links = 0;
    uint8_t motors[4] = {9, 9, 9, 9};
    Report report;
    int queued = 0;
    HANDLE event = nullptr;
} fake;

struct FakeLink : Link {
    FakeLink() { fake.open_links++; }
    ~FakeLink() override { fake.open_links--; }
    void *read_event() override { return fake.event; }
    int take(uint8_t *buf, int) override {
        EnterCriticalSection(&cs);
        int n = 0;
        if (!fake.plugged) n = -1;
        else if (fake.queued > 0 && fake.started && !fake.silent) {
            fake.queued--;
            memcpy(buf, fake.report.b, REPORT_SIZE);
            n = REPORT_SIZE;
        }
        LeaveCriticalSection(&cs);
        return n;
    }
    bool send(const uint8_t *d, int n) override {
        EnterCriticalSection(&cs);
        if (d[0] == CMD_START && n == 1) { fake.started = true; fake.starts++; }
        if (d[0] == CMD_RUMBLE && n == 5) memcpy(fake.motors, d + 1, 4);
        LeaveCriticalSection(&cs);
        return true;
    }
    void restart() override { fake.restarts++; }
};

static Link *open_fake(State *state) {
    *state = fake.busy ? BUSY : SEARCHING;
    if (fake.busy || !fake.plugged) return nullptr;
    fake.opens++;
    fake.started = false;
    return new FakeLink;
}

static void push(int reports) {
    EnterCriticalSection(&cs);
    fake.queued += reports;
    LeaveCriticalSection(&cs);
    SetEvent(fake.event);
}

template <class F> static bool wait_for(F f, int ms = 4000) {
    for (; ms > 0; ms -= 5) {
        if (f()) return true;
        Sleep(5);
    }
    return f();
}

static void test_service() {
    fake.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    fake.report.port(1, 0x14, 0x02);
    Pad p[4];
    {
        Service s(open_fake);
        Sleep(50);
        CHECK(fake.opens == 0 && s.status().state == OFF);  // nothing is opened before it is switched on

        fake.busy = true;  // another program has it
        s.set_enabled(true);
        CHECK(wait_for([&] { return s.status().state == BUSY; }));
        CHECK(fake.opens == 0);
        fake.busy = false;
        CHECK(wait_for([&] { return s.status().state == CONNECTED; }));
        // Again and again, as a real one: on a busy PC a few could be over before anybody looks
        CHECK(wait_for([&] { if (fake.queued == 0) push(3); return s.read(p) && p[1].buttons == B; }));
        CHECK(p[0].type == 0 && p[1].type == 1);
        CHECK(memcmp(fake.motors, "\0\0\0\0", 4) == 0);

        s.rumble(1, true);
        CHECK(wait_for([&] { return fake.motors[1] == 1; }));
        CHECK(wait_for([&] { return !s.read(p); }, 1000));  // no reports for a while = everything released
        CHECK(p[1].type == 0 && p[1].buttons == 0);

        CHECK(wait_for([&] { return fake.restarts > 0 && fake.starts > 1; }));  // silent adapter is asked again

        fake.plugged = false;  // pulled out
        SetEvent(fake.event);
        CHECK(wait_for([&] { return s.status().state == SEARCHING && fake.open_links == 0; }));
        fake.plugged = true;  // and back in
        CHECK(wait_for([&] { return s.status().state == CONNECTED; }));
        push(1);
        CHECK(wait_for([&] { return s.read(p); }));

        s.rumble(0, true);
        CHECK(wait_for([&] { return fake.motors[0] == 1; }));
        s.set_enabled(false);  // gives the adapter back, with the motors off
        CHECK(wait_for([&] { return s.status().state == OFF && fake.open_links == 0; }));
        CHECK(fake.motors[0] == 0 && !s.read(p));
        s.set_enabled(true);
        CHECK(wait_for([&] { return s.status().state == CONNECTED; }));
    }
    CHECK(fake.open_links == 0);  // closed when the program ends
}

int main() {
    InitializeCriticalSection(&cs);
    test_decode();
    test_neutral();
    test_service();
    printf("adapter tests: %s\n", failures ? "FAILED" : "all passed");
    return failures != 0;
}
