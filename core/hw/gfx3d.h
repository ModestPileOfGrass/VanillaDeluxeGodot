// 3D geometry and rendering: extra entry points beside the ones in hw.h.
//
// When to call, once per DS frame:
//   1. gfx3d_vblank() at the start of vertical blank, BEFORE the game's vblank handler. It takes a finished polygon
//      list and copies the rendering registers (DISP3DCNT, clear, fog, toon, edge), as the DS does.
//   2. gfx3d_render() after the game's vblank handler, because the game loads textures there.
// GXSTAT (0x04000600) should be written with hw_g3_write(0x600, value). A plain write to hw_io also works: it is
// noticed at the next command.
//
// Output pixels are 0xAABBGGRR. The DS has 6 bits per colour and 5 bits of alpha. Both are widened by repeating the
// top bits, so (c >> 2) and (a >> 3) give back the exact DS values.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gfx3d_view {
    int scale;    // 1..8
    int extra;    // extra DS pixels on the left and on the right, 0..GFX3D_MAX_EXTRA
    float blend;  // 1 = newest frame (no blending), 0 = the frame before it, between = positions in between
    int stride;   // pixels from one output line to the next, 0 = width
} gfx3d_view;

enum { GFX3D_MAX_EXTRA = 128 };

// Picture size: (256 + 2 * extra) * scale wide, 192 * scale high.
void gfx3d_render_view(uint32_t *out, const gfx3d_view *view);

// Widens the picture made by gfx3d_render. 0 = off (default), 43 = 16:9. Returns the value in use.
// Only polygons drawn in a full width viewport are shown in the extra area. The game cannot notice it.
int gfx3d_set_extra(int extra);

// 1 when the last gfx3d_vblank took a new polygon list. When 0, every blend value gives the same picture.
int gfx3d_is_new_frame(void);

// Number of threads that draw, 1..16. Default: all logical processors, at most 8.
void gfx3d_set_threads(int count);
// Stops the drawing threads. They start again on the next render. Call before unloading the library.
void gfx3d_shutdown(void);

typedef struct gfx3d_stats {
    int polygons, vertices;            // of the shown frame, as the DS counts them
    int vertex_groups, blended_groups; // groups = same matrix, texture and attributes. blended: found in both frames
    int textures;                      // decoded textures in memory
    int uses_simd;                     // 4 or 8 pixels at once
} gfx3d_stats;
void gfx3d_get_stats(gfx3d_stats *out);

#ifdef __cplusplus
}
#endif
