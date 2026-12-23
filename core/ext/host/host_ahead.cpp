// The game on its own clock inside the core process (LINK_RUN): steps, previews and corrections by core/platform/ahead.h.
// The display only picks up finished pictures (link_show.h). It never asks for a step and never waits for one.
//
// This thread sleeps until the next step is due or until the controller thread of the display writes a changed input into
// LinkMemory.input and sets the request event. Then it corrects the previews and publishes the new picture.
#include <string.h>
#include "../../platform/ahead.h"
#include "../../platform/platform.h"
#include "../../platform/state.h"
#include "../link_os.h"
#include "gfx2d.h"
#include "gfx3d.h"
#include "host.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static bool running, held;
static LinkCommand wish;           // what the display wants to see, from the last LINK_RUN
static uint32_t input_taken;
static uint32_t published;         // counts up with every finished picture
static uint32_t shown_step;        // of the run that is going on
static int64_t run_began;
static HANDLE timer;

extern "C" bool host_ahead_running(void) { return running; }

// ---------------------------------------------------------------- pictures
static LinkFrame *free_slot(uint32_t *slot) {
    // The newest ones stay: the display may need the picture of this moment and the one prepared after it. The oldest is
    // reused, but never the one the display is reading.
    for (;;) {
        const uint32_t reading = host_link->reading;
        uint32_t best = LINK_SLOTS;
        for (uint32_t s = 0; s < LINK_SLOTS; s++)
            if (s != reading && (best == LINK_SLOTS || (int32_t) (host_link->frame[s].number - host_link->frame[best].number) < 0)) best = s;
        LinkFrame *f = &host_link->frame[best];
        const uint32_t number = f->number;
        InterlockedExchange((volatile LONG *) &f->number, 0);
        if (InterlockedCompareExchange((volatile LONG *) &host_link->reading, 0, 0) != (LONG) best) {
            *slot = best;
            return f;
        }
        InterlockedExchange((volatile LONG *) &f->number, (LONG) number);  // it began to read this one just now: old, but still whole
    }
}

static void before(uint32_t step, int shown) {
    (void) step;
    run_began = link_now();
    hw_no_draw = !(shown && (wish.want & LINK_PICTURES));
    host_lists_want(&wish);
}

static void after(uint32_t step, int shown) {
    if (!shown) return;
    shown_step = step;
    uint32_t slot;
    LinkFrame *f = free_slot(&slot);
    f->time_begin = run_began;
    f->top_is_main = hw_top_is_main != 0;
    f->have = wish.want;
    if (wish.want & LINK_PICTURES)
        for (int s = 0; s < 2; s++) memcpy(f->picture[s], hw_screen[s == 0 ? !hw_top_is_main : hw_top_is_main != 0], sizeof f->picture[s]);
    const char *state = hw_state_json();
    strncpy(f->state, state ? state : "{}", sizeof f->state - 1);
    host_lists_pack(f, wish.want);
    f->time_end = link_now();
    host_link->writing = slot;   // finish() gives it its times and its number
}

static void finish(void) {
    LinkFrame *f = &host_link->frame[host_link->writing];
    const AheadPicture *p = ahead_picture(shown_step);
    if (!p) return;
    memcpy(&f->ahead, p, sizeof *p);
    f->time_input = p->input_time;
    f->input_number = input_taken;
    f->final_step = ahead_final_step();
    f->save_writes = ahead_save_data(f->save);
    MemoryBarrier();
    InterlockedExchange((volatile LONG *) &f->number, (LONG) ++published);
    host_link->newest = host_link->writing;
}

static void push_sound(void) {
    static int16_t part[1024][2];
    for (int n; (n = ahead_take_sound(part[0], 1024)) > 0;)
        for (int i = 0; i < n; i++) {
            const uint32_t at = host_link->audio_written;
            if (at - host_link->audio_taken >= LINK_AUDIO) break;  // nobody listens: let it go
            memcpy(host_link->audio[at % LINK_AUDIO], part[i], 4);
            host_link->audio_written = at + 1;
        }
}

static void take_inputs(void) {
    const uint32_t written = host_link->input_written;
    MemoryBarrier();
    if (written - input_taken > LINK_INPUTS / 2) input_taken = written - LINK_INPUTS / 2;
    for (; input_taken != written; input_taken++) {
        const LinkInput in = host_link->input[input_taken % LINK_INPUTS];
        for (uint32_t p = 0; p < 4; p++) ahead_stamp(p, in.pad[p] & 0xfff, p ? -1 : in.touch_x, p ? -1 : in.touch_y, in.time);
    }
}

// ---------------------------------------------------------------- commands
// arg[0]: 0 = back to steps on request, 1 = run, 2 = hold (the time does not count). arg[1]: AheadConfig.show
extern "C" int host_ahead_command(const LinkCommand *c) {
    wish = *c;
    snd_muted = c->muted != 0;
    const int64_t now = link_now();
    if (c->arg[0] == 0) {
        if (running) ahead_stop();
        running = false;
        return 0;
    }
    if (!running) {
        AheadConfig a = {};
        a.rate = link_clock_rate();
        a.steps_per_second = 60;
        a.show = c->arg[1];
        a.local = 1;
        a.before = before;
        a.after = after;
        input_taken = host_link->input_written ? host_link->input_written - 1 : 0;  // what is held now
        if (ahead_start(&a, now) != 0) return -1;
        published = host_link->frame[host_link->newest].number;
        // Quick to wake up: a press should not wait for a time slice of something else. It works less than 2 of 16 ms.
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        if (!timer) timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        running = true;
    }
    ahead_set_show(c->arg[1]);
    held = c->arg[0] == 2;
    ahead_pause(held, now);
    return 0;
}

// Works until the display has a new command. Returns false when the display is gone.
extern "C" bool host_ahead_run(uint32_t request, void *event, void *display) {
    while (host_link->request != request) {
        take_inputs();
        const int did = ahead_work(link_now());
        if (did & AHEAD_NEW_PICTURE) finish();
        if (did & AHEAD_NEW_SOUND) push_sound();
        if (did) continue;
        if (held) {
            HANDLE list[2] = {event, display};
            InterlockedExchange((volatile LONG *) &host_link->core_sleeps, 1);
            const DWORD w = host_link->request == request ? (DWORD) WAIT_OBJECT_0 : WaitForMultipleObjects(2, list, FALSE, 50);
            host_link->core_sleeps = 0;
            if (w == WAIT_OBJECT_0 + 1) return false;
            continue;
        }
        // Nothing to do. The controller thread sets the event for a press, the display for a command.
        InterlockedExchange((volatile LONG *) &host_link->core_sleeps, 1);
        if (host_link->request == request || host_link->input_written != input_taken) {
            host_link->core_sleeps = 0;
            continue;
        }
        const int64_t rate = link_clock_rate(), left = ahead_next_time() - link_now();
        HANDLE list[3] = {event, display, timer};
        DWORD ms = left <= 0 ? 0 : (DWORD) (left * 1000 / rate) + 1, count = 2;
        if (timer && left > 0) {
            LARGE_INTEGER due;
            due.QuadPart = -(left * 10000000 / rate) - 1;
            if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) count = 3, ms += 5;
        }
        const DWORD w = WaitForMultipleObjects(count, list, FALSE, ms > 50 ? 50 : ms);
        host_link->core_sleeps = 0;
        if (w == WAIT_OBJECT_0 + 1) return false;
    }
    return true;
}

extern "C" void host_ahead_stop(void) {
    if (running) ahead_stop();
    state_close();
    running = false;
}
