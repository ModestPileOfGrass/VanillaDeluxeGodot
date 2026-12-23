#include "link_show.h"
#include <string.h>
#include "link_os.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static LinkRun run_mode = LINK_RUN_OFF;
static AheadView view;
static uint32_t last_number;
static int64_t last_time, last_press, frame_time;
static LinkMemory *last_memory;
static SRWLOCK input_lock = SRWLOCK_INIT;
static LinkInput last_input;

bool link_is_running_free(void) { return run_mode != LINK_RUN_OFF && link_running(); }

bool link_run(LinkRun mode, int show, const LinkWish *wish) {
    const int32_t arg[2] = {mode, show};
    if (link_memory() != last_memory) {
        last_memory = link_memory();
        memset(&view, 0, sizeof view);
        last_number = 0;
        last_time = last_press = 0;
        AcquireSRWLockExclusive(&input_lock);
        last_input = {};
        last_input.touch_x = last_input.touch_y = -1;
        ReleaseSRWLockExclusive(&input_lock);
    }
    if (!link_command(LINK_RUN, arg, 2, wish)) {
        run_mode = LINK_RUN_OFF;
        link_pin(nullptr);
        return false;
    }
    if (mode == LINK_RUN_OFF) link_pin(nullptr);
    run_mode = mode;
    return true;
}

void link_input(const uint32_t pad[4], int touch_x, int touch_y, int64_t time) {
    AcquireSRWLockExclusive(&input_lock);
    LinkMemory *m = link_memory();
    if (m && m == last_memory && run_mode != LINK_RUN_OFF &&
        (memcmp(pad, last_input.pad, sizeof last_input.pad) || touch_x != last_input.touch_x || touch_y != last_input.touch_y)) {
        LinkInput &in = m->input[m->input_written % LINK_INPUTS];
        in.time = last_input.time = time;
        memcpy(in.pad, pad, sizeof in.pad);
        memcpy(last_input.pad, pad, sizeof last_input.pad);
        in.touch_x = last_input.touch_x = touch_x;
        in.touch_y = last_input.touch_y = touch_y;
        in.number = m->input_written + 1;
        in.reserved = 0;
        InterlockedIncrement((volatile LONG *) &m->input_written);
        // The core sets core_sleeps and then looks at input_written once more, so one of the two sees the other.
        if (InterlockedCompareExchange((volatile LONG *) &m->core_sleeps, 0, 0)) SetEvent(link_request_event());
    }
    ReleaseSRWLockExclusive(&input_lock);
}

// The newest version of the picture that belongs to this time. When it is not there (yet), the one closest to it.
static const LinkFrame *choose(LinkMemory *m, int64_t time) {
    for (int tries = 0; tries < 8; tries++) {
        uint32_t best = LINK_SLOTS, number = 0;
        int64_t distance = 0;
        for (uint32_t s = 0; s < LINK_SLOTS; s++) {
            const LinkFrame &f = m->frame[s];
            const uint32_t n = f.number;
            if (!n || !f.ahead.version) continue;
            const int64_t d = time < f.ahead.from ? f.ahead.from - time : time >= f.ahead.to ? time - f.ahead.to + 1 : 0;
            if (best == LINK_SLOTS || d < distance || (d == distance && (int32_t) (n - number) > 0)) best = s, number = n, distance = d;
        }
        if (best == LINK_SLOTS) return nullptr;
        InterlockedExchange((volatile LONG *) &m->reading, (LONG) best);
        if (InterlockedCompareExchange((volatile LONG *) &m->frame[best].number, 0, 0) == (LONG) number) return &m->frame[best];
    }
    return nullptr;
}

bool link_moment(int64_t time, LinkMoment *out) {
    out->frame = nullptr;
    out->steer_count = 0;
    out->press_time = 0;
    LinkMemory *m = link_memory();
    if (!m || run_mode == LINK_RUN_OFF || !link_alive()) return false;
    const LinkFrame *f = choose(m, time);
    if (!f) return false;
    link_pin(f);
    const int64_t rate = m->clock_rate, passed = last_time ? time - last_time : rate / 60;
    // A steady guess of the time between two frames: the steering needs it only roughly
    if (passed > 0 && passed < rate / 10) frame_time = frame_time ? frame_time + (passed - frame_time) / 8 : passed;
    last_time = time;
    out->frame = f;
    out->fresh = f->number != last_number;
    last_number = f->number;
    out->share = ahead_view(&view, &f->ahead, time, frame_time, rate, out->steer, &out->steer_count);
    if (f->ahead.input_time > last_press) out->press_time = last_press = f->ahead.input_time;
    return true;
}
