#include "partner_view.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {

const double PIXEL = 4096;
const double CUT = 64 * PIXEL;      // farther within one step is another place, not a motion
const double SAME = 0.05 * PIXEL;
enum { THINGS = 192 };

struct Thing {
    uint32_t id;                    // 0 = empty
    bool drawn;
    double delay;                   // steps behind the present that the distance asks for, moves slowly
    double back;                    // extra steps after a correction ...
    double off[3];                  // ... and what is left between the old and the new way, both run out within catch_ms
    double age;                     // ms since that correction
    double length;                  // ms it takes
    double shown[3], speed[3];      // last drawn place, and motion per ms
    double tau;                     // moment drawn last
    uint32_t changed;               // first step whose record was replaced by another one since the last drawing, 0 = none
    bool started;                   // ... and there its action became another one
    uint32_t seen;                  // drawing number
    ActorRecord held;
    uint32_t gone;                  // step at which it is missing, while it is held
};

double ease(double u) { return u <= 0 ? 0 : u >= 1 ? 1 : u * u * (3 - 2 * u); }
// Catching up: nearly even, with a soft end, so that the extra speed stays small
double catching(double u) { return u <= 0 ? 0 : u >= 1 ? 1 : 0.6 * u + 0.4 * ease(u); }

}  // namespace

struct PartnerView {
    PartnerRules rules;
    ActorStep step[ACTOR_STEPS];
    bool have[ACTOR_STEPS];
    uint32_t newest;
    Thing thing[THINGS];
    double lag;                     // steps between the present and the confirmed step, the recent worst case
    uint32_t drawing;
    ActorResult result[2];
    bool results;
};

namespace {

const ActorStep *step_of(const PartnerView *v, uint32_t step) {
    const uint32_t i = step % ACTOR_STEPS;
    return v->have[i] && v->step[i].step == step ? &v->step[i] : nullptr;
}
const ActorRecord *find(const ActorStep *s, uint32_t id) {
    if (s)
        for (int i = 0; i < s->count; i++)
            if (s->actor[i].id == id) return &s->actor[i];
    return nullptr;
}
const ActorRecord *player(const ActorStep *s, int slot) {
    if (s)
        for (int i = 0; i < s->count; i++)
            if (s->actor[i].slot == slot + 1) return &s->actor[i];
    return nullptr;
}
Thing *thing_of(PartnerView *v, uint32_t id, bool add) {
    Thing *empty = nullptr;
    for (uint32_t k = 0; k < THINGS; k++) {
        Thing &t = v->thing[(id + k) % THINGS];
        if (t.id == id) return &t;
        if (!t.id && !empty) empty = &t;
    }
    if (!add || !empty) return nullptr;
    memset(empty, 0, sizeof *empty);
    empty->id = id;
    return empty;
}

double apart(const PartnerView *v, double ax, double ay, double bx, double by) {
    double dx = fabs(ax - bx);
    const double ring = v->rules.ring_px * PIXEL;
    if (ring > 0) {
        dx = fmod(dx, ring);
        if (dx > ring - dx) dx = ring - dx;
    }
    return hypot(dx, ay - by) / PIXEL;
}

// The way of a thing at the moment tau. False when it does not exist there.
bool way(const PartnerView *v, uint32_t id, double tau, double out[3], const ActorRecord **from, const ActorRecord **to) {
    const uint32_t k = (uint32_t) floor(tau);
    const ActorRecord *a = find(step_of(v, k), id), *b = find(step_of(v, k + 1), id);
    if (!a && !b) return false;
    if (!a) a = b;
    if (!b) b = a;
    const double f = tau - k;
    if (fabs((double) a->x - b->x) > CUT || fabs((double) a->y - b->y) > CUT) a = b;
    out[0] = a->x + (b->x - a->x) * f;
    out[1] = a->y + (b->y - a->y) * f;
    out[2] = a->z + (b->z - a->z) * f;
    *from = a, *to = b;
    return true;
}

bool other(const ActorRecord *a, const ActorRecord *b) {
    if (!a != !b) return true;
    return a && (fabs((double) a->x - b->x) > SAME || fabs((double) a->y - b->y) > SAME || a->state != b->state || a->animation != b->animation ||
                 a->power != b->power || a->facing != b->facing || a->life != b->life);
}

}  // namespace

extern "C" {

void partner_rules(PartnerRules *r) {
    *r = {56, 128, 120, 0.25, 0, 32, 1, 0};  // measured with core/tests/partner_test.cpp, see docs/LATENCY.md
}

PartnerView *partner_new(void) {
    PartnerView *v = (PartnerView *) calloc(1, sizeof(PartnerView));
    if (v) partner_rules(&v->rules);
    return v;
}
void partner_free(PartnerView *v) { free(v); }
void partner_clear(PartnerView *v) {
    const PartnerRules r = v->rules;
    memset((void *) v, 0, sizeof *v);
    v->rules = r;
}
void partner_set_rules(PartnerView *v, const PartnerRules *r) { v->rules = *r; }

void partner_put(PartnerView *v, const ActorStep *s) {
    const ActorStep *old = step_of(v, s->step);
    if (old) {
        for (int i = 0; i < s->count; i++) {
            const ActorRecord *a = find(old, s->actor[i].id);
            if (!other(a, &s->actor[i])) continue;
            Thing *t = thing_of(v, s->actor[i].id, false);
            if (!t || (t->changed && t->changed <= s->step)) continue;
            t->changed = s->step;
            t->started = !a || a->state != s->actor[i].state || a->animation != s->actor[i].animation;
        }
        for (int i = 0; i < old->count; i++)
            if (!find(s, old->actor[i].id))
                if (Thing *t = thing_of(v, old->actor[i].id, false)) {
                    if (!t->changed || t->changed > s->step) t->changed = s->step, t->started = true;
                }
    }
    const uint32_t i = s->step % ACTOR_STEPS;
    v->step[i] = *s;
    v->have[i] = true;
    if ((int32_t) (s->step - v->newest) > 0 || !v->newest) v->newest = s->step;
}

int partner_draw(PartnerView *v, double present, uint32_t confirmed, int own, double ms, ViewActor *out) {
    const PartnerRules &r = v->rules;
    v->drawing++;
    if (!(ms > 0)) ms = 1;
    const double steps = ms * 0.06;               // of real time
    // How far the confirmed steps are behind: the recent worst case, forgotten slowly
    double behind = present - (double) confirmed;
    if (behind < 0) behind = 0;
    v->lag = behind > v->lag ? behind : v->lag - (v->lag - behind) * (1 - exp(-ms / 3000));
    double full = v->lag + r.margin;
    if (full > ACTOR_STEPS / 2) full = ACTOR_STEPS / 2;

    const uint32_t now = (uint32_t) floor(present);
    const ActorStep *a = step_of(v, now), *b = step_of(v, now + 1);
    if (!a) a = b;
    if (!a) return 0;
    const ActorRecord *me = player(a, own);
    // The game numbers things in the order in which they come. After a correction the same thing may have another number.
    for (Thing &t : v->thing) {
        if (!t.id || !t.drawn || t.held.slot || find(a, t.id) || find(b, t.id)) continue;
        const ActorRecord *best = nullptr;
        double nearest = 32;
        for (int i = 0; i < a->count; i++) {
            const ActorRecord &q = a->actor[i];
            if (q.kind != t.held.kind || thing_of(v, q.id, false)) continue;
            const double d = apart(v, q.x, q.y, t.shown[0], t.shown[1]);
            if (d < nearest) nearest = d, best = &q;
        }
        if (best) t.id = best->id;
    }
    // Everything that exists now, or existed a short time ago and is still drawn
    uint32_t id[THINGS];
    int ids = 0;
    auto want = [&](uint32_t n) {
        for (int i = 0; i < ids; i++)
            if (id[i] == n) return;
        if (n && ids < THINGS) id[ids++] = n;
    };
    for (int i = 0; i < a->count; i++) want(a->actor[i].id);
    if (b) for (int i = 0; i < b->count; i++) want(b->actor[i].id);
    for (const Thing &t : v->thing)
        if (t.id && t.drawn) want(t.id);
    if (full > 0)
        if (const ActorStep *past = step_of(v, (uint32_t) (present - full)))
            for (int i = 0; i < past->count; i++) want(past->actor[i].id);

    int count = 0;
    for (int n = 0; n < ids && count < ACTOR_MAX + 32; n++) {
        Thing *t = thing_of(v, id[n], true);
        if (!t) continue;
        const ActorRecord *here = find(a, t->id);
        if (!here && b) here = find(b, t->id);
        const bool mine = here && here->slot == own + 1;

        // 1. The delay that the distance asks for
        double target = 0;
        if (!mine && me && r.far_px > 0) {
            const double x = here ? here->x : t->shown[0], y = here ? here->y : t->shown[1];
            target = full * ease((apart(v, x, y, me->x, me->y) - r.near_px) / (r.far_px - r.near_px));
        }
        if (!t->drawn) t->delay = target;
        else if (target > t->delay) t->delay = fmin(target, t->delay + steps * r.speed);
        else t->delay = fmax(target, t->delay - steps * r.speed);

        // 2. A correction of what is drawn
        double tau = present - t->delay;
        if (t->length > 0) t->age += ms;
        double left = t->length > 0 ? 1 - catching(t->age / t->length) : 0;
        if (left <= 0) t->length = t->back = 0;
        tau -= t->back * left;
        const ActorRecord *from = nullptr, *to = nullptr;
        double at[3];
        // Own presses only change the step that is running. An older one that changed is the partner's doing (a bump).
        if (mine && t->changed >= now) t->changed = 0;
        if (t->drawn && t->changed && t->changed < tau + 1) {
            double was[3];
            for (int i = 0; i < 3; i++) was[i] = t->shown[i] + t->speed[i] * ms;  // where it would be drawn now without it
            double back = 0;
            // The own character stays in the present: only its place glides. Everything else begins where its new way begins.
            if (!mine && t->started) back = tau - (double) (t->changed - 1);
            if (back < 0) back = 0;
            if (back > 14) back = 14;
            if (r.catch_ms > 0 && way(v, t->id, tau - back, at, &from, &to)) {
                const double dx = was[0] - at[0], dy = was[1] - at[1], dz = was[2] - at[2];
                if (fabs(dx) < CUT && fabs(dy) < CUT && (back > 0.01 || hypot(dx, dy) > SAME)) {
                    t->back = t->back * left + back;
                    t->off[0] = dx, t->off[1] = dy, t->off[2] = dz;
                    t->age = 0;
                    const double part = t->back / 5;   // the same extra speed for a short and a long way
                    t->length = r.catch_ms * (part < 0.6 ? 0.6 : part > 2 ? 2 : part);
                    left = 1;
                    tau -= back;
                }
            }
        }
        t->changed = 0;
        t->started = false;

        // 3. Its place
        uint32_t flags = mine ? VIEW_OWN : 0;
        const bool exists = way(v, t->id, tau, at, &from, &to);
        const uint32_t k = (uint32_t) floor(tau);
        // 4. Coming and going of things that a partner can still change
        if (r.hold && !mine) {
            const ActorRecord *he = player(step_of(v, k + 1), 1 - own);
            const bool uncertain = (int32_t) (k + 1 - confirmed) > 0;
            if (!exists && t->drawn && uncertain) {
                if (!t->gone) t->gone = k + 1;
                const double reach = r.reach_px + 4.0 * (double) (int32_t) (k + 1 - confirmed);
                const bool near = he && apart(v, he->x, he->y, t->shown[0], t->shown[1]) <= reach;
                if (near) {
                    out[count++] = {t->id, VIEW_HELD, tau, t->shown[0], t->shown[1], t->shown[2], {t->shown[0], t->shown[1], t->shown[2]}, &t->held, &t->held};
                    t->tau = tau;
                    memset(t->speed, 0, sizeof t->speed);
                    t->seen = v->drawing;
                    continue;
                }
            }
            if (exists && !t->drawn && uncertain && !find(step_of(v, confirmed), t->id) && he && from->slot == 0 &&
                apart(v, he->x, he->y, at[0], at[1]) <= r.reach_px + 4.0 * (double) (int32_t) (k + 1 - confirmed)) {
                t->id = 0;                        // not certain that it ever comes to be
                continue;
            }
        }
        if (!exists) {
            t->id = 0;
            t->drawn = false;
            continue;
        }
        for (int i = 0; i < 3; i++) at[i] += t->off[i] * (t->length > 0 ? left : 0);
        if (!t->drawn) flags |= VIEW_NEW;
        for (int i = 0; i < 3; i++) {
            const double d = at[i] - t->shown[i];
            t->speed[i] = t->drawn && fabs(d) < CUT ? d / ms : 0;
            t->shown[i] = at[i];
        }
        t->tau = tau;
        t->drawn = true;
        t->gone = 0;
        t->held = *to;
        t->seen = v->drawing;
        ViewActor &o = out[count++];
        o = {t->id, flags, tau, at[0], at[1], at[2], {at[0], at[1], at[2]}, from, to};
        const ActorRecord *p, *q;
        way(v, t->id, present, o.here, &p, &q);
    }
    for (Thing &t : v->thing)
        if (t.id && t.seen != v->drawing) t.id = 0, t.drawn = false;

    // Counters: a change shows at once when the partner is far away, else when it is confirmed
    const ActorStep *certain = step_of(v, confirmed);
    const ActorRecord *he = player(a, 1 - own);
    const bool involved = me && he && apart(v, me->x, me->y, he->x, he->y) <= r.reach_px + 4.0 * behind + 4.0 * behind;
    for (int p = 0; p < 2; p++) {
        const ActorStep *s = r.hold && (p != own || involved) && certain ? certain : a;
        v->result[p] = s->result[p];
    }
    v->results = true;
    return count;
}

void partner_results(const PartnerView *v, ActorResult out[2]) { memcpy(out, v->result, sizeof v->result); }

double partner_delay(const PartnerView *v, uint32_t id) {
    for (const Thing &t : v->thing)
        if (t.id == id) return t.delay + (t.length > 0 ? t.back * (1 - catching(t.age / t.length)) : 0);
    return 0;
}

}  // extern "C"
