#include "vram_bank_display_setup.h"
#include "registers.h"

#include "autoload_3/display_mode_values.h"

u16 gDispOn = 1;

void GX_DispOn(void) {
    u16 a;
    gDispOn = 1;
    a = gSavedDispMode;
    switch (a) {
        default:
            reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x30000 | a << 16;
            break;

        case 0:
            reg_GX_DISPCNT |= 0x10000;
            break;
    }
}

void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0As) {
    u16 f;
    u32 r;

    f = gDispOn;
    r = reg_GX_DISPCNT;
    gSavedDispMode = dispMode;
    if (f == 0) {
        dispMode = 0;
    }
    reg_GX_DISPCNT = (r & 0xfff0fff0) | (dispMode << 16) | bgMode | (bg0As << 3);
    if (gSavedDispMode == 0) {
        gDispOn = 0;
    }
}
