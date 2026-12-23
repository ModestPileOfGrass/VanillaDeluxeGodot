// What to draw at one moment, see ahead.h. Built into the core (tests) and into the display side.
#include <string.h>
#include "ahead.h"

static const AheadSteer *find(const AheadSteer *list, int count, uint32_t id) {
    for (int i = 0; i < count; i++)
        if (list[i].id == id) return &list[i];
    return nullptr;
}

static void add(AheadSteer *list, int *count, uint32_t id, double x, double y, double z) {
    if (x == 0 && y == 0 && z == 0) return;
    for (int i = 0; i < *count; i++)
        if (list[i].id == id) {
            list[i].x += (int32_t) x, list[i].y += (int32_t) y, list[i].z += (int32_t) z;
            return;
        }
    if (*count < AHEAD_STEER) list[(*count)++] = {id, (int32_t) x, (int32_t) y, (int32_t) z};
}

static bool far_away(const AheadSteer &s) {  // farther than any motion within one step: it went somewhere else, no steering
    const int32_t most = 48 * 4096;
    return s.x > most || s.x < -most || s.y > most || s.y < -most;
}

extern "C" double ahead_view(AheadView *v, const AheadPicture *p, int64_t time, int64_t frame, int64_t rate, AheadSteer *out, int *count) {
    const double span = (double) (p->to - p->from);
    double share = span > 0 ? (double) (time - p->from) / span : 1;
    share = share < 0 ? 0 : share > 1 ? 1 : share;
    double length = (double) rate * 0.008;
    if (length > 2.0 * (double) frame) length = 2.0 * (double) frame;
    if (length < 1) length = 1;

    // Two ways to be somewhere else than the last drawn frame promised:
    //   the same step in a new version: the difference counts as much as the step was already done (v->share)
    //   the next step begins, and the step before it was made again after its last drawing: it counts in full
    AheadSteer jump[AHEAD_STEER];
    int jumps = 0;
    if (v->step == p->step && v->version != p->version) {
        for (int i = 0; i < p->steer_count; i++) {
            const AheadSteer &n = p->steer[i], *o = find(v->steer, v->steer_count, n.id);
            add(jump, &jumps, n.id, (n.x - (o ? o->x : 0)) * v->share, (n.y - (o ? o->y : 0)) * v->share, (n.z - (o ? o->z : 0)) * v->share);
        }
        for (int i = 0; i < v->steer_count; i++)
            if (!find(p->steer, p->steer_count, v->steer[i].id))
                add(jump, &jumps, v->steer[i].id, -v->steer[i].x * v->share, -v->steer[i].y * v->share, -v->steer[i].z * v->share);
    } else if (v->step + 1 == p->step && v->version && v->version != p->before_version) {
        for (int i = 0; i < p->before_count; i++) {
            const AheadSteer &n = p->before[i], *o = find(v->steer, v->steer_count, n.id);
            add(jump, &jumps, n.id, n.x - (o ? o->x : 0), n.y - (o ? o->y : 0), n.z - (o ? o->z : 0));
        }
        for (int i = 0; i < v->steer_count; i++)
            if (!find(p->before, p->before_count, v->steer[i].id)) add(jump, &jumps, v->steer[i].id, -v->steer[i].x, -v->steer[i].y, -v->steer[i].z);
    }
    if (jumps) {
        // What was left at the last drawn frame goes on together with the new difference.
        const double left = 1 - (double) (v->time - v->rest_time) / length;
        int n = 0;
        for (int i = 0; i < v->rest_count; i++) {
            AheadSteer r = v->rest[i];
            const double k = left > 0 ? left : 0;
            r.x = (int32_t) (r.x * k), r.y = (int32_t) (r.y * k), r.z = (int32_t) (r.z * k);
            if (r.x | r.y | r.z) v->rest[n++] = r;
        }
        v->rest_count = n;
        for (int i = 0; i < jumps; i++)
            if (!far_away(jump[i])) add(v->rest, &v->rest_count, jump[i].id, jump[i].x, jump[i].y, jump[i].z);
        v->rest_time = v->time;
    }
    const double left = 1 - (double) (time - v->rest_time) / length;
    int n = 0;
    if (left > 0) {
        for (int i = 0; i < v->rest_count; i++)
            out[n++] = {v->rest[i].id, (int32_t) (v->rest[i].x * left), (int32_t) (v->rest[i].y * left), (int32_t) (v->rest[i].z * left)};
    } else {
        v->rest_count = 0;
    }
    *count = n;
    v->step = p->step;
    v->version = p->version;
    v->share = share;
    v->time = time;
    v->steer_count = p->steer_count;
    memcpy(v->steer, p->steer, sizeof(AheadSteer) * (size_t) p->steer_count);
    return share;
}
