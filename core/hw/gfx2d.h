// 2D engines: extra entry points beside gfx2d_frame_begin and gfx2d_line in hw.h.
//
// Part 1 is for the platform. Part 2 hands the finished frame out as separate layers, so the host can draw
// backgrounds and sprites at positions between two frames and outside the original 256 pixels.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------- 1. platform
// Call once after line 191 of both engines, before the game's vertical blank work. Ends display capture (clears the
// busy bit of DISPCAPCNT) and moves the window logic past the last visible line.
// Captured lines are written by gfx2d_line itself, into the LCDC view of the bank, and for banks C and D also into
// the window where the game shows them next (sub BG and sub OBJ).
void gfx2d_frame_end(void);

// Sprite drawing time per line. 0 = no limit (default), 1 = drop sprites that do not fit, as the DS does.
// The DS numbers are not documented, see the GUESS in gfx2d.cpp.
extern int gfx2d_obj_time_limit;

// gfx2d_line with out = NULL draws nothing and only notes the registers of the line, for gfx2d_layers. Much faster.

// Save and restore between two frames, for core/platform/state.h. slot: 0..31. What a frame leaves for the next one is
// very little (windows that are still open, a running capture); everything else is read again from the registers.
void gfx2d_state_save(int slot);
void gfx2d_state_load(int slot);
void gfx2d_state_drop(int slot);

// ---------------------------------------------------------------- 2. layers
enum {
    GFX2D_BG_OFF,       // not shown in this mode
    GFX2D_BG_3D,        // the 3D picture (main engine BG0); 512 wide, only the first 256 pixels are filled
    GFX2D_BG_TEXT,      // tile map, scroll only
    GFX2D_BG_AFFINE8,   // tile map with 8-bit entries, matrix
    GFX2D_BG_AFFINE16,  // tile map with 16-bit entries, matrix (the level layers)
    GFX2D_BG_BITMAP8,   // 256 colour bitmap, matrix
    GFX2D_BG_BITMAP16,  // direct colour bitmap, matrix
};

typedef struct Gfx2dBg {
    uint8_t kind;       // GFX2D_BG_*
    uint8_t enabled;    // 0: the game has the layer switched off
    uint8_t priority;   // 0 = front. Same priority: lower BG number is in front, sprites are in front of both
    uint8_t wrap;       // 1: the picture repeats, 0: transparent outside
    uint8_t mosaic_w, mosaic_h;  // block size in pixels, 1 = off
    uint8_t scroll_only;  // 1: matrix is identity, x and y are all that matters
    uint8_t line_effect;  // 1: position is not the plain matrix on every line, use Gfx2dLayers.line[].bg_x / bg_y
    uint8_t jump;       // 1: new layer, new picture setup or a jump. Do not blend from the last frame
    uint16_t cnt;       // BGxCNT
    int16_t w, h;       // picture size
    // Picture position shown at screen pixel (0,0), and the matrix, in 1/256 pixels.
    // Screen pixel (sx,sy) shows picture pixel (x + pa*sx + pb*sy, y + pc*sx + pd*sy) >> 8.
    int32_t x, y;
    int16_t pa, pb, pc, pd;
    // The same for the last frame, already moved to the nearest repeat, so plain interpolation is right.
    // Equal to the current values when jump is set.
    int32_t prev_x, prev_y;
    int16_t prev_pa, prev_pb, prev_pc, prev_pd;
} Gfx2dBg;

enum { GFX2D_OBJ_NORMAL, GFX2D_OBJ_BLEND, GFX2D_OBJ_WINDOW, GFX2D_OBJ_BITMAP };

typedef struct Gfx2dObj {
    uint8_t slot;       // OAM entry, 0..127
    uint8_t priority;   // 0 = front
    uint8_t mode;       // GFX2D_OBJ_*. WINDOW sprites are masks, not pictures
    uint8_t alpha;      // bitmap sprites: 1..15 (weight alpha+1 of 16), else 0
    uint8_t depth;      // 4, 8 or 16 bits per pixel
    uint8_t palette;    // palette number, 0..15
    uint8_t ext_palette;  // 1: 256 colour palette from extended palette memory
    uint8_t hflip, vflip;
    uint8_t affine;     // 1: pa..pd are used
    uint8_t mosaic;
    uint8_t on_screen;  // 1: the box touches the 256x192 screen
    uint8_t w, h;       // picture size, 8..64
    uint8_t box_w, box_h;  // drawn area; twice the picture for double size sprites
    int16_t x, y;       // top left of the box: x -256..255, y -64..191 (a box that reaches past y 256 also shows at y-256)
    int16_t x9;         // raw 9-bit x, for gfx2d_wrap_x
    int16_t pa, pb, pc, pd;  // box centre based matrix, 1/256
    uint32_t tile_addr; // byte offset of the first tile in this engine's OBJ memory
    uint16_t attr[3];
    // Link to the last frame.
    int16_t prev;       // index in the last frame's list, -1 = new sprite
    uint8_t jump;       // 1: new sprite or teleport. Do not blend from the last frame
    uint8_t changed_tiles;  // 1: same sprite, other picture (next animation step)
    int16_t prev_x, prev_y;  // last position, moved to the nearest wrap and to the same box centre; = x, y on a jump
    int16_t prev_pa, prev_pb, prev_pc, prev_pd;
} Gfx2dObj;

// Registers that can change from line to line, as they were when the line was drawn.
typedef struct Gfx2dLine {
    uint32_t dispcnt;
    uint16_t bldcnt, master_bright;
    uint8_t eva, evb, evy;
    uint8_t in0, in1, out, objwin;  // layer enable bits: 0..3 BG, 4 sprites, 5 colour effects
    uint8_t windows;    // bit 0: window 0 on, 1: window 1 on, 2: sprite window on. 0 = no window logic at all
    // Window 0 and 1 on this line: pixels [0]..[1]-1 and [2]..[3]-1. Empty when both are equal.
    // For widescreen: an area that touches 0 or 256 should be continued to the edge.
    int16_t win[2][4];
    int32_t bg_x[4], bg_y[4];  // picture position at the left edge of this line, 1/256 pixels
} Gfx2dLine;

typedef struct Gfx2dLayers {
    int engine;
    int display_mode;   // 0 white screen, 1 normal, 2 picture from VRAM, 3 picture from main memory
    int blank;          // 1: forced blank (white) or engine off
    uint32_t backdrop;  // 0xAABBGGRR
    uint32_t dispcnt;
    Gfx2dBg bg[4];
    int obj_count;
    Gfx2dObj obj[128];  // front to back: priority, then OAM number. Sprites hidden by the game are left out
    Gfx2dLine line[192];
} Gfx2dLayers;

// Fills cur from the frame that gfx2d_line just drew. Call after line 191 and before the game runs on.
// prev: the result for the same engine one frame earlier, or NULL.
void gfx2d_layers(int engine, const Gfx2dLayers *prev, Gfx2dLayers *cur);

// Pixels, 0xAABBGGRR, A = 0 where transparent. They read the live palettes and VRAM, so call them before the game runs
// on. Colours are without blending, brightness and windows.
// Background: any part of the picture; repeats when the layer wraps. pitch in pixels.
void gfx2d_bg_pixels(const Gfx2dLayers *f, int bg, int x, int y, int w, int h, uint32_t *out, int pitch);
// Sprite: the whole w x h picture, not flipped and not transformed. WINDOW sprites give white where the mask is set.
void gfx2d_obj_pixels(const Gfx2dLayers *f, int index, uint32_t *out, int pitch);
// Changes when the sprite's pixels change; equal keys can share one texture.
uint64_t gfx2d_obj_key(const Gfx2dLayers *f, int index);

// The DS keeps 9 bits of x. For a view that shows `extra` more pixels on each side: the x to draw at.
int gfx2d_wrap_x(int x9, int box_w, int extra);

#ifdef __cplusplus
}
#endif
