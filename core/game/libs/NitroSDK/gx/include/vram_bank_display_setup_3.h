#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    VRAM_BANK_BIT_NONE = 0,
    VRAM_BANK_BIT_A = 0x1,
    VRAM_BANK_BIT_B = 0x2,
    VRAM_BANK_BIT_C = 0x4,
    VRAM_BANK_BIT_D = 0x8,
    VRAM_BANK_BIT_E = 0x10,
    VRAM_BANK_BIT_F = 0x20,
    VRAM_BANK_BIT_G = 0x40,
    VRAM_BANK_BIT_H = 0x80,
    VRAM_BANK_BIT_I = 0x100
};

u32 GX_GetSizeOfX_(u32 bits);

#ifdef __cplusplus
}
#endif
