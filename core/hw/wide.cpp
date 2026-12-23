// The frame as lists, and the reference picture made from them, see wide.h. The rules for mixing the layers are those of
// gfx2d.cpp (GBATEK); the difference is that layers are placed with the precision of the output picture and may be wider
// than 256 pixels.
//
// Words used below:
//   DS pixel       one pixel of the original picture
//   output pixel   one pixel of the result, 1 / scale of a DS pixel
//   origin         x of the original picture's left border inside the wide one, in DS pixels
#include "hw.h"
#include "gfx2d.h"
#include "gfx3d.h"
#include "wide.h"
#include <smmintrin.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#pragma clang attribute push(__attribute__((target("sse4.1"))), apply_to = function)

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef uint64_t u64;

int wide_wanted = 0, wide_skip_pass = 0, wide_shown = 1;
int wide_check, wide_check_cells, wide_check_bad, wide_check_filled;
uint64_t wide_clocks[4];

namespace {

inline int imin(int a, int b) { return a < b ? a : b; }
inline int imax(int a, int b) { return a > b ? a : b; }
inline int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline int iround(double v) { return (int) floor(v + 0.5); }
inline int floordiv(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
inline __m128i load(const void *p) { return _mm_loadu_si128((const __m128i *) p); }
inline void store(void *p, __m128i v) { _mm_storeu_si128((__m128i *) p, v); }

enum {
    ONE = 4096,
    LINES = 192,
    MAX_OUT = WIDE_MAX_WIDTH * WIDE_MAX_SCALE,
    LEVEL = 2,         // the background that holds the level's tiles
    JUMP = 48,         // pixels in one frame; more is a teleport
};

// Array that only grows
template <typename T> struct Buf {
    T *p = nullptr;
    size_t cap = 0;
    T *need(size_t n) {
        if (n > cap) {
            free((void *) p);
            p = (T *) malloc(n * sizeof(T));
            if (!p) abort();
            cap = n;
        }
        return p;
    }
};

// ---------------------------------------------------------------- one captured frame
struct BgPixels {         // the part of a layer's picture that can be needed: always the full width
    int w, h, y0;         // first kept picture row
    bool whole;           // all rows are kept
    Buf<u32> px;
    wide_fx line[4][LINES];  // x, y, previous x, previous y
};

struct Frame {
    WideFrame pub;
    Gfx2dLayers l;        // only to fetch pixels
    bool moves;
    u32 plain[LINES * 256];
    BgPixels bg[4];
    int spr_first[128];   // index into spr_px
    Buf<u32> spr_px;
    Buf<WideTile> tile;
    int still_x, still_y; // screen motion of standing things since the last frame, whole DS pixels
    int held;             // slots that point here
    Frame *next;          // all frames
};

// Finished frames never change. Only one that is neither shown, nor the one before it, nor held by a slot is used again.
Frame *g_now, *g_last, *g_frames;
bool g_any, g_have_last;

struct Slot {
    Frame *now, *last;
    bool any, have_last;
} g_slot[32];

Frame *free_frame() {
    for (Frame *f = g_frames; f; f = f->next)
        if (f != g_now && f != g_last && !f->held) return f;
    Frame *f = new Frame();
    f->next = g_frames;
    return g_frames = f;
}

int ring(int a, int b, int size) {  // shortest way from b to a
    int d = (a - b) % size;
    if (d < 0) d += size;
    return d >= size - size / 2 ? d - size : d;
}

u64 stir(u64 h, const u8 *p, size_t size) {
    for (size_t i = 0; i + 8 <= size; i += 8) {
        u64 v;
        memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x9e3779b97f4a7c15ull;
        h ^= h >> 32;
    }
    return h;
}

// ---------------------------------------------------------------- capture
void read_layers(Frame &f, const Frame *last, const WideSide *side) {
    WideFrame &p = f.pub;
    u64 palettes = 1;
    if (wide_shown) palettes = stir(stir(palettes, hw_pal, 0x200), hw_vram + 0x880000, 0x18000);
    for (int n = 0; n < 4; n++) {
        const Gfx2dBg &b = f.l.bg[n];
        WideLayer &o = p.layer[n];
        BgPixels &k = f.bg[n];
        memset(&o, 0, sizeof o);
        o.shown = b.enabled, o.kind = b.kind, o.priority = b.priority, o.wrap = b.wrap, o.w = b.w, o.h = b.h;
        o.scroll_only = b.scroll_only, o.by_line = b.line_effect, o.mosaic = b.mosaic_w;
        o.is_level = n == LEVEL && (p.flags & WIDE_LEVEL) && b.enabled;
        o.art = o.art_palette = -1;
        o.follow = ONE;
        if (side) o.art = side->art[n], o.art_palette = side->art_palette[n], o.follow = side->follow[n];
        o.pa = b.pa, o.pb = b.pb, o.pc = b.pc, o.pd = b.pd;
        o.prev_pa = b.prev_pa, o.prev_pb = b.prev_pb, o.prev_pc = b.prev_pc, o.prev_pd = b.prev_pd;
        o.line_x = k.line[0], o.line_y = k.line[1], o.line_prev_x = k.line[2], o.line_prev_y = k.line[3];
        if (!b.enabled) continue;
        const WideLayer *q = last && !b.jump && last->pub.layer[n].shown ? &last->pub.layer[n] : nullptr;

        // The fraction that the game cut off, when it is known and fits to what the registers say
        int fx = 0, fy = 0;
        if (side && side->flags & WIDE_EXACT && b.scroll_only && b.kind != GFX2D_BG_3D) {
            if (!b.line_effect && !(((side->bg_x[n] >> 12) - (b.x >> 8)) & (b.w - 1)) && !(b.x & 255)) fx = side->bg_x[n] & (ONE - 1);
            if (!(((side->bg_y[n] >> 12) - (b.y >> 8)) & (b.h - 1)) && !(b.y & 255)) fy = side->bg_y[n] & (ONE - 1);
        }
        const int limit = JUMP * ONE * (b.scroll_only ? 1 : 4);
        for (int y = 0; y < LINES; y++) {
            const int x1 = f.l.line[y].bg_x[n] * 16 + fx, y1 = f.l.line[y].bg_y[n] * 16 + fy;
            int x0 = x1, y0 = y1;
            if (q) {
                const int ox = q->line_x[y], oy = q->line_y[y];
                const int dx = b.wrap ? ring(x1, ox, b.w * ONE) : x1 - ox, dy = b.wrap && b.kind != GFX2D_BG_3D ? ring(y1, oy, b.h * ONE) : y1 - oy;
                if (abs(dx) <= limit && abs(dy) <= limit) x0 = x1 - dx, y0 = y1 - dy;
            }
            k.line[0][y] = x1, k.line[1][y] = y1, k.line[2][y] = x0, k.line[3][y] = y0;
            if (x0 != x1 || y0 != y1) f.moves = true;
        }
        o.x = k.line[0][0], o.y = k.line[1][0], o.prev_x = k.line[2][0], o.prev_y = k.line[3][0];

        k.w = b.w, k.h = b.h, k.y0 = 0, k.whole = true;
        if (!wide_shown) continue;

        const u32 d = f.l.dispcnt;
        const u32 map = (d >> 27 & 7) << 16, chr = (d >> 24 & 7) << 16;
        u64 v = palettes ^ b.cnt;
        if (b.kind == GFX2D_BG_TEXT || b.kind == GFX2D_BG_AFFINE16 || b.kind == GFX2D_BG_AFFINE8) {
            const u32 at = (map + (b.cnt >> 8 & 31) * 0x800u) & 0x7ffff, size = (u32) (b.w / 8 * (b.h / 8) * 2);
            const u32 tiles = (chr + (b.cnt >> 2 & 15) * 0x4000u) & 0x7ffff;
            v = stir(v, hw_vram + at, size), v = stir(v, hw_vram + tiles, 0x10000);
        } else if (b.kind != GFX2D_BG_3D) {
            v = stir(v, hw_vram + ((b.cnt >> 8 & 31) * 0x4000u & 0x7ffff), (u32) b.w * b.h * (b.kind == GFX2D_BG_BITMAP16 ? 2 : 1));
        }
        o.version = (u32) (v ^ v >> 32);
        if (b.kind == GFX2D_BG_3D) continue;

        if (b.scroll_only) {
            int lo = 0x7fffffff, hi = -0x7fffffff;
            for (int y = 0; y < LINES; y++) {
                lo = imin(lo, imin(k.line[1][y], k.line[3][y]));
                hi = imax(hi, imax(k.line[1][y], k.line[3][y]));
            }
            const int first = (lo >> 12) - 1, count = (hi >> 12) + 3 - first;
            if (count < b.h) k.y0 = first, k.h = count, k.whole = false;
        }
        k.px.need((size_t) k.w * (size_t) k.h);
        gfx2d_bg_pixels(&f.l, n, 0, k.y0, k.w, k.h, k.px.p, k.w);
    }
}

void read_camera(Frame &f, const Frame *last, const WideSide *side) {
    WideFrame &p = f.pub;
    WideCamera &c = p.camera;
    memset(&c, 0, sizeof c);
    f.still_x = f.still_y = 0;
    if (!side) return;
    c = side->camera;
    if (!(p.flags & WIDE_WIDEN)) c.room_left = c.room_right = 0, c.free_left = c.free_right = 0;
    else if (!c.free_left && !c.free_right) c.free_left = c.room_left * ONE, c.free_right = c.room_right * ONE;
    c.prev_free_left = c.free_left, c.prev_free_right = c.free_right;
    if (c.zoom <= 0) c.zoom = ONE;
    c.prev_x = c.x, c.prev_y = c.y, c.prev_zoom = c.zoom;
    if (!last || p.flags & WIDE_CUT || !(p.flags & WIDE_LEVEL) || !(last->pub.flags & WIDE_LEVEL)) return;
    const WideCamera &q = last->pub.camera;
    // In a level that is a ring the camera's number jumps by the whole width: use the short way
    int dx = c.x - q.x, dy = c.y - q.y;
    const int width = c.right - c.left;
    if (p.flags & WIDE_WRAP && width > 0) dx = ring(c.x, q.x, width);
    if (abs(dx) > JUMP * ONE || abs(dy) > JUMP * ONE) {
        p.flags |= WIDE_CUT;
        return;
    }
    c.prev_x = c.x - dx, c.prev_y = c.y - dy, c.prev_zoom = q.zoom;
    c.prev_free_left = q.free_left, c.prev_free_right = q.free_right;
    if (dx || dy || c.prev_zoom != c.zoom) f.moves = true;
    // The hardware works with whole pixels
    f.still_x = (c.prev_x >> 12) - (c.x >> 12), f.still_y = (c.prev_y >> 12) - (c.y >> 12);
    if (c.zoom != ONE) f.still_x = iround((double) (c.prev_x - c.x) / c.zoom), f.still_y = iround((double) (c.prev_y - c.y) / c.zoom);
}

// How far the numbering of level positions moved between the frames (only in ring levels)
void ring_shift(const Frame &f, const Frame &last, int *x, int *y) {
    *x = f.pub.camera.prev_x - last.pub.camera.x, *y = f.pub.camera.prev_y - last.pub.camera.y;
}

void read_sprites(Frame &f, const Frame *last, const WideSide *side) {
    WideFrame &p = f.pub;
    size_t total = 0;
    for (int i = 0; i < f.l.obj_count; i++) total += (size_t) f.l.obj[i].w * f.l.obj[i].h;
    f.spr_px.need(total + 1);
    const bool level = p.flags & WIDE_LEVEL, cut = p.flags & WIDE_CUT || !last;
    const WideCamera &c = p.camera;
    int shift_x = 0, shift_y = 0, at = 0;
    if (!cut && level) ring_shift(f, *last, &shift_x, &shift_y);
    p.sprite_count = f.l.obj_count;
    for (int i = 0; i < f.l.obj_count; i++) {
        const Gfx2dObj &o = f.l.obj[i];
        WideSprite &s = p.sprite[i];
        memset(&s, 0, sizeof s);
        f.spr_first[i] = at;
        if (wide_shown) gfx2d_obj_pixels(&f.l, i, f.spr_px.p + at, o.w);
        at += o.w * o.h;
        const bool screen = !level || (side && side->spr_screen[o.slot]);
        s.flags = (screen ? WIDE_SPR_SCREEN : 0) | (o.affine ? WIDE_SPR_AFFINE : 0) | (o.hflip ? WIDE_SPR_HFLIP : 0) | (o.vflip ? WIDE_SPR_VFLIP : 0) |
                  (o.mode == GFX2D_OBJ_BLEND || o.mode == GFX2D_OBJ_BITMAP ? WIDE_SPR_BLEND : 0) | (o.mode == GFX2D_OBJ_WINDOW ? WIDE_SPR_WINDOW : 0);
        s.w = o.w, s.h = o.h, s.box_w = o.box_w, s.box_h = o.box_h, s.priority = o.priority, s.palette = o.palette, s.alpha = o.alpha, s.slot = o.slot;
        s.tile = o.attr[2] & 1023;
        s.picture = wide_shown ? gfx2d_obj_key(&f.l, i) : 0;
        s.pa = s.prev_pa = o.pa, s.pb = s.prev_pb = o.pb, s.pc = s.prev_pc = o.pc, s.pd = s.prev_pd = o.pd;
        if (side) s.id = side->spr_id[o.slot], s.object = side->spr_object[o.slot], s.kind = side->spr_kind[o.slot], s.part = side->spr_part[o.slot];
        s.x = gfx2d_wrap_x(o.x9, o.box_w, WIDE_MAX_EXTRA) * ONE, s.y = o.y * ONE;
        if (!screen) {
            if (c.zoom == ONE) s.x += c.x & -ONE, s.y += c.y & -ONE;
            else s.x = (s32) (c.x + (s64) s.x * c.zoom / ONE), s.y = (s32) (c.y + (s64) s.y * c.zoom / ONE);
        }
        s.prev_x = s.x, s.prev_y = s.y;  // a new thing stands still in the level (or on the screen)
        s.flags |= WIDE_SPR_NEW;
        if (cut) continue;

        // Who was it in the last frame? The game knows; without that, gfx2d has compared the pictures.
        int k = -1;
        if (s.id) {
            for (int j = 0; j < last->pub.sprite_count && k < 0; j++)
                if (last->pub.sprite[j].id == s.id) k = j;
        }
        if (k < 0 && !o.jump && o.prev >= 0 && (!s.id || !last->pub.sprite[o.prev].id)) k = o.prev;
        if (k < 0) continue;
        const WideSprite &q = last->pub.sprite[k];
        if ((q.flags ^ s.flags) & WIDE_SPR_SCREEN) continue;
        s.flags &= ~WIDE_SPR_NEW;
        s.resized = q.box_w != o.box_w || q.box_h != o.box_h;
        // Centre to centre, because the box can change its size
        const int half_x = (o.box_w - q.box_w) * ONE / 2, half_y = (o.box_h - q.box_h) * ONE / 2;
        const int dx = s.x + half_x - q.x - (screen ? 0 : shift_x), dy = s.y + half_y - q.y - (screen ? 0 : shift_y);
        if (abs(dx) > JUMP * ONE || abs(dy) > JUMP * ONE) {
            s.flags |= WIDE_SPR_JUMP;
            continue;
        }
        s.prev_x = s.x - dx, s.prev_y = s.y - dy;
        if (o.affine && q.flags & WIDE_SPR_AFFINE && abs(o.pa - q.pa) < 96 && abs(o.pb - q.pb) < 96 && abs(o.pc - q.pc) < 96 && abs(o.pd - q.pd) < 96)
            // Only small steps; a flip must not go through a flat picture
            s.prev_pa = q.pa, s.prev_pb = q.pb, s.prev_pc = q.pc, s.prev_pd = q.pd;
        if (dx || dy || s.prev_pa != s.pa || s.prev_pb != s.pb || s.prev_pc != s.pc || s.prev_pd != s.pd) f.moves = true;
    }
}

void read_objects(Frame &f, const Frame *last, const WideSide *side) {
    WideFrame &p = f.pub;
    p.object_count = side ? clamp(side->object_count, 0, 256) : 0;
    int shift_x = 0, shift_y = 0;
    const bool cut = p.flags & WIDE_CUT || !last;
    if (!cut) ring_shift(f, *last, &shift_x, &shift_y);
    for (int i = 0; i < p.object_count; i++) {
        WideObject &o = p.object[i];
        o = side->object[i];
        o.prev_x = o.x, o.prev_y = o.y, o.prev_z = o.z;
        o.prev_rot_x = o.rot_x, o.prev_rot_y = o.rot_y, o.prev_rot_z = o.rot_z;
        const WideObject *q = nullptr;
        for (int j = 0; last && j < last->pub.object_count && !q; j++) {
            const int at = (i + j) % last->pub.object_count;  // usually the same place
            if (last->pub.object[at].id == o.id) q = &last->pub.object[at];
        }
        if (!q) {
            o.flags |= WIDE_OBJ_NEW;
        } else {
            const int dx = o.x - q->x - shift_x, dy = o.y - q->y - shift_y;
            if (cut || abs(dx) > JUMP * ONE || abs(dy) > JUMP * ONE) o.flags |= WIDE_OBJ_JUMP;
            else {
                o.prev_x = o.x - dx, o.prev_y = o.y - dy, o.prev_z = q->z;
                o.prev_rot_x = q->rot_x, o.prev_rot_y = q->rot_y, o.prev_rot_z = q->rot_z;
            }
        }
        o.first_sprite = 0, o.sprite_count = 0;
        for (int k = 0; k < p.sprite_count; k++) {
            if (p.sprite[k].object != o.id || !o.id) continue;
            if (!o.sprite_count++) o.first_sprite = (s16) k;
        }
        if (o.sprite_count) o.flags |= WIDE_OBJ_SPRITE;
        // When an object changes to a picture of another size, its sprite goes the way the object went
        if (o.flags & (WIDE_OBJ_NEW | WIDE_OBJ_JUMP) || cut || (!o.x && !o.y)) continue;
        for (int k = 0; k < p.sprite_count; k++) {
            WideSprite &s = p.sprite[k];
            if (s.object != o.id || s.flags & (WIDE_SPR_SCREEN | WIDE_SPR_NEW) || !s.resized) continue;
            s.flags &= ~WIDE_SPR_JUMP;
            s.prev_x = s.x - (o.x - o.prev_x), s.prev_y = s.y - (o.y - o.prev_y);
        }
    }
}

void read_bands(Frame &f) {
    WideFrame &p = f.pub;
    p.band_count = 0;
    for (int y = 0; y < LINES; y++) {
        const Gfx2dLine &l = f.l.line[y];
        WideBand b;
        memset(&b, 0, sizeof b);
        // A layer switched on in the middle of the picture appears two lines later
        b.shown = (u8) ((l.dispcnt & f.l.line[imax(0, y - 1)].dispcnt & f.l.line[imax(0, y - 2)].dispcnt) >> 8 & 0x1f);
        for (int n = 0; n < 4; n++)
            if (!f.l.bg[n].enabled) b.shown &= ~(1 << n);
        b.windows = l.windows, b.in0 = l.in0, b.in1 = l.in1, b.objwin = l.objwin, b.out = l.out;
        memcpy(b.win, l.win, sizeof b.win);
        b.effect = l.bldcnt >> 6 & 3, b.first = l.bldcnt & 0x3f, b.second = l.bldcnt >> 8 & 0x3f;
        b.eva = l.eva, b.evb = l.evb, b.evy = l.evy;
        const int up_down = l.master_bright >> 14, factor = imin(l.master_bright & 31, 16);
        b.master = (int8_t) (up_down == 1 ? factor : up_down == 2 ? -factor : 0);
        if (p.band_count) {
            WideBand &o = p.band[p.band_count - 1];
            b.y0 = o.y0, b.y1 = o.y1;
            if (!memcmp(&b, &o, sizeof b)) {
                o.y1 = (s16) (y + 1);
                continue;
            }
        }
        b.y0 = (s16) y, b.y1 = (s16) (y + 1);
        p.band[p.band_count++] = b;
    }
}

}  // namespace

extern "C" void wide_reset(void) { g_any = g_have_last = false; }

extern "C" void wide_state_drop(int slot) {
    Slot &s = g_slot[slot & 31];
    if (s.now) s.now->held--;
    if (s.last) s.last->held--;
    s = {};
}

extern "C" void wide_state_save(int slot) {
    wide_state_drop(slot);
    Slot &s = g_slot[slot & 31];
    s = {g_now, g_last, g_any, g_have_last};
    if (s.now) s.now->held++;
    if (s.last) s.last->held++;
}

extern "C" void wide_state_load(int slot) {
    const Slot &s = g_slot[slot & 31];
    g_now = s.now, g_last = s.last, g_any = s.any, g_have_last = s.have_last;
}

extern "C" const WideFrame *wide_frame(void) { return g_any ? &g_now->pub : nullptr; }

extern "C" void wide_capture(int engine, const WideSide *side, const uint32_t *plain) {
    g_last = g_now;
    g_now = nullptr;
    g_now = free_frame();
    g_have_last = g_any;
    g_any = true;
    Frame &f = *g_now;
    WideFrame &p = f.pub;
    const Frame *last = g_have_last && g_last->l.engine == engine && !(g_last->pub.flags & WIDE_PLAIN) ? g_last : nullptr;

    f.moves = false;
    gfx2d_layers(engine, last ? &last->l : nullptr, &f.l);
    p.flags = side ? side->flags & ~WIDE_PLAIN : 0;
    p.turn = side ? side->turn : 0;
    p.scene = side ? side->scene : -1, p.world = side ? side->world : -1, p.level = side ? side->level : -1;
    p.area = side ? side->area : -1, p.zone = side ? side->zone : -1, p.tileset = side ? side->tileset : -1;
    p.backdrop = f.l.backdrop;
    if (!last) p.flags |= WIDE_CUT;
    bool plain_only = f.l.blank != 0;
    for (int y = 0; y < LINES; y++) {
        const u32 d = f.l.line[y].dispcnt;
        if ((d >> 16 & (engine ? 1 : 3)) != 1 || d & 0x80) plain_only = true;
    }
    if (plain_only) p.flags |= WIDE_PLAIN;
    if (plain) memcpy(f.plain, plain, sizeof f.plain);
    else memset(f.plain, 0, sizeof f.plain);

    // The level itself jumped
    if (last && p.flags & WIDE_LEVEL && f.l.bg[LEVEL].enabled && last->l.bg[LEVEL].enabled && f.l.bg[LEVEL].jump) p.flags |= WIDE_CUT;
    if (last && (p.flags ^ last->pub.flags) & WIDE_LEVEL) p.flags |= WIDE_CUT;
    read_camera(f, last, side);
    if (p.flags & WIDE_CUT) last = nullptr;

    p.tile = nullptr, p.tile_cols = p.tile_rows = 0, p.change_count = 0;
    if (side && side->tile) {
        const size_t n = (size_t) side->tile_cols * (size_t) side->tile_rows;
        memcpy(f.tile.need(n + 1), side->tile, n * sizeof(WideTile));
        p.tile = f.tile.p, p.tile_x = (s16) side->tile_x, p.tile_y = (s16) side->tile_y;
        p.tile_cols = (s16) side->tile_cols, p.tile_rows = (s16) side->tile_rows;
        p.change_count = side->change_count;
        memcpy(p.change, side->change, sizeof p.change);
    }
    memset(&p.wipe, 0, sizeof p.wipe);
    if (side) p.wipe = side->wipe;
    p.wipe.prev_level = last && last->pub.wipe.active ? last->pub.wipe.level : p.wipe.level;
    if (plain_only) {
        for (WideLayer &o : p.layer) memset(&o, 0, sizeof o);
        p.sprite_count = p.band_count = 0;
        read_objects(f, last, side);
        return;
    }
    read_layers(f, last, side);
    read_sprites(f, last, side);
    read_objects(f, last, side);
    read_bands(f);
}

extern "C" int wide_copy_changed(void *to, const void *from, uint32_t size) {
    u8 *a = (u8 *) to;
    const u8 *b = (const u8 *) from;
    int copied = 0;
    for (; size >= 256; size -= 256, a += 256, b += 256) {
        __m128i d = _mm_setzero_si128();
        for (int i = 0; i < 256; i += 64) {
            __m128i d0 = _mm_or_si128(_mm_xor_si128(load(a + i), load(b + i)), _mm_xor_si128(load(a + i + 16), load(b + i + 16)));
            __m128i d1 = _mm_or_si128(_mm_xor_si128(load(a + i + 32), load(b + i + 32)), _mm_xor_si128(load(a + i + 48), load(b + i + 48)));
            d = _mm_or_si128(d, _mm_or_si128(d0, d1));
        }
        if (_mm_testz_si128(d, d)) continue;
        memcpy(a, b, 256);
        copied++;
    }
    if (size && memcmp(a, b, size)) memcpy(a, b, size), copied++;
    return copied;
}

extern "C" int wide_is_still(void) {
    if (!g_any) return 1;
    const WideFrame &p = g_now->pub;
    return p.flags & (WIDE_CUT | WIDE_PLAIN) || (!g_now->moves && !(p.layer[0].shown && p.layer[0].kind == GFX2D_BG_3D && gfx3d_is_new_frame()));
}

extern "C" void wide_sprite_pixels(int index, uint32_t *out, int pitch) {
    if (!g_any || index < 0 || index >= g_now->pub.sprite_count) return;
    const WideSprite &s = g_now->pub.sprite[index];
    for (int y = 0; y < s.h; y++) memcpy(out + y * pitch, g_now->spr_px.p + g_now->spr_first[index] + y * s.w, s.w * 4u);
}

extern "C" void wide_layer_pixels(int layer, int x, int y, int w, int h, uint32_t *out, int pitch) {
    if (!g_any || layer < 0 || layer > 3) return;
    const Frame &f = *g_now;
    const WideLayer &o = f.pub.layer[layer];
    if (!o.shown || o.kind == GFX2D_BG_3D) {
        for (int j = 0; j < h; j++) memset(out + j * pitch, 0, (size_t) w * 4);
        return;
    }
    const BgPixels &k = f.bg[layer];
    for (int j = 0; j < h; j++) {
        // Kept rows first: they have the level's columns outside the hardware's map, too
        int row = y + j - k.y0;
        if (o.wrap) row = floordiv(row, o.h) * -o.h + row;
        if (row >= 0 && row < k.h && x >= 0 && x + w <= k.w) memcpy(out + j * pitch, k.px.p + (size_t) row * (size_t) k.w + x, (size_t) w * 4);
        else gfx2d_bg_pixels(&f.l, layer, x, y + j, w, 1, out + j * pitch, pitch);
    }
}

// ---------------------------------------------------------------- 3D picture
static void default_3d(uint32_t *out, int scale, int extra, float blend, float still_x, float still_y, int shift_x, int shift_y) {
    gfx3d_view v = {};
    v.scale = scale, v.extra = extra, v.blend = blend;
#ifdef GFX3D_HAS_STILL
    v.still_x = still_x, v.still_y = still_y, v.shift_x = shift_x, v.shift_y = shift_y, v.twin = 1;
#else
    (void) still_x, (void) still_y, (void) shift_x, (void) shift_y;
#endif
    gfx3d_render_view(out, &v);
}
Wide3d wide_3d = default_3d;

namespace {

// ---------------------------------------------------------------- one output line
// A layer pixel is 0x??BBGGRR with the top byte: bits 5-7 layer + 1 (1..4 BG, 5 sprites, 6 backdrop), bits 0-4 extra:
// 3D: alpha 1..31, sprites: bit 4 blends as first target, bits 0-3 alpha of bitmap sprites. 0 = no pixel.
enum { ID_OBJ = 5, ID_BACK = 6, SEMI = 0x10 };

struct Place {
    double origin;       // DS pixels
    int centre;          // origin when the view is not pushed aside
    int clip_l, clip_r;  // DS pixels that show something
};

Place place_view(int width, double room_l, double room_r) {
    Place p;
    const int total = width - 256;
    p.centre = total / 2;
    if (room_l + room_r < total) {
        const int pad = (int) ((total - room_l - room_r) / 2);
        p.origin = pad + room_l;
        p.clip_l = pad, p.clip_r = (int) (pad + room_l + 256 + room_r);
    } else {
        p.origin = fmin(fmax(p.centre, total - room_r), room_l);
        p.clip_l = 0, p.clip_r = width;
    }
    return p;
}

Place place_now(const Frame &f, int width, double t, bool smooth) {
    const WideCamera &c = f.pub.camera;
    if (!smooth) return place_view(width, c.room_left, c.room_right);
    return place_view(width, mix(c.prev_free_left, c.free_left, t) / ONE, mix(c.prev_free_right, c.free_right, t) / ONE);
}

struct Row {
    u32 px[MAX_OUT + 64];
};

struct Composer {
    int scale, w, out_w;
    double t;
    bool smooth;
    Place place;
    int clip_l, clip_r;     // output pixels
    bool level;             // the camera is known: everything in the level gets the same offset
    bool one;               // and it is not zoomed
    double cam_x, cam_y, zoom;
    int level_ox, level_oy; // output offset of the level: level x = output x + level_ox (without zoom)
    Row bg[4];
    int bg_key_x[4], bg_key_y[4];
    bool bg_on[4], bg_new[4];
    Row obj;
    u32 obj_prio[MAX_OUT + 64];
    u8 obj_window[MAX_OUT + 64];
    int obj_l, obj_r;       // filled part of obj
    bool obj_any_semi, obj_any_window;
    u8 obj_found;           // priorities
    u32 obj_state[128];
    u32 win[MAX_OUT + 64];
    u32 top[MAX_OUT + 64], sec[MAX_OUT + 64], line[MAX_OUT + 64];
    // sprites placed for this picture
    struct Spr {
        int x, y, w, h;     // box in output pixels
        const u32 *px;
        const WideSprite *o;
        double pa, pb, pc, pd;
        bool turned;
    } spr[256];
    int spr_count;
    Buf<u32> pic3d;
    int w3d, crop3d;
};
Composer *g_c;

// Repeats every pixel of src `scale` times. src[0] starts `phase` output pixels before dst[0].
void enlarge(u32 *dst, int n, const u32 *src, int phase, int scale) {
    if (scale == 1) {
        memcpy(dst, src + phase, (size_t) n * 4);
        return;
    }
    int i = 0;
    if (phase) {
        for (; phase < scale && i < n; phase++) dst[i++] = *src;
        src++;
    }
    if (scale == 2) {
        for (; i + 8 <= n; i += 8, src += 4) {
            __m128i v = load(src);
            store(dst + i, _mm_unpacklo_epi32(v, v));
            store(dst + i + 4, _mm_unpackhi_epi32(v, v));
        }
    } else if (scale == 4) {
        for (; i + 16 <= n; i += 16, src += 4) {
            __m128i v = load(src);
            store(dst + i, _mm_shuffle_epi32(v, 0x00));
            store(dst + i + 4, _mm_shuffle_epi32(v, 0x55));
            store(dst + i + 8, _mm_shuffle_epi32(v, 0xaa));
            store(dst + i + 12, _mm_shuffle_epi32(v, 0xff));
        }
    } else {
        for (; i + scale + 8 <= n; i += scale, src++) {  // writes up to 8, the next step corrects the rest
            __m128i v = _mm_set1_epi32((int) *src);
            store(dst + i, v);
            store(dst + i + 4, v);
        }
    }
    while (i < n) {
        for (int k = 0; k < scale && i < n; k++) dst[i++] = *src;
        src++;
    }
}

// Background n on output line oy into c.bg[n]. Sets bg_new when the line differs from the one before it.
void bg_row(Composer &c, const Frame &f, int n, int oy) {
    const WideLayer &b = f.pub.layer[n];
    const BgPixels &p = f.bg[n];
    const int s = c.scale, y = oy / s;
    const u32 id = (u32) (n + 1) << 29;
    u32 *dst = c.bg[n].px;
    const double follow = (double) b.follow / ONE;
    const double shift = follow * c.place.origin + (1 - follow) * c.place.centre;
    double x = mix(b.line_prev_x[y], b.line_x[y], c.t) / ONE, v = mix(b.line_prev_y[y], b.line_y[y], c.t) / ONE;
    static u32 line[WIDE_MAX_WIDTH + 4];

    if (b.scroll_only) {
        if (!c.smooth) x = floor(x + 1e-9), v = floor(v + 1e-9);
        // The level layer takes the offset of the level, so that it can never lie half a pixel beside the objects
        const bool ground = b.is_level && c.one && !b.by_line;
        const int ox = ground ? c.level_ox + (floordiv(b.x, ONE) - floordiv(f.pub.camera.x, ONE)) * s : iround((x - shift) * s);
        const int down = ground ? c.level_oy + (y + floordiv(b.y, ONE) - floordiv(f.pub.camera.y, ONE)) * s : iround(v * s);
        const int row = floordiv(down + oy - y * s, s);
        c.bg_new[n] = !c.bg_on[n] || ox != c.bg_key_x[n] || row != c.bg_key_y[n];
        c.bg_on[n] = true;
        if (!c.bg_new[n]) return;
        c.bg_key_x[n] = ox, c.bg_key_y[n] = row;
        int r = row - p.y0;
        if (b.wrap || p.whole) r = p.whole ? (b.wrap ? row & (p.h - 1) : row) : r;
        if (r < 0 || r >= p.h || (!b.wrap && (row < 0 || row >= b.h))) {
            memset(dst, 0, (size_t) c.out_w * 4);
            return;
        }
        const u32 *src = p.px.p + (size_t) r * (size_t) p.w;
        const int first = floordiv(ox, s), count = c.w + 2;
        for (int i = 0; i < count;) {
            int at = first + i;
            if (b.wrap) at &= p.w - 1;
            else if (at < 0 || at >= p.w) {
                line[i++] = 0;
                continue;
            }
            int run = imin(count - i, p.w - at);
            memcpy(line + i, src + at, (size_t) run * 4);
            i += run;
        }
        if (b.mosaic > 1) {  // blocks start at the left border of the original picture
            const int origin = iround(c.place.origin);
            static u32 old[WIDE_MAX_WIDTH + 4];
            memcpy(old, line, (size_t) count * 4);
            for (int i = 0; i < count; i++) {
                int k = i - origin, m = floordiv(k, b.mosaic) * b.mosaic + origin;
                line[i] = old[imax(0, m)];
            }
        }
        const __m128i colour = _mm_set1_epi32(0xffffff), mark = _mm_set1_epi32((int) id), zero = _mm_setzero_si128();
        for (int i = 0; i < count; i += 4) {
            __m128i q = load(line + i);
            store(line + i, _mm_andnot_si128(_mm_cmpeq_epi32(q, zero), _mm_or_si128(_mm_and_si128(q, colour), mark)));
        }
        enlarge(dst, c.out_w, line, ox - first * s, s);
        return;
    }
    // Turned or zoomed: take the nearest pixel for every output pixel
    c.bg_new[n] = c.bg_on[n] = true;
    const double pa = mix(b.prev_pa, b.pa, c.t), pb = mix(b.prev_pb, b.pb, c.t);
    const double pc = mix(b.prev_pc, b.pc, c.t), pd = mix(b.prev_pd, b.pd, c.t);
    const double sub = (double) (oy - y * s) / s;
    // 16 bits of fraction; exact for scales 1, 2, 4 and 8
    s64 px = (s64) floor((x * 256 + pb * sub - pa * shift) * 256 + 0.5), py = (s64) floor((v * 256 + pd * sub - pc * shift) * 256 + 0.5);
    const s64 dx = (s64) floor(pa * 256 / s + 0.5), dy = (s64) floor(pc * 256 / s + 0.5);
    for (int i = 0; i < c.out_w; i++, px += dx, py += dy) {
        int sx = (int) (px >> 16), sy = (int) (py >> 16);
        if (b.wrap) sx &= p.w - 1, sy &= p.h - 1;
        else if (sx < 0 || sy < 0 || sx >= p.w || sy >= p.h) {
            dst[i] = 0;
            continue;
        }
        const u32 q = p.px.p[(size_t) sy * (size_t) p.w + (size_t) sx];
        dst[i] = q ? (q & 0xffffff) | id : 0;
    }
}

// The 3D picture on output line oy
void row_3d(Composer &c, const Frame &f, int oy) {
    const int s = c.scale, y = oy / s;
    u32 *dst = c.bg[0].px;
    const u32 *src = c.pic3d.p + (size_t) oy * (size_t) c.w3d;
    const int scroll = f.pub.layer[0].line_x[y] / ONE;
    const int from = c.crop3d + (scroll >= 256 ? scroll - 512 : scroll) * s;
    const __m128i colour = _mm_set1_epi32(0xffffff), id = _mm_set1_epi32(1 << 29);
    int i = 0;
    for (; i < c.out_w && from + i < 0; i++) dst[i] = 0;
    for (; i + 4 <= c.out_w && from + i + 4 <= c.w3d; i += 4) {
        __m128i q = load(src + from + i), a = _mm_srli_epi32(q, 27);
        q = _mm_or_si128(_mm_or_si128(_mm_and_si128(q, colour), id), _mm_slli_epi32(a, 24));
        store(dst + i, _mm_andnot_si128(_mm_cmpeq_epi32(a, _mm_setzero_si128()), q));
    }
    for (; i < c.out_w; i++) {
        u32 q = from + i >= 0 && from + i < c.w3d ? src[from + i] : 0;
        dst[i] = q >> 27 ? (q & 0xffffff) | 1u << 29 | (q >> 27) << 24 : 0;
    }
    if (f.pub.wipe.active && f.pub.wipe.mode == 2) {
        // The black cover of a screen change is only as wide as the original picture: it goes on to both sides
        const int l = clamp(iround(c.place.origin * s), 0, c.out_w - 1), r = clamp(iround((c.place.origin + 256) * s) - 1, 0, c.out_w - 1);
        const u32 cover = 1u << 29 | 31u << 24;
        if (dst[l] == cover) for (int k = 0; k < l; k++) dst[k] = cover;
        if (dst[r] == cover) for (int k = r + 1; k < c.out_w; k++) dst[k] = cover;
    }
    c.bg_on[0] = c.bg_new[0] = true;
}

void place_for_picture(Composer &c, const Frame &f, int hud) {
    c.spr_count = 0;
    const int s = c.scale;
    for (int i = 0; i < f.pub.sprite_count; i++) {
        const WideSprite &o = f.pub.sprite[i];
        double x = mix(o.prev_x, o.x, c.t) / ONE, y = mix(o.prev_y, o.y, c.t) / ONE;
        Composer::Spr q;
        if (!(o.flags & WIDE_SPR_SCREEN) && c.one) {
            if (!c.smooth) x = iround(x), y = iround(y);
            q.x = iround(x * s) - c.level_ox, q.y = iround(y * s) - c.level_oy;
        } else if (!(o.flags & WIDE_SPR_SCREEN)) {
            x = (x - c.cam_x) / c.zoom, y = (y - c.cam_y) / c.zoom;
            if (!c.smooth) x = iround(x), y = iround(y);
            q.x = iround((x + c.place.origin) * s), q.y = iround(y * s);
        } else {
            if (!c.smooth) x = iround(x), y = iround(y);
            double at = c.level ? c.place.centre : c.place.origin;
            if (c.level && hud == WIDE_HUD_HIDE) continue;
            if (c.level && hud == WIDE_HUD_EDGES) {
                const int mid = o.x / ONE + o.box_w / 2;
                if (mid < 96) at = 0;
                else if (mid >= 160) at = c.w - 256;
            }
            q.x = iround((x + at) * s), q.y = iround(y * s);
        }
        q.w = o.box_w * s, q.h = o.box_h * s;
        q.px = f.spr_px.p + f.spr_first[i];
        q.o = &o;
        q.turned = o.flags & WIDE_SPR_AFFINE;
        q.pa = mix(o.prev_pa, o.pa, c.t), q.pb = mix(o.prev_pb, o.pb, c.t);
        q.pc = mix(o.prev_pc, o.pc, c.t), q.pd = mix(o.prev_pd, o.pd, c.t);
        const int top = f.l.obj[i].y;
        for (int copy = 0; copy < 2; copy++) {  // boxes that reach past y 256 come in again at the top
            if (copy) {
                if (top + o.box_h <= 256) break;
                q.y -= 256 * s;
            }
            if (q.x >= c.out_w || q.x + q.w <= 0 || q.y >= LINES * s || q.y + q.h <= 0) continue;
            c.spr[c.spr_count++] = q;
        }
    }
}

// Sprites on output line oy. Returns true when the line differs from the one before it.
bool obj_row(Composer &c, int oy) {
    const int s = c.scale;
    bool changed = oy == 0;
    for (int i = 0; i < c.spr_count; i++) {
        const Composer::Spr &q = c.spr[i];
        const int v = oy - q.y;
        u32 state = v < 0 || v >= q.h ? 0 : q.turned ? (u32) v + 1 : (u32) (v / s) + 1;
        if (state != c.obj_state[i]) changed = true, c.obj_state[i] = state;
    }
    if (!changed) return false;
    if (c.obj_r > c.obj_l) memset(c.obj.px + c.obj_l, 0, (size_t) (c.obj_r - c.obj_l) * 4);
    if (c.obj_any_window) memset(c.obj_window, 0, (size_t) c.out_w);
    c.obj_l = c.out_w, c.obj_r = 0;
    c.obj_any_semi = c.obj_any_window = false;
    c.obj_found = 0;
    for (int i = c.spr_count - 1; i >= 0; i--) {
        if (!c.obj_state[i]) continue;
        const Composer::Spr &q = c.spr[i];
        const WideSprite &o = *q.o;
        const int v = oy - q.y, first = imax(0, q.x), last = imin(c.out_w, q.x + q.w);
        u32 mark = (u32) ID_OBJ << 29;
        if (o.flags & WIDE_SPR_BLEND) mark |= (u32) (SEMI | o.alpha) << 24, c.obj_any_semi = true;
        const bool window = o.flags & WIDE_SPR_WINDOW;
        if (window) c.obj_any_window = true;
        else c.obj_found |= 1 << o.priority, c.obj_l = imin(c.obj_l, first), c.obj_r = imax(c.obj_r, last);
        auto put = [&](int x, u32 colour) {
            if (!colour) return;
            if (window) c.obj_window[x] = 1;
            else c.obj.px[x] = (colour & 0xffffff) | mark, c.obj_prio[x] = o.priority;
        };
        if (!q.turned) {
            const int ly = v / s, sy = o.flags & WIDE_SPR_VFLIP ? o.h - 1 - ly : ly;
            const u32 *src = q.px + sy * o.w;
            for (int x = first; x < last;) {
                const int lx = (x - q.x) / s, end = imin(last, q.x + (lx + 1) * s);
                const u32 colour = src[o.flags & WIDE_SPR_HFLIP ? o.w - 1 - lx : lx];
                for (; x < end; x++) put(x, colour);
            }
        } else {
            // Distances from the middle of the box in output pixels
            const double dy = v - o.box_h * s / 2.0, dx = first - q.x - o.box_w * s / 2.0;
            s64 rx = (s64) floor(((dx * q.pa + dy * q.pb) / s + (o.w << 7)) * 256 + 0.5);
            s64 ry = (s64) floor(((dx * q.pc + dy * q.pd) / s + (o.h << 7)) * 256 + 0.5);
            const s64 ax = (s64) floor(q.pa * 256 / s + 0.5), ay = (s64) floor(q.pc * 256 / s + 0.5);
            for (int x = first; x < last; x++, rx += ax, ry += ay) {
                const u32 tx = (u32) (rx >> 16), ty = (u32) (ry >> 16);
                if (tx < o.w && ty < o.h) put(x, q.px[ty * o.w + tx]);
            }
        }
    }
    return true;
}

// Which layers may be seen where, for one DS line. Returns false when there are no windows.
bool window_row(Composer &c, const WideBand &l) {
    if (!l.windows) return false;
    const int s = c.scale;
    const __m128i out = _mm_set1_epi32(l.out);
    for (int x = 0; x < c.out_w; x += 4) store(c.win + x, out);
    if (l.windows & 4 && c.obj_any_window)
        for (int x = 0; x < c.out_w; x++)
            if (c.obj_window[x]) c.win[x] = l.objwin;
    for (int w = 1; w >= 0; w--) {
        if (!(l.windows >> w & 1)) continue;
        const u32 inside = w ? l.in1 : l.in0;
        for (int k = 0; k < 4; k += 2) {
            const int a = l.win[w][k], b = l.win[w][k + 1];
            if (a >= b) continue;
            // A window that reaches the border of the original picture goes on to the border of the wide one
            const int x0 = a <= 0 ? 0 : clamp(iround((c.place.origin + a) * s), 0, c.out_w);
            const int x1 = b >= 256 ? c.out_w : clamp(iround((c.place.origin + b) * s), 0, c.out_w);
            for (int x = x0; x < x1; x++) c.win[x] = inside;
        }
    }
    return true;
}

// Puts a layer in front of what is there. layer_bit: bit in the window masks. prio: -1, or only sprites of this priority.
void push(Composer &c, const u32 *px, int from, int to, bool window, u32 layer_bit, int prio) {
    const __m128i zero = _mm_setzero_si128(), bit = _mm_set1_epi32((int) layer_bit), want = _mm_set1_epi32(prio);
    for (int x = from & ~3; x < to; x += 4) {
        __m128i p = load(px + x), none = _mm_cmpeq_epi32(p, zero);
        if (window) none = _mm_or_si128(none, _mm_cmpeq_epi32(_mm_and_si128(load(c.win + x), bit), zero));
        if (prio >= 0) none = _mm_or_si128(none, _mm_andnot_si128(_mm_cmpeq_epi32(load(c.obj_prio + x), want), _mm_set1_epi32(-1)));
        __m128i t = load(c.top + x);
        store(c.sec + x, _mm_blendv_epi8(t, load(c.sec + x), none));
        store(c.top + x, _mm_blendv_epi8(p, t, none));
    }
}

inline __m128i six(__m128i v) { return _mm_and_si128(_mm_srli_epi16(v, 2), _mm_set1_epi8(0x3f)); }
inline __m128i eight(__m128i v) {  // bytes with 6 bits -> 8 bits
    return _mm_or_si128(_mm_and_si128(_mm_slli_epi16(v, 2), _mm_set1_epi8((char) 0xfc)), _mm_and_si128(_mm_srli_epi16(v, 4), _mm_set1_epi8(3)));
}

// Blending, brightness and master brightness, 6 bits per channel, the same sums as in gfx2d.cpp.
void effects(Composer &c, const WideBand &l, bool has3d, bool blends, bool window, u32 *out) {
    const int mode = l.effect;
    const int updown = l.master > 0 ? 1 : l.master < 0 ? 2 : 0, factor = abs(l.master);
    alignas(16) u8 first[16] = {}, second[16] = {};
    for (int i = 0; i < 6; i++) first[i + 1] = l.first >> i & 1 ? 0xff : 0, second[i + 1] = l.second >> i & 1 ? 0xff : 0;
    const __m128i lut1 = load(first), lut2 = load(second), zero = _mm_setzero_si128();
    const __m128i spread = _mm_set1_epi32(0x01010101);
    const __m128i max6 = _mm_set1_epi16(63);
    const __m128i lo_a = _mm_setr_epi8(0, -1, 0, -1, 0, -1, 0, -1, 4, -1, 4, -1, 4, -1, 4, -1);
    const __m128i hi_a = _mm_setr_epi8(8, -1, 8, -1, 8, -1, 8, -1, 12, -1, 12, -1, 12, -1, 12, -1);
    for (int x = 0; x < c.out_w; x += 4) {
        const __m128i top = load(c.top + x), sec = load(c.sec + x);
        const __m128i ta = _mm_srli_epi32(top, 24), sa = _mm_srli_epi32(sec, 24);
        const __m128i tid = _mm_srli_epi32(ta, 5), sid = _mm_srli_epi32(sa, 5);
        const __m128i is_first = _mm_shuffle_epi8(lut1, _mm_mullo_epi32(tid, spread));
        __m128i shine = _mm_set1_epi32(-1);  // window allows effects
        if (window) shine = _mm_cmpgt_epi32(_mm_and_si128(load(c.win + x), _mm_set1_epi32(0x20)), zero);
        __m128i v = six(top), done = zero;
        if (blends) {
            const __m128i pair = _mm_shuffle_epi8(lut2, _mm_mullo_epi32(sid, spread));
            const __m128i obj = _mm_and_si128(_mm_cmpeq_epi32(tid, _mm_set1_epi32(ID_OBJ)), _mm_cmpgt_epi32(_mm_and_si128(ta, _mm_set1_epi32(SEMI)), zero));
            const __m128i is_obj = _mm_and_si128(pair, obj);
            const __m128i is_3d = has3d ? _mm_and_si128(pair, _mm_cmpeq_epi32(tid, _mm_set1_epi32(1))) : zero;
            done = _mm_or_si128(is_obj, is_3d);
            __m128i any = done;
            if (mode == 1) any = _mm_or_si128(any, _mm_and_si128(pair, _mm_and_si128(is_first, shine)));
            if (_mm_movemask_epi8(any)) {
                const __m128i alpha = _mm_and_si128(ta, _mm_set1_epi32(15)), bitmap = _mm_and_si128(is_obj, _mm_cmpgt_epi32(alpha, zero));
                __m128i ea = _mm_blendv_epi8(_mm_set1_epi32(l.eva), _mm_add_epi32(alpha, _mm_set1_epi32(1)), bitmap);
                __m128i eb = _mm_blendv_epi8(_mm_set1_epi32(l.evb), _mm_sub_epi32(_mm_set1_epi32(15), alpha), bitmap);
                const __m128i a3 = _mm_and_si128(ta, _mm_set1_epi32(31));
                // 3D: weights of 32 parts, everything else: of 16. Both as 32 parts, with their own rounding below.
                ea = _mm_blendv_epi8(ea, _mm_add_epi32(a3, _mm_set1_epi32(1)), is_3d);
                eb = _mm_blendv_epi8(eb, _mm_sub_epi32(_mm_set1_epi32(31), a3), is_3d);
                const __m128i s6 = six(sec);
                __m128i r[2];
                for (int half = 0; half < 2; half++) {
                    const __m128i pick = half ? hi_a : lo_a;
                    const __m128i a = _mm_shuffle_epi8(ea, pick), b = _mm_shuffle_epi8(eb, pick), d3 = _mm_shuffle_epi8(is_3d, half ? _mm_setr_epi8(8, 8, 8, 8, 8, 8, 8, 8, 12, 12, 12, 12, 12, 12, 12, 12) : _mm_setr_epi8(0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4));
                    const __m128i t16 = half ? _mm_unpackhi_epi8(v, zero) : _mm_unpacklo_epi8(v, zero);
                    const __m128i s16_ = half ? _mm_unpackhi_epi8(s6, zero) : _mm_unpacklo_epi8(s6, zero);
                    const __m128i sum = _mm_add_epi16(_mm_mullo_epi16(t16, a), _mm_mullo_epi16(s16_, b));
                    const __m128i flat = _mm_min_epi16(_mm_srli_epi16(_mm_add_epi16(sum, _mm_set1_epi16(8)), 4), max6);
                    const __m128i soft = _mm_srli_epi16(_mm_add_epi16(sum, _mm_set1_epi16(16)), 5);
                    r[half] = _mm_blendv_epi8(flat, soft, d3);
                }
                v = _mm_blendv_epi8(v, _mm_packus_epi16(r[0], r[1]), any);
            }
        }
        if (mode >= 2 && l.evy) {
            const __m128i on = _mm_andnot_si128(done, _mm_and_si128(is_first, shine));
            if (_mm_movemask_epi8(on)) {
                const __m128i vy = _mm_set1_epi16(l.evy);
                __m128i r[2];
                for (int half = 0; half < 2; half++) {
                    const __m128i q = half ? _mm_unpackhi_epi8(v, zero) : _mm_unpacklo_epi8(v, zero);
                    if (mode == 2) r[half] = _mm_add_epi16(q, _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(max6, q), vy), _mm_set1_epi16(8)), 4));
                    else r[half] = _mm_sub_epi16(q, _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(q, vy), _mm_set1_epi16(7)), 4));
                }
                v = _mm_blendv_epi8(v, _mm_packus_epi16(r[0], r[1]), on);
            }
        }
        if (updown == 1 || updown == 2) {
            const __m128i k = _mm_set1_epi16((s16) factor);
            __m128i r[2];
            for (int half = 0; half < 2; half++) {
                const __m128i q = half ? _mm_unpackhi_epi8(v, zero) : _mm_unpacklo_epi8(v, zero);
                if (updown == 1) r[half] = _mm_add_epi16(q, _mm_srli_epi16(_mm_mullo_epi16(_mm_sub_epi16(max6, q), k), 4));
                else r[half] = _mm_sub_epi16(q, _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(q, k), _mm_set1_epi16(15)), 4));
            }
            v = _mm_packus_epi16(r[0], r[1]);
        }
        store(out + x, _mm_or_si128(eight(v), _mm_set1_epi32((int) 0xff000000)));
    }
}

// Fills the parts of a finished line that lie outside the level
void sides(Composer &c, u32 *row, int mode) {
    if (c.clip_l <= 0 && c.clip_r >= c.out_w) return;
    for (int x = 0; x < c.clip_l; x++) {
        u32 q = 0xff000000;
        const int from = 2 * c.clip_l - 1 - x;
        if (mode == WIDE_SIDES_MIRROR && from < c.clip_r) q |= row[from] >> 2 & 0x3f3f3f;
        row[x] = q;
    }
    for (int x = c.clip_r; x < c.out_w; x++) {
        u32 q = 0xff000000;
        const int from = 2 * c.clip_r - 1 - x;
        if (mode == WIDE_SIDES_MIRROR && from >= c.clip_l) q |= row[from] >> 2 & 0x3f3f3f;
        row[x] = q;
    }
}

void compose_plain(Composer &c, const Frame &f, u32 *out, int stride, int side_mode) {
    const int s = c.scale, at = c.place.centre * s;
    c.clip_l = at, c.clip_r = at + 256 * s;
    for (int y = 0; y < LINES; y++) {
        u32 *row = out + (size_t) (y * s) * (size_t) stride;
        enlarge(c.top, 256 * s, f.plain + y * 256, 0, s);
        memcpy(row + at, c.top, (size_t) (256 * s) * 4);
        sides(c, row, side_mode);
        for (int k = 1; k < s; k++) memcpy(row + (size_t) k * (size_t) stride, row, (size_t) c.out_w * 4);
    }
}

}  // namespace

extern "C" float wide_origin(const WideView *view, int *bar_left, int *bar_right) {
    const int width = clamp(view->width, 256, WIDE_MAX_WIDTH) & ~1;
    Place p = {};
    if (g_any) p = place_now(*g_now, width, view->time, view->smooth != 0);
    else p.clip_r = width;
    if (bar_left) *bar_left = p.clip_l;
    if (bar_right) *bar_right = width - p.clip_r;
    return (float) p.origin;
}

extern "C" void wide_compose(uint32_t *out, const WideView *view) {
    if (!g_c) g_c = new Composer();
    Composer &c = *g_c;
    c.scale = clamp(view->scale, 1, WIDE_MAX_SCALE);
    c.w = clamp(view->width, 256, WIDE_MAX_WIDTH) & ~1;
    c.out_w = c.w * c.scale;
    const int stride = view->stride ? view->stride : c.out_w, s = c.scale;
    if (!g_any) {
        for (int y = 0; y < LINES * s; y++) memset(out + (size_t) y * (size_t) stride, 0, (size_t) c.out_w * 4);
        return;
    }
    const Frame &f = *g_now;
    const WideFrame &p = f.pub;
    c.t = p.flags & WIDE_CUT || view->time >= 1 ? 1 : view->time > 0 ? view->time : 0;
    c.smooth = view->smooth != 0;
    c.place = place_now(f, c.w, c.t, c.smooth);
    if (p.flags & WIDE_PLAIN) return compose_plain(c, f, out, stride, view->sides);
    c.clip_l = c.place.clip_l * s, c.clip_r = c.place.clip_r * s;

    // One offset for everything that stands in the level
    const WideCamera &cam = p.camera;
    c.level = p.flags & WIDE_LEVEL;
    c.zoom = c.level ? mix(cam.prev_zoom, cam.zoom, c.t) / ONE : 1;
    c.one = c.level && cam.zoom == ONE && cam.prev_zoom == ONE;
    c.cam_x = mix(cam.prev_x, cam.x, c.t) / ONE, c.cam_y = mix(cam.prev_y, cam.y, c.t) / ONE;
    if (!c.smooth && c.one) c.cam_x = floor(c.cam_x + 1e-9), c.cam_y = floor(c.cam_y + 1e-9);
    c.level_ox = c.one ? iround((c.cam_x - c.place.origin) * s) : 0;
    c.level_oy = c.one ? iround(c.cam_y * s) : 0;

    const bool has3d = p.layer[0].shown && p.layer[0].kind == GFX2D_BG_3D;
    if (has3d) {
        // Output position of the original picture's corner, as the level has it
        const int zero_x = c.one ? floordiv(cam.x, ONE) * s - c.level_ox : iround(c.place.origin * s);
        const int zero_y = c.one ? floordiv(cam.y, ONE) * s - c.level_oy : 0;
        const int whole = clamp(iround(c.place.origin), 0, c.w - 256);
        const int extra = imax(whole, c.w - 256 - whole);
        c.w3d = (256 + 2 * extra) * s;
        c.crop3d = (extra - whole) * s;
        const int wanted = zero_x - whole * s;
        c.pic3d.need((size_t) c.w3d * (size_t) (LINES * s));
        wide_3d(c.pic3d.p, s, extra, (float) c.t, (float) f.still_x, (float) f.still_y, wanted, zero_y);
    }

    place_for_picture(c, f, view->hud);
    for (int n = 0; n < 4; n++) c.bg_on[n] = false;
    memset(c.obj_state, 0, sizeof c.obj_state);
    c.obj_l = c.out_w, c.obj_r = 0;
    memset(c.obj.px, 0, (size_t) c.out_w * 4);
    memset(c.obj_window, 0, (size_t) c.out_w);
    c.obj_any_semi = c.obj_any_window = false;
    c.obj_found = 0;

    const u32 back = (p.backdrop & 0xffffff) | (u32) ID_BACK << 29;
    u32 *before = nullptr;
    const WideBand *band = p.band;
    for (int oy = 0; oy < LINES * s; oy++) {
        const int y = oy / s;
        while (y >= band->y1) band++;
        const WideBand &l = *band;
        u32 *row = c.line, *to = out + (size_t) oy * (size_t) stride;
        bool changed = oy % s == 0;
        for (int n = 0; n < 4; n++) {
            const WideLayer &b = p.layer[n];
            if (!(l.shown >> n & 1)) {
                c.bg_on[n] = false;
                continue;
            }
            if (b.kind == GFX2D_BG_3D) row_3d(c, f, oy);
            else bg_row(c, f, n, oy);
            changed |= c.bg_new[n];
        }
        const bool sprites = l.shown & 0x10;
        if (sprites) changed |= obj_row(c, oy);
        if (!changed && before) {
            memcpy(to, before, (size_t) c.out_w * 4);
            continue;
        }
        const bool window = window_row(c, l);
        const __m128i fill = _mm_set1_epi32((int) back);
        for (int x = 0; x < c.out_w; x += 4) store(c.top + x, fill), store(c.sec + x, _mm_setzero_si128());
        for (int prio = 3; prio >= 0; prio--) {
            for (int n = 3; n >= 0; n--)
                if (c.bg_on[n] && p.layer[n].priority == prio) push(c, c.bg[n].px, 0, c.out_w, window, 1u << n, -1);
            if (sprites && c.obj_found >> prio & 1 && c.obj_r > c.obj_l) push(c, c.obj.px, c.obj_l, c.obj_r, window, 0x10, prio);
        }
        const int mode = l.effect;
        const bool blends = l.second && (mode == 1 || (sprites && c.obj_any_semi) || c.bg_on[0]);
        if (!blends && mode < 2 && !l.master) {
            const __m128i solid = _mm_set1_epi32((int) 0xff000000);
            for (int x = 0; x < c.out_w; x += 4) store(row + x, _mm_or_si128(load(c.top + x), solid));
        } else effects(c, l, has3d && c.bg_on[0], blends, window, row);
        sides(c, row, view->sides);
        memcpy(to, row, (size_t) c.out_w * 4);
        before = to;
    }
}

#pragma clang attribute pop
