// The scheduler of the game's steps. See ahead.h.
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#elif defined(__wasi__)
#define _POSIX_C_SOURCE 200809L
#include <time.h>
#else
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <time.h>
#endif
#include <math.h>
#include <string.h>
#include "ahead.h"
#include "host_sound.h"
#include "platform.h"
#include "state.h"

namespace {

enum { STAMPS = 256, SOUND_QUEUE = 32768, POSES = 256, SAVE_SIZE = 0x2000 };
const uint32_t NONE = 0xffffffff;

// Buttons of one player for one step
struct Entry {
    uint32_t step;       // NONE = empty
    uint32_t pad, held;  // held: for the steps after it
    int16_t touch_x, touch_y;
    bool pen;            // still down after it
    int64_t time;        // when it was read, 0 = unknown
};

struct Pose { uint32_t id; int32_t x, y, z; };

// What one run of a step left behind
struct Record {
    uint32_t step;       // NONE = empty
    AheadInput used;
    uint32_t version;    // how often it ran
    bool shown;          // its newest run made a picture for the display
    int sound_frames;
    int pose_count;
    bool saved;          // the game wrote to the save chip
    bool restart;        // the game asked for a reset of the console: nothing may run after it until it is final
    int64_t input_time;
    AheadSteer next_steer[AHEAD_STEER];  // for the next step's picture
    int next_steer_count;
    Pose pose[POSES];    // after the step
    Pose first[POSES];   // after its first run
    int first_count;
    int16_t sound[AHEAD_SOUND * 2];
    uint8_t save[SAVE_SIZE];
};

AheadConfig sConfig;
bool sRunning, sPaused;
int64_t sPausedAt;
Record sRecord[AHEAD_RING];
Entry sEntry[AHEAD_PLAYERS][AHEAD_RING];
AheadInput sBase;            // buttons held before the oldest entry that counts
uint32_t sBaseStep;
uint32_t sDone[AHEAD_PLAYERS];  // partners: no more changes up to this step
bool sChanged;               // the table changed since the last look
uint32_t sLive, sFinal, sSounded;
uint32_t sKeepFrom;          // saves from here on stay, see ahead_keep_from. NONE = only what the scheduler needs
int64_t sWorkStart;          // for react_us
bool sReacting;
int64_t sShownAt;            // when the last picture was asked for
uint8_t sSave[SAVE_SIZE];
uint32_t sSaveNumber;
int16_t sSound[SOUND_QUEUE * 2];
uint32_t sSoundIn, sSoundOut;
AheadStats sStats;

// ---------------------------------------------------------------- shared with the controller thread
#ifdef _WIN32
SRWLOCK sLock = SRWLOCK_INIT;
struct Locked {
    Locked() { AcquireSRWLockExclusive(&sLock); }
    ~Locked() { ReleaseSRWLockExclusive(&sLock); }
};
#elif defined(__wasi__)
// The WASI build runs on one core thread; its scheduler callbacks are serialized by the host.
struct Locked {
    Locked() {}
    ~Locked() {}
};
#else
pthread_mutex_t sLock = PTHREAD_MUTEX_INITIALIZER;
struct Locked {
    Locked() { pthread_mutex_lock(&sLock); }
    ~Locked() { pthread_mutex_unlock(&sLock); }
};
#endif

int64_t clock_now() {
#ifdef _WIN32
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
#else
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0;
    return (int64_t) t.tv_sec * 1000000000 + t.tv_nsec;
#endif
}
int64_t sStart;              // step sStartStep is due then
uint32_t sStartStep;
double sPerStep = 1;         // clock counts
uint32_t sClosed;            // no more stamps for steps up to this one
AheadStamp sStamp[STAMPS];
uint32_t sStampNumber, sStampTaken;
struct Local {
    uint32_t held;           // now
    uint32_t step;           // the next stamp's step: the values below belong to it
    uint32_t before;         // buttons of the step before it
    uint32_t pad, fixed;     // its buttons, and which of them have changed already
    int touch_x, touch_y, tap_x, tap_y;
} sLocal[AHEAD_PLAYERS];

int64_t due_time(uint32_t step) { return sStart + (int64_t) llround((double) (int32_t) (step - sStartStep) * sPerStep); }

uint32_t due_at(int64_t now) {
    if (now < sStart) return sStartStep - 1;
    uint32_t n = sStartStep + (uint32_t) ((double) (now - sStart) / sPerStep);
    // The division may be off by one count at the border
    while (due_time(n + 1) <= now) n++;
    while (due_time(n) > now) n--;
    return n;
}

// ---------------------------------------------------------------- table of buttons
Entry &entry_of(uint32_t player, uint32_t step) { return sEntry[player][step % AHEAD_RING]; }
Record &record_of(uint32_t step) { return sRecord[step % AHEAD_RING]; }

void set_entry(uint32_t player, uint32_t step, uint32_t pad, uint32_t held, int touch_x, int touch_y, bool pen, int64_t time = 0) {
    Entry &e = entry_of(player, step);
    e.step = step;
    e.pad = pad;
    e.held = held;
    e.touch_x = (int16_t) touch_x;
    e.touch_y = (int16_t) touch_y;
    e.pen = pen;
    e.time = time;
    sChanged = true;
}

const AheadInput NOTHING = {{0, 0, 0, 0}, -1, -1, {{-1, -1}, {-1, -1}, {-1, -1}}};

void put_touch(AheadInput &in, uint32_t p, int x, int y) {
    if (x < 0) x = y = -1;
    if (p == 0) in.touch_x = (int16_t) x, in.touch_y = (int16_t) y;
    else in.more[p - 1].x = (int16_t) x, in.more[p - 1].y = (int16_t) y;
}

AheadInput buttons_for(uint32_t step) {
    AheadInput in = NOTHING;
    for (uint32_t p = 0; p < AHEAD_PLAYERS; p++) {
        if (!((sConfig.local | sConfig.remote) >> p & 1)) continue;
        const Entry &e = entry_of(p, step);
        if (e.step == step) {
            in.pad[p] = e.pad;
            put_touch(in, p, e.touch_x, e.touch_y);
            continue;
        }
        // Not known (yet): what was held last
        in.pad[p] = sBase.pad[p];
        p == 0 ? put_touch(in, p, sBase.touch_x, sBase.touch_y) : put_touch(in, p, sBase.more[p - 1].x, sBase.more[p - 1].y);
        for (uint32_t k = step - 1; k > sBaseStep; k--) {
            const Entry &o = entry_of(p, k);
            if (o.step != k) continue;
            in.pad[p] = o.held;
            put_touch(in, p, o.pen ? o.touch_x : -1, o.touch_y);
            break;
        }
    }
    return in;
}

bool same_input(const AheadInput &a, const AheadInput &b) { return !memcmp(&a, &b, sizeof a); }

// Steps up to `step` will never be asked for again: keep what was held after them.
void move_base(uint32_t step) {
    if ((int32_t) (step - sBaseStep) <= 0) return;
    AheadInput held = sBase;
    for (uint32_t p = 0; p < AHEAD_PLAYERS; p++)
        for (uint32_t k = step; k > sBaseStep; k--) {
            const Entry &o = entry_of(p, k);
            if (o.step != k) continue;
            held.pad[p] = o.held;
            put_touch(held, p, o.pen ? o.touch_x : -1, o.touch_y);
            break;
        }
    sBase = held;
    sBaseStep = step;
}

// ---------------------------------------------------------------- running
const Pose *find_pose(const Record &r, uint32_t id, int hint) {
    if (hint < r.pose_count && r.pose[hint].id == id) return &r.pose[hint];
    for (int i = 0; i < r.pose_count; i++)
        if (r.pose[i].id == id) return &r.pose[i];
    return nullptr;
}

int sToGo;

void run_step(uint32_t step, bool shown) {
    int64_t t0, t1;
    if (sConfig.show > 0 || sConfig.back > 0) state_save();
    const AheadInput in = buttons_for(step);
    Record &r = record_of(step);
    const bool again = r.step == step;
    if (!again) {
        r.step = step;
        r.version = 0;
    }
    r.used = in;
    // The newest press that this step or an earlier one ran with
    r.input_time = record_of(step - 1).step == step - 1 ? record_of(step - 1).input_time : 0;
    for (uint32_t p = 0; p < AHEAD_PLAYERS; p++)
        if (entry_of(p, step).step == step && entry_of(p, step).time > r.input_time) r.input_time = entry_of(p, step).time;
    const int writes = hw_save_writes;
    if (sConfig.before) sConfig.before(step, shown);
    t0 = clock_now();
    if (sConfig.remote) sound_log_begin(step);
    if (sConfig.run) sConfig.run(step, &in);
    else hw_step(in.pad[0] & 0xfffff, in.touch_x, in.touch_y);
    t1 = clock_now();
    if (sConfig.remote) sound_log_end();
    sLive = step;
    sStats.runs++;
    const double us = (double) (t1 - t0) * 1e6 / (double) sConfig.rate;
    sStats.run_us += (us - sStats.run_us) * (sStats.run_us == 0 ? 1.0 : 0.05);

    int frames = snd_ready();
    r.sound_frames = frames > AHEAD_SOUND ? (int) AHEAD_SOUND : frames;
    if (r.sound_frames) snd_mix(r.sound, r.sound_frames);
    for (frames -= r.sound_frames; frames > 0;) {  // more than a step makes: only after a start or a load
        int16_t rest[256 * 2];
        const int n = frames > 256 ? 256 : frames;
        snd_mix(rest, n);
        frames -= n;
    }
    r.restart = core_wants_restart() != 0;
    r.saved = hw_save_writes != writes;
    if (r.saved) memcpy(r.save, hw_save, SAVE_SIZE);

    // The picture of the next step shows this step. How far it is from where the first version of it was:
    r.pose_count = state_poses((uint32_t *) r.pose, POSES);
    if (!again) {
        r.first_count = r.pose_count;
        memcpy(r.first, r.pose, sizeof(Pose) * (size_t) r.pose_count);
    }
    r.next_steer_count = 0;
    for (int i = 0; again && i < r.first_count && r.next_steer_count < AHEAD_STEER; i++) {
        const Pose *now = find_pose(r, r.first[i].id, i);
        if (!now) continue;
        const int32_t dx = r.first[i].x - now->x, dy = r.first[i].y - now->y, dz = r.first[i].z - now->z;
        if (dx | dy | dz) r.next_steer[r.next_steer_count++] = {r.first[i].id, dx, dy, dz};
    }
    r.shown = shown;
    r.version++;
    if (sConfig.after) sConfig.after(step, shown);
}

uint32_t partner_limit(uint32_t due) {
    uint32_t limit = due;
    for (uint32_t p = 0; p < AHEAD_PLAYERS; p++)
        if ((sConfig.remote >> p & 1) && (int32_t) (sDone[p] - limit) < 0) limit = sDone[p];
    return limit;
}

void queue_sound(const Record &r) {
    for (int i = 0; i < r.sound_frames; i++) {
        if (sSoundIn - sSoundOut >= SOUND_QUEUE) return;  // nobody takes it
        memcpy(&sSound[(sSoundIn++ % SOUND_QUEUE) * 2], &r.sound[i * 2], 4);
    }
}

void reset_all(int64_t now) {
    for (Record &r : sRecord) r.step = NONE, r.pose_count = r.next_steer_count = 0;
    for (auto &player : sEntry)
        for (Entry &e : player) e.step = NONE;
    sLive = sFinal = sSounded = sBaseStep = hw_frame;
    Locked lock;
    sStart = now;
    sStartStep = hw_frame + 1;
    sClosed = hw_frame;
    sStampTaken = sStampNumber;
    for (uint32_t p = 0; p < AHEAD_PLAYERS; p++) {
        sDone[p] = hw_frame;
        sBase.pad[p] = sConfig.local >> p & 1 ? sLocal[p].held : 0;
        put_touch(sBase, p, sConfig.local >> p & 1 ? sLocal[p].touch_x : -1, sLocal[p].touch_y);
        sLocal[p].step = 0;  // the next stamp starts from what is held
    }
    sChanged = false;
}

}  // namespace

extern "C" {

int ahead_start(const AheadConfig *config, int64_t now) {
    ahead_stop();
    sConfig = *config;
    if (sConfig.rate <= 0) return 1;
    if (sConfig.steps_per_second <= 0) sConfig.steps_per_second = 60;
    if (sConfig.back < 0) sConfig.back = 0;
    if (sConfig.back > AHEAD_MAX_BACK) sConfig.back = AHEAD_MAX_BACK;
    sConfig.show = sConfig.show < 0 ? 0 : sConfig.show > AHEAD_MAX_SHOW ? (int) AHEAD_MAX_SHOW : sConfig.show;
    if (!state_is_open() && state_open(STATE_MAX_SAVES) != 0) return 2;
    sPerStep = (double) sConfig.rate / sConfig.steps_per_second;
    for (Local &l : sLocal) l = {0, 0, 0, 0, 0, -1, -1, -1, -1};
    sBase = NOTHING;
    memset(&sStats, 0, sizeof sStats);
    sSoundIn = sSoundOut = 0;
    memcpy(sSave, hw_save, SAVE_SIZE);
    sSaveNumber = 1;
    sReacting = false;
    sShownAt = now;
    sPaused = false;
    sKeepFrom = NONE;
    reset_all(now);
    sRunning = true;
    if (sConfig.remote) sound_show_start();
    return 0;
}

uint32_t ahead_settle(void) {
    if (sRunning && sLive != sFinal && state_load(sFinal) == 0) sLive = sFinal;
    return sLive;
}

void ahead_stop(void) {
    ahead_settle();  // the game must stand at a step that really happened, not at a preview
    sRunning = false;
    sound_show_stop();
}

void ahead_restart(int64_t now) {
    state_drop_after(0);
    memcpy(sSave, hw_save, SAVE_SIZE);
    sSaveNumber++;
    reset_all(now);
    if (sRunning && sConfig.remote) sound_show_start();
}

void ahead_pause(int on, int64_t now) {
    if (!sRunning || (on != 0) == sPaused) return;
    sPaused = on != 0;
    if (sPaused) {
        sPausedAt = now;
        return;
    }
    Locked lock;
    sStart += now - sPausedAt;
}

void ahead_set_show(int show) { sConfig.show = show < 0 ? 0 : show > AHEAD_MAX_SHOW ? (int) AHEAD_MAX_SHOW : show; }

void ahead_shift_clock(int64_t counts) {
    Locked lock;
    sStart += counts;
}

// ---------------------------------------------------------------- stamps
uint32_t ahead_stamp(uint32_t player, uint32_t held, int touch_x, int touch_y, int64_t time) {
    if (player >= AHEAD_PLAYERS) return 0;
    if (touch_x < 0) touch_x = touch_y = -1;
    Locked lock;
    Local &l = sLocal[player];
    if (l.held == held && l.touch_x == touch_x && l.touch_y == touch_y) return 0;
    // The first step that is not due at `time`, and that the game has not closed.
    uint32_t step = due_at(time) + 1;
    if (due_time(step - 1) == time) step--;  // read exactly when it is due: still in time
    if ((int32_t) (step - sClosed) <= 0) step = sClosed + 1;
    step += (uint32_t) sConfig.delay;
    // The first change of a button after a step decides what it is in the next step. A second one within the same step
    // waits for the step after it: so nothing that was stamped is ever taken back, and no short press or short release
    // is lost.
    if (step != l.step) {
        l.before = step - 1 == l.step ? l.pad : l.held;
        l.fixed = l.before ^ l.held;
        l.pad = l.held;
        l.step = step;
        l.tap_x = l.tap_y = -1;
    }
    const uint32_t changed = (l.before ^ held) & ~l.fixed;
    l.fixed |= changed;
    l.pad = (l.pad & l.fixed & ~changed) | (held & changed) | (l.before & ~l.fixed);
    if (touch_x >= 0 && l.touch_x < 0) l.tap_x = touch_x, l.tap_y = touch_y;
    l.held = held;
    l.touch_x = touch_x;
    l.touch_y = touch_y;
    AheadStamp &s = sStamp[++sStampNumber % STAMPS];
    s.number = sStampNumber;
    s.step = step;
    s.time = time;
    s.player = player;
    s.held = held;
    s.pad = l.pad;
    s.touch_x = (int16_t) (touch_x >= 0 ? touch_x : l.tap_x);
    s.touch_y = (int16_t) (touch_x >= 0 ? touch_y : l.tap_y);
    s.pen = touch_x >= 0;
    return s.number;
}

int ahead_next_stamp(uint32_t after, AheadStamp *out) {
    Locked lock;
    if (after >= sStampNumber) return 0;
    uint32_t n = after + 1;
    if (sStampNumber - n >= STAMPS) n = sStampNumber - STAMPS + 1;
    *out = sStamp[n % STAMPS];
    return 1;
}

void ahead_input(uint32_t step, uint32_t player, uint32_t pad, int known) {
    if (player >= AHEAD_PLAYERS) return;
    if ((int32_t) (step - sFinal) <= 0 || step - sFinal >= AHEAD_RING - AHEAD_MAX_SHOW) {
        if ((int32_t) (step - sFinal) <= 0 && record_of(step).step == step && record_of(step).used.pad[player] == pad) return;
        sStats.too_old++;
        return;
    }
    set_entry(player, step, pad, pad, -1, -1, false);
    if (known) ahead_partner_done(player, step);
}

void ahead_partner(const AheadStamp *c) {
    if (c->player >= AHEAD_PLAYERS) return;
    if ((int32_t) (c->step - sFinal) <= 0 || c->step - sFinal >= AHEAD_RING - AHEAD_MAX_SHOW) {
        sStats.too_old++;
        return;
    }
    set_entry(c->player, c->step, c->pad, c->held, c->touch_x, c->touch_y, c->pen != 0);
}

void ahead_partner_done(uint32_t player, uint32_t step) {
    if (player < AHEAD_PLAYERS && (int32_t) (step - sDone[player]) > 0) sDone[player] = step;
}

// ---------------------------------------------------------------- work
int ahead_work(int64_t now) {
    if (!sRunning || sPaused) return 0;
    int did = 0;
    uint32_t due;
    {
        Locked lock;
        due = due_at(now);
        // The computer stood still: a game for one goes on from here instead of racing to catch up.
        if (!sConfig.remote && (int32_t) (due - sLive) > 6) {
            sStart += due_time(due) - due_time(sLive + 1);
            sStats.late += due - sLive - 1;
            due = sLive + 1;
        }
        if ((int32_t) (due - sClosed) > 0) sClosed = due;
        for (; sStampTaken != sStampNumber; sStampTaken++) {
            if (sStampNumber - sStampTaken > STAMPS) sStampTaken = sStampNumber - STAMPS;
            const AheadStamp &s = sStamp[(sStampTaken + 1) % STAMPS];
            if (!(sConfig.local >> s.player & 1)) continue;
            set_entry(s.player, s.step, s.pad, s.held, s.touch_x, s.touch_y, s.pen != 0, s.time);
            if (!sReacting) {
                sWorkStart = clock_now();
                sReacting = true;
            }
        }
    }

    // The first step that ran with other buttons than those we know now
    if (sChanged) {
        sChanged = false;
        for (uint32_t k = sFinal + 1; (int32_t) (sLive - k) >= 0; k++) {
            const AheadInput in = buttons_for(k);
            if (record_of(k).step == k && same_input(record_of(k).used, in)) continue;
            if (state_load(k - 1) != 0) {
                sStats.too_old++;
                break;
            }
            sStats.corrections++;
            sStats.steps_again += sLive - (k - 1);
            sLive = k - 1;
            did |= AHEAD_DID_CORRECT;
            break;
        }
    }

    // Steps whose time has come and that ran with the right buttons
    for (uint32_t k = sSounded + 1; (int32_t) (due - k) >= 0 && (int32_t) (sLive - k) >= 0; k++) {
        if (sConfig.remote) {
            Record &heard = record_of(k);  // the game's own sound of the step makes room for what may be heard of it
            heard.sound_frames = sound_show(k, partner_limit(k), heard.sound, AHEAD_SOUND);
        }
        queue_sound(record_of(k));
        sSounded = k;
        sStats.steps++;
        did |= AHEAD_NEW_SOUND;
    }
    uint32_t last = partner_limit(due);
    if ((int32_t) (last - sLive) > 0) last = sLive;
    if ((int32_t) (last - sFinal) > 0) {
        for (uint32_t k = sFinal + 1; (int32_t) (last - k) >= 0; k++)
            if (record_of(k).saved) {
                memcpy(sSave, record_of(k).save, SAVE_SIZE);
                sSaveNumber++;
            }
        sFinal = last;
        move_base(last);
        state_drop_before(sKeepFrom != NONE && (int32_t) (sKeepFrom - last) < 0 ? sKeepFrom : last);
        if (record_of(last).restart && record_of(last).step == last && sLive == last && state_restart()) sStats.restarts++;
        did |= AHEAD_NEW_FINAL;
    }

    // Run what is missing for the picture of this moment, then prepare the next one.
    const uint32_t wanted = due + (uint32_t) sConfig.show;
    // Far behind a partner's buttons: do not run further than can be taken back.
    const uint32_t limit = sFinal + (uint32_t) sConfig.back + (uint32_t) sConfig.show + 1;
    const bool waits = record_of(sLive).step == sLive && record_of(sLive).restart && sLive != sFinal;
    const bool may_run = !waits && (!sConfig.remote || (int32_t) (limit - sLive) > 0);
    if ((int32_t) (wanted - sLive) > 0 && may_run) {
        if ((int32_t) (due - sLive) > 1) sStats.late++;
        sToGo = (int) (wanted - (sLive + 1));
        // Online a PC that is too slow is late at every step. It must not stop showing pictures because of that.
        const double unseen = sConfig.remote ? (double) (now - sShownAt) / (double) sConfig.rate : 0;
        if (unseen > 0.1 && sToGo > 2) sToGo = 2;
        const bool shown = sLive + 1 == wanted || unseen > 0.15;
        if (shown) sToGo = 0;
        run_step(sLive + 1, shown);
        did |= AHEAD_DID_RUN;
        if (shown) sShownAt = now, did |= AHEAD_NEW_PICTURE;
        if (sLive == wanted) {
            if (sReacting) {
                const double us = (double) (clock_now() - sWorkStart) * 1e6 / (double) sConfig.rate;
                sStats.react_us += (us - sStats.react_us) * (sStats.react_us == 0 ? 1.0 : 0.1);
                sReacting = false;
            }
        }
    } else if (sConfig.show > 0 && sLive == wanted && may_run) {
        sToGo = 0;
        run_step(sLive + 1, true);
        sShownAt = now;
        did |= AHEAD_DID_RUN | AHEAD_NEW_PICTURE;
    } else {
        sReacting = false;
    }
    return did;
}

void ahead_keep_from(uint32_t step) { sKeepFrom = step; }

int64_t ahead_next_time(void) {
    Locked lock;
    return due_time(sClosed + 1);
}

uint32_t ahead_due_step(int64_t now) {
    Locked lock;
    return due_at(now);
}
uint32_t ahead_final_step(void) { return sFinal; }
uint32_t ahead_live_step(void) { return sLive; }
int ahead_to_go(void) { return sToGo; }
int64_t ahead_step_time(uint32_t step) {
    Locked lock;
    return due_time(step);
}

// ---------------------------------------------------------------- results
const AheadPicture *ahead_picture(uint32_t step) {
    static AheadPicture out;
    const Record &r = record_of(step);
    if (r.step != step || !r.shown || (int32_t) (sLive - step) < 0) return nullptr;
    out.step = step;
    out.version = r.version;
    out.from = ahead_step_time(step - (uint32_t) sConfig.show);
    out.to = ahead_step_time(step - (uint32_t) sConfig.show + 1);
    const Record &shows = record_of(step - 1), &last = record_of(step - 2);
    out.input_time = shows.step == step - 1 ? shows.input_time : 0;
    out.steer_count = shows.step == step - 1 ? shows.next_steer_count : 0;
    memcpy(out.steer, shows.next_steer, sizeof(AheadSteer) * (size_t) out.steer_count);
    out.before_version = shows.step == step - 1 ? shows.version : 0;
    out.before_count = last.step == step - 2 ? last.next_steer_count : 0;
    memcpy(out.before, last.next_steer, sizeof(AheadSteer) * (size_t) out.before_count);
    return &out;
}

uint32_t ahead_shown_step(int64_t time) { return ahead_due_step(time) + (uint32_t) sConfig.show; }

int ahead_take_sound(int16_t *stereo, int max_frames) {
    int n = 0;
    for (; n < max_frames && sSoundOut != sSoundIn; n++, sSoundOut++) memcpy(&stereo[n * 2], &sSound[(sSoundOut % SOUND_QUEUE) * 2], 4);
    return n;
}

uint32_t ahead_save_data(uint8_t out[0x2000]) {
    if (out) memcpy(out, sSave, SAVE_SIZE);
    return sSaveNumber;
}

int ahead_used_input(uint32_t step, AheadInput *out) {
    const Record &r = record_of(step);
    if (r.step != step || (int32_t) (sLive - step) < 0) return 1;
    *out = r.used;
    return 0;
}

void ahead_get_stats(AheadStats *out) { *out = sStats; }

}  // extern "C"
