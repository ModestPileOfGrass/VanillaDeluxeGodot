#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02072230E {
    /* 00 */ u8 mUnk_00[0x1c];
    /* 1c */ u32 mUnk_1c[19];
} Unk02072230E;

typedef struct Unk02072230 {
    /* 00 */ s32 mUnk_00;
    /* 04 */ u8 mUnk_04[4];
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[2];
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d[7];
    /* 14 */ u32 mUnk_14;
    /* 18 */ u32 mUnk_18;
    /* 1c */ union {
        u32 mUnk_1c[16];
        struct {
            /* 1c */ u8 mUnk_1c_0;
            /* 1d */ u8 mUnk_1d;
            /* 1e */ u8 mUnk_1e[0x3e];
        } mUnk_1c_b;
    };
    /* 5c */ void *mUnk_5c[16];
    /* 9c */ s32 mUnk_9c;
    /* a0 */ u8 mUnk_a0[0x158];
    /* 1f8 */ Unk02072230E mUnk_1f8[16];
} Unk02072230;

s32 WBTi_SwitchNextCommand(Unk02072230 *transfer, void *buffer, s32 unused);

#ifdef __cplusplus
}
#endif
