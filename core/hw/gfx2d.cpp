// PC version of the two DS 2D engines. Written from the public hardware documentation (GBATEK).
//
// One line is built like this: every background and the sprites are drawn into line buffers (16-bit colour and a byte
// that says if there is a pixel), the two front pixels per position are picked, then colour effects run in 6 bits per
// channel and the result becomes 8 bits per channel.
// Colours: 5 bits each for red, green, blue. In palettes bit 15 is the sixth, lowest bit of green; everything else gets
// 0 there. In direct colour pictures bit 15 only says that there is a pixel.
#include "hw.h"
#include "gfx2d.h"
#include <smmintrin.h>
#include <string.h>

// SSE4.1 for this file only, whatever the build flags say. The engine that hosts the game needs SSE4.2 anyway.
#pragma clang attribute push(__attribute__((target("sse4.1"))), apply_to = function)

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;

static inline u16 rd16(const void *p) { u16 v; memcpy(&v, p, 2); return v; }
static inline u32 rd32(const void *p) { u32 v; memcpy(&v, p, 4); return v; }
static inline __m128i load(const void *p) { return _mm_loadu_si128((const __m128i *) p); }
static inline void store(void *p, __m128i v) { _mm_storeu_si128((__m128i *) p, v); }
static inline __m128i select(__m128i mask, __m128i yes, __m128i no) { return _mm_blendv_epi8(no, yes, mask); }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }

int gfx2d_obj_time_limit = 0;

// ---------------------------------------------------------------- video memory
// The game's data is flat in hw_vram. The bank registers only decide which 16 KB pages the engines can see: a page
// without a bank reads as zero, as on the DS.
enum { PAGE = 0x4000, LCDC = 0x800000 };
alignas(16) static const u8 zero_page[PAGE] = {};

static struct {
    u8 cnt[10];             // VRAMCNT A..G, WRAMCNT, H, I at the last update
    bool ready;
    const u8 *bg[2][32];    // 512 KB (the sub engine's 128 KB repeat)
    const u8 *obj[2][16];   // 256 KB (the same)
    const u8 *bg_ext[2][4]; // 8 KB palette slots
    const u8 *obj_ext[2];
} mem;

static void map_pages(const u8 **table, u32 window, int first, int count, int mask) {
    for (int i = first; i < first + count; i++) table[i & mask] = hw_vram + window + (i & mask) * PAGE;
}

static void update_banks() {
    const u8 *cnt = hw_io + 0x240;
    if (mem.ready && !memcmp(cnt, mem.cnt, 10)) return;
    memcpy(mem.cnt, cnt, 10);
    mem.ready = true;
    for (int e = 0; e < 2; e++) {
        for (auto &p : mem.bg[e]) p = zero_page;
        for (auto &p : mem.obj[e]) p = zero_page;
        for (auto &p : mem.bg_ext[e]) p = zero_page;
        mem.obj_ext[e] = zero_page;
    }
    for (int bank = 0; bank < 4; bank++) {  // A..D, 128 KB
        int mst = cnt[bank] & 7, ofs = cnt[bank] >> 3 & 3;
        if (!(cnt[bank] & 0x80)) continue;
        if (bank < 2) mst &= 3;
        if (mst == 1) map_pages(mem.bg[0], 0, ofs * 8, 8, 31);
        if (mst == 2 && bank < 2) map_pages(mem.obj[0], 0x400000, (ofs & 1) * 8, 8, 15);
        if (mst == 4 && bank == 2) map_pages(mem.bg[1], 0x200000, 0, 8, 7);
        if (mst == 4 && bank == 3) map_pages(mem.obj[1], 0x600000, 0, 8, 7);
    }
    if (cnt[4] & 0x80) {  // E, 64 KB
        int mst = cnt[4] & 7;
        if (mst == 1) map_pages(mem.bg[0], 0, 0, 4, 31);
        if (mst == 2) map_pages(mem.obj[0], 0x400000, 0, 4, 15);
        if (mst == 4)
            for (int i = 0; i < 4; i++) mem.bg_ext[0][i] = hw_vram + LCDC + 0x80000 + i * 0x2000;
    }
    for (int bank = 5; bank < 7; bank++) {  // F, G, 16 KB
        int mst = cnt[bank] & 7, ofs = cnt[bank] >> 3 & 3, page = (ofs & 1) + (ofs >> 1) * 4;
        const u8 *data = hw_vram + LCDC + 0x90000 + (bank - 5) * 0x4000;
        if (!(cnt[bank] & 0x80)) continue;
        // These banks also appear 32 KB higher. Both places count as mapped.
        if (mst == 1) map_pages(mem.bg[0], 0, page, 1, 31), map_pages(mem.bg[0], 0, page + 2, 1, 31);
        if (mst == 2) map_pages(mem.obj[0], 0x400000, page, 1, 15), map_pages(mem.obj[0], 0x400000, page + 2, 1, 15);
        if (mst == 4)
            for (int i = 0; i < 2; i++) mem.bg_ext[0][(ofs & 1) * 2 + i] = data + i * 0x2000;
        if (mst == 5) mem.obj_ext[0] = data;
    }
    if (cnt[8] & 0x80) {  // H, 32 KB
        int mst = cnt[8] & 3;
        if (mst == 1) map_pages(mem.bg[1], 0x200000, 0, 2, 7), map_pages(mem.bg[1], 0x200000, 4, 2, 7);
        if (mst == 2)
            for (int i = 0; i < 4; i++) mem.bg_ext[1][i] = hw_vram + LCDC + 0x98000 + i * 0x2000;
    }
    if (cnt[9] & 0x80) {  // I, 16 KB
        int mst = cnt[9] & 3;
        if (mst == 1) map_pages(mem.bg[1], 0x200000, 2, 2, 7), map_pages(mem.bg[1], 0x200000, 6, 2, 7);
        if (mst == 2) map_pages(mem.obj[1], 0x600000, 0, 8, 7);
        if (mst == 3) mem.obj_ext[1] = hw_vram + LCDC + 0xa0000;
    }
    for (int i = 8; i < 32; i++) mem.bg[1][i] = mem.bg[1][i & 7];
    for (int i = 8; i < 16; i++) mem.obj[1][i] = mem.obj[1][i & 7];
}

static inline const u8 *bg_ptr(int e, u32 a) { return mem.bg[e][a >> 14 & 31] + (a & (PAGE - 1)); }
static inline const u8 *obj_ptr(int e, u32 a) { return mem.obj[e][a >> 14 & 15] + (a & (PAGE - 1)); }

// Bank A..D as the display and the capture unit see it: only while it is given to the CPU.
static u8 *lcdc_bank(int bank) {
    u8 cnt = hw_io[0x240 + bank];
    return (cnt & 0x80) && !(cnt & (bank < 2 ? 3 : 7)) ? hw_vram + LCDC + bank * 0x20000 : NULL;
}

// ---------------------------------------------------------------- backgrounds
struct Bg {
    u8 kind;
    bool wrap, eight;       // eight: 256 colour tiles
    int w, h;
    u32 map, chars;         // byte offsets in BG memory
    const u16 *pal;         // 256 colours, or 16 x 256 for tiles with a palette number
    u32 pal_mask;           // 0xf when the map entry selects one of 16 large palettes
};

static const u8 mode_kind[8][2] = {  // BG2, BG3. 1 text, 2 affine, 3 extended, 4 large bitmap
    {1, 1}, {1, 2}, {2, 2}, {1, 3}, {2, 3}, {3, 3}, {4, 0}, {0, 0}};

static void setup_bg(int e, int n, u32 dispcnt, u16 cnt, Bg *b) {
    int mode = dispcnt & 7, size = cnt >> 14, type = 1;
    memset(b, 0, sizeof *b);
    b->w = b->h = 256;
    if (n >= 2) type = mode_kind[mode][n - 2];
    if (n == 0 && e == 0 && dispcnt & 8) {
        b->kind = GFX2D_BG_3D;
        b->w = 512, b->h = 192, b->wrap = true;
        return;
    }
    if (mode == 7 || (mode == 6 && (n != 2 || e))) type = 0;
    if (!type) return;
    u32 map_base = e ? 0 : (dispcnt >> 27 & 7) * 0x10000, char_base = e ? 0 : (dispcnt >> 24 & 7) * 0x10000;
    b->map = map_base + (cnt >> 8 & 31) * 0x800;
    b->chars = char_base + (cnt >> 2 & 15) * 0x4000;
    b->pal = (const u16 *) (hw_pal + e * 0x400);
    b->wrap = type == 1 || cnt & 0x2000;
    b->eight = true;
    if (type == 1) {
        b->kind = GFX2D_BG_TEXT;
        b->w = size & 1 ? 512 : 256, b->h = size & 2 ? 512 : 256;
        b->eight = cnt & 0x80;
    } else if (type == 2 || (type == 3 && !(cnt & 0x80))) {
        b->kind = type == 2 ? GFX2D_BG_AFFINE8 : GFX2D_BG_AFFINE16;
        b->w = b->h = 128 << size;
    } else if (type == 3) {
        static const s16 bw[4] = {128, 256, 512, 512}, bh[4] = {128, 256, 256, 512};
        b->kind = cnt & 4 ? GFX2D_BG_BITMAP16 : GFX2D_BG_BITMAP8;
        b->w = bw[size], b->h = bh[size];
        b->map = (cnt >> 8 & 31) * 0x4000;
    } else {
        b->kind = GFX2D_BG_BITMAP8;
        b->w = size & 1 ? 1024 : 512, b->h = size & 1 ? 512 : 1024;
        b->map = 0;
    }
    if (dispcnt >> 30 & 1 && b->eight && (b->kind == GFX2D_BG_TEXT || b->kind == GFX2D_BG_AFFINE16)) {
        b->pal = (const u16 *) mem.bg_ext[e][n < 2 && cnt & 0x2000 ? n + 2 : n];
        b->pal_mask = 15;
    }
}

// A line of pixels: colours, and 0xff where there is a pixel. Pixel 0 of the screen is at index 8.
struct Line {
    alignas(16) u16 colour[8 + 256 + 8];
    alignas(16) u8 on[8 + 256 + 8];
};

// The sixteen 16-colour palettes, split into low and high bytes for a byte shuffle.
struct Lut {
    __m128i lo[16], hi[16];
};
static void make_lut(const u8 *pal, Lut *lut) {
    const __m128i low = _mm_set1_epi16(0xff);
    for (int i = 0; i < 16; i++) {
        __m128i a = load(pal + i * 32), b = load(pal + i * 32 + 16);
        lut->lo[i] = _mm_packus_epi16(_mm_and_si128(a, low), _mm_and_si128(b, low));
        lut->hi[i] = _mm_packus_epi16(_mm_srli_epi16(a, 8), _mm_srli_epi16(b, 8));
    }
}

// Eight pixels of a tile row: colours, and in the low half of *on 0xff per pixel that is not transparent.
static inline __m128i row16(u32 bits, const Lut &lut, int pal, bool flip, __m128i *on) {
    const __m128i nibble = _mm_set1_epi8(15);
    __m128i v = _mm_cvtsi32_si128((int) bits);
    v = _mm_unpacklo_epi8(_mm_and_si128(v, nibble), _mm_and_si128(_mm_srli_epi16(v, 4), nibble));
    if (flip) v = _mm_shuffle_epi8(v, _mm_set_epi8(8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7));
    *on = _mm_cmpgt_epi8(v, _mm_setzero_si128());
    return _mm_unpacklo_epi8(_mm_shuffle_epi8(lut.lo[pal], v), _mm_shuffle_epi8(lut.hi[pal], v));
}
static inline __m128i row256(const u8 *src, const u16 *pal, bool flip, __m128i *on) {
    __m128i v = _mm_loadl_epi64((const __m128i *) src), none = _mm_cmpeq_epi8(v, _mm_setzero_si128());
#define C(i) (s16) pal[src[i]]
    __m128i c = _mm_set_epi16(C(7), C(6), C(5), C(4), C(3), C(2), C(1), C(0));
#undef C
    if (flip) {
        c = _mm_shuffle_epi8(c, _mm_set_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14));
        none = _mm_shuffle_epi8(none, _mm_set_epi8(8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7));
    }
    *on = _mm_xor_si128(none, _mm_set1_epi8(-1));
    return c;
}

// Address of the map entry row for text maps: out[0] left half, out[1] right half.
static inline void text_rows(int e, const Bg &b, int y, const u8 **out) {
    u32 row = b.map + (y >> 3 & 31) * 64;
    if (y & 256 && b.h == 512) row += b.w == 512 ? 0x1000 : 0x800;
    out[0] = bg_ptr(e, row);
    out[1] = b.w == 512 ? bg_ptr(e, row + 0x800) : out[0];
}

// One line of tiles, from tile column tx on, into pixels at..end-1 of dst. Values used for every tile are locals on purpose.
template <int KIND, bool EIGHT> static void draw_tiles(int e, const Bg &b, int tx, int y, Line *dst, int at, int end, const Lut &lut) {
    const u8 *const *pages = mem.bg[e];
    const u8 *rows[2];
    const int tiles = b.w >> 3, wrap = b.wrap ? tiles - 1 : -1, row = y & 7;
    const u32 chars = b.chars, pal_mask = b.pal_mask;
    const u16 *pal = b.pal;
    if (KIND == GFX2D_BG_TEXT) text_rows(e, b, y, rows);
    else rows[0] = rows[1] = bg_ptr(e, b.map + (y >> 3) * tiles * (KIND == GFX2D_BG_AFFINE16 ? 2 : 1));
    for (; at < end; at += 8, tx++) {
        __m128i on = _mm_setzero_si128();
        tx &= wrap;
        if (KIND == GFX2D_BG_TEXT || (u32) tx < (u32) tiles) {
            const u32 entry = KIND == GFX2D_BG_TEXT ? rd16(rows[tx >> 5] + (tx & 31) * 2)
                              : KIND == GFX2D_BG_AFFINE16 ? rd16(rows[0] + tx * 2) : rows[0][tx];
            const int ty = entry & 0x800 ? 7 - row : row;
            const u32 a = chars + (entry & 1023) * (EIGHT ? 64 : 32) + ty * (EIGHT ? 8 : 4);
            const u8 *src = pages[a >> 14 & 31] + (a & (PAGE - 1));
            if (EIGHT) {
                if (rd32(src) | rd32(src + 4))
                    store(dst->colour + at, row256(src, pal + (entry >> 12 & pal_mask) * 256, entry & 0x400, &on));
            } else if (u32 bits = rd32(src)) store(dst->colour + at, row16(bits, lut, entry >> 12, entry & 0x400, &on));
        }
        _mm_storel_epi64((__m128i *) (dst->on + at), on);
    }
}

// Unscaled run of n pixels (n <= 256) starting at picture position x, y, into screen pixels 0..n-1.
static void draw_run(int e, const Bg &b, int x, int y, Line *dst, int n, const Lut &lut) {
    if (b.wrap) y &= b.h - 1, x &= b.w - 1;
    if (y < 0 || y >= b.h) {
        memset(dst->on + 8, 0, n);
        return;
    }
    if (b.kind == GFX2D_BG_TEXT || b.kind == GFX2D_BG_AFFINE16 || b.kind == GFX2D_BG_AFFINE8) {
        const int from = 8 - (x & 7), end = 8 + n;
        if (b.kind == GFX2D_BG_AFFINE16) draw_tiles<GFX2D_BG_AFFINE16, true>(e, b, x >> 3, y, dst, from, end, lut);
        else if (b.kind == GFX2D_BG_AFFINE8) draw_tiles<GFX2D_BG_AFFINE8, true>(e, b, x >> 3, y, dst, from, end, lut);
        else if (b.eight) draw_tiles<GFX2D_BG_TEXT, true>(e, b, x >> 3, y, dst, from, end, lut);
        else draw_tiles<GFX2D_BG_TEXT, false>(e, b, x >> 3, y, dst, from, end, lut);
        return;
    }
    u16 *c = dst->colour + 8;
    u8 *on = dst->on + 8;
    while (n > 0) {
        if (b.wrap) x &= b.w - 1;
        int count = x < 0 ? imin(n, -x) : x < b.w ? imin(n, b.w - x) : n;
        if (x < 0 || x >= b.w) memset(on, 0, count);
        else if (b.kind == GFX2D_BG_BITMAP16) {
            const u8 *src = bg_ptr(e, b.map + (y * b.w + x) * 2);
            for (int i = 0; i < count; i++) {
                int v = (s16) rd16(src + i * 2);
                c[i] = v & 0x7fff, on[i] = (u8) (v >> 15);
            }
        } else {
            const u8 *src = bg_ptr(e, b.map + y * b.w + x);
            for (int i = 0; i < count; i++) c[i] = b.pal[src[i]], on[i] = src[i] ? 0xff : 0;
        }
        x += count, c += count, on += count, n -= count;
    }
}

template <int KIND> static void draw_matrix_kind(int e, const Bg &b, s32 rx, s32 ry, int pa, int pc, Line *dst) {
    const int tiles = b.w >> 3;
    for (int i = 8; i < 8 + 256; i++, rx += pa, ry += pc) {
        int x = rx >> 8, y = ry >> 8;
        if (b.wrap) x &= b.w - 1, y &= b.h - 1;
        else if ((u32) x >= (u32) b.w || (u32) y >= (u32) b.h) {
            dst->on[i] = 0;
            continue;
        }
        if (KIND == GFX2D_BG_BITMAP16) {
            u16 c = rd16(bg_ptr(e, b.map + (y * b.w + x) * 2));
            dst->colour[i] = c & 0x7fff, dst->on[i] = c >> 15 ? 0xff : 0;
            continue;
        }
        const u16 *pal = b.pal;
        u32 c;
        if (KIND == GFX2D_BG_BITMAP8) c = *bg_ptr(e, b.map + y * b.w + x);
        else if (KIND == GFX2D_BG_AFFINE8) {
            u32 t = *bg_ptr(e, b.map + (y >> 3) * tiles + (x >> 3));
            c = *bg_ptr(e, b.chars + t * 64 + (y & 7) * 8 + (x & 7));
        } else {
            u32 t = rd16(bg_ptr(e, b.map + ((y >> 3) * tiles + (x >> 3)) * 2));
            int tx = t & 0x400 ? 7 - (x & 7) : x & 7, ty = t & 0x800 ? 7 - (y & 7) : y & 7;
            c = *bg_ptr(e, b.chars + (t & 1023) * 64 + ty * 8 + tx);
            pal += (t >> 12 & b.pal_mask) * 256;
        }
        dst->colour[i] = pal[c], dst->on[i] = c ? 0xff : 0;
    }
}

static void draw_matrix(int e, const Bg &b, s32 rx, s32 ry, int pa, int pc, Line *dst) {
    switch (b.kind) {
        case GFX2D_BG_AFFINE8: draw_matrix_kind<GFX2D_BG_AFFINE8>(e, b, rx, ry, pa, pc, dst); break;
        case GFX2D_BG_AFFINE16: draw_matrix_kind<GFX2D_BG_AFFINE16>(e, b, rx, ry, pa, pc, dst); break;
        case GFX2D_BG_BITMAP8: draw_matrix_kind<GFX2D_BG_BITMAP8>(e, b, rx, ry, pa, pc, dst); break;
        default: draw_matrix_kind<GFX2D_BG_BITMAP16>(e, b, rx, ry, pa, pc, dst); break;
    }
}

// ---------------------------------------------------------------- state kept from line to line
struct Sprite {
    s16 x;
    u8 y, w, h, box_w, box_h;
    u8 mode, prio, pal;
    bool affine, hflip, vflip, eight, mosaic;
    u16 tile;
    s16 pa, pb, pc, pd;
};

struct Engine {
    s32 ref[2][2];          // running affine position of BG2, BG3
    u32 ref_reg[2][2];      // register values it came from
    s32 ref_block[2][2];    // the same at the first line of the current mosaic block
    bool ref_step[2];       // drawn on the last line: moves on before the next one
    bool win_v[2], win_h[2];  // window comparators
    u8 bg_mosaic_y, bg_mosaic_max, obj_mosaic_y, obj_mosaic_max;
    u8 layers[2];           // layer switches of the last two lines
    bool capture;           // display capture runs in this frame (main engine)
    bool line192_done;
    // Decoded sprites
    alignas(16) u8 oam[1024];
    bool oam_ready;
    Sprite spr[128];
    u8 count[192];
    u8 list[192][128];      // sprites on each line, front first
    Gfx2dLine line[192];
};
static Engine engines[2];

static inline const u8 *regs(int e) { return hw_io + e * 0x1000; }

static void decode_sprite(const u8 *oam, int i, Sprite *s) {
    static const u8 width[3][4] = {{8, 16, 32, 64}, {16, 32, 32, 64}, {8, 8, 16, 32}};
    static const u8 height[3][4] = {{8, 16, 32, 64}, {8, 8, 16, 32}, {16, 32, 32, 64}};
    u16 a0 = rd16(oam + i * 8), a1 = rd16(oam + i * 8 + 2), a2 = rd16(oam + i * 8 + 4);
    int shape = a0 >> 14, size = a1 >> 14;
    s->x = a1 & 0x1ff;
    if (s->x >= 256) s->x -= 512;
    s->y = a0 & 0xff;
    s->w = shape < 3 ? width[shape][size] : 8;  // the invalid shape 3 draws as 8x8
    s->h = shape < 3 ? height[shape][size] : 8;
    s->affine = a0 & 0x100;
    bool twice = s->affine && a0 & 0x200;
    s->box_w = twice ? s->w * 2 : s->w;
    s->box_h = twice ? s->h * 2 : s->h;
    s->mode = a0 >> 10 & 3;
    s->mosaic = a0 & 0x1000;
    s->eight = a0 & 0x2000;
    s->hflip = !s->affine && a1 & 0x1000;
    s->vflip = !s->affine && a1 & 0x2000;
    s->tile = a2 & 1023;
    s->prio = a2 >> 10 & 3;
    s->pal = a2 >> 12;
    const u8 *m = oam + (a1 >> 9 & 31) * 32 + 6;
    s->pa = (s16) rd16(m), s->pb = (s16) rd16(m + 8), s->pc = (s16) rd16(m + 16), s->pd = (s16) rd16(m + 24);
}

static bool sprite_hidden(const u8 *oam, int i) { return (oam[i * 8 + 1] & 3) == 2; }

static bool oam_same(const u8 *a, const u8 *b) {
    __m128i diff = _mm_setzero_si128();
    for (int i = 0; i < 1024; i += 64) {
        __m128i d0 = _mm_xor_si128(load(a + i), load(b + i)), d1 = _mm_xor_si128(load(a + i + 16), load(b + i + 16));
        __m128i d2 = _mm_xor_si128(load(a + i + 32), load(b + i + 32)), d3 = _mm_xor_si128(load(a + i + 48), load(b + i + 48));
        diff = _mm_or_si128(diff, _mm_or_si128(_mm_or_si128(d0, d1), _mm_or_si128(d2, d3)));
    }
    return _mm_movemask_epi8(_mm_cmpeq_epi8(diff, _mm_setzero_si128())) == 0xffff;
}

static void update_sprites(int e) {
    Engine &g = engines[e];
    const u8 *oam = hw_oam + e * 0x400;
    if (g.oam_ready && oam_same(oam, g.oam)) return;
    memcpy(g.oam, oam, 1024);
    g.oam_ready = true;
    memset(g.count, 0, sizeof g.count);
    for (int i = 0; i < 128; i++) decode_sprite(g.oam, i, &g.spr[i]);
    for (int prio = 0; prio < 4; prio++)
        for (int i = 0; i < 128; i++) {
            const Sprite &s = g.spr[i];
            if (s.prio != prio || sprite_hidden(g.oam, i)) continue;
            if (s.x + s.box_w <= 0 && !gfx2d_obj_time_limit) continue;
            for (int k = 0; k < s.box_h; k++) {
                int y = (s.y + k) & 0xff;
                if (y < 192) g.list[y][g.count[y]++] = (u8) i;
            }
        }
}

// ---------------------------------------------------------------- sprites on one line
enum { MARGIN = 128, OBJ_SEMI = 0x80, OBJ_ON = 0x40 };
// obj_attr: bits 0-1 priority, 2-5 alpha of bitmap sprites (never 0) or 0, 6 pixel present, 7 blends as first target
alignas(16) static u16 obj_colour[MARGIN + 256 + MARGIN];
alignas(16) static u8 obj_attr[MARGIN + 256 + MARGIN];
alignas(16) static u8 obj_window[MARGIN + 256 + MARGIN];
static u8 obj_mosaic[256];  // 1: the pixel belongs to a sprite with mosaic. Only used on lines with such sprites

struct ObjSetup {
    int e;
    u32 dispcnt;
    const u16 *pal;         // standard
    const u16 *ext;         // or NULL
    const Lut *lut;
};

// Byte offset of the sprite's first pixel row, and of the next row (tiles: next tile row).
static u32 sprite_address(int e, u32 dispcnt, const Sprite &s, u32 *stride) {
    if (s.mode == GFX2D_OBJ_BITMAP) {
        if (dispcnt & 0x40) {
            *stride = s.w * 2;
            return s.tile << (dispcnt >> 22 & 1 && !e ? 8 : 7);
        }
        u32 mask = dispcnt & 0x20 ? 31 : 15;
        *stride = dispcnt & 0x20 ? 512 : 256;
        return (s.tile & mask) * 0x10 + (s.tile & ~mask) * 0x80;
    }
    if (dispcnt & 0x10) {
        *stride = (s.w >> 3) * (s.eight ? 64 : 32);
        return s.tile << (5 + (dispcnt >> 20 & 3));
    }
    *stride = 32 * 32;
    return (s.eight ? s.tile & ~1 : s.tile) * 32;
}

// One pixel of the picture: colour, or -1 where transparent.
template <int DEPTH> static inline int sprite_pixel(const ObjSetup &o, const u16 *pal, u32 base, u32 stride, int x, int y) {
    if (DEPTH == 16) {
        int c = rd16(obj_ptr(o.e, base + y * stride + x * 2));
        return c >> 15 ? c & 0x7fff : -1;
    }
    if (DEPTH == 8) {
        u32 c = *obj_ptr(o.e, base + (y >> 3) * stride + (x >> 3) * 64 + (y & 7) * 8 + (x & 7));
        return c ? pal[c] : -1;
    }
    u32 c = *obj_ptr(o.e, base + (y >> 3) * stride + (x >> 3) * 32 + (y & 7) * 4 + (x >> 1 & 3));
    c = x & 1 ? c >> 4 : c & 15;
    return c ? pal[c] : -1;
}

template <int DEPTH>
static void draw_sprite_slow(const ObjSetup &o, const Sprite &s, const u16 *pal, u32 base, u32 stride, int ly, int attr, bool mosaic) {
    int first = imax(0, -s.x), last = imin(s.box_w, 256 - s.x);
    s32 rx = 0, ry = 0;
    if (s.affine) {
        int dy = ly - s.box_h / 2, dx = -(s.box_w / 2);
        rx = dx * s.pa + dy * s.pb + (s.w << 7);
        ry = dx * s.pc + dy * s.pd + (s.h << 7);
    }
    for (int i = first; i < last; i++) {
        int px = i, py = ly, x = s.x + i;
        if (s.affine) {
            px = (rx + i * s.pa) >> 8, py = (ry + i * s.pc) >> 8;
            if ((u32) px >= s.w || (u32) py >= s.h) continue;
        } else {
            if (s.hflip) px = s.w - 1 - px;
            if (s.vflip) py = s.h - 1 - py;
        }
        int c = sprite_pixel<DEPTH>(o, pal, base, stride, px, py);
        if (s.mode == GFX2D_OBJ_WINDOW) {  // GUESS: no horizontal mosaic for sprite windows
            if (c >= 0) obj_window[MARGIN + x] = 1;
            continue;
        }
        if (c < 0) {
            // Without any opaque pixel the rearmost sprite decides if the place takes part in the mosaic
            if (mosaic && !(obj_attr[MARGIN + x] & OBJ_ON) && !(obj_mosaic[x] & 2)) obj_mosaic[x] = s.mosaic | 2;
            continue;
        }
        obj_colour[MARGIN + x] = (u16) c, obj_attr[MARGIN + x] = (u8) attr;
        if (mosaic) obj_mosaic[x] = s.mosaic;
    }
}

// pal: 256 colours for 8-bit tiles. 4-bit tiles use the table.
static void draw_sprite_fast(const ObjSetup &o, const Sprite &s, const u16 *pal, u32 base, u32 stride, int ly, int attr) {
    if (s.vflip) ly = s.h - 1 - ly;
    u32 step = s.eight ? 64 : 32;
    u32 a = base + (ly >> 3) * stride + (ly & 7) * (s.eight ? 8 : 4);
    int tiles = s.w >> 3;
    const __m128i at = _mm_set1_epi8((char) attr);
    for (int t = 0; t < tiles; t++) {
        int x = s.x + t * 8;
        if (x <= -8) continue;
        if (x >= 256) break;
        const u8 *src = obj_ptr(o.e, a + (s.hflip ? tiles - 1 - t : t) * step);
        __m128i c, on;
        if (s.eight) {
            if (!(rd32(src) | rd32(src + 4))) continue;
            c = row256(src, pal, s.hflip, &on);
        } else {
            u32 bits = rd32(src);
            if (!bits) continue;
            c = row16(bits, *o.lut, s.pal, s.hflip, &on);
        }
        u16 *d = obj_colour + MARGIN + x;
        u8 *f = obj_attr + MARGIN + x;
        store(d, select(_mm_unpacklo_epi8(on, on), c, load(d)));
        _mm_storel_epi64((__m128i *) f, select(on, at, _mm_loadl_epi64((const __m128i *) f)));
    }
}

// Returns bits: 0..3 priorities present, 4 blending sprites present, 5 sprite window present.
static int draw_sprites(int e, int y, u32 dispcnt, int mosaic_w, const Lut *lut) {
    Engine &g = engines[e];
    int count = g.count[y], found = 0;
    if (!count) return 0;
    ObjSetup o = {e, dispcnt, (const u16 *) (hw_pal + e * 0x400 + 0x200),
                  dispcnt >> 31 ? (const u16 *) mem.obj_ext[e] : NULL, lut};
    memset(obj_attr + MARGIN, 0, 256);
    memset(obj_window + MARGIN, 0, 256);

    u32 skip[4] = {};
    if (gfx2d_obj_time_limit) {
        // GUESS: GBATEK gives the rule for the GBA (n cycles, 10 + 2n for rotated sprites) and only the line timing for
        // the DS (256 of 355 dots visible, 6 cycles per dot). The DS totals below follow from both.
        int left = dispcnt & 0x800000 ? 256 * 6 - 6 : 355 * 6 - 6;
        u32 here[4] = {};
        for (int k = 0; k < count; k++) here[g.list[y][k] >> 5] |= 1u << (g.list[y][k] & 31);
        for (int i = 0; i < 128; i++) {
            if (!(here[i >> 5] >> (i & 31) & 1)) continue;
            left -= g.spr[i].affine ? 10 + g.spr[i].box_w * 2 : g.spr[i].w;
            if (left < 0) skip[i >> 5] |= 1u << (i & 31);
        }
    }

    bool mosaic = false;
    for (int k = 0; k < count && mosaic_w > 1; k++) mosaic |= g.spr[g.list[y][k]].mosaic;
    if (mosaic) memset(obj_mosaic, 0, 256);

    for (int k = count - 1; k >= 0; k--) {
        int i = g.list[y][k];
        const Sprite &s = g.spr[i];
        if (skip[i >> 5] >> (i & 31) & 1 || s.x + s.box_w <= 0) continue;
        int ly = (y - s.y) & 0xff, attr = s.prio | OBJ_ON;
        if (s.mosaic) ly = imax(0, ly - g.obj_mosaic_y);  // stops at the sprite's top row
        if (s.mode == GFX2D_OBJ_WINDOW) {
            if (!(dispcnt & 0x8000)) continue;
            found |= 32;
        } else found |= 1 << s.prio;
        if (s.mode == GFX2D_OBJ_BLEND) attr |= OBJ_SEMI, found |= 16;
        u32 stride, base = sprite_address(e, dispcnt, s, &stride);
        if (s.mode == GFX2D_OBJ_BITMAP) {
            if (!s.pal || (dispcnt & 0x60) == 0x60) continue;  // alpha 0 and the reserved mapping show nothing
            attr |= OBJ_SEMI | s.pal << 2, found |= 16;
            draw_sprite_slow<16>(o, s, NULL, base, stride, ly, attr, mosaic);
        } else if (s.eight) {
            const u16 *pal = o.ext ? o.ext + s.pal * 256 : o.pal;
            if (s.affine || mosaic || s.mode == GFX2D_OBJ_WINDOW) draw_sprite_slow<8>(o, s, pal, base, stride, ly, attr, mosaic);
            else draw_sprite_fast(o, s, pal, base, stride, ly, attr);
        } else {
            if (s.affine || mosaic || s.mode == GFX2D_OBJ_WINDOW) draw_sprite_slow<4>(o, s, o.pal + s.pal * 16, base, stride, ly, attr, mosaic);
            else draw_sprite_fast(o, s, NULL, base, stride, ly, attr);
        }
    }
    // Horizontal mosaic works on the finished sprite line: inside a run of marked pixels the first one of each block counts.
    // GUESS: right for sprites that do not overlap (checked), not always where mosaic sprites overlap. The game keeps the
    // sprite mosaic size at 0.
    for (int x = 1; x < 256 && mosaic; x++)
        if (x % mosaic_w && obj_mosaic[x] & obj_mosaic[x - 1] & 1)
            obj_colour[MARGIN + x] = obj_colour[MARGIN + x - 1], obj_attr[MARGIN + x] = obj_attr[MARGIN + x - 1];
    return found;
}

// ---------------------------------------------------------------- windows
// The DS compares the line and pixel counters with the window edges. The right or bottom edge wins when both match,
// and the state stays until the next match, also into the next line or frame.
static void window_lines(int e, int line) {
    const u8 *io = regs(e);
    line &= 0xff;
    for (int w = 0; w < 2; w++) {
        int bottom = io[0x44 + w * 2], top = io[0x45 + w * 2];
        if (line == bottom) engines[e].win_v[w] = false;
        else if (line == top) engines[e].win_v[w] = true;
    }
}

static void window_span(Engine &g, const u8 *io, int w, s16 *span) {
    int right = io[0x40 + w * 2], left = io[0x41 + w * 2];
    bool open = g.win_h[w];
    span[0] = span[1] = span[2] = span[3] = 0;
    if (g.win_v[w]) {
        if (open) span[1] = (s16) right;
        if (left > right) span[2] = (s16) left, span[3] = 256;
        else if (left < right && !open) span[0] = (s16) left, span[1] = (s16) right;
    }
    g.win_h[w] = left > right;
}

// ---------------------------------------------------------------- putting the layers together
static Line bg_line[4];
static Lut lut_bg, lut_obj;
alignas(16) static u8 win_mask[256];
alignas(16) static u16 top_c[256], sec_c[256];  // front pixel and the one behind it
alignas(16) static u8 top_a[256], sec_a[256];   // layer bit 0..5 (BLDCNT order), bit 7 = OBJ_SEMI
alignas(16) static u16 plane[3][256];           // 6-bit red, green, blue
alignas(16) static u16 plane3d[4][256];         // the same for the 3D picture, and its alpha (5 bits)
alignas(16) static u8 present3d[256];

struct Pushed {
    const u16 *colour;
    const u8 *on;  // 0xff per pixel; sprites: attributes
    int layer;  // 0..3 BG, 4..7 sprites with priority 0..3
};

template <bool WINDOW, bool SECOND> static void push_layer(const Pushed &p) {
    const bool obj = p.layer >= 4;
    const __m128i id = _mm_set1_epi8((char) (obj ? 0x10 : 1 << p.layer)), semi = _mm_set1_epi8((char) OBJ_SEMI);
    const __m128i want = _mm_set1_epi8((char) (OBJ_ON | (p.layer & 3))), key = _mm_set1_epi8(OBJ_ON | 3);
    for (int x = 0; x < 256; x += 16) {
        __m128i m = load(p.on + x), a = id;
        if (obj) {
            a = _mm_or_si128(a, _mm_and_si128(m, semi));
            m = _mm_cmpeq_epi8(_mm_and_si128(m, key), want);
        }
        if (WINDOW) m = _mm_and_si128(m, _mm_cmpeq_epi8(_mm_and_si128(load(win_mask + x), id), id));
        if (!_mm_movemask_epi8(m)) continue;
        __m128i m0 = _mm_unpacklo_epi8(m, m), m1 = _mm_unpackhi_epi8(m, m);
        __m128i c0 = load(p.colour + x), c1 = load(p.colour + x + 8);
        __m128i t0 = load(top_c + x), t1 = load(top_c + x + 8), ta = load(top_a + x);
        if (SECOND) {
            store(sec_c + x, select(m0, t0, load(sec_c + x)));
            store(sec_c + x + 8, select(m1, t1, load(sec_c + x + 8)));
            store(sec_a + x, select(m, ta, load(sec_a + x)));
        }
        store(top_c + x, select(m0, c0, t0));
        store(top_c + x + 8, select(m1, c1, t1));
        store(top_a + x, select(m, a, ta));
    }
}

static void split_3d(const u32 *src, int scroll) {
    alignas(16) u32 moved[256];
    if (scroll) {
        for (int x = 0; x < 256; x++) {
            int sx = (x + scroll) & 511;
            moved[x] = sx < 256 ? src[sx] : 0;
        }
        src = moved;
    }
    const __m128i six = _mm_set1_epi32(0x3f);
    for (int x = 0; x < 256; x += 8) {
        __m128i a = load(src + x), b = load(src + x + 4);
#define CHANNEL(shift) _mm_packs_epi32(_mm_and_si128(_mm_srli_epi32(a, shift), six), _mm_and_si128(_mm_srli_epi32(b, shift), six))
        store(plane3d[0] + x, CHANNEL(2));
        store(plane3d[1] + x, CHANNEL(10));
        store(plane3d[2] + x, CHANNEL(18));
#undef CHANNEL
        __m128i al = _mm_packs_epi32(_mm_srli_epi32(a, 27), _mm_srli_epi32(b, 27));
        store(plane3d[3] + x, al);
        __m128i on = _mm_cmpgt_epi16(al, _mm_setzero_si128());
        _mm_storel_epi64((__m128i *) (present3d + x), _mm_packs_epi16(on, on));
    }
}

static inline void expand(__m128i c, __m128i *out) {
    const __m128i m = _mm_set1_epi16(0x3e);
    out[0] = _mm_and_si128(_mm_slli_epi16(c, 1), m);
    out[1] = _mm_or_si128(_mm_and_si128(_mm_srli_epi16(c, 4), m), _mm_srli_epi16(c, 15));
    out[2] = _mm_and_si128(_mm_srli_epi16(c, 9), m);
}

static inline __m128i widen(const u8 *p) { return _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *) p), _mm_setzero_si128()); }

static inline void write_pixels(u32 *out, __m128i r, __m128i g, __m128i b) {
#define TO8(v) _mm_or_si128(_mm_slli_epi16(v, 2), _mm_srli_epi16(v, 4))
    __m128i rg = _mm_or_si128(TO8(r), _mm_slli_epi16(TO8(g), 8));
    __m128i ba = _mm_or_si128(TO8(b), _mm_set1_epi16((s16) 0xff00));
#undef TO8
    store(out, _mm_unpacklo_epi16(rg, ba));
    store(out + 4, _mm_unpackhi_epi16(rg, ba));
}

// Colours of the front pixels, with all colour effects, into plane[].
static void colour_effects(u16 bldcnt, int eva, int evb, int evy, bool has3d, bool blends) {
    const int mode = bldcnt >> 6 & 3;
    const __m128i zero = _mm_setzero_si128(), one = _mm_set1_epi16(1), bit7 = _mm_set1_epi16(0x80), max6 = _mm_set1_epi16(63);
    const __m128i first = _mm_set1_epi16(bldcnt & 0x3f), second = _mm_set1_epi16(bldcnt >> 8 & 0x3f);
    const __m128i va = _mm_set1_epi16((s16) eva), vb = _mm_set1_epi16((s16) evb), vy = _mm_set1_epi16((s16) evy);
    for (int x = 0; x < 256; x += 8) {
        __m128i t[3], s[3];
        __m128i ta = widen(top_a + x);
        expand(load(top_c + x), t);
        __m128i top3d = zero;
        if (has3d) {
            top3d = _mm_cmpeq_epi16(ta, one);
            for (int k = 0; k < 3; k++) t[k] = select(top3d, load(plane3d[k] + x), t[k]);
        }
        __m128i done = zero;  // pixels that already got an effect
        if (blends) {
            __m128i sa = widen(sec_a + x);
            __m128i pair = _mm_cmpgt_epi16(_mm_and_si128(sa, second), zero);
            __m128i is_obj = _mm_and_si128(pair, _mm_cmpeq_epi16(_mm_and_si128(ta, bit7), bit7));
            __m128i is_3d = _mm_and_si128(pair, top3d);
            done = _mm_or_si128(is_obj, is_3d);
            __m128i mix = is_obj;
            if (mode == 1) {
                __m128i on = _mm_cmpgt_epi16(_mm_and_si128(ta, first), zero);
                on = _mm_and_si128(on, _mm_cmpgt_epi16(_mm_and_si128(widen(win_mask + x), _mm_set1_epi16(0x20)), zero));
                mix = _mm_or_si128(mix, _mm_and_si128(_mm_and_si128(on, pair), _mm_andnot_si128(top3d, _mm_set1_epi16(-1))));
            }
            __m128i any = _mm_or_si128(mix, is_3d);
            if (_mm_movemask_epi8(any)) {
                expand(load(sec_c + x), s);
                if (has3d) {
                    __m128i sec3d = _mm_cmpeq_epi16(sa, one);
                    for (int k = 0; k < 3; k++) s[k] = select(sec3d, load(plane3d[k] + x), s[k]);
                }
                __m128i at = widen(obj_attr + MARGIN + x);
                __m128i alpha = _mm_and_si128(_mm_srli_epi16(at, 2), _mm_set1_epi16(15));
                __m128i bitmap = _mm_and_si128(is_obj, _mm_cmpgt_epi16(alpha, zero));
                __m128i ea = select(bitmap, _mm_add_epi16(alpha, one), va);
                __m128i eb = select(bitmap, _mm_sub_epi16(_mm_set1_epi16(15), alpha), vb);
                __m128i a3 = load(plane3d[3] + x), b3 = _mm_sub_epi16(_mm_set1_epi16(31), a3);
                a3 = _mm_add_epi16(a3, one);
                for (int k = 0; k < 3; k++) {
                    __m128i v = _mm_add_epi16(_mm_mullo_epi16(t[k], ea), _mm_mullo_epi16(s[k], eb));
                    v = _mm_min_epi16(_mm_srli_epi16(_mm_add_epi16(v, _mm_set1_epi16(8)), 4), max6);
                    if (has3d) {
                        __m128i w = _mm_add_epi16(_mm_mullo_epi16(t[k], a3), _mm_mullo_epi16(s[k], b3));
                        v = select(is_3d, _mm_srli_epi16(_mm_add_epi16(w, _mm_set1_epi16(16)), 5), v);
                    }
                    t[k] = select(any, v, t[k]);
                }
            }
        }
        if (mode >= 2) {
            __m128i on = _mm_cmpgt_epi16(_mm_and_si128(ta, first), zero);
            on = _mm_and_si128(on, _mm_cmpgt_epi16(_mm_and_si128(widen(win_mask + x), _mm_set1_epi16(0x20)), zero));
            on = _mm_andnot_si128(done, on);
            for (int k = 0; k < 3; k++) {
                __m128i v;
                if (mode == 2) v = _mm_add_epi16(t[k], _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(max6, t[k]), vy), _mm_set1_epi16(8)), 4));
                else v = _mm_sub_epi16(t[k], _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(t[k], vy), _mm_set1_epi16(7)), 4));
                t[k] = select(on, v, t[k]);
            }
        }
        for (int k = 0; k < 3; k++) store(plane[k] + x, t[k]);
    }
}

// ---------------------------------------------------------------- display capture
static void capture_line(int y, u32 cnt, u32 dispcnt, const u32 *line3d) {
    static const s16 widths[4] = {128, 256, 256, 256}, heights[4] = {128, 64, 128, 192};
    int w = widths[cnt >> 20 & 3], h = heights[cnt >> 20 & 3], bank = cnt >> 16 & 3;
    if (y >= h) return;
    u8 *dst = lcdc_bank(bank);
    if (!dst) return;
    u32 to = (cnt >> 18 & 3) * 0x4000 + y * w;  // in pixels, wraps in the bank
    u16 a[256], b[256];
    bool use_a = (cnt >> 29 & 3) != 1, use_b = (cnt >> 29 & 3) != 0;
    if (use_a) {
        if (cnt & 0x1000000) {  // the 3D picture alone, moved by BG0HOFS also when BG0 is off
            const int scroll = rd16(hw_io + 0x10);
            for (int x = 0; x < w; x++) {
                int sx = (x + scroll) & 511;
                u32 c = line3d && sx < 256 ? line3d[sx] : 0;
                a[x] = (c >> 3 & 0x1f) | (c >> 6 & 0x3e0) | (c >> 9 & 0x7c00) | (c >> 27 ? 0x8000 : 0);
            }
        } else
            for (int x = 0; x < w; x++) a[x] = 0x8000 | plane[0][x] >> 1 | plane[1][x] >> 1 << 5 | plane[2][x] >> 1 << 10;
    }
    if (use_b) {
        const u8 *src = cnt & 0x2000000 ? NULL : lcdc_bank(dispcnt >> 18 & 3);  // the main memory source is not supported
        u32 from = ((dispcnt >> 16 & 3) == 2 ? 0 : (cnt >> 26 & 3) * 0x4000) + y * 256;
        for (int x = 0; x < w; x++) b[x] = src ? rd16(src + ((from + x) & 0xffff) * 2) : 0;
    }
    if (use_a && use_b) {
        u32 eva = imin(cnt & 31, 16), evb = imin(cnt >> 8 & 31, 16);
        for (int x = 0; x < w; x++) {
            u32 fa = a[x] >> 15 ? eva : 0, fb = b[x] >> 15 ? evb : 0, c = fa || fb ? 0x8000 : 0;
            for (int k = 0; k < 15; k += 5) c |= imin(31, ((a[x] >> k & 31) * fa + (b[x] >> k & 31) * fb + 8) >> 4) << k;
            a[x] = (u16) c;
        }
    }
    const u16 *res = use_a ? a : b;
    // The game shows bank C as sub BG and bank D as sub OBJ in the next frame. On the DS that is the same memory; here
    // it is a second copy, kept equal unless another bank is mapped there now.
    u8 *copy = bank == 2 && mem.bg[1][0] == zero_page && mem.bg[1][2] == zero_page ? hw_vram + 0x200000
               : bank == 3 && mem.obj[1][0] == zero_page ? hw_vram + 0x600000 : NULL;
    for (int x = 0; x < w; x++) {
        u32 at = ((to + x) & 0xffff) * 2;
        memcpy(dst + at, &res[x], 2);
        if (copy) memcpy(copy + at, &res[x], 2);
    }
}

// ---------------------------------------------------------------- frame and line
extern "C" void gfx2d_frame_end(void) {
    for (int e = 0; e < 2; e++) {
        if (!engines[e].line192_done) window_lines(e, 192);
        engines[e].line192_done = true;
        if (engines[e].capture) hw_io[0x67] &= 0x7f;
        engines[e].capture = false;
    }
}

extern "C" void gfx2d_frame_begin(void) {
    update_banks();
    for (int e = 0; e < 2; e++) {
        Engine &g = engines[e];
        const u8 *io = regs(e);
        // Lines without a picture. Registers are assumed to have changed at the start of the vertical blank.
        for (int line = g.line192_done ? 193 : 192; line < 263; line++) window_lines(e, line);
        g.line192_done = false;
        g.capture = false;
        for (int i = 0; i < 2; i++)
            for (int k = 0; k < 2; k++) {
                g.ref_reg[i][k] = rd32(io + 0x28 + i * 16 + k * 4);
                g.ref[i][k] = (s32) (g.ref_reg[i][k] << 4) >> 4;
            }
        g.ref_step[0] = g.ref_step[1] = false;
        g.layers[0] = g.layers[1] = io[1];
    }
}

struct Kept {
    bool win_v[2], win_h[2], capture, line192_done;
};
static Kept kept[32][2];

extern "C" void gfx2d_state_save(int slot) {
    for (int e = 0; e < 2; e++) {
        const Engine &g = engines[e];
        kept[slot][e] = {{g.win_v[0], g.win_v[1]}, {g.win_h[0], g.win_h[1]}, g.capture, g.line192_done};
    }
}

extern "C" void gfx2d_state_load(int slot) {
    for (int e = 0; e < 2; e++) {
        Engine &g = engines[e];
        const Kept &k = kept[slot][e];
        for (int w = 0; w < 2; w++) g.win_v[w] = k.win_v[w], g.win_h[w] = k.win_h[w];
        g.capture = k.capture, g.line192_done = k.line192_done;
    }
}

extern "C" void gfx2d_state_drop(int) {}

static void white_line(u32 *out) { memset(out, 0xff, 256 * 4); }

extern "C" void gfx2d_line(int e, int y, const uint32_t *line3d, uint32_t *out) {
    Engine &g = engines[e];
    const u8 *io = regs(e);
    const u32 dispcnt = rd32(io);
    const u16 mosaic = rd16(io + 0x4c), bright = rd16(io + 0x6c), bldcnt = rd16(io + 0x50);
    if (y < 0 || y > 191) return;
    update_banks();

    // Counters that run on every line, whatever is shown.
    window_lines(e, y);
    if (y == 0 || g.bg_mosaic_y >= g.bg_mosaic_max) g.bg_mosaic_y = 0, g.bg_mosaic_max = mosaic >> 4 & 15;
    else g.bg_mosaic_y++;
    if (y == 0 || g.obj_mosaic_y >= g.obj_mosaic_max) g.obj_mosaic_y = 0, g.obj_mosaic_max = mosaic >> 12;
    else g.obj_mosaic_y++;
    // A position written between two lines counts for the line that just ended, so the step to this line comes after it.
    // A write of the same value cannot be seen here. The game writes positions in the vertical blank only.
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 2; k++) {
            u32 v = rd32(io + 0x28 + i * 16 + k * 4);
            if (v != g.ref_reg[i][k]) g.ref_reg[i][k] = v, g.ref[i][k] = (s32) (v << 4) >> 4;
            if (g.ref_step[i]) g.ref[i][k] += (s16) rd16(io + 0x22 + i * 16 + k * 4);
        }
        g.ref_step[i] = false;
        if (g.bg_mosaic_y == 0) memcpy(g.ref_block[i], g.ref[i], sizeof g.ref[i]);
    }

    Gfx2dLine &rec = g.line[y];
    memset(&rec, 0, sizeof rec);
    rec.dispcnt = dispcnt, rec.bldcnt = bldcnt, rec.master_bright = bright;
    const u16 bldalpha = rd16(io + 0x52), bldy = rd16(io + 0x54);
    const int eva = imin(bldalpha & 31, 16), evb = imin(bldalpha >> 8 & 31, 16), evy = imin(bldy & 31, 16);
    rec.eva = (u8) eva, rec.evb = (u8) evb, rec.evy = (u8) evy;
    rec.windows = dispcnt >> 13 & 7;
    rec.in0 = io[0x48] & 0x3f, rec.in1 = io[0x49] & 0x3f, rec.out = io[0x4a] & 0x3f, rec.objwin = io[0x4b] & 0x3f;
    for (int w = 0; w < 2; w++) window_span(g, io, w, rec.win[w]);

    // A layer switched on in the middle of the picture appears two lines later, switched off it is gone at once.
    const u8 switches = g.layers[0] & g.layers[1];
    g.layers[0] = g.layers[1], g.layers[1] = (u8) (dispcnt >> 8);

    if (!out) {  // only the notes for gfx2d_layers
        const u8 show = dispcnt >> 8 & 0xf & switches;
        for (int n = 0; n < 4; n++) {
            if (!(show >> n & 1)) continue;
            Bg b;
            const u16 cnt = rd16(io + 8 + n * 2);
            const bool blocks = cnt & 0x40;
            setup_bg(e, n, dispcnt, cnt, &b);
            if (b.kind == GFX2D_BG_OFF) continue;
            if (b.kind == GFX2D_BG_3D) rec.bg_x[0] = (rd16(io + 0x10) & 511) << 8, rec.bg_y[0] = y << 8;
            else if (b.kind == GFX2D_BG_TEXT) {
                rec.bg_x[n] = (rd16(io + 0x10 + n * 4) & 511) << 8;
                rec.bg_y[n] = ((rd16(io + 0x12 + n * 4) + y - (blocks ? g.bg_mosaic_y : 0)) & 511) << 8;
            } else {
                const s32 *ref = blocks ? g.ref_block[n - 2] : g.ref[n - 2];
                rec.bg_x[n] = ref[0], rec.bg_y[n] = ref[1];
                g.ref_step[n - 2] = true;
            }
        }
        return;
    }

    const int display = dispcnt >> 16 & (e ? 1 : 3);
    const u32 capcnt = rd32(hw_io + 0x64);
    if (e == 0 && y == 0) g.capture = capcnt >> 31;
    const bool capture = e == 0 && g.capture;
    const bool blank = dispcnt & 0x80, off = e && !(hw_io[0x305] & 2);
    if (off || (blank && !capture && display == 1) || (display == 0 && !capture)) {
        // Master brightness still darkens a forced blank, but not a switched off display.
        // GUESS: an engine without power (POWCNT) is white.
        if (off || !display || (bright >> 14) != 2) return white_line(out);
        int level = 63 - ((63 * imin(bright & 31, 16) + 15) >> 4);
        level = level << 2 | level >> 4;
        memset(out, level, 256 * 4);
        for (int x = 0; x < 256; x++) out[x] |= 0xff000000;
        return;
    }

    const bool draw = display == 1 || capture;
    if (draw && blank) {
        for (int k = 0; k < 3; k++)
            for (int x = 0; x < 256; x++) plane[k][x] = 63;
    } else if (draw) {
        Bg bg[4];
        Pushed order[8];
        int layers = 0, sprites = 0;
        bool has3d = false, lut_ready = false;
        u8 show = dispcnt >> 8 & 0x1f & switches;

        if (show & 0x10) {
            make_lut(hw_pal + e * 0x400 + 0x200, &lut_obj);
            update_sprites(e);
            sprites = draw_sprites(e, y, dispcnt, (mosaic >> 8 & 15) + 1, &lut_obj);
        }

        // Which layers can be seen anywhere on this line
        const bool window = rec.windows != 0;
        if (window) {
            memset(win_mask, rec.out, 256);
            if (rec.windows & 4 && sprites & 32)
                for (int x = 0; x < 256; x++)
                    if (obj_window[MARGIN + x]) win_mask[x] = rec.objwin;
            for (int w = 1; w >= 0; w--)
                if (rec.windows >> w & 1)
                    for (int k = 0; k < 4; k += 2) memset(win_mask + rec.win[w][k], w ? rec.in1 : rec.in0, rec.win[w][k + 1] - rec.win[w][k]);
        } else memset(win_mask, 0x3f, 256);

        for (int n = 0; n < 4; n++) {
            u16 cnt = rd16(io + 8 + n * 2);
            if (!(show >> n & 1)) continue;
            setup_bg(e, n, dispcnt, cnt, &bg[n]);
            const Bg &b = bg[n];
            Line *dst = &bg_line[n];
            if (b.kind == GFX2D_BG_OFF) {
                show &= ~(1 << n);
                continue;
            }
            if (b.kind == GFX2D_BG_3D) {
                int scroll = rd16(io + 0x10) & 511;
                rec.bg_x[0] = scroll << 8, rec.bg_y[0] = y << 8;
                if (line3d) split_3d(line3d, scroll), has3d = true;
                else show &= ~1;
                continue;
            }
            if (!b.eight && !lut_ready) make_lut(hw_pal + e * 0x400, &lut_bg), lut_ready = true;
            const bool blocks = cnt & 0x40;
            if (b.kind == GFX2D_BG_TEXT) {
                int sx = rd16(io + 0x10 + n * 4) & 511, sy = (rd16(io + 0x12 + n * 4) + y - (blocks ? g.bg_mosaic_y : 0)) & 511;
                rec.bg_x[n] = sx << 8, rec.bg_y[n] = sy << 8;
                draw_run(e, b, sx, sy, dst, 256, lut_bg);
            } else {
                const u8 *m = io + n * 16;
                const s16 pa = (s16) rd16(m), pc = (s16) rd16(m + 4);
                const s32 *ref = blocks ? g.ref_block[n - 2] : g.ref[n - 2];
                const s32 rx = ref[0], ry = ref[1];
                rec.bg_x[n] = rx, rec.bg_y[n] = ry;
                if (pa == 256 && pc == 0) draw_run(e, b, rx >> 8, ry >> 8, dst, 256, lut_bg);
                else draw_matrix(e, b, rx, ry, pa, pc, dst);
                g.ref_step[n - 2] = true;
            }
            int size = (mosaic & 15) + 1;
            if (blocks && size > 1)
                for (int x = 0; x < 256; x += size)
                    for (int k = x + 1; k < x + size && k < 256; k++) dst->colour[8 + k] = dst->colour[8 + x], dst->on[8 + k] = dst->on[8 + x];
        }

        // Back to front: priority 3 first, inside a priority BG3 first and sprites last
        for (int prio = 3; prio >= 0; prio--) {
            for (int n = 3; n >= 0; n--)
                if (show >> n & 1 && (io[8 + n * 2] & 3) == prio)
                    order[layers++] = {bg_line[n].colour + 8, bg[n].kind == GFX2D_BG_3D ? present3d : bg_line[n].on + 8, n};
            if (sprites >> prio & 1) order[layers++] = {obj_colour + MARGIN, obj_attr + MARGIN, 4 + prio};
        }

        const int mode = bldcnt >> 6 & 3;
        const bool blends = bldcnt & 0x3f00 && (mode == 1 || sprites & 16 || has3d);
        const __m128i back = _mm_set1_epi16((s16) rd16(hw_pal + e * 0x400));
        for (int x = 0; x < 256; x += 8) store(top_c + x, back);
        memset(top_a, 0x20, 256);
        if (blends) memset(sec_c, 0, 512), memset(sec_a, 0, 256);
        for (int i = 0; i < layers; i++) {
            if (window) blends ? push_layer<true, true>(order[i]) : push_layer<true, false>(order[i]);
            else blends ? push_layer<false, true>(order[i]) : push_layer<false, false>(order[i]);
        }

        if (!has3d && !blends && mode < 2 && !capture && display == 1 && !(bright >> 14)) {
            for (int x = 0; x < 256; x += 8) {
                __m128i c[3];
                expand(load(top_c + x), c);
                write_pixels(out + x, c[0], c[1], c[2]);
            }
            return;
        }
        colour_effects(bldcnt, eva, evb, evy, has3d, blends);
    }

    alignas(16) u16 direct[256];
    if (display >= 2) {  // 3, main memory display, is not supported: black. The game never uses it
        const u8 *src = display == 2 ? lcdc_bank(dispcnt >> 18 & 3) : NULL;
        if (src) memcpy(direct, src + y * 512, 512);  // before the capture of the same line changes it
        else memset(direct, 0, 512);
    }
    if (capture) {
        capture_line(y, capcnt, dispcnt, line3d);
        if (y == 191) hw_io[0x67] &= 0x7f;
    }
    if (display == 0) return white_line(out);
    if (display >= 2)
        for (int x = 0; x < 256; x += 8) {
            __m128i c[3];
            expand(_mm_and_si128(load(direct + x), _mm_set1_epi16(0x7fff)), c);
            for (int k = 0; k < 3; k++) store(plane[k] + x, c[k]);
        }
    const int up_down = bright >> 14;
    const __m128i f = _mm_set1_epi16((s16) imin(bright & 31, 16)), max6 = _mm_set1_epi16(63);
    for (int x = 0; x < 256; x += 8) {
        __m128i c[3];
        for (int k = 0; k < 3; k++) {
            __m128i v = load(plane[k] + x);
            if (up_down == 1) v = _mm_add_epi16(v, _mm_srli_epi16(_mm_mullo_epi16(_mm_sub_epi16(max6, v), f), 4));
            if (up_down == 2) v = _mm_sub_epi16(v, _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(v, f), _mm_set1_epi16(15)), 4));
            c[k] = v;
        }
        write_pixels(out + x, c[0], c[1], c[2]);
    }
}

// ---------------------------------------------------------------- layers for the host
enum { JUMP = 32, BG_JUMP = 48 };  // pixels per frame; more than this is a teleport, not a movement

static u32 colour32(u32 c) {
    u32 r = c & 31, g = (c >> 4 & 62) | (c >> 15 & 1), b = c >> 10 & 31;
    r = r << 3 | r >> 3, g = g << 2 | g >> 4, b = b << 3 | b >> 3;
    return 0xff000000 | b << 16 | g << 8 | r;
}

// Shortest way from b to a on a ring.
static int ring(int a, int b, int size) {
    int d = (a - b) & (size - 1);
    return d >= size / 2 ? d - size : d;
}

static void link_bg(const Gfx2dBg *p, Gfx2dBg *c) {
    c->prev_x = c->x, c->prev_y = c->y;
    c->prev_pa = c->pa, c->prev_pb = c->pb, c->prev_pc = c->pc, c->prev_pd = c->pd;
    c->jump = 1;
    if (!p || !p->enabled || !c->enabled || p->kind != c->kind || p->w != c->w || p->h != c->h || p->cnt >> 2 != c->cnt >> 2) return;
    int dx = c->wrap ? ring(c->x, p->x, c->w * 256) : c->x - p->x;
    int dy = c->wrap ? ring(c->y, p->y, c->h * 256) : c->y - p->y;
    if (dx > BG_JUMP * 256 || dx < -BG_JUMP * 256 || dy > BG_JUMP * 256 || dy < -BG_JUMP * 256) return;
    c->jump = 0;
    c->prev_x = c->x - dx, c->prev_y = c->y - dy;
    c->prev_pa = p->pa, c->prev_pb = p->pb, c->prev_pc = p->pc, c->prev_pd = p->pd;
}

// Pairs the sprites of two frames. The game fills OAM from the front every frame, so slots move when a sprite appears.
// The best pair is the nearest one of the same size, counted from where the old sprite was heading; same slot, same
// tiles and same palette count in its favour.
static void link_sprites(const Gfx2dLayers *p, Gfx2dLayers *c) {
    enum { COSTS = JUMP * 4 + 64 };
    static u16 pairs[128 * 128], next[128 * 128], head[COSTS];
    int count = 0;
    bool used[128] = {};
    memset(head, 0xff, sizeof head);
    for (int i = 0; i < c->obj_count; i++) {
        Gfx2dObj &s = c->obj[i];
        s.prev = -1, s.jump = 1, s.changed_tiles = 0;
        s.prev_x = s.x, s.prev_y = s.y;
        s.prev_pa = s.pa, s.prev_pb = s.pb, s.prev_pc = s.pc, s.prev_pd = s.pd;
        for (int k = 0; p && k < p->obj_count; k++) {
            const Gfx2dObj &q = p->obj[k];
            if (q.w != s.w || q.h != s.h || q.depth != s.depth || (q.mode == GFX2D_OBJ_WINDOW) != (s.mode == GFX2D_OBJ_WINDOW)) continue;
            int dx = ring(s.x9 * 2 + s.box_w, q.x9 * 2 + q.box_w, 1024) / 2, dy = ring(s.y * 2 + s.box_h, q.y * 2 + q.box_h, 512) / 2;
            if (dx > JUMP || dx < -JUMP || dy > JUMP || dy < -JUMP) continue;
            int vx = q.x - q.prev_x, vy = q.y - q.prev_y, ex = dx - vx, ey = dy - vy;
            int still = imax(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy), moving = imax(ex < 0 ? -ex : ex, ey < 0 ? -ey : ey);
            int shift = s.slot > q.slot ? s.slot - q.slot : q.slot - s.slot;
            int cost = imin(still + 2, moving) * 4 + imin(shift, 8);
            if (q.tile_addr != s.tile_addr) cost += 32;
            if (q.palette != s.palette) cost += 8;
            if (q.hflip != s.hflip || q.vflip != s.vflip) cost += 4;
            if (cost >= COSTS) continue;
            pairs[count] = (u16) (i << 8 | k);
            next[count] = head[cost];
            head[cost] = (u16) count++;
        }
    }
    for (int cost = 0; cost < COSTS; cost++)
        for (u16 at = head[cost]; at != 0xffff; at = next[at]) {
            Gfx2dObj &s = c->obj[pairs[at] >> 8];
            const Gfx2dObj &q = p->obj[pairs[at] & 0xff];
            if (s.prev >= 0 || used[pairs[at] & 0xff]) continue;
            s.prev = pairs[at] & 0xff;
            used[s.prev] = true;
            s.jump = 0;
            s.changed_tiles = q.tile_addr != s.tile_addr;
            s.prev_x = (s16) (s.x - ring(s.x9 * 2 + s.box_w, q.x9 * 2 + q.box_w, 1024) / 2);
            s.prev_y = (s16) (s.y - ring(s.y * 2 + s.box_h, q.y * 2 + q.box_h, 512) / 2);
            if (s.affine && q.affine) s.prev_pa = q.pa, s.prev_pb = q.pb, s.prev_pc = q.pc, s.prev_pd = q.pd;
        }
    // The rest: the same sprite in the same slot that went far keeps its identity, but must not slide.
    for (int i = 0; p && i < c->obj_count; i++) {
        Gfx2dObj &s = c->obj[i];
        for (int k = 0; s.prev < 0 && k < p->obj_count; k++) {
            const Gfx2dObj &q = p->obj[k];
            if (used[k] || q.slot != s.slot || q.tile_addr != s.tile_addr || q.w != s.w || q.h != s.h || q.depth != s.depth) continue;
            s.prev = (s16) k;
            used[k] = true;
        }
    }
}

extern "C" void gfx2d_layers(int e, const Gfx2dLayers *prev, Gfx2dLayers *f) {
    Engine &g = engines[e];
    const u8 *io = regs(e);
    memcpy(f->line, g.line, sizeof f->line);
    // The setup of the first line counts for the whole picture; what differs is in line[].
    const u32 dispcnt = f->line[0].dispcnt;
    f->engine = e;
    f->dispcnt = dispcnt;
    f->display_mode = dispcnt >> 16 & (e ? 1 : 3);
    f->blank = dispcnt >> 7 & 1 || (e && !(hw_io[0x305] & 2));
    f->backdrop = colour32(rd16(hw_pal + e * 0x400));
    update_banks();

    for (int n = 0; n < 4; n++) {
        Gfx2dBg &b = f->bg[n];
        Bg s;
        u16 cnt = rd16(io + 8 + n * 2), mosaic = rd16(io + 0x4c);
        memset(&b, 0, sizeof b);
        setup_bg(e, n, dispcnt, cnt, &s);
        b.kind = s.kind, b.cnt = cnt, b.priority = cnt & 3, b.wrap = s.wrap;
        b.enabled = dispcnt >> (8 + n) & 1 && s.kind != GFX2D_BG_OFF;
        b.w = (s16) s.w, b.h = (s16) s.h;
        b.mosaic_w = b.mosaic_h = 1;
        if (cnt & 0x40 && s.kind != GFX2D_BG_3D) b.mosaic_w = (mosaic & 15) + 1, b.mosaic_h = (mosaic >> 4 & 15) + 1;
        b.pa = b.pd = 256;
        b.x = f->line[0].bg_x[n], b.y = f->line[0].bg_y[n];
        if (s.kind >= GFX2D_BG_AFFINE8) {
            const u8 *m = io + n * 16;
            b.pa = (s16) rd16(m), b.pb = (s16) rd16(m + 2), b.pc = (s16) rd16(m + 4), b.pd = (s16) rd16(m + 6);
        }
        b.scroll_only = b.pa == 256 && b.pd == 256 && !b.pb && !b.pc;
        int xm = s.wrap ? s.w * 256 - 1 : -1, ym = s.wrap && s.kind != GFX2D_BG_3D ? s.h * 256 - 1 : -1;
        for (int y = 1; y < 192 && b.enabled && !b.line_effect; y++) {
            int my = y - y % b.mosaic_h;
            b.line_effect = ((f->line[y].bg_x[n] - (b.x + b.pb * my)) & xm) || ((f->line[y].bg_y[n] - (b.y + b.pd * my)) & ym)
                            || (f->line[y].dispcnt ^ dispcnt) >> (8 + n) & 1;
        }
        link_bg(prev ? &prev->bg[n] : NULL, &b);
    }

    f->obj_count = 0;
    if (dispcnt & 0x1000) {
        update_sprites(e);
        for (int prio = 0; prio < 4; prio++)
            for (int i = 0; i < 128; i++) {
                const Sprite &s = g.spr[i];
                if (s.prio != prio || sprite_hidden(g.oam, i)) continue;
                if (s.mode == GFX2D_OBJ_BITMAP && (!s.pal || (dispcnt & 0x60) == 0x60)) continue;
                if (s.mode == GFX2D_OBJ_WINDOW && !(dispcnt & 0x8000)) continue;
                Gfx2dObj &o = f->obj[f->obj_count++];
                u32 stride;
                memset(&o, 0, sizeof o);
                o.slot = (u8) i, o.priority = s.prio, o.mode = s.mode;
                o.alpha = s.mode == GFX2D_OBJ_BITMAP ? s.pal : 0;
                o.depth = s.mode == GFX2D_OBJ_BITMAP ? 16 : s.eight ? 8 : 4;
                o.palette = s.pal;
                o.ext_palette = o.depth == 8 && dispcnt >> 31;
                o.hflip = s.hflip, o.vflip = s.vflip, o.affine = s.affine, o.mosaic = s.mosaic;
                o.w = s.w, o.h = s.h, o.box_w = s.box_w, o.box_h = s.box_h;
                o.x = s.x, o.x9 = s.x & 0x1ff;
                o.y = s.y >= 192 ? s.y - 256 : s.y;
                o.pa = o.pd = 256;
                if (s.affine) o.pa = s.pa, o.pb = s.pb, o.pc = s.pc, o.pd = s.pd;
                o.on_screen = s.x + s.box_w > 0 && (o.y + s.box_h > 0 || o.y >= 0);
                o.tile_addr = sprite_address(e, dispcnt, s, &stride) & (e ? 0x1ffff : 0x3ffff);
                for (int k = 0; k < 3; k++) o.attr[k] = rd16(g.oam + i * 8 + k * 2);
            }
    }
    link_sprites(prev, f);
}

extern "C" void gfx2d_bg_pixels(const Gfx2dLayers *f, int n, int x, int y, int w, int h, uint32_t *out, int pitch) {
    Bg b;
    Lut lut;
    Line row;
    update_banks();
    setup_bg(f->engine, n, f->dispcnt, f->bg[n].cnt, &b);
    make_lut(hw_pal + f->engine * 0x400, &lut);
    for (int j = 0; j < h; j++, out += pitch) {
        if (b.kind == GFX2D_BG_OFF || b.kind == GFX2D_BG_3D) {
            memset(out, 0, w * 4);
            continue;
        }
        for (int i = 0; i < w; i += 256) {
            int count = imin(256, w - i);
            draw_run(f->engine, b, x + i, y + j, &row, count, lut);
            for (int k = 0; k < count; k++) out[i + k] = row.on[8 + k] ? colour32(row.colour[8 + k]) : 0;
        }
    }
}

struct SpriteSource {
    ObjSetup o;
    Sprite s;
    const u16 *pal;
    u32 base, stride;
};

static void sprite_source(const Gfx2dLayers *f, int index, SpriteSource *r) {
    const Gfx2dObj &q = f->obj[index];
    u8 oam[1024] = {};
    int e = f->engine;
    update_banks();
    memcpy(oam, q.attr, 6);
    decode_sprite(oam, 0, &r->s);
    r->o = {e, f->dispcnt, (const u16 *) (hw_pal + e * 0x400 + 0x200), NULL, NULL};
    r->base = sprite_address(e, f->dispcnt, r->s, &r->stride);
    r->pal = q.depth == 4 ? r->o.pal + q.palette * 16 : q.ext_palette ? (const u16 *) mem.obj_ext[e] + q.palette * 256 : r->o.pal;
}

extern "C" void gfx2d_obj_pixels(const Gfx2dLayers *f, int index, uint32_t *out, int pitch) {
    SpriteSource r;
    sprite_source(f, index, &r);
    const Gfx2dObj &q = f->obj[index];
    for (int y = 0; y < q.h; y++, out += pitch)
        for (int x = 0; x < q.w; x++) {
            int c = q.depth == 16 ? sprite_pixel<16>(r.o, r.pal, r.base, r.stride, x, y)
                    : q.depth == 8 ? sprite_pixel<8>(r.o, r.pal, r.base, r.stride, x, y)
                                   : sprite_pixel<4>(r.o, r.pal, r.base, r.stride, x, y);
            out[x] = c < 0 ? 0 : q.mode == GFX2D_OBJ_WINDOW ? 0xffffffff : colour32(c);
        }
}

static u64 mix(u64 h, const u8 *p, int size) {
    for (int i = 0; i < size; i += 8) {
        u64 v;
        memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x9e3779b97f4a7c15ull;
        h ^= h >> 29;
    }
    return h;
}

extern "C" uint64_t gfx2d_obj_key(const Gfx2dLayers *f, int index) {
    SpriteSource r;
    sprite_source(f, index, &r);
    const Gfx2dObj &q = f->obj[index];
    u64 h = 0x51ed270b9f3a6c4dull ^ (q.w | q.h << 8 | q.depth << 16 | (q.mode == GFX2D_OBJ_WINDOW) << 24);
    if (q.depth == 16) {
        for (int y = 0; y < q.h; y++) h = mix(h, obj_ptr(f->engine, r.base + y * r.stride), q.w * 2);
        return h;
    }
    int tile = q.depth == 8 ? 64 : 32;
    for (int y = 0; y < q.h / 8; y++)
        for (int x = 0; x < q.w / 8; x++) h = mix(h, obj_ptr(f->engine, r.base + y * r.stride + x * tile), tile);
    return mix(h, (const u8 *) r.pal, q.depth == 8 ? 512 : 32);
}

extern "C" int gfx2d_wrap_x(int x9, int box_w, int extra) {
    // The gap between the right edge of the view and the first x that can still reach its left edge is split in half.
    int right = 256 + extra, left = 512 - extra - box_w;
    return (x9 & 511) >= (right + left + 1) / 2 ? (x9 & 511) - 512 : x9 & 511;
}

#pragma clang attribute pop
