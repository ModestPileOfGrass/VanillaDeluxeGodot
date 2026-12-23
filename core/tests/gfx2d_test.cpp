// Command line test for core/hw/gfx2d.cpp.
//
//   gfx2d_test self                 cases computed by hand, then random setups against the slow renderer below
//   gfx2d_test fuzz COUNT [SEED]    more random setups
//   gfx2d_test fixture DIR...       hardware snapshots with reference pictures (-o DIR writes pictures of differences)
//   gfx2d_test bench DIR...         time per frame for both engines
//   gfx2d_test rows DIR             lines that differ
//   gfx2d_test pixel DIR E X Y      what each layer has at one pixel
//
// The slow renderer follows the GBATEK rules one pixel at a time and shares no code with gfx2d.cpp.
#include "../hw/hw.h"
#include "../hw/gfx2d.h"
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

extern "C" {
uint8_t hw_io[0x2000];
uint8_t hw_pal[0x800];
uint8_t hw_vram[0x8a4000];
uint8_t hw_oam[0x800];
}

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;
typedef int32_t s32;

static u16 get16(const u8 *p) { return (u16) (p[0] | p[1] << 8); }
static u32 get32(const u8 *p) { return get16(p) | (u32) get16(p + 2) << 16; }
static void put16(u8 *p, u32 v) { p[0] = (u8) v, p[1] = (u8) (v >> 8); }
static void put32(u8 *p, u32 v) { put16(p, v), put16(p + 2, v >> 16); }
static void io16(u32 a, u32 v) { put16(hw_io + a, v); }
static void io32(u32 a, u32 v) { put32(hw_io + a, v); }

static u32 seed = 1;
static u32 rnd() { return seed = seed * 1664525u + 1013904223u, seed ^ seed >> 15; }
static u32 rnd(u32 n) { return (rnd() >> 4) % n; }

static uint32_t picture[2][192][256], wanted[2][192][256], line3d[192][256];
static bool use3d;
static int failures;

// ---------------------------------------------------------------- slow renderer
struct Ref {
    // comparator state
    bool wv[2][2], wh[2][2];
    s32 ax[2][2], ay[2][2], bx[2][2], by[2][2];  // running position, and at the start of the mosaic block
    u32 seen[2][4];
    bool step[2][2];
    int age[2][5];  // lines since the layer was switched on
    int mosBg[2], mosObj[2], limBg[2], limObj[2];
} ref;

static bool bank(int i, int mst, int *ofs) {
    static const int at[9] = {0, 1, 2, 3, 4, 5, 6, 8, 9};
    u8 c = hw_io[0x240 + at[i]];
    int m = c & (i < 2 || i > 6 ? 3 : 7);
    *ofs = c >> 3 & 3;
    return c & 0x80 && m == mst;
}
static bool within(u32 a, u32 start, u32 size) { return a >= start && a < start + size; }
static u8 bgByte(int e, u32 a) {
    int o;
    a &= e ? 0x1ffff : 0x7ffff;
    bool ok = false;
    if (!e) {
        for (int i = 0; i < 4; i++) ok |= bank(i, 1, &o) && within(a, o * 0x20000, 0x20000);
        ok |= bank(4, 1, &o) && within(a, 0, 0x10000);
        for (int i = 5; i < 7; i++) ok |= bank(i, 1, &o) && within(a & ~0x8000u, (o & 1) * 0x4000 + (o >> 1) * 0x10000, 0x4000);
    } else {
        ok |= bank(2, 4, &o);
        ok |= bank(7, 1, &o) && (a & 0x8000) == 0;
        ok |= bank(8, 1, &o) && (a & 0x8000) != 0;
    }
    return ok ? hw_vram[(e ? 0x200000 : 0) + a] : 0;
}
static u8 objByte(int e, u32 a) {
    int o;
    a &= e ? 0x1ffff : 0x3ffff;
    bool ok = false;
    if (!e) {
        for (int i = 0; i < 2; i++) ok |= bank(i, 2, &o) && within(a, (o & 1) * 0x20000, 0x20000);
        ok |= bank(4, 2, &o) && within(a, 0, 0x10000);
        for (int i = 5; i < 7; i++) ok |= bank(i, 2, &o) && within(a & ~0x8000u, (o & 1) * 0x4000 + (o >> 1) * 0x10000, 0x4000);
    } else ok = bank(3, 4, &o) || bank(8, 2, &o);
    return ok ? hw_vram[(e ? 0x600000 : 0x400000) + a] : 0;
}
static u16 bgHalf(int e, u32 a) { return (u16) (bgByte(e, a) | bgByte(e, a + 1) << 8); }
static u16 bgExt(int e, int slot, int i) {
    int o;
    u32 a = slot * 0x2000 + i * 2;
    if (e) return bank(7, 2, &o) ? get16(hw_vram + 0x898000 + a) : 0;
    for (int f = 6; f >= 5; f--)
        if (bank(f, 4, &o) && slot / 2 == (o & 1)) return get16(hw_vram + (f == 5 ? 0x890000 : 0x894000) + a % 0x4000);
    return bank(4, 4, &o) ? get16(hw_vram + 0x880000 + a) : 0;
}
static u16 objExt(int e, int i) {
    int o;
    if (e) return bank(8, 3, &o) ? get16(hw_vram + 0x8a0000 + i * 2) : 0;
    if (bank(6, 5, &o)) return get16(hw_vram + 0x894000 + i * 2);
    return bank(5, 5, &o) ? get16(hw_vram + 0x890000 + i * 2) : 0;
}
static u16 stdPal(int e, int obj, int i) { return get16(hw_pal + e * 0x400 + obj * 0x200 + i * 2); }

struct Px {
    bool on;
    int r, g, b;     // 6 bit
    int layer;       // 0..3 BG, 4 OBJ, 5 backdrop
    int prio;
    bool semi, bmp, is3d;
    int alpha;
};
static Px px15(int c, int layer, int prio) {
    Px p = {};
    p.on = true, p.r = (c & 31) * 2, p.g = (c >> 5 & 31) * 2 + (c >> 15 & 1), p.b = (c >> 10 & 31) * 2, p.layer = layer, p.prio = prio;
    return p;
}

static Px refBg(int e, int n, int x, int y) {
    const u8 *io = hw_io + e * 0x1000;
    u32 disp = get32(io);
    u16 cnt = get16(io + 8 + n * 2), mos = get16(io + 0x4c);
    int mode = disp & 7, prio = cnt & 3, size = cnt >> 14;
    Px none = {};
    if (ref.age[e][n] < 3) return none;
    if (n == 0 && !e && disp & 8) {
        int sx = (x + get16(io + 0x10)) & 511;
        if (!use3d || sx > 255) return none;
        u32 c = line3d[y][sx];
        if (!(c >> 24)) return none;
        Px p = {};
        p.on = true, p.r = (c & 255) / 4, p.g = (c >> 8 & 255) / 4, p.b = (c >> 16 & 255) / 4, p.layer = 0, p.prio = prio;
        p.is3d = true, p.alpha = (c >> 24) / 8;
        return p;
    }
    // T text, A affine, E extended, L large bitmap. One letter per BG mode
    static const char kinds[4][9] = {"TTTTTT--", "TTTTTT--", "TTATAEL-", "TAAEEE--"};
    char kind = kinds[n][mode];
    if (kind == '-' || (kind == 'L' && e)) return none;
    u32 mapb = e ? 0 : (disp >> 27 & 7) << 16, chrb = e ? 0 : (disp >> 24 & 7) << 16;
    u32 map = mapb + (cnt >> 8 & 31) * 2048, chr = chrb + (cnt >> 2 & 15) * 16384;
    bool ext = disp >> 30 & 1;
    if (cnt & 0x40) x -= x % ((mos & 15) + 1);
    int my = cnt & 0x40 ? ref.mosBg[e] : 0;
    if (kind == 'T') {
        int w = size & 1 ? 512 : 256, h = size & 2 ? 512 : 256;
        int px = (x + get16(io + 0x10 + n * 4)) & (w - 1), py = (y - my + get16(io + 0x12 + n * 4)) & (h - 1);
        int block = (px >> 8) + (py >> 8) * (w == 512 ? 2 : 1);
        u16 t = bgHalf(e, map + block * 2048 + ((py & 255) / 8 * 32 + (px & 255) / 8) * 2);
        int tx = px & 7, ty = py & 7;
        if (t & 0x400) tx = 7 - tx;
        if (t & 0x800) ty = 7 - ty;
        if (cnt & 0x80) {
            int c = bgByte(e, chr + (t & 1023) * 64 + ty * 8 + tx);
            if (!c) return none;
            return px15(ext ? bgExt(e, n < 2 && cnt & 0x2000 ? n + 2 : n, (t >> 12) * 256 + c) : stdPal(e, 0, c), n, prio);
        }
        int c = bgByte(e, chr + (t & 1023) * 32 + ty * 4 + tx / 2) >> (tx & 1) * 4 & 15;
        return c ? px15(stdPal(e, 0, (t >> 12) * 16 + c), n, prio) : none;
    }
    const u8 *m = io + n * 16;
    s32 rx = (cnt & 0x40 ? ref.bx[e][n - 2] : ref.ax[e][n - 2]) + (s16) get16(m) * x;
    s32 ry = (cnt & 0x40 ? ref.by[e][n - 2] : ref.ay[e][n - 2]) + (s16) get16(m + 4) * x;
    int px = rx >> 8, py = ry >> 8, w, h;
    int sub = kind == 'E' ? (cnt & 0x80 ? (cnt & 4 ? 'D' : 'B') : 'M') : kind;
    if (sub == 'A' || sub == 'M') w = h = 128 << size;
    else if (sub == 'L') w = size & 1 ? 1024 : 512, h = size & 1 ? 512 : 1024;
    else w = size == 0 ? 128 : size == 1 ? 256 : 512, h = size == 0 ? 128 : size == 3 ? 512 : 256;
    if (cnt & 0x2000) px &= w - 1, py &= h - 1;
    if (px < 0 || py < 0 || px >= w || py >= h) return none;
    int c;
    switch (sub) {
        case 'A':
            c = bgByte(e, chr + bgByte(e, map + py / 8 * (w / 8) + px / 8) * 64 + (py & 7) * 8 + (px & 7));
            return c ? px15(stdPal(e, 0, c), n, prio) : none;
        case 'M': {
            u16 t = bgHalf(e, map + (py / 8 * (w / 8) + px / 8) * 2);
            int tx = t & 0x400 ? 7 - (px & 7) : px & 7, ty = t & 0x800 ? 7 - (py & 7) : py & 7;
            c = bgByte(e, chr + (t & 1023) * 64 + ty * 8 + tx);
            return c ? px15(ext ? bgExt(e, n, (t >> 12) * 256 + c) : stdPal(e, 0, c), n, prio) : none;
        }
        case 'D':
            c = bgHalf(e, (cnt >> 8 & 31) * 16384 + (py * w + px) * 2);
            return c & 0x8000 ? px15(c & 0x7fff, n, prio) : none;
        default:
            c = bgByte(e, (sub == 'L' ? 0 : (cnt >> 8 & 31) * 16384) + py * w + px);
            return c ? px15(stdPal(e, 0, c), n, prio) : none;
    }
}

// Front sprite pixel, whether the sprite window covers this pixel, and whether the pixel takes part in the mosaic.
static Px refObjPlain(int e, int x, int y, bool *inWindow, bool *mosaic) {
    const u8 *io = hw_io + e * 0x1000, *oam = hw_oam + e * 1024;
    u32 disp = get32(io);
    Px best = {};
    int rear = -1;
    *inWindow = *mosaic = false;
    if (ref.age[e][4] < 3) return best;
    for (int i = 0; i < 128; i++) {
        u16 a0 = get16(oam + i * 8), a1 = get16(oam + i * 8 + 2), a2 = get16(oam + i * 8 + 4);
        bool aff = a0 >> 8 & 1, b9 = a0 >> 9 & 1;
        if (!aff && b9) continue;
        int shape = a0 >> 14, size = a1 >> 14, mode = a0 >> 10 & 3, w = 8, h = 8;
        if (shape == 0) w = h = 8 << size;
        static const int longer[4] = {16, 32, 32, 64}, shorter[4] = {8, 8, 16, 32};
        if (shape == 1) w = longer[size], h = shorter[size];
        if (shape == 2) h = longer[size], w = shorter[size];
        int bw = aff && b9 ? w * 2 : w, bh = aff && b9 ? h * 2 : h;
        int ox = a1 & 511, oy = a0 & 255;
        if (ox > 255) ox -= 512;
        int lx = x - ox, ly = (y - oy) & 255;
        if (lx < 0 || lx >= bw || ly >= bh) continue;
        if (a0 & 0x1000) {
            ly -= ref.mosObj[e];
            if (ly < 0) ly = 0;
        }
        int px, py;
        if (aff) {
            const u8 *m = oam + (a1 >> 9 & 31) * 32 + 6;
            int dx = lx - bw / 2, dy = ly - bh / 2;
            px = ((s16) get16(m) * dx + (s16) get16(m + 8) * dy + w * 128) >> 8;
            py = ((s16) get16(m + 16) * dx + (s16) get16(m + 24) * dy + h * 128) >> 8;
            if (px < 0 || py < 0 || px >= w || py >= h) continue;
        } else {
            px = a1 & 0x1000 ? w - 1 - lx : lx;
            py = a1 & 0x2000 ? h - 1 - ly : ly;
        }
        int tile = a2 & 1023, pal = a2 >> 12, prio = a2 >> 10 & 3, col;
        // Where no sprite has an opaque pixel, the rearmost one decides about the mosaic
        if (mode != 2 && !(mode == 3 && (!pal || (disp & 0x60) == 0x60)) && !best.on && prio * 128 + i > rear) rear = prio * 128 + i, *mosaic = a0 & 0x1000;
        if (mode == 3) {
            if (!pal || (disp & 0x60) == 0x60) continue;
            u32 a;
            if (disp & 0x40) a = tile * (!e && disp >> 22 & 1 ? 256 : 128) + (py * w + px) * 2;
            else if (disp & 0x20) a = (tile & 31) * 16 + (tile & ~31) * 128 + py * 512 + px * 2;
            else a = (tile & 15) * 16 + (tile & ~15) * 128 + py * 256 + px * 2;
            col = objByte(e, a) | objByte(e, a + 1) << 8;
            if (!(col & 0x8000)) continue;
            col &= 0x7fff;
        } else {
            bool big = a0 & 0x2000;
            int unit = big ? 64 : 32;
            u32 a;
            if (disp & 0x10) a = tile * (32 << (disp >> 20 & 3)) + (py / 8 * (w / 8) + px / 8) * unit;
            else a = (big ? tile & ~1 : tile) * 32 + py / 8 * 1024 + px / 8 * unit;
            int c = big ? objByte(e, a + (py & 7) * 8 + (px & 7)) : objByte(e, a + (py & 7) * 4 + (px & 7) / 2) >> (px & 1) * 4 & 15;
            if (!c) continue;
            if (mode == 2) {
                if (disp & 0x8000) *inWindow = true;
                continue;
            }
            col = big ? (disp >> 31 ? objExt(e, pal * 256 + c) : stdPal(e, 1, c)) : stdPal(e, 1, pal * 16 + c);
        }
        if (best.on && best.prio <= prio) continue;
        best = px15(col, 4, prio);
        best.semi = mode == 1 || mode == 3, best.bmp = mode == 3, best.alpha = pal;
        *mosaic = a0 & 0x1000;
    }
    return best;
}
static Px refObj(int e, int x, int y, bool *inWindow) {
    int size = (hw_io[e * 0x1000 + 0x4d] & 15) + 1;
    bool here, left, unused;
    Px p = refObjPlain(e, x, y, inWindow, &here);
    while (here && x % size) {
        Px q = refObjPlain(e, x - 1, y, &unused, &left);
        if (!left) break;
        p = q, x--;
    }
    return p;
}

static u32 to8(int r, int g, int b) {
    return 0xff000000u | (u32) (b << 2 | b >> 4) << 16 | (u32) (g << 2 | g >> 4) << 8 | (u32) (r << 2 | r >> 4);
}
static int least(int a, int b) { return a < b ? a : b; }

static void refVertical(int e, int line) {
    const u8 *io = hw_io + e * 0x1000;
    for (int w = 0; w < 2; w++) {
        if ((line & 255) == io[0x44 + w * 2]) ref.wv[e][w] = false;
        else if ((line & 255) == io[0x45 + w * 2]) ref.wv[e][w] = true;
    }
}
static void refLatch(int e, bool all) {
    const u8 *io = hw_io + e * 0x1000;
    if (all) ref.step[e][0] = ref.step[e][1] = false;
    for (int k = 0; k < 4; k++) {
        u32 v = get32(io + 0x28 + (k >> 1) * 16 + (k & 1) * 4);
        if (!all && v == ref.seen[e][k]) continue;
        ref.seen[e][k] = v;
        s32 s = v & 0x8000000 ? (s32) (v | 0xf0000000) : (s32) (v & 0xfffffff);
        if (k & 1) ref.ay[e][k >> 1] = s;
        else ref.ax[e][k >> 1] = s;
    }
    for (int k = 0; k < 2; k++) {
        if (!ref.step[e][k]) continue;
        ref.ax[e][k] += (s16) get16(io + 0x22 + k * 16), ref.ay[e][k] += (s16) get16(io + 0x26 + k * 16);
        ref.step[e][k] = false;
    }
}
static void refBegin() {
    for (int e = 0; e < 2; e++) {
        for (int n = 0; n < 5; n++) ref.age[e][n] = hw_io[e * 0x1000 + 1] >> n & 1 ? 9 : 0;
        for (int l = 193; l < 263; l++) refVertical(e, l);
        refLatch(e, true);
    }
}
static void refEnd() { refVertical(0, 192), refVertical(1, 192); }
static void refLine(int e, int y, u32 *out) {
    const u8 *io = hw_io + e * 0x1000;
    u32 disp = get32(io);
    u16 bld = get16(io + 0x50), mos = get16(io + 0x4c), mb = get16(io + 0x6c);
    int eva = least(io[0x52] & 31, 16), evb = least(io[0x53] & 31, 16), evy = least(io[0x54] & 31, 16);
    refVertical(e, y);
    refLatch(e, false);
    for (int n = 0; n < 5; n++) ref.age[e][n] = disp >> (8 + n) & 1 ? ref.age[e][n] + 1 : 0;
    if (y == 0 || ref.mosBg[e] >= ref.limBg[e]) ref.mosBg[e] = 0, ref.limBg[e] = mos >> 4 & 15;
    else ref.mosBg[e]++;
    if (y == 0 || ref.mosObj[e] >= ref.limObj[e]) ref.mosObj[e] = 0, ref.limObj[e] = mos >> 12;
    else ref.mosObj[e]++;
    for (int k = 0; k < 2 && !ref.mosBg[e]; k++) ref.bx[e][k] = ref.ax[e][k], ref.by[e][k] = ref.ay[e][k];
    bool wh[2] = {ref.wh[e][0], ref.wh[e][1]};
    int f = least(mb & 31, 16);
    for (int x = 0; x < 256; x++) {
        for (int w = 0; w < 2; w++) {
            if (x == io[0x40 + w * 2]) wh[w] = false;
            else if (x == io[0x41 + w * 2]) wh[w] = true;
        }
        int c[3] = {63, 63, 63};
        int shown = disp >> 16 & (e ? 1 : 3);
        bool off = !shown || (e && !(hw_io[0x305] & 2));
        if (!off && shown == 2) {
            int b = disp >> 18 & 3, o;
            u16 v = bank(b, 0, &o) ? get16(hw_vram + 0x800000 + b * 0x20000 + (y * 256 + x) * 2) : 0;
            c[0] = (v & 31) * 2, c[1] = (v >> 5 & 31) * 2, c[2] = (v >> 10 & 31) * 2;
        } else if (!off && !(disp & 0x80)) {
            bool ow;
            Px obj = refObj(e, x, y, &ow);
            int mask = 0x3f;
            if (disp >> 13 & 7) {
                mask = io[0x4a];
                if (disp & 0x8000 && ow) mask = io[0x4b];
                if (disp & 0x4000 && wh[1] && ref.wv[e][1]) mask = io[0x49];
                if (disp & 0x2000 && wh[0] && ref.wv[e][0]) mask = io[0x48];
            }
            Px a = px15(stdPal(e, 0, 0), 5, 4), b = {};
            for (int p = 3; p >= 0; p--) {
                for (int n = 3; n >= 0; n--) {
                    if ((get16(io + 8 + n * 2) & 3) != p || !(mask >> n & 1)) continue;
                    Px v = refBg(e, n, x, y);
                    if (v.on) b = a, a = v;
                }
                if (obj.on && obj.prio == p && mask & 0x10) b = a, a = obj;
            }
            bool second = b.on && bld >> (8 + b.layer) & 1, first = bld >> a.layer & 1 && mask & 0x20;
            int va[3] = {a.r, a.g, a.b}, vb[3] = {b.r, b.g, b.b}, mode = bld >> 6 & 3;
            for (int k = 0; k < 3; k++) {
                int v = va[k];
                if (a.semi && second) v = least(63, (v * (a.bmp ? a.alpha + 1 : eva) + vb[k] * (a.bmp ? 15 - a.alpha : evb) + 8) / 16);
                else if (a.is3d && second) v = (v * (a.alpha + 1) + vb[k] * (31 - a.alpha) + 16) / 32;
                else if (first && mode == 1 && second) v = least(63, (v * eva + vb[k] * evb + 8) / 16);
                else if (first && mode == 2) v += ((63 - v) * evy + 8) / 16;
                else if (first && mode == 3) v -= (v * evy + 7) / 16;
                c[k] = v;
            }
        }
        for (int k = 0; k < 3 && !off; k++) {
            if (mb >> 14 == 1) c[k] += (63 - c[k]) * f / 16;
            if (mb >> 14 == 2) c[k] -= (c[k] * f + 15) / 16;
        }
        out[x] = to8(c[0], c[1], c[2]);
    }
    ref.wh[e][0] = wh[0], ref.wh[e][1] = wh[1];
    for (int n = 2; n < 4; n++) {
        int mode = disp & 7;
        bool matrix = n == 2 ? mode == 2 || mode >= 4 : mode >= 1 && mode < 6;
        bool drawn = (disp >> 16 & (e ? 1 : 3)) == 1 && !(disp & 0x80) && !(e && !(hw_io[0x305] & 2));
        ref.step[e][n - 2] = matrix && mode != 7 && !(mode == 6 && e) && ref.age[e][n] >= 3 && drawn;
    }
}

// ---------------------------------------------------------------- comparing
static void writePpm(const std::string &name, const u32 *a, const u32 *b) {
    FILE *f = fopen(name.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n768 192\n255\n");
    for (int y = 0; y < 192; y++)
        for (int k = 0; k < 3; k++)
            for (int x = 0; x < 256; x++) {
                u32 p = a[y * 256 + x], q = b[y * 256 + x], v = k == 0 ? p : k == 1 ? q : p == q ? 0xff000000 : 0xffffffff;
                fputc(v & 255, f), fputc(v >> 8 & 255, f), fputc(v >> 16 & 255, f);
            }
    fclose(f);
}

static int compare(const char *name, const char *outDir) {
    int total = 0;
    for (int e = 0; e < 2; e++) {
        int bad = 0, bx = -1, by = -1, worst = 0;
        for (int y = 0; y < 192; y++)
            for (int x = 0; x < 256; x++) {
                u32 p = picture[e][y][x], q = wanted[e][y][x];
                if (p == q) continue;
                if (!bad++) bx = x, by = y;
                for (int k = 0; k < 24; k += 8) {
                    int d = abs((int) (p >> k & 255) - (int) (q >> k & 255));
                    if (d > worst) worst = d;
                }
            }
        if (bad) {
            printf("%s %s: %d pixels differ (largest channel difference %d), first at %d,%d: %08x, wanted %08x\n", name,
                   e ? "sub" : "main", bad, worst, bx, by, picture[e][by][bx], wanted[e][by][bx]);
            if (outDir) writePpm(std::string(outDir) + "/" + name + (e ? "_sub.ppm" : "_main.ppm"), picture[e][0], wanted[e][0]);
        }
        total += bad;
    }
    if (total) failures++;
    return total;
}

// ---------------------------------------------------------------- the picture again, from the layers API
// Draws the layers the way a host would (whole pictures placed at positions) and gives the same line back.
static Gfx2dLayers layers[2][2];
static int layersAt;

static void drawFromLayers(const Gfx2dLayers *f, u32 (*out)[256]) {
    int e = f->engine;
    static u32 bgPic[4][192][256], objPic[128][64][64];
    static bool objIn[192][256];
    static int objOf[192][256], objSrc[192][256];
    for (int n = 0; n < 4; n++) {
        const Gfx2dBg &b = f->bg[n];
        if (!b.enabled || b.kind == GFX2D_BG_3D) continue;
        for (int y = 0; y < 192; y++) {
            const Gfx2dLine &l = f->line[y];
            if (b.scroll_only) {
                gfx2d_bg_pixels(f, n, l.bg_x[n] >> 8, l.bg_y[n] >> 8, 256, 1, bgPic[n][y], 256);
                continue;
            }
            for (int x = 0; x < 256; x++)
                gfx2d_bg_pixels(f, n, (l.bg_x[n] + b.pa * x) >> 8, (l.bg_y[n] + b.pc * x) >> 8, 1, 1, &bgPic[n][y][x], 1);
        }
    }
    memset(objIn, 0, sizeof objIn);
    memset(objOf, -1, sizeof objOf);
    for (int i = f->obj_count - 1; i >= 0; i--) {
        const Gfx2dObj &o = f->obj[i];
        gfx2d_obj_pixels(f, i, objPic[i][0], 64);
        for (int by = 0; by < o.box_h; by++)
            for (int bx = 0; bx < o.box_w; bx++) {
                int x = o.x + bx, y = o.y + by, px = bx, py = by;
                if (y >= 256) y -= 256;
                if (x < 0 || x > 255 || y < 0 || y > 191) continue;
                if (o.affine) {
                    int dx = bx - o.box_w / 2, dy = by - o.box_h / 2;
                    px = (o.pa * dx + o.pb * dy + o.w * 128) >> 8, py = (o.pc * dx + o.pd * dy + o.h * 128) >> 8;
                    if (px < 0 || py < 0 || px >= o.w || py >= o.h) continue;
                }
                if (o.hflip) px = o.w - 1 - px;
                if (o.vflip) py = o.h - 1 - py;
                if (!objPic[i][py][px]) continue;
                if (o.mode == GFX2D_OBJ_WINDOW) objIn[y][x] = true;
                else objOf[y][x] = i, objSrc[y][x] = py * 64 + px;
            }
    }
    for (int y = 0; y < 192; y++) {
        const Gfx2dLine &l = f->line[y];
        for (int x = 0; x < 256; x++) {
            int c[3] = {63, 63, 63};
            bool white = f->display_mode == 0 || f->blank;
            if (!white) {
                int mask = 0x3f;
                auto inside = [&](int w) { return (x >= l.win[w][0] && x < l.win[w][1]) || (x >= l.win[w][2] && x < l.win[w][3]); };
                if (l.windows) {
                    mask = l.out;
                    if (l.windows & 4 && objIn[y][x]) mask = l.objwin;
                    if (l.windows & 2 && inside(1)) mask = l.in1;
                    if (l.windows & 1 && inside(0)) mask = l.in0;
                }
                u32 col[2] = {f->backdrop, 0};
                int id[2] = {5, -1}, obj[2] = {-1, -1};
                auto put = [&](u32 v, int layer, int i) { col[1] = col[0], id[1] = id[0], obj[1] = obj[0], col[0] = v, id[0] = layer, obj[0] = i; };
                for (int p = 3; p >= 0; p--) {
                    for (int n = 3; n >= 0; n--) {
                        const Gfx2dBg &b = f->bg[n];
                        if (!b.enabled || b.priority != p || !(mask >> n & 1)) continue;
                        u32 v = 0;
                        if (b.kind == GFX2D_BG_3D) {
                            int sx = (x + (b.x >> 8)) & 511;
                            v = use3d && sx < 256 ? line3d[y][sx] : 0;
                        } else v = bgPic[n][y][x];
                        if (v >> 24) put(v, n, -1);
                    }
                    int i = objOf[y][x];
                    if (i >= 0 && f->obj[i].priority == p && mask & 0x10) put(objPic[i][objSrc[y][x] / 64][objSrc[y][x] % 64], 4, i);
                }
                bool second = id[1] >= 0 && l.bldcnt >> (8 + id[1]) & 1, first = l.bldcnt >> id[0] & 1 && mask & 0x20;
                bool semi = obj[0] >= 0 && f->obj[obj[0]].mode != GFX2D_OBJ_NORMAL, is3d = id[0] == 0 && f->bg[0].kind == GFX2D_BG_3D;
                int alpha = semi ? f->obj[obj[0]].alpha : 0, mode = l.bldcnt >> 6 & 3;
                int ea = alpha ? alpha + 1 : l.eva, eb = alpha ? 15 - alpha : l.evb;
                for (int k = 0; k < 3; k++) {
                    int v = (col[0] >> k * 8 & 255) >> 2, q = (col[1] >> k * 8 & 255) >> 2;
                    if (semi && second) v = least(63, (v * ea + q * eb + 8) / 16);
                    else if (is3d && second) v = (v * ((col[0] >> 27) + 1) + q * (31 - (col[0] >> 27)) + 16) / 32;
                    else if (first && mode == 1 && second) v = least(63, (v * l.eva + q * l.evb + 8) / 16);
                    else if (first && mode == 2) v += ((63 - v) * l.evy + 8) / 16;
                    else if (first && mode == 3) v -= (v * l.evy + 7) / 16;
                    c[k] = v;
                }
            }
            int m = l.master_bright >> 14, g = least(l.master_bright & 31, 16);
            for (int k = 0; k < 3 && f->display_mode && !(e && !(hw_io[0x305] & 2)); k++) {
                if (m == 1) c[k] += (63 - c[k]) * g / 16;
                if (m == 2) c[k] -= (c[k] * g + 15) / 16;
            }
            out[y][x] = to8(c[0], c[1], c[2]);
        }
    }
}

// ---------------------------------------------------------------- hand made cases
static void clearAll() {
    memset(hw_io, 0, sizeof hw_io), memset(hw_pal, 0, sizeof hw_pal), memset(hw_oam, 0, sizeof hw_oam), memset(hw_vram, 0, sizeof hw_vram);
    for (int i = 0; i < 256; i++) put16(hw_oam + i * 8, 0x200);
    io16(0x304, 0x820f);
    hw_io[0x240] = 0x80, hw_io[0x241] = 0x81, hw_io[0x242] = 0x84, hw_io[0x243] = 0x84;  // A CPU, B main BG, C sub BG, D sub OBJ
    hw_io[0x244] = 0x82, hw_io[0x245] = 0x85, hw_io[0x246] = 0x8c;                       // E main OBJ, F OBJ and G BG palettes (slots 2, 3)
    use3d = false;
}
static void draw() {
    gfx2d_frame_begin();
    for (int y = 0; y < 192; y++)
        for (int e = 0; e < 2; e++) gfx2d_line(e, y, use3d ? line3d[y] : NULL, picture[e][y]);
    gfx2d_frame_end();
}
static void expect(const char *what, int e, int x, int y, u32 rgb) {
    u32 got = picture[e][y][x];
    if (got == (rgb | 0xff000000)) return;
    printf("FAIL %s: engine %d pixel %d,%d is %08x, wanted ff%06x\n", what, e, x, y, got, rgb);
    failures++;
}
static void oam(int e, int i, u32 a0, u32 a1, u32 a2) {
    put16(hw_oam + e * 1024 + i * 8, a0), put16(hw_oam + e * 1024 + i * 8 + 2, a1), put16(hw_oam + e * 1024 + i * 8 + 4, a2);
}

// Colours below are 0xBBGGRR. A 5-bit value c becomes 6 bits as 2c and 8 bits as 4*2c + 2c/16: 31 -> fb, 16 -> 82.
static void selfTests() {
    clearAll();
    draw();
    expect("display off is white", 0, 0, 0, 0xffffff);
    expect("display off is white", 1, 255, 191, 0xffffff);

    // Backdrop, forced blank, master brightness
    io32(0, 0x10000), io32(0x1000, 0x10000);
    put16(hw_pal, 0x001f), put16(hw_pal + 0x400, 0x4210);  // red; grey 16,16,16
    draw();
    expect("backdrop", 0, 10, 10, 0x0000fb);
    expect("backdrop sub", 1, 10, 10, 0x828282);
    io16(0x6c, 0x8000 | 8), io16(0x106c, 0x4000 | 8);  // half down: 62 -> 31 -> 7d; half up: 32 -> 32 + 31*8/16 = 47 -> be
    draw();
    expect("master down", 0, 0, 0, 0x00007d);
    expect("master up", 1, 0, 0, 0xbebebe);
    io16(0x6c, 0x8010), io16(0x106c, 0x401f);
    draw();
    expect("master black", 0, 0, 0, 0);
    expect("master white", 1, 0, 0, 0xffffff);
    io16(0x6c, 0), io16(0x106c, 0), io32(0, 0x10080);
    draw();
    expect("forced blank", 0, 0, 0, 0xffffff);

    // Text background: tile 1 has colour 1 in its top left pixel; map entry (0,0) = tile 1 with palette 2, (1,0) flipped both ways
    clearAll();
    io32(0, 0x10100), io16(8, 0x0004 | 1 << 8);  // BG0, chars at 16K, map at 2K
    hw_vram[0x4000 + 32] = 1;
    put16(hw_vram + 0x800, 0x2001), put16(hw_vram + 0x802, 0x2c01);
    put16(hw_pal + 33 * 2, 0x03e0);
    draw();
    expect("text tile", 0, 0, 0, 0x00fb00);
    expect("text transparent", 0, 1, 0, 0);
    expect("text flips", 0, 15, 7, 0x00fb00);
    io16(0x10, 505), io16(0x12, 250);  // x 505..511 is left of the map start: pixel 0 of the map at screen 7; y 250: map line 256 at screen 6
    draw();
    expect("text scroll wraps", 0, 7, 6, 0x00fb00);
    hw_io[0x241] = 0;
    draw();
    expect("bank off shows nothing", 0, 7, 6, 0);

    // Sprite 8x8 in 1D mapping with boundary 128: tile number 3 = byte 384
    clearAll();
    io32(0, 0x11010 | 2 << 20);
    memset(hw_vram + 0x400000 + 384, 0x11, 32);
    put16(hw_pal + 0x200 + 0x52, 0x7c00);  // palette 2 colour 9 stays unused
    put16(hw_pal + 0x200 + 0x42, 0x7c00);  // palette 2 colour 1
    oam(0, 5, 20, 508, 0x2003);  // x = -4
    draw();
    expect("sprite", 0, 0, 20, 0xfb0000);
    expect("sprite", 0, 3, 27, 0xfb0000);
    expect("sprite edge", 0, 4, 20, 0);
    expect("sprite below", 0, 0, 28, 0);
    oam(0, 5, 252, 0, 0x2003);  // wraps from the bottom
    draw();
    expect("sprite wraps at the top", 0, 0, 3, 0xfb0000);
    expect("sprite wraps at the top", 0, 0, 4, 0);

    // Alpha: semi-transparent sprite over the backdrop. 62*8/16 = 31 -> 7d
    oam(0, 5, 20 | 0x400, 0, 0x2003);
    put16(hw_pal, 0x001f);
    io16(0x50, 0x2000), io16(0x52, 0x0808);
    draw();
    expect("semi-transparent sprite", 0, 0, 20, 0x7d007d);
    io16(0x50, 0x0010);  // no second target: plain
    draw();
    expect("no second target", 0, 0, 20, 0xfb0000);
    io16(0x50, 0x00d0), io16(0x54, 16);  // darken sprites, still no second target
    draw();
    expect("semi-transparent sprite darkens", 0, 0, 20, 0);

    // Window 0: x 10..19, y 7..9, sprites and effects off inside
    io16(0x50, 0), io32(0, 0x13010 | 2 << 20), io16(0x40, 10 << 8 | 20), io16(0x44, 7 << 8 | 10), io16(0x48, 0), io16(0x4a, 0x3f);
    oam(0, 5, 0, 8, 0x2003), oam(0, 6, 8, 8, 0x2003);
    draw();
    draw();
    expect("outside window", 0, 9, 7, 0xfb0000);
    expect("inside window", 0, 10, 7, 0x0000fb);
    expect("above window", 0, 10, 6, 0xfb0000);
    expect("below window", 0, 10, 10, 0xfb0000);
    io16(0x44, 5 << 8 | 10);  // DS quirk: line 261 counts as line 5, so the window is already open at line 0
    draw();
    draw();
    expect("window top 1..6 opens at line 0", 0, 10, 0, 0x0000fb);

    // 3D layer in front of the backdrop: alpha 15 of 31 -> weights 16/32. Blue 62: (0*16 + 62*16 + 16) >> 5 = 31
    clearAll();
    use3d = true;
    memset(line3d, 0, sizeof line3d);
    line3d[50][60] = 0x7b0000ff;  // red, alpha 15
    io32(0, 0x10108), io16(0x50, 0x2000), put16(hw_pal, 0x7c00);
    draw();
    expect("3D alpha", 0, 60, 50, 0x7d0082);  // red 63: (63*16 + 16) >> 5 = 32 -> 82
    expect("3D empty", 0, 61, 50, 0xfb0000);
    io16(0x10, 20);
    draw();
    expect("3D scroll", 0, 40, 50, 0x7d0082);
    io16(0x50, 0);
    draw();
    expect("3D without second target", 0, 40, 50, 0x0000ff);

    // Sub engine bitmap sprite, 2D mapping 256 dots wide
    clearAll();
    io32(0x1000, 0x11020);
    put16(hw_vram + 0x600000 + 2 * 512 + 16 * 2, 0x801f);  // picture line 2, pixel 16: tile column 2
    oam(1, 0, 0x0c00, 30, 0xf002);
    draw();
    expect("bitmap sprite", 1, 30, 2, 0x0000fb);
    expect("bitmap sprite", 1, 31, 2, 0);

    // Capture to bank D, then show it as sub sprites (what two games with two 3D screens do)
    clearAll();
    hw_io[0x243] = 0x80;
    io32(0, 0x10000), put16(hw_pal, 0x1234), io32(0x64, 0x80330010);
    draw();
    if (get16(hw_vram + 0x860000 + 0x17ffe) != 0x9234 || get16(hw_vram + 0x600000 + 0x100) != 0x9234 || hw_io[0x67] & 0x80) printf("FAIL capture\n"), failures++;
    printf("hand made cases done\n");
}

// ---------------------------------------------------------------- random setups
static void randomSetup() {
    static const u8 maps[4][9] = {{0x83, 0x81, 0x84, 0x84, 0x82, 0x85, 0x8c, 0x82, 0x83},  // the levels
                                  {0x81, 0x8a, 0x91, 0x84, 0x84, 0x82, 0x85, 0x81, 0x81},
                                  {0x81, 0x89, 0x91, 0x99, 0x82, 0x92, 0x85, 0x81, 0x82},
                                  {0x82, 0x8a, 0x84, 0x80, 0x81, 0x91, 0x99, 0x00, 0x82}};
    const u8 *m = maps[rnd(4)];
    static const int at[9] = {0, 1, 2, 3, 4, 5, 6, 8, 9};
    for (int i = 0; i < 9; i++) hw_io[0x240 + at[i]] = m[i];
    io16(0x304, 0x820f);
    // Video memory: a mix of noise, empty tiles and small values
    for (u32 a = 0; a < sizeof hw_vram; a += 32) {
        u32 region = a >> 20;
        if (region != 0 && region != 2 && region != 4 && region != 6 && region != 8) continue;
        if ((a & 0xfffff) >= (region == 8 ? 0xa4000 : 0x80000)) continue;
        u32 kind = rnd(4);
        for (int i = 0; i < 32; i += 4) put32(hw_vram + a + i, kind == 0 ? 0 : kind == 1 ? rnd() & rnd() & 0x3f3f3f3f : rnd() ^ rnd() << 16);
    }
    for (int i = 0; i < 0x800; i += 2) put16(hw_pal + i, rnd());
    for (int e = 0; e < 2; e++) {
        u32 b = e * 0x1000, disp = 0x10000 | (rnd() & 0xc0f0fff7) | (rnd(4) ? 8 : 0);
        disp &= ~0x80u;
        if (!e) disp |= rnd(2) << 24 | rnd(3) << 27;
        if (rnd(3)) disp &= ~0xe000u;
        if (!e && !rnd(12)) disp = (disp & ~0x30000u) | 0x20000 | rnd(4) << 18;
        if (rnd(3)) disp |= 0x1f00;
        io32(b, disp);
        for (int n = 0; n < 4; n++) {
            io16(b + 8 + n * 2, rnd() & (rnd(3) ? 0xffbf : 0xffff));
            io16(b + 0x10 + n * 4, rnd()), io16(b + 0x12 + n * 4, rnd());
        }
        for (int n = 2; n < 4; n++) {
            bool plain = rnd(2);
            for (int k = 0; k < 4; k++) io16(b + n * 16 + k * 2, plain ? (k == 0 || k == 3 ? 256 : 0) : k == 0 || k == 3 ? 256 + rnd(400) - 200 : rnd(400) - 200);
            io32(b + n * 16 + 8, (rnd(700) - 200) * 256 + rnd(256)), io32(b + n * 16 + 12, (rnd(700) - 200) * 256 + rnd(256));
        }
        for (int k = 0x40; k < 0x4c; k += 2) io16(b + k, rnd());
        io16(b + 0x4c, rnd(3) ? 0 : rnd());
        io16(b + 0x50, rnd()), io16(b + 0x52, rnd()), io16(b + 0x54, rnd());
        io16(b + 0x6c, rnd(4) ? 0 : rnd());
        int amount = rnd(129);
        for (int i = 0; i < 128; i++) {
            u32 a0 = rnd(), a1 = rnd();
            if (rnd(4)) a0 &= ~0x100u;          // fewer rotated ones
            if (rnd(3)) a0 &= ~0x1c00u;
            if (i >= amount) a0 = 0x200;
            oam(e, i, a0, a1, rnd());
            bool scale = (i & 3) == 0 || (i & 3) == 3;
            put16(hw_oam + e * 1024 + i * 8 + 6, scale ? 100 + rnd(400) : rnd(300) - 150);
        }
    }
    use3d = rnd(4);
    if (get32(hw_io) & 8 || (hw_io[0] & 7) == 6)
        for (auto &l : line3d)
            for (auto &p : l) {
                u32 c = rnd() & 0xfcfcfc, a = rnd(3) == 0 ? 0 : rnd(3) ? 31 : rnd(32);
                p = c | (c >> 6 & 0x030303) | (a * 255 + 15) / 31 << 24;
            }
}

static void lineChange(int y) {  // what the game's line interrupt does, and a bit more
    if (rnd(6)) return;
    u32 b = rnd(2) * 0x1000;
    (void) y;
    switch (rnd(7)) {
        case 0: io16(b + 0x40, rnd()); break;
        case 1: io16(b + 0x42, rnd()); break;
        case 2: io16(b + 0x44, rnd()); break;
        case 3: io16(b + 0x10 + rnd(8) * 2, rnd()); break;
        case 4: io32(b + 0x28 + rnd(2) * 16 + rnd(2) * 4, rnd(300) * 256); break;
        case 5: io16(b + 0x20 + rnd(2) * 16 + rnd(4) * 2, rnd(500)); break;
        case 6: hw_io[b + 1] ^= 1 << rnd(5); break;
    }
}

static void fuzz(int count) {
    int bad = 0, badLayers = 0;
    for (int i = 0; i < count; i++) {
        u32 start = seed;
        randomSetup();
        bool changes = rnd(2);
        u32 keep = seed;
        std::vector<u8> before(hw_io, hw_io + sizeof hw_io);
        gfx2d_frame_begin();
        for (int y = 0; y < 192; y++) {
            for (int e = 0; e < 2; e++) gfx2d_line(e, y, use3d ? line3d[y] : NULL, picture[e][y]);
            if (changes) lineChange(y);
        }
        Gfx2dLayers *l = layers[layersAt ^= 1];
        for (int e = 0; e < 2; e++) gfx2d_layers(e, NULL, &l[e]);
        gfx2d_frame_end();
        u32 after = seed;
        memcpy(hw_io, before.data(), sizeof hw_io), seed = keep;
        refBegin();
        for (int y = 0; y < 192; y++) {
            for (int e = 0; e < 2; e++) refLine(e, y, wanted[e][y]);
            if (changes) lineChange(y);
        }
        refEnd();
        if (seed != after) printf("test error: different random sequence\n"), failures++;
        char name[40];
        snprintf(name, sizeof name, "fuzz_%08x", start);
        if (compare(name, NULL) && ++bad >= 10) return;
        // The layers API, for setups without the things it leaves to the host
        for (int e = 0; e < 2; e++) {
            const u8 *io = hw_io + e * 0x1000;
            if (l[e].display_mode != 1 || get16(io + 0x4c) || (l[e].bg[0].line_effect && l[e].bg[0].kind == GFX2D_BG_3D)) continue;
            if (memcmp(io + 0x20, before.data() + e * 0x1000 + 0x20, 8) || memcmp(io + 0x30, before.data() + e * 0x1000 + 0x30, 8)) continue;
            bool same = true;
            for (int y = 1; y < 192; y++) same &= l[e].line[y].dispcnt == l[e].line[0].dispcnt;
            if (!same) continue;
            drawFromLayers(&l[e], picture[e]);
            snprintf(name, sizeof name, "layers_%08x", start);
        }
        if (compare(name, NULL) && ++badLayers >= 10) return;
    }
    printf("%d random setups done\n", count);
}

// ---------------------------------------------------------------- linking between frames
static void linkTests() {
    clearAll();
    io32(0, 0x11010 | 2 << 20);
    static Gfx2dLayers a, b, c;
    // A row of equal coins, 16 apart, moving left by 3; a new sprite takes slot 0 in the second frame
    for (int i = 0; i < 8; i++) oam(0, i, 50, 100 + i * 16, 7);
    draw(), gfx2d_layers(0, NULL, &a);
    oam(0, 0, 90, 10, 9);
    for (int i = 0; i < 8; i++) oam(0, i + 1, 50, 97 + i * 16, 7);
    draw(), gfx2d_layers(0, &a, &b);
    bool ok = b.obj_count == 9 && b.obj[0].jump && b.obj[0].prev == -1;
    for (int i = 0; i < 8; i++) ok &= !b.obj[i + 1].jump && b.obj[i + 1].prev == i && b.obj[i + 1].prev_x - b.obj[i + 1].x == 3;
    // Third frame: slot 0 gone again, faster than half the distance, across the left edge
    for (int i = 0; i < 8; i++) oam(0, i, 50, 97 - 3 + i * 16, i == 3 ? 8 : 7);
    oam(0, 8, 0x200, 0, 0), oam(0, 20, 200, 300, 7);
    draw(), gfx2d_layers(0, &b, &c);
    for (int i = 0; i < 8; i++) ok &= !c.obj[i].jump && c.obj[i].prev == i + 1 && c.obj[i].prev_x - c.obj[i].x == 3;
    ok &= c.obj[3].changed_tiles && !c.obj[2].changed_tiles && c.obj[8].jump;
    // Background: 508 -> 4 is a step of 8 to the right on a 512 wide map, 4 -> 200 is a jump
    io32(0, 0x10100), io16(8, 0x4000), io16(0x10, 508);
    draw(), gfx2d_layers(0, NULL, &a);
    io16(0x10, 4);
    draw(), gfx2d_layers(0, &a, &b);
    ok &= !b.bg[0].jump && b.bg[0].x == 4 * 256 && b.bg[0].prev_x == -4 * 256 && b.bg[0].scroll_only && !b.bg[0].line_effect;
    io16(0x10, 200);
    draw(), gfx2d_layers(0, &b, &a);
    ok &= a.bg[0].jump && a.bg[0].prev_x == a.bg[0].x;
    ok &= gfx2d_wrap_x(290, 16, 43) == 290 && gfx2d_wrap_x(480, 64, 43) == -32 && gfx2d_wrap_x(410, 64, 43) == -102;
    printf(ok ? "links between frames done\n" : "FAIL links between frames\n");
    failures += !ok;
}

// ---------------------------------------------------------------- hardware snapshots
static std::vector<u8> readFile(const std::string &name) {
    std::vector<u8> v;
    if (FILE *f = fopen(name.c_str(), "rb")) {
        fseek(f, 0, SEEK_END), v.resize(ftell(f)), fseek(f, 0, SEEK_SET);
        if (!v.empty() && fread(v.data(), 1, v.size(), f) != v.size()) v.clear();
        fclose(f);
    }
    return v;
}
static std::vector<u8> snapLines;

static bool loadFixture(const std::string &dir) {
    auto part = [&](const char *name, u8 *to, size_t size) {
        std::vector<u8> v = readFile(dir + "/" + name);
        if (v.size() < size) return printf("%s: %s is missing or short\n", dir.c_str(), name), false;
        memcpy(to, v.data(), size);
        return true;
    };
    memset(hw_vram, 0, sizeof hw_vram);
    static u8 cnt[9], pic3d[192 * 1024];
    if (!part("io.bin", hw_io, 0x2000) || !part("pal.bin", hw_pal, 0x800) || !part("oam.bin", hw_oam, 0x800) || !part("vramcnt.bin", cnt, 9)
        || !part("map_main_bg.bin", hw_vram, 0x80000) || !part("map_sub_bg.bin", hw_vram + 0x200000, 0x20000)
        || !part("map_main_obj.bin", hw_vram + 0x400000, 0x40000) || !part("map_sub_obj.bin", hw_vram + 0x600000, 0x20000)
        || !part("vram.bin", hw_vram + 0x800000, 0xa4000) || !part("screen.bin", (u8 *) wanted, sizeof wanted)
        || !part("gx_picture.bin", pic3d, sizeof pic3d))
        return false;
    memcpy(hw_io + 0x240, cnt, 7), memcpy(hw_io + 0x248, cnt + 7, 2);
    snapLines = readFile(dir + "/lines.bin");
    use3d = true;
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 256; x++) {  // 6 bits per channel in separate bytes, alpha 0..31 in the top byte
            u32 c = get32(pic3d + (y * 256 + x) * 4), rgb = c & 0x3f3f3f;
            line3d[y][x] = rgb << 2 | (rgb >> 4 & 0x030303) | ((c >> 24 & 31) * 255 + 15) / 31 << 24;
        }
    return true;
}
static void setLine(int y) {
    if (snapLines.size() < 192 * 2 * 0x70) return;
    for (int e = 0; e < 2; e++) {
        const u8 *l = &snapLines[(y * 2 + e) * 0x70];
        memcpy(hw_io + e * 0x1000, l, 4), memcpy(hw_io + e * 0x1000 + 8, l + 8, 0x58);
        memcpy(hw_io + e * 0x1000 + 0x64, l + 0x64, 12);
    }
}
// Brings both renderers to a known state: windows closed.
static void settle() {
    static u8 keep[0x2000];
    static u32 tmp[256];
    memcpy(keep, hw_io, sizeof keep);
    memset(hw_io, 0, 0x240), memset(hw_io + 0x1000, 0, 0x1000);
    gfx2d_frame_begin(), refBegin();
    for (int y = 0; y < 192; y++)
        for (int e = 0; e < 2; e++) gfx2d_line(e, y, NULL, tmp), refLine(e, y, tmp);
    gfx2d_frame_end(), refEnd();
    memcpy(hw_io, keep, sizeof keep);
}
static void drawFixture(bool capture) {
    setLine(0);
    gfx2d_frame_begin();
    for (int y = 0; y < 192; y++) {
        setLine(y);
        if (!capture) hw_io[0x67] &= 0x7f;
        for (int e = 0; e < 2; e++) gfx2d_line(e, y, line3d[y], picture[e][y]);
    }
    gfx2d_frame_end();
}

static std::string baseName(std::string d) {
    while (!d.empty() && (d.back() == '/' || d.back() == '\\')) d.pop_back();
    size_t at = d.find_last_of("/\\");
    return at == std::string::npos ? d : d.substr(at + 1);
}

int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "self";
    const char *outDir = NULL;
    std::vector<std::string> args;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
        else args.push_back(argv[i]);
    }
    if (mode == "self") {
        selfTests();
        linkTests();
        clearAll();
        fuzz(60);
    } else if (mode == "fuzz") {
        if (args.size() > 1) seed = strtoul(args[1].c_str(), NULL, 16);
        fuzz(args.empty() ? 200 : atoi(args[0].c_str()));
    } else if (mode == "fixture") {
        int good = 0, layerScreens = 0;
        const bool quiet = args.size() > 20;
        for (auto &d : args) {
            if (!loadFixture(d)) {
                failures++;
                continue;
            }
            std::string name = baseName(d);
            settle();
            drawFixture(false), drawFixture(true);  // twice: the window state of line 0 comes from the frame before
            if (compare(name.c_str(), outDir)) continue;
            std::vector<u8> cap = readFile(d + "/capture.bin");  // optional: the bank after display capture
            if (!cap.empty()) {
                const u8 *got = hw_vram + 0x800000 + (hw_io[0x66] & 3) * 0x20000;
                size_t at = 0;
                while (at < cap.size() && got[at] == cap[at]) at++;
                if (at < cap.size()) {
                    printf("%s: capture differs at byte %05x: %04x, wanted %04x (DISPCAPCNT %08x)\n", name.c_str(), (int) at,
                           get16(got + (at & ~1)), get16(&cap[at & ~1]), get32(hw_io + 0x64));
                    failures++;
                    continue;
                }
                loadFixture(d);
                if ((hw_io[2] & 3) == 2) {  // shows the bank that is being captured to: the slow renderer has no capture
                    good++;
                    continue;
                }
            }
            // The slow renderer and the layers must give the same picture
            for (int pass = 0; pass < 2; pass++) {
                setLine(0);
                refBegin();
                for (int y = 0; y < 192; y++) {
                    setLine(y);
                    for (int e = 0; e < 2; e++) refLine(e, y, picture[e][y]);
                }
                refEnd();
            }
            if (compare((name + " (slow renderer)").c_str(), NULL)) continue;
            Gfx2dLayers *l = layers[0];
            drawFixture(false);
            for (int e = 0; e < 2; e++) {
                gfx2d_layers(e, NULL, &l[e]);
                bool plain = l[e].display_mode < 2 && !get16(hw_io + e * 0x1000 + 0x4c);  // mosaic is left to the host
                for (int y = 1; y < 192; y++) {                                           // so are matrices that change on the way
                    const u8 *a = &snapLines[e * 0x70], *b = &snapLines[(y * 2 + e) * 0x70];
                    plain &= !memcmp(a, b, 2) && !memcmp(a + 0x20, b + 0x20, 8) && !memcmp(a + 0x30, b + 0x30, 8);
                    plain &= l[e].bg[0].kind != GFX2D_BG_3D || !memcmp(a + 0x10, b + 0x10, 2);
                }
                if (plain) drawFromLayers(&l[e], picture[e]), layerScreens++;
            }
            if (compare((name + " (layers)").c_str(), outDir)) continue;
            if (!quiet) printf("%s: equal\n", name.c_str());
            good++;
        }
        printf("%d of %d snapshots equal, %d screens also drawn from the layers\n", good, (int) args.size(), layerScreens);
    } else if (mode == "bench") {
        for (auto &d : args) {
            if (!loadFixture(d)) continue;
            double best = 1e9, sum = 0;
            for (int i = 0; i < 400; i++) {
                auto t0 = std::chrono::steady_clock::now();
                drawFixture(false);
                double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                sum += ms, best = ms < best ? ms : best;
            }
            static Gfx2dLayers a, b;
            gfx2d_layers(0, NULL, &a);
            auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 100; i++) gfx2d_layers(0, &a, &b);
            double lay = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 100;
            printf("%s: both engines %.3f ms average, %.3f best; gfx2d_layers %.3f ms\n", baseName(d).c_str(), sum / 400, best, lay);
        }
    } else if (mode == "rows" && args.size() == 1 && loadFixture(args[0])) {
        drawFixture(false), drawFixture(false);
        for (int e = 0; e < 2; e++) {
            printf("%d:", e);
            for (int y = 0; y < 192; y++) {
                int bad = 0;
                for (int x = 0; x < 256; x++) bad += picture[e][y][x] != wanted[e][y][x];
                if (bad) printf(" %d(%d)", y, bad);
            }
            printf("\n");
        }
    } else if (mode == "pixel" && args.size() == 4 && loadFixture(args[0])) {
        int e = atoi(args[1].c_str()), x = atoi(args[2].c_str()), y = atoi(args[3].c_str());
        settle();
        drawFixture(false), drawFixture(false);
        for (int pass = 0; pass < 2; pass++) {
            setLine(0);
            refBegin();
            for (int l = 0; l < 192 && !pass; l++) {
                static u32 tmp[256];
                setLine(l);
                refLine(0, l, tmp), refLine(1, l, tmp);
            }
            if (!pass) refEnd();
        }
        for (int l = 0; l <= y; l++) {
            setLine(l);
            static u32 tmp[256];
            for (int k = 0; k < 2; k++) {
                if (l < y) refLine(k, l, tmp);
            }
        }
        static u32 tmp[256];
        refLine(e, y, tmp);
        const u8 *io = hw_io + e * 0x1000;
        printf("got %08x, slow renderer %08x, wanted %08x\nDISPCNT %08x BLDCNT %04x BLDALPHA %04x BLDY %04x MASTER %04x MOSAIC %04x WIN %08x %08x %08x VRAMCNT", picture[e][y][x],
               tmp[x], wanted[e][y][x], get32(io), get16(io + 0x50), get16(io + 0x52), get16(io + 0x54), get16(io + 0x6c), get16(io + 0x4c), get32(io + 0x40), get32(io + 0x44), get32(io + 0x48));
        for (int i = 0; i < 10; i++) printf(" %02x", hw_io[0x240 + i]);
        bool in;
        Px o = refObj(e, x, y, &in);
        printf("\nsprite: %d colour %02x %02x %02x prio %d semi %d bitmap %d alpha %d, sprite window %d\n", o.on, o.r, o.g, o.b, o.prio, o.semi, o.bmp, o.alpha, in);
        for (int n = 0; n < 4; n++) {
            Px b = refBg(e, n, x, y);
            printf("BG%d: cnt %04x ofs %08x on %d colour %02x %02x %02x alpha %d\n", n, get16(io + 8 + n * 2), get32(io + 0x10 + n * 4), b.on, b.r, b.g, b.b, b.alpha);
        }
        printf("backdrop %04x, windows open: vertical %d %d horizontal at the end %d %d\n", stdPal(e, 0, 0), ref.wv[e][0], ref.wv[e][1], ref.wh[e][0], ref.wh[e][1]);
        for (int i = 0; i < 128; i++) {
            const u8 *a = hw_oam + e * 1024 + i * 8;
            int s = get16(a) >> 14, z = get16(a + 2) >> 14, d = (a[1] & 3) == 3 ? 2 : 1;
            static const u8 big[4][4] = {{8, 16, 32, 64}, {16, 32, 32, 64}, {8, 8, 16, 32}, {8, 8, 8, 8}}, tall[4][4] = {{8, 16, 32, 64}, {8, 8, 16, 32}, {16, 32, 32, 64}, {8, 8, 8, 8}};
            if ((a[1] & 3) != 2 && ((y - a[0]) & 255) < tall[s][z] * d && ((x - get16(a + 2)) & 511) < big[s][z] * d)
                printf("OAM %d: %04x %04x %04x\n", i, get16(a), get16(a + 2), get16(a + 4));
        }
    } else {
        printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) printf("%d FAILED\n", failures);
    return failures ? 1 : 0;
}
