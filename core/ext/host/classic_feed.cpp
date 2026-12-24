// See classic_feed.h.
#include "classic_feed.h"
#include "gfx2d.h"
#include "gfx3d.h"
#include "wide.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;

namespace { ClassicPicture g_pic[CLASSIC_PICTURES]; u32 g_number; void touch(int n, int y, int h) { for (int s = y / CLASSIC_STRIP; s * CLASSIC_STRIP < y + h && s < CLASSIC_STRIPS; s++) g_pic[n].changed[s] = g_number; } }

static_assert(sizeof(ClassicHead) == 256 && sizeof(ClassicLayer) == 128 && sizeof(ClassicSprite) == 96 && sizeof(ClassicLine) == 32 &&
              sizeof(ClassicVertex) == 64 && sizeof(ClassicBatch) == 64, "classic_feed.h");

namespace {

// ---------------------------------------------------------------- output block
struct Block {
    u8 *p;
    size_t n, cap;
    s32 room(size_t bytes) {  // returns the offset; memory may move
        const size_t at = (n + 15) & ~(size_t) 15;
        if (at + bytes > cap) {
            cap = (at + bytes) * 3 / 2 + 65536;
            u8 *q = (u8 *) realloc(p, cap);
            if (!q) abort();
            p = q;
        }
        n = at + bytes;
        return (s32) at;
    }
} blk;
template <class T> T *at(s32 offset) { return (T *) (blk.p + offset); }
ClassicHead &head() { return *(ClassicHead *) blk.p; }

inline int floordiv(int a, int b) { int q = a / b; return q - (a % b != 0 && (a < 0) != (b < 0)); }
inline int mod(int a, int b) { return a - floordiv(a, b) * b; }
inline int up16(int a) { return (a + 15) & ~15; }

inline u32 premultiply(u32 c) {
    const u32 a = c >> 24;
    if (a == 255) return c;
    if (!a) return 0;
    const u32 rb = (c & 0xff00ff) * a + 0x800080, g = (c >> 8 & 0xff) * a + 0x80;
    return ((rb + (rb >> 8 & 0xff00ff)) >> 8 & 0xff00ff) | ((g + (g >> 8)) & 0xff00) | a << 24;
}

// ---------------------------------------------------------------- atlas: a picture keeps its place as long as it is used
struct Cell {
    u64 key;
    int x, y, w, h;      // with margin, sizes rounded up
    u32 used;            // turn of the last use
};
// 1024 lines are 4 MB, the backgrounds of a wide picture up to 2 MB. All lists of a step together have LINK_BLOB (8 MB): with
// 2048 lines the block never fitted again, and the picture stayed 4:3 until the program was closed.
enum { MAX_CELLS = 1024, MAX_ATLAS_H = 1024, FIRST_ATLAS_H = 256 };
struct Atlas {
    Cell cell[MAX_CELLS];
    int count, height;
    struct Shelf { int y, h, x; } shelf[256];
    int shelves, bottom;
    u32 turn;
    u32 *px;             // CLASSIC_ATLAS_W * MAX_ATLAS_H
    bool full;           // something found no place in this picture
} at_;

void atlas_clear() { at_.count = at_.shelves = at_.bottom = 0, at_.height = FIRST_ATLAS_H; }

int size_class(int v) {  // 8 16 24 32 48 64 96 128 192 256 ..
    int s = 8;
    while (s < v) s = s & (s - 1) ? s / 3 * 4 : s < 16 ? s * 2 : s / 2 * 3;
    return s;
}

// Finds or makes the place for a w x h picture. fresh: the pixels must be written. NULL: no room.
Cell *atlas_place(u64 key, int w, int h, bool *fresh) {
    const int W = size_class(w) + 2 * CLASSIC_MARGIN, H = size_class(h) + 2 * CLASSIC_MARGIN;
    Cell *old = nullptr;
    *fresh = false;
    for (int i = 0; i < at_.count; i++) {
        Cell &c = at_.cell[i];
        if (c.key == key) { c.used = at_.turn; return &c; }
        // the longest unused cell of this size, but not one that was on screen a moment ago
        if (c.w == W && c.h == H && at_.turn - c.used > 8 && (!old || at_.turn - c.used > at_.turn - old->used)) old = &c;
    }
    *fresh = true;
    if (!old) {
        if (at_.count == MAX_CELLS) return at_.full = true, nullptr;
        Atlas::Shelf *s = nullptr;
        for (int i = 0; i < at_.shelves && !s; i++)
            if (at_.shelf[i].h == H && at_.shelf[i].x + W <= CLASSIC_ATLAS_W) s = &at_.shelf[i];
        if (!s) {
            if (at_.shelves == 256 || at_.bottom + H > MAX_ATLAS_H || W > CLASSIC_ATLAS_W) return at_.full = true, nullptr;
            s = &at_.shelf[at_.shelves++];
            s->y = at_.bottom, s->h = H, s->x = 0, at_.bottom += H;
            while (at_.height < at_.bottom) at_.height *= 2;
        }
        old = &at_.cell[at_.count++];
        old->x = s->x, old->y = s->y, old->w = W, old->h = H;
        s->x += W;
    }
    old->key = key, old->used = at_.turn;
    touch(4, old->y, H);   // whoever asked for the place writes the picture now
    for (int y = 0; y < H; y++) memset(at_.px + (old->y + y) * CLASSIC_ATLAS_W + old->x, 0, (size_t) W * 4);
    return old;
}
u32 *cell_pixels(const Cell *c) { return at_.px + (c->y + CLASSIC_MARGIN) * CLASSIC_ATLAS_W + c->x + CLASSIC_MARGIN; }

// ---------------------------------------------------------------- backgrounds
int g_layer_w[4], g_layer_h[4], g_scene;

void put_layer(const WideFrame &f, int n, s32 out, int extra) {
    const WideLayer &b = f.layer[n];
    ClassicLayer o;
    memset(&o, 0, sizeof o);
    o.shown = b.shown, o.kind = b.kind, o.priority = b.priority, o.by_line = b.by_line, o.scroll_only = b.scroll_only;
    o.wrap = b.wrap, o.is_level = b.is_level, o.version = (s32) b.version, o.mosaic = b.mosaic, o.follow = b.follow;
    o.x = b.x, o.y = b.y, o.prev_x = b.prev_x, o.prev_y = b.prev_y, o.pic_w = b.w, o.pic_h = b.h;
    o.pa = b.pa, o.pb = b.pb, o.pc = b.pc, o.pd = b.pd;
    o.prev_pa = b.prev_pa, o.prev_pb = b.prev_pb, o.prev_pc = b.prev_pc, o.prev_pd = b.prev_pd;
    if (b.shown && b.kind != GFX2D_BG_3D && b.kind != GFX2D_BG_OFF) {
        // every picture position that may be seen at any moment between the two frames
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
        for (int t = 0; t < 2; t++) {
            const double A = (t ? b.prev_pa : b.pa) / 256.0, B = (t ? b.prev_pb : b.pb) / 256.0;
            const double C = (t ? b.prev_pc : b.pc) / 256.0, D = (t ? b.prev_pd : b.pd) / 256.0;
            double ox0 = (t ? b.prev_x : b.x) / 4096.0, ox1 = ox0, oy0 = (t ? b.prev_y : b.y) / 4096.0, oy1 = oy0;
            int far_y = 192;
            if (b.by_line) {  // line_x, line_y have the position of every line
                const wide_fx *lx = t ? b.line_prev_x : b.line_x, *ly = t ? b.line_prev_y : b.line_y;
                for (int y = 0; y < 192; y++) {
                    const double px = lx[y] / 4096.0, py = ly[y] / 4096.0;
                    if (!y || px < ox0) ox0 = px;
                    if (!y || px > ox1) ox1 = px;
                    if (!y || py < oy0) oy0 = py;
                    if (!y || py > oy1) oy1 = py;
                }
                far_y = 1;
            }
            for (int k = 0; k < 4; k++) {
                const double sx = k & 1 ? 256 + extra : -extra, sy = k & 2 ? far_y : 0;
                const double px = A * sx + B * sy, py = C * sx + D * sy;
                if (ox0 + px < x0) x0 = ox0 + px;
                if (ox1 + px > x1) x1 = ox1 + px;
                if (oy0 + py < y0) y0 = oy0 + py;
                if (oy1 + py > y1) y1 = oy1 + py;
            }
        }
        // whole blocks of 16 and a border for the filters; the size only grows, so the reader keeps its textures
        const int X0 = floordiv((int) floor(x0) - CLASSIC_MARGIN, 16) * 16, Y0 = floordiv((int) floor(y0) - CLASSIC_MARGIN, 16) * 16;
        int w = up16((int) ceil(x1) + CLASSIC_MARGIN - X0), h = up16((int) ceil(y1) + CLASSIC_MARGIN - Y0);
        if (w > 1024) w = 1024;
        if (h > 1024) h = 1024;
        const int least_w = up16(256 + 2 * extra + 2 * CLASSIC_MARGIN + 31), least_h = up16(192 + 2 * CLASSIC_MARGIN + 31);
        if (w < least_w) w = least_w;
        if (h < least_h) h = least_h;
        if (w > g_layer_w[n]) g_layer_w[n] = w;
        if (h > g_layer_h[n]) g_layer_h[n] = h;
        o.w = w = g_layer_w[n], o.h = h = g_layer_h[n], o.x0 = X0, o.y0 = Y0;
        ClassicPicture &kept = g_pic[n];
        if (!kept.px || kept.w != w || kept.h != h) {
            free((void *) kept.px);
            kept.px = (u32 *) calloc((size_t) w * h, 4), kept.w = w, kept.h = h;
            if (!kept.px) abort();
            touch(n, 0, h);
        }
        u32 *px = (u32 *) kept.px;
        static u32 now[1024];
        const int split = w - mod(X0, w);  // columns before the wrap
        for (int y = 0; y < h; y++) {
            const int line = mod(Y0 + y, h);
            u32 *row = px + (size_t) line * w;
            wide_layer_pixels(n, X0, Y0 + y, split, 1, now + w - split, w);
            if (split < w) wide_layer_pixels(n, X0 + split, Y0 + y, w - split, 1, now, w);
            if (memcmp(row, now, (size_t) w * 4)) memcpy(row, now, (size_t) w * 4), touch(n, line, 1);
        }
        if (b.by_line) {
            o.line_at = blk.room(192 * 4 * sizeof(float));
            float *l = at<float>(o.line_at);
            for (int y = 0; y < 192; y++) {
                *l++ = b.line_x[y] / 4096.0f, *l++ = b.line_y[y] / 4096.0f;
                *l++ = b.line_prev_x[y] / 4096.0f, *l++ = b.line_prev_y[y] / 4096.0f;
            }
        }
    }
    *at<ClassicLayer>(out + n * (s32) sizeof o) = o;
}

// ---------------------------------------------------------------- sprites
u64 mix_key(u64 h, u64 v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdull ^ h >> 29; }
int g_root[128];
int root(int i) { while (g_root[i] != i) i = g_root[i] = g_root[g_root[i]]; return i; }

// Two sprites are parts of one picture: same layer, same movement, whole pixels apart, and they touch.
bool together(const WideSprite &a, const WideSprite &b) {
    if ((a.flags | b.flags) & (WIDE_SPR_AFFINE | WIDE_SPR_WINDOW)) return false;
    if ((a.flags ^ b.flags) & (WIDE_SPR_SCREEN | WIDE_SPR_BLEND) || a.priority != b.priority || a.alpha != b.alpha) return false;
    if (a.x - a.prev_x != b.x - b.prev_x || a.y - a.prev_y != b.y - b.prev_y || (a.x - b.x) & 4095 || (a.y - b.y) & 4095) return false;
    const int dx = (b.x - a.x) >> 12, dy = (b.y - a.y) >> 12;
    return dx <= a.w && dx >= -b.w && dy <= a.h && dy >= -b.h;
}

int put_sprites(const WideFrame &f, s32 out) {
    int made = 0;
    static u32 px[64 * 64];
    static int order[128];   // root -> smallest list index
    const int n = f.sprite_count;
    for (int i = 0; i < n; i++) g_root[i] = i;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            if (!together(f.sprite[i], f.sprite[j])) continue;
            const int a = root(i), b = root(j);
            if (a != b) g_root[a > b ? a : b] = a > b ? b : a;
        }
    // Union size limit: rows of tiles as wide as the screen are fine
    for (int i = 0; i < n; i++) order[i] = root(i);
    for (int r = n - 1; r >= 0; r--) {  // back to front
        if (order[r] != r) continue;
        const WideSprite &a = f.sprite[r];
        int x0 = 0, y0 = 0, x1 = a.w, y1 = a.h;
        u64 key = 1;
        for (int i = r; i < n; i++) {
            if (order[i] != r) continue;
            const WideSprite &s = f.sprite[i];
            const int dx = (s.x - a.x) >> 12, dy = (s.y - a.y) >> 12;
            if (dx < x0) x0 = dx;
            if (dy < y0) y0 = dy;
            if (dx + s.w > x1) x1 = dx + s.w;
            if (dy + s.h > y1) y1 = dy + s.h;
            key = mix_key(key, s.picture), key = mix_key(key, (u64) (u32) dx << 32 | (u32) dy);
            key = mix_key(key, s.flags & (WIDE_SPR_HFLIP | WIDE_SPR_VFLIP));
        }
        const int w = x1 - x0, h = y1 - y0;
        bool fresh;
        const Cell *c = atlas_place(key, w, h, &fresh);
        if (!c) continue;
        if (fresh) {
            u32 *to = cell_pixels(c);
            for (int i = n - 1; i >= r; i--) {  // back to front inside the picture, too
                if (order[i] != r) continue;
                const WideSprite &s = f.sprite[i];
                wide_sprite_pixels(i, px, 64);
                const int dx = ((s.x - a.x) >> 12) - x0, dy = ((s.y - a.y) >> 12) - y0;
                const bool affine = s.flags & WIDE_SPR_AFFINE;  // mirroring is in the matrix then
                for (int y = 0; y < s.h; y++) {
                    const u32 *from = px + (!affine && s.flags & WIDE_SPR_VFLIP ? s.h - 1 - y : y) * 64;
                    u32 *row = to + (dy + y) * CLASSIC_ATLAS_W + dx;
                    for (int x = 0; x < s.w; x++) {
                        const u32 p = from[!affine && s.flags & WIDE_SPR_HFLIP ? s.w - 1 - x : x];
                        if (p >> 24) row[x] = p | 0xff000000;
                    }
                }
            }
        }
        ClassicSprite o;
        memset(&o, 0, sizeof o);
        const bool affine = a.flags & WIDE_SPR_AFFINE;
        o.ax = c->x + CLASSIC_MARGIN, o.ay = c->y + CLASSIC_MARGIN, o.w = w, o.h = h;
        o.x = a.x + x0 * 4096, o.y = a.y + y0 * 4096, o.prev_x = a.prev_x + x0 * 4096, o.prev_y = a.prev_y + y0 * 4096;
        o.box_w = affine ? a.box_w : w, o.box_h = affine ? a.box_h : h, o.priority = a.priority;
        o.flags = (a.flags & WIDE_SPR_SCREEN ? CLASSIC_SPR_SCREEN : 0) | (affine ? CLASSIC_SPR_AFFINE : 0) |
                  (a.flags & WIDE_SPR_BLEND ? CLASSIC_SPR_BLEND : 0) | (a.flags & WIDE_SPR_WINDOW ? CLASSIC_SPR_WINDOW : 0);
        o.pa = affine ? a.pa / 256.0f : 1, o.pb = affine ? a.pb / 256.0f : 0, o.pc = affine ? a.pc / 256.0f : 0, o.pd = affine ? a.pd / 256.0f : 1;
        o.prev_pa = affine ? a.prev_pa / 256.0f : 1, o.prev_pb = affine ? a.prev_pb / 256.0f : 0;
        o.prev_pc = affine ? a.prev_pc / 256.0f : 0, o.prev_pd = affine ? a.prev_pd / 256.0f : 1;
        o.alpha = a.alpha ? (a.alpha + 1) / 16.0f : 1, o.object = a.object;
        at<ClassicSprite>(out)[made++] = o;
    }
    return made;
}

// ---------------------------------------------------------------- 3D
int wrap_texel(int v, int size, int how) {
    if (how == GFX3D_CLAMP) return v < 0 ? 0 : v >= size ? size - 1 : v;
    if (how == GFX3D_REPEAT) return v & (size - 1);
    v &= 2 * size - 1;
    return v >= size ? 2 * size - 1 - v : v;
}

// Nothing lies beyond an edge of a cut-out picture that is mostly empty there. Edges that are mostly filled go on, since
// another piece usually follows (bricks, ground).
bool empty_edge(const gfx3d_texture &t, int side) {  // 0 left, 1 right, 2 top, 3 bottom
    const int n = side < 2 ? t.h : t.w;
    int filled = 0;
    for (int i = 0; i < n; i++) filled += t.pixels[side == 0 ? i * t.w : side == 1 ? i * t.w + t.w - 1 : side == 2 ? i : (t.h - 1) * t.w + i] >> 24 != 0;
    return filled * 2 < n;
}

const Cell *put_texture(const gfx3d_texture &t, int ws, int wt) {
    bool fresh;
    const Cell *c = atlas_place(mix_key(mix_key(3, t.key), (u64) (ws * 4 + wt)), t.w, t.h, &fresh);
    if (!c || !fresh) return c;
    u32 *to = cell_pixels(c);
    const int m = CLASSIC_MARGIN;
    for (int y = -m; y < t.h + m; y++) {
        const uint32_t *from = t.pixels + wrap_texel(y, t.h, wt) * t.w;
        u32 *row = to + y * CLASSIC_ATLAS_W;
        for (int x = -m; x < t.w + m; x++) row[x] = premultiply(from[wrap_texel(x, t.w, ws)]);
    }
    if (t.alpha) {
        const bool none[4] = {ws == GFX3D_CLAMP && empty_edge(t, 0), ws == GFX3D_CLAMP && empty_edge(t, 1),
                              wt == GFX3D_CLAMP && empty_edge(t, 2), wt == GFX3D_CLAMP && empty_edge(t, 3)};
        for (int y = -m; y < t.h + m; y++)
            for (int x = -m; x < t.w + m; x++)
                if ((x < 0 && none[0]) || (x >= t.w && none[1]) || (y < 0 && none[2]) || (y >= t.h && none[3])) to[y * CLASSIC_ATLAS_W + x] = 0;
    }
    return c;
}

void put_3d(void) {
    const gfx3d_list *l = gfx3d_draw_list();
    if (!l) return;
    const s32 vat = blk.room((size_t) l->vertex_count * sizeof(ClassicVertex));
    ClassicVertex *v = at<ClassicVertex>(vat);
    for (int i = 0; i < l->vertex_count; i++) {
        const gfx3d_vertex &a = l->vertex[i];
        ClassicVertex &o = v[i];
        memcpy(o.clip, a.clip, 32);
        o.uv[0] = a.uv[0], o.uv[1] = a.uv[1], o.prev_uv[0] = a.prev_uv[0], o.prev_uv[1] = a.prev_uv[1];
        o.color = a.color | 0xff000000, o.prev_color = a.prev_color | 0xff000000;
        for (int k = 0; k < 4; k++) o.uv_rect[k] = (uint16_t) (a.uv_rect[k] < 0 ? 0 : a.uv_rect[k] > 1024 ? 1024 : a.uv_rect[k]);
    }
    const s32 iat = blk.room((size_t) l->index_count * 4);
    memcpy(blk.p + iat, l->index, (size_t) l->index_count * 4);
    const s32 bat = blk.room((size_t) l->batch_count * sizeof(ClassicBatch));
    for (int i = 0; i < l->batch_count; i++) {
        const gfx3d_batch &b = l->batch[i];
        ClassicBatch o;
        memset(&o, 0, sizeof o);
        o.first_index = b.first_index, o.index_count = b.index_count, o.mode = b.mode, o.alpha = b.alpha, o.id = b.id;
        o.wrap_s = b.wrap_s, o.wrap_t = b.wrap_t, o.object = b.object;
        // On a DS a see-through pixel is only fogged when what lies behind it is, too: here the empty background
        const bool fog_here = b.fog && (i < l->first_soft || l->clear_fog);
        o.flags = (b.kind == GFX3D_CUTOUT ? CLASSIC_B_CUTOUT : 0) | (fog_here ? CLASSIC_B_FOG : 0) | (b.depth_equal ? CLASSIC_B_EQUAL : 0) |
                  (b.depth_write ? CLASSIC_B_DEPTH_WRITE : 0) | (b.rect ? CLASSIC_B_RECT : 0) | (b.pixel_exact ? CLASSIC_B_EXACT : 0) |
                  (b.flat ? CLASSIC_B_FLAT : 0) | (b.clipped ? CLASSIC_B_CLIPPED : 0) | (b.wire ? CLASSIC_B_WIRE : 0) |
                  (b.kind >= GFX3D_SHADOW_MASK ? CLASSIC_B_SHADOW : 0);
        o.clip_xy = (b.clip_rect[0] & 0xffff) | b.clip_rect[1] << 16, o.clip_wh = (b.clip_rect[2] & 0xffff) | b.clip_rect[3] << 16;
        if (b.texture >= 0) {
            const gfx3d_texture &t = l->texture[b.texture];
            // Many pictures are set to repeat but are shown exactly once. Then nothing of the far edge may shine in at the
            // near one, which the DS never does because it does not filter.
            float low[2] = {1e9f, 1e9f}, high[2] = {-1e9f, -1e9f};
            for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++)
                for (int c = 0; c < 2; c++) {
                    const float now = l->vertex[k].uv[c], old = l->vertex[k].prev_uv[c];
                    low[c] = fminf(low[c], fminf(now, old)), high[c] = fmaxf(high[c], fmaxf(now, old));
                }
            if (low[0] > -0.6f && high[0] < t.w + 0.6f) o.wrap_s = GFX3D_CLAMP;
            if (low[1] > -0.6f && high[1] < t.h + 0.6f) o.wrap_t = GFX3D_CLAMP;
            if (const Cell *c = put_texture(t, o.wrap_s, o.wrap_t)) o.ax = c->x + CLASSIC_MARGIN, o.ay = c->y + CLASSIC_MARGIN, o.tw = t.w, o.th = t.h;
        }
        at<ClassicBatch>(bat)[i] = o;
    }
    const s32 fat = blk.room(41 * 4);
    float *fog = at<float>(fat);
    memcpy(fog, l->fog.table, 33 * 4), memcpy(fog + 33, l->fog.color, 16);
    fog[37] = l->fog.start, fog[38] = l->fog.width, fog[39] = l->fog.alpha_only, fog[40] = l->camera_count ? l->camera[0].depth_is_w : 0;
    const s32 tat = blk.room(32 * 4);
    memcpy(blk.p + tat, l->toon, 32 * 4);
    ClassicHead &h = head();
    h.vertex_count = l->vertex_count, h.vertex_at = vat, h.index_count = l->index_count, h.index_at = iat;
    h.batch_count = l->batch_count, h.batch_at = bat, h.first_soft = l->first_soft, h.fog_at = l->fog.on ? fat : 0, h.toon_at = tat;
    h.blend_on = l->blend_on, h.alpha_ref = l->alpha_ref, h.clear_image = l->clear_image, h.tex_count = l->texture_count;
    memcpy(h.clear, l->clear_color, 16);
}

}  // namespace

extern "C" const ClassicPicture *classic_picture(int n) { return &g_pic[n]; }
extern "C" void classic_picture_again(int n, int line, int lines) { g_number++, touch(n, line, lines), g_number--; }
extern "C" void classic_feed_number(uint32_t number) { g_number = number; }
extern "C" void classic_feed_reset(void) {
    atlas_clear();
    if (at_.px) at_.height = FIRST_ATLAS_H;
    memset(g_layer_w, 0, sizeof g_layer_w), memset(g_layer_h, 0, sizeof g_layer_h);
}

static const void *make_block(int extra, uint32_t *size) {
    const WideFrame *f = wide_frame();
    if (!f) return *size = 0, nullptr;
    if (!at_.px) {
        at_.px = (u32 *) calloc((size_t) CLASSIC_ATLAS_W * MAX_ATLAS_H, 4);
        if (!at_.px) return *size = 0, nullptr;
        at_.height = FIRST_ATLAS_H;
    }
    if (f->scene != g_scene) memset(g_layer_w, 0, sizeof g_layer_w), memset(g_layer_h, 0, sizeof g_layer_h), g_scene = f->scene;
    if (extra < 0) extra = 0;
    if (extra > WIDE_MAX_EXTRA) extra = WIDE_MAX_EXTRA;
    at_.turn++;
    at_.full = false;
    blk.n = 0;
    blk.room(sizeof(ClassicHead));
    memset(&head(), 0, sizeof(ClassicHead));
    const s32 layers = blk.room(4 * sizeof(ClassicLayer));
    memset(blk.p + layers, 0, 4 * sizeof(ClassicLayer));
    const s32 lines = blk.room(192 * sizeof(ClassicLine));
    memset(blk.p + lines, 0, 192 * sizeof(ClassicLine));
    for (int i = 0; i < f->band_count; i++) {
        const WideBand &b = f->band[i];
        ClassicLine o;
        o.shown_windows = b.shown | (u32) b.windows << 8;
        o.allowed = b.in0 | (u32) b.in1 << 8 | (u32) b.objwin << 16 | (u32) b.out << 24;
        for (int k = 0; k < 4; k++) o.win[k] = (u32) (b.win[k / 2][k % 2 * 2] & 0xffff) | (u32) b.win[k / 2][k % 2 * 2 + 1] << 16;
        o.targets = b.effect | (u32) b.first << 8 | (u32) b.second << 16;
        o.weights = b.eva | (u32) b.evb << 8 | (u32) b.evy << 16 | (u32) (b.master + 16) << 24;
        for (int y = b.y0; y < b.y1 && y < 192; y++) at<ClassicLine>(lines)[y] = o;
    }
    for (int n = 0; n < 4; n++) put_layer(*f, n, layers, extra);
    const s32 sprites = blk.room((size_t) (f->sprite_count + 1) * sizeof(ClassicSprite));
    const int made = put_sprites(*f, sprites);
    if (f->layer[0].shown && f->layer[0].kind == GFX2D_BG_3D && !(f->flags & WIDE_PLAIN)) put_3d();
    if (g_pic[4].h != at_.height) touch(4, 0, at_.height);
    g_pic[4].px = at_.px, g_pic[4].w = CLASSIC_ATLAS_W, g_pic[4].h = at_.height;
    ClassicHead &h = head();
    h.magic = CLASSIC_MAGIC, h.version = CLASSIC_VERSION, h.bytes = (u32) blk.n, h.flags = f->flags;
    h.backdrop = f->backdrop, h.extra = extra, h.turn = f->turn, h.still = (u32) wide_is_still();
    h.layer_at = layers, h.sprite_count = made, h.sprite_at = sprites, h.line_at = lines;
    h.atlas_w = CLASSIC_ATLAS_W, h.atlas_h = at_.height;
    h.cam_x = f->camera.x, h.cam_y = f->camera.y, h.prev_cam_x = f->camera.prev_x, h.prev_cam_y = f->camera.prev_y;
    h.zoom = f->camera.zoom, h.prev_zoom = f->camera.prev_zoom;
    h.room_left = h.prev_room_left = f->camera.room_left, h.room_right = h.prev_room_right = f->camera.room_right;
    h.free_left = f->camera.free_left, h.free_right = f->camera.free_right;
    h.prev_free_left = f->camera.prev_free_left, h.prev_free_right = f->camera.prev_free_right;
    h.cover = f->wipe.active && f->wipe.mode == 2;
    *size = (u32) blk.n;
    return blk.p;
}

extern "C" const void *classic_feed(int extra, uint32_t *size) {
    const void *block = make_block(extra, size);
    if (!block || !at_.full) return block;
    // Full of old pictures: start over with those of this moment
    atlas_clear();
    return make_block(extra, size);
}
