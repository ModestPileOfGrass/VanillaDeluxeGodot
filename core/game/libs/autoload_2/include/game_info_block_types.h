#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02097ed8R {
    /* 00 */ u8 mUnk_00 : 4;
    /* 00 */ u8 mUnk_00b : 4;
    /* 01 */ u8 mUnk_01[21];
} Unk02097ed8R;

typedef struct GameInfoBlock {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u8 mUnk_04a : 2;
    /* 04 */ u8 mUnk_04b : 6;
    /* 05 */ u8 mUnk_05;
    /* 06 */ u8 mUnk_06;
    /* 07 */ u8 mUnk_07;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a;
    /* 0b */ u8 mUnk_0b;
    /* 0c */ union {
        u16 mH;
        u8 mB;
    } mUnk_0c;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ Unk02097ed8R mUnk_10[4];
    /* 68 */ u8 mUnk_68[8];
} GameInfoBlock;

#ifdef __cplusplus
}
#endif
