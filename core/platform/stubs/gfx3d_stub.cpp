// Used by build.py while core/hw/gfx3d.cpp is missing or with --stub gfx3d: draws nothing. Keeps GXSTAT at "ready".
#include "hw.h"
#include <string.h>
static void ready(void) { *(uint32_t *) (hw_io + 0x600) = (*(uint32_t *) (hw_io + 0x600) & 0xc0000000) | 0x06000000; }
extern "C" {
void hw_g3_write(uint32_t, uint32_t) { ready(); }
void hw_g3_write_block(uint32_t, const void *, uint32_t) { ready(); }
void gfx3d_reset(void) { ready(); }
void gfx3d_shutdown(void) {}
void gfx3d_vblank(void) { ready(); }
void gfx3d_render(uint32_t *out, int scale) { memset(out, 0, 256 * 192 * 4 * scale * scale); }
}
