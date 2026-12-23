#include "vram_bank_display_setup_2.h"
#include "registers.h"

u32 GX_VBlankIntr(s32 enable) {
    u32 previous;

    previous = reg_GX_DISPSTAT & 0x8;
    if (enable != 0) {
        reg_GX_DISPSTAT |= 0x8;
    } else {
        reg_GX_DISPSTAT &= ~0x8;
    }
    return previous;
}
