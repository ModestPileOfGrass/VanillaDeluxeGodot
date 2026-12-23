#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207e614E {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
} Unk0207e614E;

typedef struct Unk0207e614F {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u8 *mUnk_04;
    /* 08 */ u8 *mUnk_08;
    /* 0c */ Unk0207e614E *mUnk_0c;
    /* 10 */ Unk0207e614E *mUnk_10;
    /* 14 */ u32 mUnk_14;
} Unk0207e614F;

typedef struct Unk0207e614R {
    /* 00 */ u32 mUnk_00[16];
    /* 40 */ u32 mUnk_40;
    /* 44 */ u32 mUnk_44;
    /* 48 */ u32 mUnk_48;
    /* 4c */ u16 mUnk_4c;
    /* 4e */ u8 mUnk_4e;
    /* 4f */ u8 mUnk_4f;
    /* 50 */ u8 mUnk_50;
} Unk0207e614R;

typedef struct Unk0207e614 {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u32 mUnk_14;
    /* 18 */ u32 mUnk_18;
    /* 1c */ Unk0207e614R mUnk_1c;
} Unk0207e614;

u32 RestoreFrameRegistersFromStack(Unk0207e614 *a, Unk0207e614F *b);
void ParseExceptionFrameRecord(Unk0207e614 *a, Unk0207e614F *b);

#ifdef __cplusplus
}
#endif
