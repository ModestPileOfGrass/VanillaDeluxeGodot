#include "gc_adapter.h"
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace gc {
namespace {

const DWORD SEARCH_EVERY_MS = 1500;
const DWORD SILENT_AFTER_MS = 1000;  // no report for this long: ask the adapter to start again
const DWORD STALE_AFTER_MS = 300;    // no report for this long: treat the controllers as released

struct Lock {
    explicit Lock(SRWLOCK *l) : l_(l) { AcquireSRWLockExclusive(l_); }
    ~Lock() { ReleaseSRWLockExclusive(l_); }
    SRWLOCK *l_;
};

}  // namespace

struct Service::Impl {
    Opener opener;
    HANDLE thread = nullptr;
    HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);  // something below changed
    volatile LONG stop = 0, enabled = 0;

    SRWLOCK lock = SRWLOCK_INIT;  // guards everything below
    Neutral neutral[4];
    Pad pads[4] = {};
    bool have = false;
    uint8_t motor[4] = {};
    bool motor_changed = false;
    State state = OFF;
    int rate = 0;
    void (*volatile listener)(const Pad pads[4]) = nullptr;

    static DWORD WINAPI entry(void *self) {
        ((Impl *) self)->run();
        return 0;
    }

    void set_state(State s) {
        Lock l(&lock);
        state = s;
        if (s != CONNECTED) {
            rate = 0;
            have = false;
            memset(pads, 0, sizeof pads);
            for (Neutral &n : neutral) n.forget();
        }
    }

    void tell_nobody() {  // the listener must not keep a button that was down when the reports ended
        const Pad none[4] = {};
        if (listener) listener(none);
    }

    void run() {
        while (!stop) {
            if (!enabled) {
                set_state(OFF);
                WaitForSingleObject(wake, INFINITE);
                continue;
            }
            State s = SEARCHING;
            Link *link = opener(&s);
            if (!link) {
                set_state(s);
                WaitForSingleObject(wake, SEARCH_EVERY_MS);
                continue;
            }
            // Reads only wait on the device, so a high priority costs nothing and keeps the polling steady.
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
            stream(link);
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
            delete link;
            set_state(enabled ? SEARCHING : OFF);
            tell_nobody();
            if (enabled && !stop) WaitForSingleObject(wake, 200);  // unplugged: give Windows a moment
        }
        set_state(OFF);
    }

    static void send_start(Link *link) {
        const uint8_t start = CMD_START;
        link->send(&start, 1);
    }

    void send_motors(Link *link, bool all_off) {
        uint8_t cmd[5] = {CMD_RUMBLE};
        {
            Lock l(&lock);
            if (all_off) memset(motor, 0, sizeof motor);
            memcpy(cmd + 1, motor, 4);
            motor_changed = false;
        }
        link->send(cmd, sizeof cmd);
    }

    void stream(Link *link) {
        send_start(link);
        send_motors(link, true);
        set_state(CONNECTED);
        HANDLE events[2] = {(HANDLE) link->read_event(), wake};
        DWORD last_report = GetTickCount(), last_start = last_report, window = last_report;
        int count = 0;
        while (!stop && enabled) {
            const DWORD w = WaitForMultipleObjects(2, events, FALSE, 100);
            if (w == WAIT_FAILED) break;
            bool send;
            {
                Lock l(&lock);
                send = motor_changed;
            }
            if (send) send_motors(link, false);

            uint8_t buf[64];
            int n;
            bool lost = false;
            while ((n = link->take(buf, sizeof buf)) != 0) {
                if (n < 0) {
                    lost = true;
                    break;
                }
                Pad now[4];
                {
                    Lock l(&lock);
                    if (!decode(buf, n, neutral, pads)) continue;
                    have = true;
                    last_report = GetTickCount();
                    count++;
                    memcpy(now, pads, sizeof now);
                }
                if (listener) listener(now);
            }
            if (lost) break;

            const DWORD now = GetTickCount();
            if (now - window >= 1000) {
                Lock l(&lock);
                rate = (int) (count * 1000ull / (now - window));
                count = 0;
                window = now;
            }
            if (now - last_report > STALE_AFTER_MS) {
                bool was;
                {
                    Lock l(&lock);
                    was = have;
                    have = false;
                }
                if (was) tell_nobody();
            }
            if (now - last_report > SILENT_AFTER_MS && now - last_start > SILENT_AFTER_MS) {
                link->restart();
                send_start(link);
                last_start = now;
            }
        }
        send_motors(link, true);  // never leave a motor running for the next program
    }
};

Service::Service(Opener opener) : impl_(new Impl) { impl_->opener = opener; }

Service::~Service() {
    InterlockedExchange(&impl_->stop, 1);
    SetEvent(impl_->wake);
    if (impl_->thread) {
        WaitForSingleObject(impl_->thread, INFINITE);
        CloseHandle(impl_->thread);
    }
    CloseHandle(impl_->wake);
    delete impl_;
}

void Service::set_enabled(bool on) {
    InterlockedExchange(&impl_->enabled, on);
    if (on && !impl_->thread) impl_->thread = CreateThread(nullptr, 0, Impl::entry, impl_, 0, nullptr);
    SetEvent(impl_->wake);
}

bool Service::read(Pad out[4]) {
    Lock l(&impl_->lock);
    if (!impl_->have) {
        memset(out, 0, sizeof(Pad) * 4);
        return false;
    }
    memcpy(out, impl_->pads, sizeof(Pad) * 4);
    return true;
}

Status Service::status() {
    Lock l(&impl_->lock);
    return {impl_->state, impl_->rate};
}

void Service::rumble(int port, bool on) {
    if (port < 0 || port > 3) return;
    {
        Lock l(&impl_->lock);
        if (impl_->motor[port] == (uint8_t) on) return;
        impl_->motor[port] = on;
        impl_->motor_changed = true;
    }
    SetEvent(impl_->wake);
}

void Service::recalibrate(int port) {
    Lock l(&impl_->lock);
    if (port >= 0 && port < 4) impl_->neutral[port].forget();
}

void Service::inject(const uint8_t *report, int size) {
    Pad now[4];
    {
        Lock l(&impl_->lock);
        if (!decode(report, size, impl_->neutral, impl_->pads)) return;
        impl_->have = true;
        impl_->state = CONNECTED;
        memcpy(now, impl_->pads, sizeof now);
    }
    if (impl_->listener) impl_->listener(now);
}

void Service::set_listener(void (*fn)(const Pad pads[4])) { impl_->listener = fn; }

}  // namespace gc
