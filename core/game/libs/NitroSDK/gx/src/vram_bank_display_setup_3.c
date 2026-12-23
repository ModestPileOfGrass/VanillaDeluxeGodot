#include "vram_bank_display_setup_3.h"

u32 GX_GetSizeOfX_(u32 bits) {
    u32 size = 0;

    if (bits & VRAM_BANK_BIT_A) {
        size += 0x20000;
    }
    if (bits & VRAM_BANK_BIT_B) {
        size += 0x20000;
    }
    if (bits & VRAM_BANK_BIT_C) {
        size += 0x20000;
    }
    if (bits & VRAM_BANK_BIT_D) {
        size += 0x20000;
    }
    if (bits & VRAM_BANK_BIT_E) {
        size += 0x10000;
    }
    if (bits & VRAM_BANK_BIT_F) {
        size += 0x4000;
    }
    if (bits & VRAM_BANK_BIT_G) {
        size += 0x4000;
    }
    if (bits & VRAM_BANK_BIT_H) {
        size += 0x8000;
    }
    if (bits & VRAM_BANK_BIT_I) {
        size += 0x4000;
    }
    return size;
}
