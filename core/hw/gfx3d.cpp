// PC version of the DS 3D hardware. This file: commands, matrices, lighting, polygon lists, readable registers and
// the link between two frames. The picture is drawn by gfx3d_raster.inl.
//
// Sources: GBATEK, publicly known findings about how the hardware rounds (edge slopes, coverage, lighting), and
// comparisons with pictures recorded in melonDS, used as an outside test tool. No code was taken from an emulator.
// All geometry is integer math with the DS bit widths.
#include "hw.h"
#include "gfx3d.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__wasi__)
#include <pthread.h>
#include <unistd.h>
#endif

typedef int8_t s8;
typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
typedef uint32_t u32;
typedef int64_t s64;
typedef uint64_t u64;

namespace {

inline s32 sext(u32 v, int bits) { return (s32) (v << (32 - bits)) >> (32 - bits); }
inline int imin(int a, int b) { return a < b ? a : b; }
inline int imax(int a, int b) { return a > b ? a : b; }
inline u32 io32(u32 o) { u32 v; memcpy(&v, hw_io + o, 4); return v; }
inline u16 io16(u32 o) { u16 v; memcpy(&v, hw_io + o, 2); return v; }
inline void io32w(u32 o, u32 v) { memcpy(hw_io + o, &v, 4); }

// Array that only grows. Elements are plain data.
template <typename T> struct Buf {
    T *p = nullptr;
    int n = 0, cap = 0;
    void reserve(int want) {
        if (want <= cap) return;
        cap = imax(want, cap ? cap * 2 : 256);
        p = (T *) realloc((void *) p, sizeof(T) * (size_t) cap);
        if (!p) abort();
    }
    T &add() { reserve(n + 1); return p[n++]; }
    T &operator[](int i) { return p[i]; }
    const T &operator[](int i) const { return p[i]; }
    void release() { free((void *) p); p = nullptr; n = cap = 0; }
};

// ---------------------------------------------------------------- polygon lists
enum { MAX_POLYS = 2048, MAX_VERTS = 6144, MAX_RECORDS = 16384 };

struct Vtx {
    s32 pos[4];   // clip space x y z w
    u8 col[3];    // 0..31
    s16 st[2];    // 1/16 texels, after the texture matrix
    s32 group;
};

enum { PF_SHOWN = 1, PF_FRONT = 2, PF_EXTRA = 4 };  // inside the DS picture; front side; too many for the DS, draw list only

struct Poly {
    s32 v[4];      // indices into the vertex list
    u8 n;
    u8 flags;      // PF_*
    u16 key;       // sort key: bottom line << 8 | top line
    u32 attr, tex, pal;
    u8 vp[4];      // viewport x0 y0 x1 y1 as written
};

// A run of vertices with the same matrix, texture and attributes. Used to find the same thing in the last frame.
struct Group {
    s32 first, count;
    u32 tex, pal, attr;
    u32 h_geo, h_full;   // hash of the vertices as sent: positions only, and with texture data
    float sx[4], sy[4], w;  // screen position of four of the vertices, DS pixels; w = 0: not in front of the camera
    s32 prev;            // group in the last frame, -1 = none
    float moved;         // since the last frame
    u8 same_tex;
};

#include "gfx3d_track.inl"

struct List {
    Track t;                 // for the draw list, only filled when it is switched on
    Buf<Vtx> v;
    Buf<Poly> p;
    Buf<Group> g;
    int hw_polys, hw_verts;  // as counted by the DS
    bool manual_sort, wbuffer, overflow;
    u32 linked;              // number of the list that the prev fields belong to, 0 = none
    u32 number;              // of this list, never used twice
    int pins;                // saved states that need it
    List *twin;              // see gfx3d_twin_begin
    bool empty() const { return !(v.n | p.n | g.n | t.cam.n | t.mtl.n | t.model.n); }
    void clear(u32 mode) {
        static u32 numbers;
        number = ++numbers;
        linked = 0;
        twin = nullptr;
        v.n = p.n = g.n = hw_polys = hw_verts = 0;
        // GUESS: the sort bit counts for the list after the swap, as GBATEK says. melonDS uses it for the list before it.
        // Only the first frame after a scene change could show a difference: the game keeps the bits during a scene.
        manual_sort = mode & 1;
        wbuffer = (mode >> 1) & 1;
        overflow = false;
        t.clear(g_track.wanted);
    }
};

struct Regs {  // rendering registers, copied at vertical blank
    u16 cnt, clear_depth, clear_offset, fog_offset;
    u32 clear_color, fog_color;
    u8 alpha_ref;
    bool enabled;
    u16 edge[8], toon[32];
    u8 fog[32];
};

// ---------------------------------------------------------------- lock
#ifdef _WIN32
SRWLOCK g_lock = SRWLOCK_INIT;
struct Locked {
    Locked() { AcquireSRWLockExclusive(&g_lock); }
    ~Locked() { ReleaseSRWLockExclusive(&g_lock); }
};
#elif defined(__wasi__)
struct Locked {};
#else
pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
struct Locked {
    Locked() { pthread_mutex_lock(&g_lock); }
    ~Locked() { pthread_mutex_unlock(&g_lock); }
};
#endif

// Lists: one being built, up to two waiting for a vertical blank, the shown one and the one before it. A finished list
// never changes (except its links to the one before it, which are always the same), so a saved state only has to pin it.
enum { SLOTS = 32, MAX_WAITING = 2, MAX_LISTS = 6 + SLOTS * (2 + MAX_WAITING) };
List *g_list[MAX_LISTS];
int g_list_count;
List *g_build, *g_shown, *g_last, *g_wait[MAX_WAITING];
int g_waiting;
bool g_new_frame;
Regs g_regs;
int g_extra;
int g_blended_groups;

List *g_twin, *g_twin_from;  // finished twin of g_build; the list that waits while its twin is built

// Twins are drawn instead of the lists they belong to while this exists
struct UseTwin {
    List *shown, *last;
    explicit UseTwin(bool on) : shown(g_shown), last(g_last) {
        if (!on || !g_shown || !g_shown->twin) return;
        g_shown = shown->twin;
        if (last == shown) g_last = g_shown;
        else if (last && last->twin) g_last = last->twin;
    }
    ~UseTwin() { g_shown = shown, g_last = last; }
};

bool list_in_use(const List *l) {
    bool used = l->pins || l == g_build || l == g_shown || l == g_last || l == g_twin || l == g_twin_from;
    for (int i = 0; i < g_waiting; i++) used |= l == g_wait[i];
    return used;
}

List *free_list() {
    for (int k = 0; k < g_list_count; k++) {
        List *l = g_list[k];
        bool used = list_in_use(l);
        for (int i = 0; i < g_list_count && !used; i++) used = g_list[i]->twin == l && list_in_use(g_list[i]);
        if (!used) return l;
    }
    if (g_list_count == MAX_LISTS) abort();
    List *l = (List *) calloc(1, sizeof(List));  // zero = empty buffers
    if (!l) abort();
    return g_list[g_list_count++] = l;
}

// ---------------------------------------------------------------- geometry state
struct Mtx { s32 m[16]; };
const Mtx IDENTITY = {{4096, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 4096}};

struct Light {
    s32 dir[3];   // toward the light, 9 bits of fraction
    s32 recip;    // 1 / (1 - z) for the shine level
    u8 col[3];
};

struct Geo {
    // command input
    u32 pack;            // packed commands still to do
    int pack_left, pack_n;
    u32 pack_buf[32];
    u32 port_cmd;        // direct ports
    int port_n;
    u32 port_buf[32];

    u32 mode;
    Mtx proj, pos, vec, tex, clip;
    Mtx s_proj, s_tex, s_pos[32], s_vec[32];
    u32 sp_proj, sp_pos, sp_tex;
    bool clip_dirty, results_dirty;

    bool error, box_hit;
    u32 irq_mode;        // GXSTAT bits 30-31
    u32 stat_shadow;     // what we last put in hw_io

    u32 behind[2];       // FIFO entries written after each waiting swap (MAX_WAITING)

    // vertex state
    s16 cur[3];
    u8 color[3];
    s16 raw_st[2], st[2];
    s32 normal[3];
    u32 attr_next, attr, teximage, pltt;
    u8 vp[4];
    Light light[4];
    u8 dif[3], amb[3], spe[3], emi[3];
    bool shine_on;
    u8 shine[128];

    // primitive assembly
    u32 prim;
    s32 vi[4];
    int nvi;
    int strip_len;       // polygons so far in this strip
    int strip_shared;    // vertices the next strip polygon can share with the one before it: 0 or 2
    bool new_group;
} g;

const u8 PARAMS[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 1, 1, 1, 0, 16, 12, 16, 12, 9, 3, 3, 0, 0, 0,  // 10 matrix
    1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,      // 20 vertex, attributes
    1, 1, 1, 1, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     // 30 material, light
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,      // 40 begin, end
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,      // 50 swap
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,      // 60 viewport
    3, 2, 1,                                             // 70 box, position, vector test
};

// ---------------------------------------------------------------- matrices
// c = a * c, row vectors, 12 bits of fraction
void mtx_mul(Mtx &c, const s32 *a) {
    Mtx r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.m[i * 4 + j] = (s32) (((s64) a[i * 4] * c.m[j] + (s64) a[i * 4 + 1] * c.m[4 + j] +
                                     (s64) a[i * 4 + 2] * c.m[8 + j] + (s64) a[i * 4 + 3] * c.m[12 + j]) >> 12);
    c = r;
}

void mtx_scale(Mtx &c, const s32 *s) {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++) c.m[i * 4 + j] = (s32) (((s64) c.m[i * 4 + j] * s[i]) >> 12);
}

void mtx_trans(Mtx &c, const s32 *t) {
    for (int j = 0; j < 4; j++)
        c.m[12 + j] = (s32) (((s64) t[0] * c.m[j] + (s64) t[1] * c.m[4 + j] + (s64) t[2] * c.m[8 + j] +
                              ((s64) c.m[12 + j] << 12)) >> 12);
}

void update_clip() {
    if (!g.clip_dirty) return;
    g.clip_dirty = false;
    g.clip = g.proj;
    mtx_mul(g.clip, g.pos.m);
}

void matrices_changed() {
    g.results_dirty = true;
    if (g.mode != 3) {
        g.clip_dirty = true;
        g.new_group = true;
    }
}

enum MtxOp { LOAD, MULT, SCALE, TRANS };
void mtx_apply(MtxOp op, const s32 *a) {
    Mtx *t[2] = {nullptr, nullptr};
    switch (g.mode) {
        case 0: t[0] = &g.proj; break;
        case 1: t[0] = &g.pos; break;
        case 2: t[0] = &g.pos; t[1] = op == SCALE ? nullptr : &g.vec; break;  // scaling leaves normals alone
        case 3: t[0] = &g.tex; break;
    }
    for (Mtx *m : t) {
        if (!m) continue;
        switch (op) {
            case LOAD: memcpy(m->m, a, 64); break;
            case MULT: mtx_mul(*m, a); break;
            case SCALE: mtx_scale(*m, a); break;
            case TRANS: mtx_trans(*m, a); break;
        }
    }
    matrices_changed();
}

// Fills a 4x4 matrix from rows of 3
void expand(const u32 *p, int rows, s32 *m) {
    memcpy(m, IDENTITY.m, 64);
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < 3; j++) m[i * 4 + j] = (s32) p[i * 3 + j];
}

// Position and vector stack: 31 entries, 6 bit pointer. Projection and texture stack: one entry, 1 bit pointer.
void stack_push() {
    if (g.mode == 0) {
        if (g.sp_proj) g.error = true;
        g.s_proj = g.proj;
        g.sp_proj ^= 1;
    } else if (g.mode == 3) {
        if (g.sp_tex) g.error = true;
        g.s_tex = g.tex;
        g.sp_tex ^= 1;
    } else {
        if (g.sp_pos > 30) g.error = true;
        g.s_pos[g.sp_pos & 31] = g.pos;
        g.s_vec[g.sp_pos & 31] = g.vec;
        g.sp_pos = (g.sp_pos + 1) & 63;
    }
    g.results_dirty = true;
}

void stack_pop(u32 p) {
    if (g.mode == 0) {
        if (!g.sp_proj) g.error = true;
        g.sp_proj ^= 1;
        g.proj = g.s_proj;
    } else if (g.mode == 3) {
        if (!g.sp_tex) g.error = true;
        g.sp_tex ^= 1;
        g.tex = g.s_tex;
    } else {
        g.sp_pos = (g.sp_pos - (u32) sext(p, 6)) & 63;
        if (g.sp_pos > 30) g.error = true;
        g.pos = g.s_pos[g.sp_pos & 31];
        g.vec = g.s_vec[g.sp_pos & 31];
    }
    matrices_changed();
}

void stack_store(u32 n) {
    n &= 31;
    if (g.mode == 0) {
        g.s_proj = g.proj;
    } else if (g.mode == 3) {
        g.s_tex = g.tex;
    } else {
        if (n > 30) g.error = true;
        g.s_pos[n] = g.pos;
        g.s_vec[n] = g.vec;
    }
}

void stack_restore(u32 n) {
    n &= 31;
    if (g.mode == 0) {
        g.proj = g.s_proj;
    } else if (g.mode == 3) {
        g.tex = g.s_tex;
    } else {
        if (n > 30) g.error = true;
        g.pos = g.s_pos[n];
        g.vec = g.s_vec[n];
    }
    matrices_changed();
}

// ---------------------------------------------------------------- lighting
void unpack_rgb(u32 v, u8 *c) {
    c[0] = v & 31;
    c[1] = (v >> 5) & 31;
    c[2] = (v >> 10) & 31;
}

void unpack_dir(u32 v, s32 *d) {
    for (int i = 0; i < 3; i++) d[i] = sext(v >> (i * 10), 10);
}

// Direction times the vector matrix, low 12 bits dropped (9 bits of fraction left)
void turn(const s32 *d, s32 *r) {
    for (int j = 0; j < 3; j++) r[j] = (s32) ((u32) d[0] * g.vec.m[j] + (u32) d[1] * g.vec.m[4 + j] + (u32) d[2] * g.vec.m[8 + j]) >> 12;
}

void set_light_dir(u32 v) {
    Light &l = g.light[v >> 30];
    s32 d[3], r[3];
    unpack_dir(v, d);
    turn(d, r);
    for (int j = 0; j < 3; j++) l.dir[j] = sext((u32) -r[j], 11);
    // The shine level is 2 cos^2(a/2) - 1 = (n.l + n.z)^2 / (1 - l.z) - 1; the DS keeps 1 / (1 - l.z)
    s32 den = 512 - sext((u32) r[2], 11);
    l.recip = den ? (1 << 18) / den : 0;
}

void do_normal(u32 v) {
    unpack_dir(v, g.normal);
    if ((g.teximage >> 30) == 2) {
        for (int j = 0; j < 2; j++) {
            s64 a = (s64) g.normal[0] * g.tex.m[j] + (s64) g.normal[1] * g.tex.m[4 + j] + (s64) g.normal[2] * g.tex.m[8 + j];
            g.st[j] = (s16) (g.raw_st[j] + (s32) (a >> 21));
        }
    }

    s32 n[3];
    turn(g.normal, n);
    for (s32 &c : n) c = sext((u32) c, 11);
    u32 acc[3];  // 5 bit colour, 14 bits of fraction
    for (int c = 0; c < 3; c++) acc[c] = (u32) g.emi[c] << 14;

    for (int i = 0; i < 4; i++) {
        if (!(g.attr & (1u << i))) continue;
        const Light &l = g.light[i];
        s32 dot = 0, level = 0;
        for (int j = 0; j < 3; j++) dot += (l.dir[j] * n[j]) >> 9;
        if (dot > 0) {
            s32 d = sext((u32) dot, 11);
            for (int c = 0; c < 3; c++) acc[c] += (u32) (g.dif[c] * l.col[c] * d) & 0xfffff;
            s32 h = sext((u32) (dot + n[2]), 11);
            h = ((h * h) >> 10) & 0x3ff;
            level = ((h * l.recip) >> 8) - 512;
            level = level < 0 ? 0 : sext((u32) level, 14);
            level = level < 0 ? 0 : imin(level, 511);
        }
        if (g.shine_on) level = g.shine[level >> 2] << 1;
        for (int c = 0; c < 3; c++) acc[c] += (u32) ((g.spe[c] * level + (g.amb[c] << 9)) * l.col[c]);
    }
    for (int c = 0; c < 3; c++) g.color[c] = (u8) (acc[c] >> 14 > 31 ? 31 : acc[c] >> 14);
}

// ---------------------------------------------------------------- clipping, exact version
struct ClipVtx {
    s32 pos[4];
    s32 a[5];  // r g b with 12 bits of fraction, s, t
    bool cut;
};

// Point on the line from the outside vertex to the inside one where axis = side * w
void cut_exact(ClipVtx &r, const ClipVtx &out, const ClipVtx &in, int axis, int side) {
    s64 num = (s64) out.pos[3] - side * (s64) out.pos[axis];
    s64 den = num - ((s64) in.pos[3] - side * (s64) in.pos[axis]);
    for (int i = 0; i < 4; i++)
        if (i != axis) r.pos[i] = (s32) (out.pos[i] + ((s64) (in.pos[i] - out.pos[i]) * num) / den);
    r.pos[axis] = side * r.pos[3];
    for (int i = 0; i < 5; i++)
        r.a[i] = out.a[i] == in.a[i] ? out.a[i] : (s32) (out.a[i] + ((s64) (in.a[i] - out.a[i]) * num) / den);
    r.cut = true;
}

// Clips to the view volume: z, then y, then x. v has room for 10. Returns the vertex count, 0 = nothing left.
int clip_exact(ClipVtx *v, int n, bool far_ok) {
    ClipVtx t[10];
    static const u8 AXIS[3] = {2, 1, 0};
    for (int plane = 0; plane < 6; plane++) {
        int axis = AXIS[plane >> 1], side = plane & 1 ? -1 : 1;
        u32 outside = 0;
        for (int i = 0; i < n; i++)
            if (side > 0 ? v[i].pos[axis] > v[i].pos[3] : v[i].pos[axis] < (s32) (0u - (u32) v[i].pos[3])) outside |= 1u << i;
        if (plane == 2 || plane == 4)  // colours go back to 5 bits between the axes
            for (int i = 0; i < n; i++)
                for (int k = 0; k < 3; k++) v[i].a[k] |= 0xfff;
        if (!outside) continue;
        if (plane == 0 && !far_ok) return 0;  // polygons that reach the far plane are hidden as a whole
        int m = 0;
        for (int i = 0; i < n; i++) {
            if (!(outside >> i & 1)) {
                if (m < 10) t[m++] = v[i];
                continue;
            }
            int before = i ? i - 1 : n - 1, after = i + 1 < n ? i + 1 : 0;
            if (!(outside >> before & 1) && m < 10) cut_exact(t[m++], v[i], v[before], axis, side);
            if (!(outside >> after & 1) && m < 10) cut_exact(t[m++], v[i], v[after], axis, side);
        }
        n = m;
        if (!n) return 0;
        memcpy(v, t, sizeof(ClipVtx) * (size_t) n);
    }
    return n;
}

void to_clip_vtx(ClipVtx &c, const Vtx &v) {
    memcpy(c.pos, v.pos, 16);
    for (int i = 0; i < 3; i++) c.a[i] = (v.col[i] << 12) + 0xfff;
    c.a[3] = v.st[0];
    c.a[4] = v.st[1];
    c.cut = false;
}

// Viewport in screen lines (y down): x, y, width, height with the DS wrap
struct Port { int x, y, w, h; };
Port port_of(const u8 *vp) {
    Port p;
    int top = (191 - vp[3]) & 0xff, bottom = (191 - vp[1]) & 0xff;
    p.x = vp[0];
    p.y = top;
    p.w = (vp[2] - vp[0] + 1) & 0x1ff;
    p.h = (bottom - top + 1) & 0xff;
    return p;
}

void to_screen_exact(const s32 *pos, const Port &p, s32 *x, s32 *y) {
    u32 w = (u32) pos[3] & 0xffffff;
    if (!w) {
        *x = *y = 0;
        return;
    }
    s64 px = (s64) pos[0] + w, py = (s64) w - pos[1];
    if (w > 0xffff) {  // the divider takes 16 bits
        px >>= 1;
        py >>= 1;
        w >>= 1;
    }
    *x = (s32) ((px * p.w) / (s64) (w * 2) + p.x) & 0x1ff;
    *y = (s32) ((py * p.h) / (s64) (w * 2) + p.y) & 0xff;
}

// ---------------------------------------------------------------- polygons
// Sign of the determinant of three (x, y, w) rows: > 0 when the vertices run counterclockwise on screen (front)
int facing(const s32 *a, const s32 *b, const s32 *c) {
    double ax = a[0], ay = a[1], aw = a[3], bx = b[0], by = b[1], bw = b[3], cx = c[0], cy = c[1], cw = c[3];
    double t0 = by * cw - cy * bw, t1 = bx * cw - cx * bw, t2 = bx * cy - cx * by;
    double d = ax * t0 - ay * t1 + aw * t2;
    double size = (fabs(ax) + fabs(ay) + fabs(aw)) * (fabs(bx) + fabs(by) + fabs(bw)) * (fabs(cx) + fabs(cy) + fabs(cw));
    if (fabs(d) > size * 1e-14) return d > 0 ? 1 : -1;
    // Too close for doubles: 96 bit sum
    s64 n0 = (s64) b[1] * c[3] - (s64) c[1] * b[3], n1 = (s64) c[0] * b[3] - (s64) b[0] * c[3],
        n2 = (s64) b[0] * c[1] - (s64) c[0] * b[1];
    s64 hi = 0, lo = 0;
    const s64 ns[3] = {n0, n1, n2};
    const s32 as[3] = {a[0], a[1], a[3]};
    for (int i = 0; i < 3; i++) {
        lo += (s64) (ns[i] & 0xffff) * as[i];
        hi += (ns[i] >> 16) * as[i];
    }
    hi += lo >> 16;
    lo &= 0xffff;
    return hi > 0 || (hi == 0 && lo) ? 1 : hi < 0 ? -1 : 0;
}

void add_polygon(const s32 *vi, int n) {
    List &l = *g_build;
    int strip_n = g.strip_len++;
    int shared = g.prim >= 2 && strip_n ? g.strip_shared : 0;
    g.strip_shared = 0;

    const Vtx *v[4];
    for (int i = 0; i < n; i++) v[i] = &l.v[vi[i]];
    int face = facing(v[0]->pos, v[1]->pos, v[2]->pos);
    if (face > 0 && !(g.attr & 0x80)) return;
    if (face < 0 && !(g.attr & 0x40)) return;

    // The DS clips now and stores the result. Here only the outcome matters: visible or not, how many vertices.
    ClipVtx c[10];
    for (int i = 0; i < n; i++) to_clip_vtx(c[i], *v[i]);
    int left = clip_exact(c, n, g.attr & 0x1000);

    int flags = face >= 0 ? PF_FRONT : 0;
    u16 key = 0;
    if (left) {
        Port port = port_of(g.vp);
        s32 x0 = 0, y0 = 0, top = 255, bottom = 0;
        bool dot = true;
        for (int i = 0; i < left; i++) {
            s32 x, y;
            to_screen_exact(c[i].pos, port, &x, &y);
            if (!i) x0 = x, y0 = y;
            dot &= x == x0 && y == y0;
            top = imin(top, y);
            bottom = imax(bottom, y);
        }
        key = (u16) (bottom << 8 | top);
        // One dot polygons farther away than DISP_1DOT_DEPTH are hidden unless attribute bit 13 is set.
        // GUESS: every vertex must be farther, and 0 = never written = hides nothing. The game never sets the register.
        const u32 limit = io16(0x610) & 0x7fff;
        if (dot && limit && !(g.attr & 0x2000)) {
            bool hide = true;
            for (int i = 0; i < left; i++) hide &= ((u32) c[i].pos[3] & 0xffffff) >> 9 > limit;
            if (hide) left = 0;
        }
    }
    if (left) {
        int add = left == n ? left - shared : left;
        if (!g_twin_from && (l.hw_polys >= MAX_POLYS || l.hw_verts + add > MAX_VERTS)) {
            l.overflow = true;
            if (!l.t.on) return;
            flags |= PF_EXTRA;
        } else {
            l.hw_polys++;
            l.hw_verts += add;
            flags |= PF_SHOWN;
        }
        if (g.prim >= 2 && left == n && !(flags & PF_EXTRA)) {
            // vertices the next polygon of the strip starts with
            int a = g.prim == 3 ? 3 : strip_n & 1 ? 2 : 0, b = g.prim == 3 ? 2 : strip_n & 1 ? 1 : 2;
            if (!c[a].cut && !c[b].cut) g.strip_shared = 2;
        }
    }
    if (l.p.n >= MAX_RECORDS) return;
    Poly &p = l.p.add();
    p.n = (u8) n;
    for (int i = 0; i < 4; i++) p.v[i] = i < n ? vi[i] : 0;
    p.flags = (u8) flags;
    p.key = key;
    p.attr = g.attr;
    p.tex = g.teximage;
    p.pal = g.pltt;
    memcpy(p.vp, g.vp, 4);
}

// Polygon attributes that tell things apart between two frames: not the transparency, which fades, and not the polygon
// id, which the particle system hands out by draw order.
const u32 ATTR_KIND = ~0x3f1f0000u;

inline u32 mix(u32 h, u32 v) {
    h = (h ^ v) * 0x9e3779b1u;
    return h ^ (h >> 15);
}

void add_vertex() {
    List &l = *g_build;
    update_clip();
    const s32 *m = g.clip.m;
    const s16 *c = g.cur;
    Vtx &v = l.v.add();
    for (int j = 0; j < 4; j++)
        v.pos[j] = (s32) (((s64) c[0] * m[j] + (s64) c[1] * m[4 + j] + (s64) c[2] * m[8 + j] + ((s64) m[12 + j] << 12)) >> 12);
    memcpy(v.st, g.st, 4);
    if ((g.teximage >> 30) == 3) {  // only for this vertex, the current coordinate stays as sent
        const s32 *t = g.tex.m;
        for (int j = 0; j < 2; j++)
            v.st[j] = (s16) (g.raw_st[j] + (s32) (((s64) c[0] * t[j] + (s64) c[1] * t[4 + j] + (s64) c[2] * t[8 + j]) >> 24));
    }
    memcpy(v.col, g.color, 3);

    if (g.new_group || !l.g.n) {
        g.new_group = false;
        Group &n = l.g.add();
        memset((void *) &n, 0, sizeof n);
        n.first = l.v.n - 1;
        n.tex = g.teximage;
        n.pal = g.pltt;
        n.attr = g.attr;
        n.h_geo = g.prim;
        n.h_full = mix(mix(mix(g.prim, g.teximage), g.pltt), g.attr & ATTR_KIND);
        n.prev = -1;
    }
    Group &gr = l.g[l.g.n - 1];
    v.group = l.g.n - 1;
    gr.count++;
    u32 xy = (u16) c[0] | (u32) (u16) c[1] << 16, z = (u16) c[2] | (u32) g.nvi << 16;
    gr.h_geo = mix(mix(gr.h_geo, xy), z);
    gr.h_full = mix(mix(mix(gr.h_full, xy), z), (u16) g.raw_st[0] | (u32) (u16) g.raw_st[1] << 16);

    s32 *b = g.vi;
    b[g.nvi++] = l.v.n - 1;
    switch (g.prim) {
        case 0:
            if (g.nvi == 3) {
                g.nvi = 0;
                add_polygon(b, 3);
            }
            break;
        case 1:
            if (g.nvi == 4) {
                g.nvi = 0;
                add_polygon(b, 4);
            }
            break;
        case 2:
            if (g.nvi == 3) {  // every second triangle runs the other way round
                s32 t[3] = {b[0], b[1], b[2]};
                if (g.strip_len & 1) t[0] = b[1], t[1] = b[0];
                g.nvi = 2;
                add_polygon(t, 3);
                b[0] = b[1];
                b[1] = b[2];
            }
            break;
        case 3:
            if (g.nvi == 4) {
                s32 t[4] = {b[0], b[1], b[3], b[2]};
                g.nvi = 2;
                add_polygon(t, 4);
                b[0] = b[2];
                b[1] = b[3];
            }
            break;
    }
}

// ---------------------------------------------------------------- tests
void box_test(const u32 *p) {
    update_clip();
    s16 lo[3] = {(s16) p[0], (s16) (p[0] >> 16), (s16) p[1]};
    s16 hi[3] = {(s16) (lo[0] + (s16) (p[1] >> 16)), (s16) (lo[1] + (s16) p[2]), (s16) (lo[2] + (s16) (p[2] >> 16))};
    ClipVtx corner[8];
    memset((void *) corner, 0, sizeof corner);
    for (int i = 0; i < 8; i++) {
        s16 c[3];
        for (int k = 0; k < 3; k++) c[k] = i >> k & 1 ? hi[k] : lo[k];
        const s32 *m = g.clip.m;
        for (int j = 0; j < 4; j++)
            corner[i].pos[j] = (s32) (((s64) c[0] * m[j] + (s64) c[1] * m[4 + j] + (s64) c[2] * m[8 + j] + ((s64) m[12 + j] << 12)) >> 12);
    }
    static const u8 FACE[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
    g.box_hit = false;
    for (const u8 *f : FACE) {
        ClipVtx c[10];
        for (int i = 0; i < 4; i++) c[i] = corner[f[i]];
        if (clip_exact(c, 4, g.attr & 0x1000)) {
            g.box_hit = true;
            break;
        }
    }
}

void pos_test(const u32 *p) {
    update_clip();
    g.cur[0] = (s16) p[0];
    g.cur[1] = (s16) (p[0] >> 16);
    g.cur[2] = (s16) p[1];
    const s32 *m = g.clip.m;
    for (int j = 0; j < 4; j++)
        io32w(0x620 + j * 4, (u32) (((s64) g.cur[0] * m[j] + (s64) g.cur[1] * m[4 + j] + (s64) g.cur[2] * m[8 + j] + ((s64) m[12 + j] << 12)) >> 12));
}

void vec_test(u32 p) {
    s32 d[3];
    unpack_dir(p, d);
    for (int j = 0; j < 3; j++) {
        s64 r = ((s64) d[0] * g.vec.m[j] + (s64) d[1] * g.vec.m[4 + j] + (s64) d[2] * g.vec.m[8 + j]) >> 9;
        u16 v = (u16) sext((u32) r, 13);  // 12 bits of fraction, the sign fills the top 4 bits
        memcpy(hw_io + 0x630 + j * 2, &v, 2);
    }
}

// ---------------------------------------------------------------- readable registers
void write_counts() {
    io32w(0x604, (u32) g_build->hw_polys | (u32) g_build->hw_verts << 16);
}

void write_status() {
    // never busy: command queue empty (bits 25, 26), no work left
    g.stat_shadow = g.irq_mode << 30 | 0x06000000 | (g.error ? 0x8000 : 0) | (g.sp_proj & 1) << 13 | (g.sp_pos & 31) << 8 |
                    (g.box_hit ? 2 : 0);
    io32w(0x600, g.stat_shadow);
}

// Notices a plain write to GXSTAT since the last command
void read_status() {
    u32 v = io32(0x600);
    if (v == g.stat_shadow) return;
    g.irq_mode = v >> 30;
    if (v & 0x8000) {
        // The DS also resets the projection and texture stacks here. With a plain write the game may still read the old
        // projection level and pop by that amount, which gives the same end state. So it stays if the game can see it.
        g.error = false;
        g.sp_tex = 0;
        if (!(v & 0x2000)) g.sp_proj = 0;
    }
    write_status();
}

void write_results() {
    write_status();
    if (g.results_dirty) {
        g.results_dirty = false;
        update_clip();
        memcpy(hw_io + 0x640, g.clip.m, 64);
        for (int i = 0; i < 3; i++) memcpy(hw_io + 0x680 + i * 12, g.vec.m + i * 4, 12);
    }
    if (!g_waiting) write_counts();  // the counters are reset by the vertical blank after a swap
}

// ---------------------------------------------------------------- commands
void swap_buffers(u32 p) {
    if (g_twin_from) return;  // a twin ends with gfx3d_twin_end
    Locked lock;
    if (g_waiting == MAX_WAITING) g_waiting--;  // the DS would stop here until the next vertical blank
    g_build->twin = g_twin;
    g_twin = nullptr;
    g.behind[g_waiting] = 0;
    g_wait[g_waiting++] = g_build;
    g_build = nullptr;
    g_build = free_list();
    g_build->clear(p);
    g.new_group = true;
    g.nvi = 0;
    g.strip_len = 0;
}

void set_attr32(u32 &d, u32 v) {
    if (d != v) {
        d = v;
        g.new_group = true;
    }
}

void exec_exact(u32 cmd, const u32 *p) {
    s32 m[16];
    switch (cmd) {
        case 0x10: g.mode = p[0] & 3; break;
        case 0x11: stack_push(); break;
        case 0x12: stack_pop(p[0]); break;
        case 0x13: stack_store(p[0]); break;
        case 0x14: stack_restore(p[0]); break;
        case 0x15: mtx_apply(LOAD, IDENTITY.m); break;
        case 0x16: mtx_apply(LOAD, (const s32 *) p); break;
        case 0x17: expand(p, 4, m); mtx_apply(LOAD, m); break;
        case 0x18: mtx_apply(MULT, (const s32 *) p); break;
        case 0x19: expand(p, 4, m); mtx_apply(MULT, m); break;
        case 0x1a: expand(p, 3, m); mtx_apply(MULT, m); break;
        case 0x1b: mtx_apply(SCALE, (const s32 *) p); break;
        case 0x1c: mtx_apply(TRANS, (const s32 *) p); break;

        case 0x20: unpack_rgb(p[0], g.color); break;
        case 0x21: do_normal(p[0]); break;
        case 0x22:
            g.raw_st[0] = (s16) p[0];
            g.raw_st[1] = (s16) (p[0] >> 16);
            if ((g.teximage >> 30) == 1) {
                const s32 *t = g.tex.m;
                for (int j = 0; j < 2; j++)
                    g.st[j] = (s16) (((s64) g.raw_st[0] * t[j] + (s64) g.raw_st[1] * t[4 + j] + t[8 + j] + t[12 + j]) >> 12);
            } else {
                g.st[0] = g.raw_st[0];
                g.st[1] = g.raw_st[1];
            }
            break;
        case 0x23:
            g.cur[0] = (s16) p[0];
            g.cur[1] = (s16) (p[0] >> 16);
            g.cur[2] = (s16) p[1];
            add_vertex();
            break;
        case 0x24:
            for (int i = 0; i < 3; i++) g.cur[i] = (s16) ((p[0] >> (i * 10) & 0x3ff) << 6);
            add_vertex();
            break;
        case 0x25: g.cur[0] = (s16) p[0]; g.cur[1] = (s16) (p[0] >> 16); add_vertex(); break;
        case 0x26: g.cur[0] = (s16) p[0]; g.cur[2] = (s16) (p[0] >> 16); add_vertex(); break;
        case 0x27: g.cur[1] = (s16) p[0]; g.cur[2] = (s16) (p[0] >> 16); add_vertex(); break;
        case 0x28:
            for (int i = 0; i < 3; i++) g.cur[i] = (s16) (g.cur[i] + sext(p[0] >> (i * 10), 10));
            add_vertex();
            break;
        case 0x29: g.attr_next = p[0]; break;  // used from the next BEGIN_VTXS on
        case 0x2a: set_attr32(g.teximage, p[0]); break;
        case 0x2b: set_attr32(g.pltt, p[0] & 0x1fff); break;

        case 0x30:
            unpack_rgb(p[0], g.dif);
            unpack_rgb(p[0] >> 16, g.amb);
            if (p[0] & 0x8000) memcpy(g.color, g.dif, 3);
            break;
        case 0x31:
            unpack_rgb(p[0], g.spe);
            unpack_rgb(p[0] >> 16, g.emi);
            g.shine_on = p[0] & 0x8000;
            break;
        case 0x32: set_light_dir(p[0]); break;
        case 0x33: unpack_rgb(p[0], g.light[p[0] >> 30].col); break;
        case 0x34: memcpy(g.shine, p, 128); break;

        case 0x40:
            g.prim = p[0] & 3;
            g.nvi = 0;
            g.strip_len = 0;
            g.strip_shared = 0;
            set_attr32(g.attr, g.attr_next);
            break;
        case 0x41: break;  // END_VTXS does nothing on the DS
        case 0x50: swap_buffers(p[0]); break;
        case 0x60:
            for (int i = 0; i < 4; i++) g.vp[i] = (u8) (p[0] >> (i * 8));
            break;
        case 0x70: box_test(p); break;
        case 0x71: pos_test(p); break;
        case 0x72: vec_test(p[0]); break;
        default: break;
    }
}

void exec(u32 cmd, const u32 *p) {
    if (g_waiting) g.behind[g_waiting - 1] += cmd < 128 && PARAMS[cmd] ? PARAMS[cmd] : 1;
    if (!g_track.wanted) {
        exec_exact(cmd, p);
        return;
    }
    track_before(cmd);
    exec_exact(cmd, p);
    track_after(cmd, p);
}

// Runs packed commands without parameters until one needs a word
void pack_advance() {
    while (g.pack_left) {
        u32 cmd = g.pack & 0xff;
        if (cmd < 128 && PARAMS[cmd]) return;
        exec(cmd, nullptr);
        g.pack >>= 8;
        g.pack_left--;
    }
}

void fifo_words(const u32 *w, u32 count) {
    while (count) {
        if (!g.pack_left) {
            g.pack = *w++;
            count--;
            g.pack_left = 4;
            g.pack_n = 0;
            pack_advance();
            continue;
        }
        u32 cmd = g.pack & 0xff;
        int need = PARAMS[cmd];
        const u32 *p;
        if (!g.pack_n && count >= (u32) need) {
            p = w;
            w += need;
            count -= (u32) need;
        } else {
            g.pack_buf[g.pack_n++] = *w++;
            count--;
            if (g.pack_n < need) continue;
            p = g.pack_buf;
        }
        exec(cmd, p);
        g.pack_n = 0;
        g.pack >>= 8;
        g.pack_left--;
        pack_advance();
    }
}

void port_word(u32 cmd, u32 value) {
    int need = PARAMS[cmd];
    if (cmd != g.port_cmd) {
        g.port_cmd = cmd;
        g.port_n = 0;
    }
    if (need) {
        g.port_buf[g.port_n++] = value;
        if (g.port_n < need) return;
    }
    g.port_n = 0;
    exec(cmd, g.port_buf);
}

// The geometry engine stops at a swap until the vertical blank. The commands behind it wait in the FIFO (256 entries) and the
// pipe (4). When both are full, the program itself has to wait. Without this, a scene that swaps twice in one turn would
// show every later 3D picture one frame late, in games with 3D on both screens on the wrong screen.
bool must_wait() {
    if (!g_waiting || g_twin_from) return false;
    u32 n = 0;
    for (int i = 0; i < g_waiting; i++) n += g.behind[i];
    return n > 260;
}

}  // namespace

extern "C" void (*gfx3d_wait_vblank)(void);
void (*gfx3d_wait_vblank)(void);

extern "C" void hw_g3_write_block(uint32_t offset, const void *words, uint32_t count) {
    if (!g_build) gfx3d_reset();
    if (!(io16(0x304) & 8)) return;  // geometry engine switched off
    read_status();
    if (offset == 0x600) {
        if (!count) return;
        u32 v = ((const u32 *) words)[count - 1];
        g.irq_mode = v >> 30;
        if (v & 0x8000) {
            g.error = false;
            g.sp_proj = 0;
            g.sp_tex = 0;
        }
        write_status();
        return;
    }
    if (offset < 0x400 || offset >= 0x600) return;
    if (offset < 0x440) fifo_words((const u32 *) words, count);
    else for (u32 i = 0; i < count; i++) port_word(offset >> 2 & 0x7f, ((const u32 *) words)[i]);
    write_results();
    if (gfx3d_wait_vblank && must_wait()) gfx3d_wait_vblank();
}

extern "C" void hw_g3_write(uint32_t offset, uint32_t value) { hw_g3_write_block(offset, &value, 1); }

// ---------------------------------------------------------------- frames
namespace {

void copy_regs() {
    Regs &r = g_regs;
    r.cnt = io16(0x60);
    r.enabled = io16(0x304) & 4;
    r.alpha_ref = io16(0x340) & 31;
    r.clear_color = io32(0x350);
    r.clear_depth = io16(0x354) & 0x7fff;
    r.clear_offset = io16(0x356);
    r.fog_color = io32(0x358);
    r.fog_offset = io16(0x35c) & 0x7fff;
    memcpy(r.edge, hw_io + 0x330, 16);
    for (int i = 0; i < 32; i++) r.fog[i] = hw_io[0x360 + i] & 0x7f;
    memcpy(r.toon, hw_io + 0x380, 64);
}

// ---------------------------------------------------------------- link between two frames
// Screen distance above which a thing is taken as a jump (DS pixels per frame)
const float JUMP = 32, JUMP_OTHER_TEX = 16;

float g_still_x, g_still_y;  // see gfx3d_view

bool screen_pos(const double *p, float *x, float *y) {
    if (p[3] <= 0) return false;
    *x = (float) (p[0] / p[3] * 128);
    *y = (float) (p[1] / p[3] * 96);
    return true;
}

void find_screen_pos(List &l) {
    for (int i = 0; i < l.g.n; i++) {
        Group &x = l.g[i];
        x.w = 0;
        for (int k = 0; k < 4; k++) {
            const s32 *q = l.v[x.first + x.count * k / 4].pos;
            double p[4] = {(double) q[0], (double) q[1], (double) q[2], (double) q[3]};
            if (!screen_pos(p, &x.sx[k], &x.sy[k])) {
                x.w = 0;
                break;
            }
            x.w += (float) q[3];
        }
    }
}

// Distance on the screen, with a penalty for a changed transparency (particles that fade have different ages)
float move_cost(const Group &a, const Group &b) {
    if (a.w <= 0 || b.w <= 0 || a.w > b.w * 2 || b.w > a.w * 2) return 1e9f;
    float d = 0;
    for (int k = 0; k < 4; k++) d += fabsf(a.sx[k] + g_still_x - b.sx[k]) + fabsf(a.sy[k] - g_still_y - b.sy[k]);
    return d * 0.25f + 0.5f * fabsf((float) (a.attr >> 16 & 31) - (float) (b.attr >> 16 & 31));
}

// No vertex may move farther than twice the limit
bool shape_ok(const List &last, const List &now, const Group &a, const Group &b, float limit) {
    for (int i = 0; i < b.count; i++) {
        const s32 *p = last.v[a.first + i].pos, *q = now.v[b.first + i].pos;
        double dp[4] = {(double) p[0], (double) p[1], (double) p[2], (double) p[3]};
        double dq[4] = {(double) q[0], (double) q[1], (double) q[2], (double) q[3]};
        float ax, ay, bx, by;
        bool pa = screen_pos(dp, &ax, &ay), qa = screen_pos(dq, &bx, &by);
        if (pa != qa) return false;
        if (pa && (fabsf(ax + g_still_x - bx) > limit * 2 || fabsf(ay - g_still_y - by) > limit * 2)) return false;
    }
    return true;
}

void link(List &last, List &now, int from, int to, float cost, float limit, bool same_tex) {
    Group &x = last.g[from], &y = now.g[to];
    if (cost > limit || !shape_ok(last, now, x, y, limit)) return;
    y.prev = from;
    y.same_tex = same_tex;
    y.moved = cost;
}

int float_cmp(const void *a, const void *b) {
    float x = *(const float *) a, y = *(const float *) b;
    return x < y ? -1 : x > y;
}

struct Item { u32 key, key2; s32 index; };

// Pairs a[0..na) with b[0..nb), both in draw order, keeping the order and moving everything as little as possible.
void pair_up(List &last, List &now, const Item *a, int na, const Item *b, int nb, float limit, bool same_tex) {
    enum { MAX_DP = 256 };
    static float cost[MAX_DP + 1][MAX_DP + 1];
    if ((na == 1 && nb == 1) || na > MAX_DP || nb > MAX_DP) {
        if (na != nb) return;
        for (int i = 0; i < na; i++)
            link(last, now, a[i].index, b[i].index, move_cost(last.g[a[i].index], now.g[b[i].index]), limit, same_tex);
    } else {
        const float gap = limit * 0.5f;  // price of leaving one out
        for (int i = 0; i <= na; i++)
            for (int j = 0; j <= nb; j++) {
                if (!i || !j) {
                    cost[i][j] = (float) (i + j) * gap;
                    continue;
                }
                float best = fminf(cost[i - 1][j], cost[i][j - 1]) + gap;
                float c = move_cost(last.g[a[i - 1].index], now.g[b[j - 1].index]);
                if (c <= limit) best = fminf(best, cost[i - 1][j - 1] + c);
                cost[i][j] = best;
            }
        for (int i = na, j = nb; i && j;) {
            if (cost[i][j] == cost[i - 1][j] + gap) i--;
            else if (cost[i][j] == cost[i][j - 1] + gap) j--;
            else {
                i--, j--;
                link(last, now, a[i].index, b[j].index, move_cost(last.g[a[i].index], now.g[b[j].index]), limit, same_tex);
            }
        }
    }
    // Equal things usually move alike. One that seems to move much farther than the middle one of its kind is a new
    // one that took the place of an old one (particles).
    static Buf<float> moves;
    moves.n = 0;
    for (int j = 0; j < nb; j++)
        if (now.g[b[j].index].prev >= 0) moves.add() = now.g[b[j].index].moved;
    if (moves.n < 3) return;
    qsort(moves.p, (size_t) moves.n, sizeof(float), float_cmp);
    const float most = moves[moves.n / 2] * 2 + 4;
    for (int j = 0; j < nb; j++)
        if (now.g[b[j].index].prev >= 0 && now.g[b[j].index].moved > most) now.g[b[j].index].prev = -1;
}

// Three rounds: same vertices and texture, same vertices with another texture (animation), then same texture and
// vertex count with other vertices (sprites and particles built by the game).
void link_frames(List &last, List &now) {
    struct Kind { u32 key, key2; s32 count[2], start[2]; };
    static Buf<Kind> kind;
    static Buf<s32> table;       // hash table of kinds, -1 = free
    static Buf<Item> all[2];     // what is left to link: last frame, this frame
    static Buf<Item> sorted[2];  // the same by kind, in draw order
    static Buf<s32> kind_of[2];
    static Buf<u8> used;
    now.linked = last.number;
    g_blended_groups = 0;
    find_screen_pos(last);
    find_screen_pos(now);
    for (int i = 0; i < now.g.n; i++) now.g[i].prev = -1;
    used.reserve(last.g.n + 1);
    memset(used.p, 0, (size_t) last.g.n);
    int slots = 64;
    while (slots < (last.g.n + now.g.n) * 2) slots *= 2;
    table.reserve(slots);
    for (int round = 0; round < 3; round++) {
        kind.n = 0;
        for (int i = 0; i < slots; i++) table[i] = -1;
        for (int k = 0; k < 2; k++) {
            List &l = k ? now : last;
            all[k].n = kind_of[k].n = 0;
            for (int i = 0; i < l.g.n; i++) {
                const Group &x = l.g[i];
                if (k ? x.prev >= 0 : used[i] != 0) continue;
                Item t;
                t.index = i;
                t.key = round == 0 ? x.h_full : round == 1 ? x.h_geo : mix(x.tex, x.pal);
                t.key2 = round == 2 ? mix(x.attr & ATTR_KIND, (u32) x.count) : (u32) x.count;
                u32 at = mix(t.key, t.key2) & (u32) (slots - 1);
                while (table[(int) at] >= 0 && (kind[table[(int) at]].key != t.key || kind[table[(int) at]].key2 != t.key2)) at = (at + 1) & (u32) (slots - 1);
                if (table[(int) at] < 0) {
                    if (k) continue;     // nothing like it in the last frame
                    table[(int) at] = kind.n;
                    Kind &n = kind.add();
                    memset((void *) &n, 0, sizeof n);
                    n.key = t.key;
                    n.key2 = t.key2;
                }
                kind[table[(int) at]].count[k]++;
                all[k].add() = t;
                kind_of[k].add() = table[(int) at];
            }
        }
        if (!all[1].n) continue;
        for (int k = 0; k < 2; k++) {
            int at = 0;
            for (int i = 0; i < kind.n; i++) {
                kind[i].start[k] = at;
                at += kind[i].count[k];
            }
            sorted[k].reserve(at + 1);
            for (int i = 0; i < all[k].n; i++) sorted[k][kind[kind_of[k][i]].start[k]++] = all[k][i];
        }
        for (int i = 0; i < kind.n; i++) {
            const Kind &n = kind[i];
            if (n.count[1]) pair_up(last, now, &sorted[0][n.start[0] - n.count[0]], n.count[0], &sorted[1][n.start[1] - n.count[1]], n.count[1], round == 1 ? JUMP_OTHER_TEX : JUMP, round != 1);
        }
        for (int i = 0; i < now.g.n; i++)
            if (now.g[i].prev >= 0) used[now.g[i].prev] = 1;
    }
    for (int i = 0; i < now.g.n; i++) g_blended_groups += now.g[i].prev >= 0;
}

}  // namespace

#include "gfx3d_raster.inl"
#include "gfx3d_list.inl"

// ---------------------------------------------------------------- saved states
namespace {

struct Slot {
    bool used, new_frame, tracked, has_part;
    u8 mode;                     // sort and depth flags of the list that is being built
    int waiting;
    List *shown, *last, *wait[MAX_WAITING];
    Geo geo;
    Regs regs;
    TrackState track;
    List part;                   // copy of a list that was only partly built
} g_slot[SLOTS];

template <typename T> void copy_buf(Buf<T> &to, const Buf<T> &from) {
    to.reserve(from.n);
    if (from.n) memcpy((void *) to.p, (const void *) from.p, sizeof(T) * (size_t) from.n);
    to.n = from.n;
}

void copy_list(List &to, const List &from) {
    copy_buf(to.v, from.v);
    copy_buf(to.p, from.p);
    copy_buf(to.g, from.g);
    copy_buf(to.t.v, from.t.v);
    copy_buf(to.t.g, from.t.g);
    copy_buf(to.t.cam, from.t.cam);
    copy_buf(to.t.mtl, from.t.mtl);
    copy_buf(to.t.model, from.t.model);
    copy_buf(to.t.bone, from.t.bone);
    to.t.on = from.t.on;
    to.hw_polys = from.hw_polys;
    to.hw_verts = from.hw_verts;
    to.manual_sort = from.manual_sort;
    to.wbuffer = from.wbuffer;
    to.overflow = from.overflow;
}

void pin(const Slot &s, int by) {
    s.shown->pins += by;
    s.last->pins += by;
    for (int i = 0; i < s.waiting; i++) s.wait[i]->pins += by;
}

void drop_state(Slot &s) {
    if (s.used) pin(s, -1);
    s.used = false;
}

void drop_states() {
    for (Slot &s : g_slot) drop_state(s);
}

}  // namespace

extern "C" void gfx3d_state_save(int slot) {
    if (slot < 0 || slot >= SLOTS) return;
    if (!g_build) gfx3d_reset();
    Locked lock;
    Slot &s = g_slot[slot];
    drop_state(s);
    s.used = true;
    s.new_frame = g_new_frame;
    s.waiting = g_waiting;
    s.shown = g_shown;
    s.last = g_last;
    for (int i = 0; i < g_waiting; i++) s.wait[i] = g_wait[i];
    pin(s, 1);
    s.geo = g;
    s.regs = g_regs;
    s.tracked = g_track.wanted;
    if (s.tracked) s.track = g_track;
    s.mode = (u8) (g_build->manual_sort | g_build->wbuffer << 1);
    s.has_part = !g_build->empty();
    if (s.has_part) copy_list(s.part, *g_build);
}

extern "C" void gfx3d_state_load(int slot) {
    if (slot < 0 || slot >= SLOTS || !g_slot[slot].used) return;
    Locked lock;
    const Slot &s = g_slot[slot];
    g = s.geo;
    g_regs = s.regs;
    g_new_frame = s.new_frame;
    g_shown = s.shown;
    g_last = s.last;
    g_waiting = s.waiting;
    for (int i = 0; i < g_waiting; i++) g_wait[i] = s.wait[i];
    const bool wanted = g_track.wanted;  // a setting of the host, not a part of the state
    const gfx3d_source_calls *calls = g_track.calls;
    if (s.tracked) g_track = s.track;
    else if (wanted) track_reset();      // switched on since then: go on from the rounded values
    g_track.wanted = wanted;
    g_track.calls = calls;
    g_build = nullptr;
    g_build = free_list();
    g_build->clear(s.mode);
    if (s.has_part) copy_list(*g_build, s.part);
}

extern "C" void gfx3d_state_drop(int slot) {
    if (slot < 0 || slot >= SLOTS) return;
    Locked lock;
    drop_state(g_slot[slot]);
}

extern "C" void gfx3d_reset(void) {
    {
        Locked lock;
        memset((void *) &g, 0, sizeof g);
        g.proj = g.pos = g.vec = g.tex = g.clip = g.s_proj = g.s_tex = IDENTITY;
        for (int i = 0; i < 32; i++) g.s_pos[i] = g.s_vec[i] = IDENTITY;
        g.vp[2] = 255;
        g.vp[3] = 191;
        g.results_dirty = true;
        g_waiting = 0;
        g_new_frame = false;
        drop_states();
        g_build = g_shown = g_last = nullptr;
        List **const three[3] = {&g_build, &g_shown, &g_last};
        for (List **l : three) {
            *l = free_list();
            (*l)->clear(0);
        }
        u16 pow = io16(0x304) | 0xc;  // 3D on until the game says otherwise
        memcpy(hw_io + 0x304, &pow, 2);
        copy_regs();
        textures_reset();
        track_reset();
    }
    write_results();
}

extern "C" void gfx3d_vblank(void) {
    if (!g_build) gfx3d_reset();
    {
        Locked lock;
        g_new_frame = g_waiting > 0;
        if (g_waiting) {
            g_last = g_shown;
            g_shown = g_wait[0];
            g_waiting--;
            for (int i = 0; i < g_waiting; i++) g_wait[i] = g_wait[i + 1], g.behind[i] = g.behind[i + 1];
        } else {
            g_last = g_shown;  // same picture again: nothing to blend
        }
        copy_regs();
    }
    // DISP3DCNT bits 12 and 13 are error flags: writing 1 clears them, so they read back as our state
    u16 cnt = io16(0x60) & ~0x3000;
    if (g_build->overflow) cnt |= 0x2000;
    memcpy(hw_io + 0x60, &cnt, 2);
    read_status();
    if (!g_waiting) write_counts();
}

static Geo g_twin_state;
static TrackState g_twin_track;

extern "C" void gfx3d_twin_begin(void) {
    if (!g_build) gfx3d_reset();
    if (g_twin_from) return;
    Locked lock;
    g_twin = nullptr;
    g_twin_state = g;
    g_twin_track = g_track;
    List *t = free_list();
    t->clear(0);
    const u32 number = t->number;
    copy_list(*t, *g_build);
    t->number = number, t->linked = 0, t->twin = nullptr, t->pins = 0;
    g_twin_from = g_build;
    g_build = t;
}

extern "C" void gfx3d_twin_end(void) {
    if (!g_twin_from) return;
    {
        Locked lock;
        g_twin = g_build;
        g_build = g_twin_from;
        g_twin_from = nullptr;
        g = g_twin_state;
        g_track = g_twin_track;
        g.results_dirty = true;
    }
    write_results();
}

extern "C" int gfx3d_is_new_frame(void) { return g_new_frame; }

extern "C" int gfx3d_set_extra(int extra) { return g_extra = imax(0, imin(extra, GFX3D_MAX_EXTRA)); }

extern "C" void gfx3d_render_view(uint32_t *out, const gfx3d_view *view) {
    if (!g_build) gfx3d_reset();
    Locked lock;
    gfx3d_view v = *view;
    v.scale = imax(1, imin(v.scale, 8));
    v.extra = imax(0, imin(v.extra, GFX3D_MAX_EXTRA));
    if (!(v.blend >= 0)) v.blend = 0;
    if (v.blend > 1 || !g_new_frame) v.blend = 1;
    if (!v.stride) v.stride = (256 + 2 * v.extra) * v.scale;
    g_still_x = v.still_x, g_still_y = v.still_y;
    UseTwin use(v.twin != 0);
    if (v.blend < 1 && g_shown->linked != g_last->number) link_frames(*g_last, *g_shown);
    render(out, v);
}

extern "C" void gfx3d_render(uint32_t *out, int scale) {
    gfx3d_view v = {};
    v.scale = scale, v.extra = g_extra, v.blend = 1;
    gfx3d_render_view(out, &v);
}

extern "C" void gfx3d_get_stats(gfx3d_stats *s) {
    memset(s, 0, sizeof *s);
    if (!g_shown) return;
    Locked lock;
    s->polygons = g_shown->hw_polys;
    s->vertices = g_shown->hw_verts;
    s->vertex_groups = g_shown->g.n;
    s->blended_groups = g_shown->linked == g_last->number ? g_blended_groups : 0;
    s->textures = textures_count();
    s->uses_simd = simd_width();
}
