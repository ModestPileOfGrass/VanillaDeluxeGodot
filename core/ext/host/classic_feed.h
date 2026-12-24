// One frame of the game as one block of plain numbers, for the Classic pictures that are better than the DS screen:
// every background, sprite and 3D texture as its own small picture, plus the 3D polygons.
// The reader is scripts/core/classic/classic_draw.gd.
//
// Built from core/hw/wide.h and core/hw/gfx3d.h, so it changes nothing in the game. Use, after hw_step and
// wide_capture (sys_wide), with gfx3d_list_enable(1):
//     uint32_t size;
//     const void *block = classic_feed(extra, &size);     // valid until the next call
// The block stands alone: a reader that missed some frames can use the next one. Pictures keep their place from frame to
// frame, so the reader only has to redraw the parts that differ from what it has.
//
// The pictures of the backgrounds and the atlas are not in the block: they are megabytes and hardly change. They stay in
// classic_picture(), and every strip of 16 lines says in which turn it changed last. host_lists.cpp sends the strips that the
// display does not have yet, nsmb_core.cpp puts them together again.
//
// Everything is little endian, 32 bits per number. Offsets are bytes from the start. "fx": 4096 = 1 DS pixel.
// Pictures: 0xAABBGGRR, colours already multiplied by alpha.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { CLASSIC_MAGIC = 0x31534c43, CLASSIC_VERSION = 2, CLASSIC_MARGIN = 8, CLASSIC_ATLAS_W = 1024 };

typedef struct ClassicHead {
    uint32_t magic, version, bytes, flags;               // 0   flags: WIDE_* of wide.h
    uint32_t backdrop; int32_t extra; uint32_t turn, still;  // 4   still: 1 = every moment between two frames looks the same
    int32_t layer_at, sprite_count, sprite_at, line_at;  // 8   4 ClassicLayer, ClassicSprite back to front, 192 ClassicLine
    int32_t atlas_w, atlas_h, none, plain_at;            // 12  plain: the finished DS picture, 256 x 192
    int32_t cam_x, cam_y, prev_cam_x, prev_cam_y;        // 16  fx
    int32_t zoom, prev_zoom, room_left, room_right;      // 20
    int32_t prev_room_left, prev_room_right, engine, tex_count;  // 24
    int32_t vertex_count, vertex_at, index_count, index_at;  // 28
    int32_t batch_count, batch_at, first_soft, fog_at;   // 32  fog_at: 33 floats, then colour (4), start, width, alpha_only, depth_is_w
    int32_t toon_at, blend_on; float alpha_ref; int32_t clear_image;  // 36  toon_at: 32 colours
    float clear[4];                                      // 40
    int32_t free_left, free_right, prev_free_left, prev_free_right;  // 44  fx, free room beside the DS picture (WideCamera)
    int32_t cover;                                       // 48  1: a screen change covers the picture with a black shape
    int32_t reserved[15];
} ClassicHead;

typedef struct ClassicLayer {      // 32 numbers
    int32_t shown, kind, priority, by_line;              // kind: GFX2D_BG_* of gfx2d.h, 1 = the 3D picture
    int32_t scroll_only, wrap, is_level, version;
    // Its picture: picture pixel (x, y) is stored at (x mod w, y mod h). Filled for x0 <= x < x0 + w, y0 <= y < y0 + h.
    int32_t w, h, none, x0;
    int32_t y0, line_at, pic_w, pic_h;                   // line_at: 192 x (x, y, prev_x, prev_y) floats, 0 = none
    int32_t x, y, prev_x, prev_y;                        // fx, picture position at the original picture's corner
    int32_t pa, pb, pc, pd, prev_pa, prev_pb, prev_pc, prev_pd;  // 256 = 1
    int32_t mosaic, follow, reserved[2];                 // follow: WideLayer.follow
} ClassicLayer;

enum { CLASSIC_SPR_SCREEN = 1, CLASSIC_SPR_AFFINE = 2, CLASSIC_SPR_BLEND = 4, CLASSIC_SPR_WINDOW = 8 };
typedef struct ClassicSprite {     // 24 numbers. Sprites that belong together are one entry, so there are no seams
    int32_t ax, ay, w, h;                                // in the atlas, without the margin
    int32_t x, y, prev_x, prev_y;                        // fx: level position, or screen position (SCREEN)
    int32_t box_w, box_h, flags, priority;
    float pa, pb, pc, pd, prev_pa, prev_pb, prev_pc, prev_pd;  // from the middle of the box, 1 = 1:1, mirroring inside
    float alpha; uint32_t object; int32_t reserved[2];
} ClassicSprite;

typedef struct ClassicLine {       // 8 numbers, see WideBand of wide.h
    uint32_t shown_windows;        // shown | windows << 8
    uint32_t allowed;              // in0 | in1 << 8 | objwin << 16 | out << 24
    uint32_t win[4];               // window 0: a | b << 16, c | d << 16; window 1 the same
    uint32_t targets;              // effect | first << 8 | second << 16
    uint32_t weights;              // eva | evb << 8 | evy << 16 | (master + 16) << 24
} ClassicLine;

typedef struct ClassicVertex {     // 64 bytes
    float clip[4], prev_clip[4];
    float uv[2], prev_uv[2];       // texels
    uint32_t color, prev_color;    // 0xffBBGGRR
    uint16_t uv_rect[4];
} ClassicVertex;

enum { CLASSIC_B_CUTOUT = 1, CLASSIC_B_FOG = 2, CLASSIC_B_EQUAL = 4, CLASSIC_B_DEPTH_WRITE = 8, CLASSIC_B_RECT = 16,
       CLASSIC_B_EXACT = 32, CLASSIC_B_FLAT = 64, CLASSIC_B_CLIPPED = 128, CLASSIC_B_WIRE = 256, CLASSIC_B_SHADOW = 512 };
typedef struct ClassicBatch {      // 16 numbers
    int32_t first_index, index_count;
    int32_t ax, ay, tw, th;        // its texture in the atlas, tw 0 = none
    uint32_t flags, mode;          // mode: GFX3D_MODULATE ..
    float alpha; int32_t id, wrap_s, wrap_t;
    int32_t clip_xy, clip_wh;      // x | y << 16
    uint32_t object, reserved;
} ClassicBatch;

// extra: DS pixels to prepare on each side of the original picture, 0..WIDE_MAX_EXTRA. NULL before the first frame.
const void *classic_feed(int extra, uint32_t *size);
enum { CLASSIC_PICTURES = 5, CLASSIC_STRIP = 16, CLASSIC_STRIPS = 1024 / CLASSIC_STRIP };
typedef struct ClassicPicture {    // 0 to 3: backgrounds, 4: atlas
    const uint32_t *px;            // w * h, NULL = not used yet
    int32_t w, h;
    uint32_t changed[CLASSIC_STRIPS];  // number given to classic_feed_number() when these 16 lines changed last
} ClassicPicture;
const ClassicPicture *classic_picture(int n);
void classic_picture_again(int n, int line, int lines);  // these lines did not get through
void classic_feed_number(uint32_t number);  // before classic_feed: goes up with every call
void classic_feed_reset(void);     // forgets where pictures were: new game

#ifdef __cplusplus
}
#endif
