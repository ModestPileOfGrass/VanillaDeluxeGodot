// Online: what the display needs to draw a partner at another moment than the present (platform/partner_view.h). Every run of
// every step goes into a ring in shared memory, also the ones that correct an older step: where everything is, and how the
// partners' models stand, with the names and columns of host_lists.cpp.
#include <string.h>
#include "../../net/net_api.h"
#include "../../platform/platform.h"
#include "gfx3d.h"
#include "host.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void *array(LinkPast *p, const char *name, uint32_t type, uint32_t count) {
    static const uint32_t SIZE[LINK_TYPES] = {4, 4, 8, 1, 8, 1};
    const uint32_t at = (p->used + 15) & ~15u, bytes = SIZE[type] * count;
    if (p->arrays >= LINK_PAST_ARRAYS || at + bytes > LINK_PAST_BLOB) return nullptr;
    LinkArray &a = p->array[p->arrays++];
    memset(&a, 0, sizeof a);
    strncpy(a.name, name, sizeof a.name - 1);
    a.type = type, a.count = count, a.offset = at;
    p->used = at + bytes;
    return p->blob + at;
}

// The models of one object. The list that step k makes shows the state after step k - 1.
static void pack_models(LinkPast *p, const gfx3d_list *l, uint32_t object) {
    int row[16], n = 0, bones = 0;
    for (int i = 0; i < l->model_count && n < 16; i++)
        if (l->model[i].object == object) row[n++] = i, bones += l->model[i].bone_count;
    if (!n) return;
    int32_t *m = (int32_t *) array(p, "d3_model", LINK_I32, (uint32_t) n * 12);
    float *mf = (float *) array(p, "d3_model_f", LINK_F32, (uint32_t) n * 24);
    int32_t *a = (int32_t *) array(p, "d3_anim", LINK_I32, (uint32_t) n * 24);
    float *af = (float *) array(p, "d3_anim_f", LINK_F32, (uint32_t) n * 18);
    float *b = (float *) array(p, "d3_bone_f", LINK_F32, (uint32_t) bones * 24);
    static char names[1 << 14];
    size_t used = 0;
    if (!m || !mf || !a || !af || !b) {
        p->arrays = p->used = 0;
        return;
    }
    memset(a, 0, (size_t) n * 96);
    memset(af, 0, (size_t) n * 72);
    for (int i = 0, first = 0; i < n; i++) {
        const gfx3d_model &q = l->model[row[i]];
        const int32_t numbers[12] = {q.file, q.index, (int32_t) q.object, q.object_kind, q.part, q.is_new, first, q.bone_count, q.anim_count, q.bone_scaling, q.camera, 0};
        memcpy(m + i * 12, numbers, sizeof numbers);
        memcpy(mf + i * 24, q.base, 48);
        memcpy(mf + i * 24 + 12, q.prev_base, 48);
        for (int k = 0; k < 6 && k < q.anim_count; k++) {
            int32_t *x = a + (i * 6 + k) * 4;
            float *y = af + (i * 6 + k) * 3;
            memcpy(x, q.anim[k].kind, 4);
            x[1] = q.anim[k].file, x[2] = q.anim[k].index, x[3] = q.anim[k].frame_count;
            y[0] = q.anim[k].frame, y[1] = q.anim[k].prev_frame, y[2] = q.anim[k].weight;
        }
        for (int k = 0; k < q.bone_count; k++) {
            memcpy(b + (first + k) * 24, l->bone[q.first_bone + k].m, 48);
            memcpy(b + (first + k) * 24 + 12, l->bone[q.first_bone + k].prev_m, 48);
        }
        first += q.bone_count;
        for (const char *s = q.name; s && *s && used < sizeof names - 4; s++) names[used++] = *s;
        names[used++] = '\n';
    }
    names[used] = 0;
    if (char *o = (char *) array(p, "d3_names", LINK_TEXT, (uint32_t) used + 1)) memcpy(o, names, used + 1);
}

extern "C" void host_partner_after(uint32_t step, uint32_t want) {
    if (!net_playing()) return;
    LinkPast *p = &host_link->past[step % LINK_PAST];
    InterlockedExchange((volatile LONG *) &p->number, 0);
    p->actors.step = step;
    actors_read(&p->actors);
    p->arrays = p->used = 0;
    p->partner = 0;
    const int own = net_own_place();
    for (int i = 0; i < p->actors.count; i++)
        if (p->actors.actor[i].slot && p->actors.actor[i].slot != own + 1) p->partner = p->actors.actor[i].id;
    if ((want & LINK_LIST_3D) && p->partner)
        if (const gfx3d_list *l = gfx3d_draw_list()) pack_models(p, l, p->partner);
    MemoryBarrier();
    InterlockedExchange((volatile LONG *) &p->number, InterlockedIncrement((volatile LONG *) &host_link->past_written));
}
