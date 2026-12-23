// Used by build.py while core/hw/gfx2d.cpp is missing or with --stub gfx2d: black picture.
#include "hw.h"
#include <string.h>
extern "C" {
void gfx2d_frame_begin(void) {}
void gfx2d_frame_end(void) {}
void gfx2d_line(int, int, const uint32_t *, uint32_t *out) { memset(out, 0, 256 * 4); }
}
