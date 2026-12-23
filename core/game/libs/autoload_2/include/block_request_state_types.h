#pragma once

#include "types.h"
#include "sound_archive_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02048ed4 {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ FSArchive *mUnk_08;
    /* 0c */ u8 mUnk_0c[0x20];
    /* 2c */ s32 mUnk_2c;
    /* 30 */ void *mUnk_30;
    /* 34 */ s32 mUnk_34;
    /* 38 */ s32 mUnk_38;
} Unk02048ed4;

typedef union Unk02048890B {
    /* 00 */ u32 w;
    struct {
        /* 00 */ u32 mUnk_0a : 4;
        /* 00 */ u32 mUnk_0b : 4;
        /* 00 */ u32 mUnk_0c : 24;
    } f;
} Unk02048890B;

typedef struct Unk02048890N {
    /* 00 */ struct Unk02048890N *mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u8 mUnk_08[0x30];
    /* 38 */ FSFile mUnk_38;
    /* 80 */ s32 mUnk_80;
    /* 84 */ s32 mUnk_84;
    /* 88 */ s32 mUnk_88;
    /* 8c */ u32 mUnk_8c;
    /* 90 */ s32 mUnk_90;
    /* 94 */ s32 mUnk_94;
    /* 98 */ s32 mUnk_98;
    /* 9c */ s32 mUnk_9c;
    /* a0 */ s32 mUnk_a0;
    /* a4 */ s32 mUnk_a4[2];
    /* ac */ u8 mUnk_ac[0x14];
    /* c0 */ u8 mUnk_c0[2][0x400];
} Unk02048890N;

typedef struct Unk02048890B2 {
    /* 00 */ u8 mUnk_00[2];
} Unk02048890B2;

typedef struct Unk02048890E {
    /* 00 */ Unk02048890B mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u8 mUnk_08;
    /* 09 */ Unk02048890B2 mUnk_09;
    /* 0b */ u8 mUnk_0b;
} Unk02048890E;

typedef struct BlockRequestState {
    /* 0000 */ Unk02048890E mUnk_0000[32];
    /* 0180 */ u8 mUnk_0180[0xb04 - 0x180];
    /* 0b04 */ u32 mUnk_0b04;
    /* 0b08 */ u8 mUnk_0b08[0x3540 - 0xb08];
    /* 3540 */ Unk02048890N *mUnk_3540;
    /* 3544 */ Unk02048890N *mUnk_3544;
    /* 3548 */ Unk02048890N *mUnk_3548;
    /* 354c */ s32 mUnk_354c;
    /* 3550 */ s32 mUnk_3550;
    /* 3554 */ s32 mUnk_3554;
    /* 3558 */ s32 mUnk_3558;
    /* 355c */ s32 mUnk_355c;
    /* 3560 */ s32 mUnk_3560;
    /* 3564 */ s32 mUnk_3564;
    /* 3568 */ s32 mUnk_3568;
    /* 356c */ u32 mUnk_356c;
} BlockRequestState;

typedef struct Unk02048404 {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ s32 mUnk_04;
    /* 08 */ u8 mUnk_08[0x20];
} Unk02048404;

typedef struct Unk02048120 {
    /* 000 */ Unk02048404 *mUnk_000[16];
    /* 040 */ void *mUnk_040[16];
    /* 080 */ void *mUnk_080[16];
    /* 0c0 */ Unk02048404 mUnk_0c0[16];
    /* 340 */ u8 mUnk_340[0x188];
    /* 4c8 */ u16 mUnk_4c8;
    /* 4ca */ u8 mUnk_4ca[0x636];
    /* b00 */ void *mUnk_b00;
    /* b04 */ s32 mUnk_b04;
    /* b08 */ u32 mUnk_b08;
    /* b0c */ s32 mUnk_b0c;
} Unk02048120;

typedef struct Unk020487c0 {
    /* 000 */ struct Unk020487c0 *mUnk_000;
    /* 004 */ u8 mUnk_004[0x34];
    /* 038 */ FSFile mUnk_038;
    /* 080 */ s32 mUnk_080;
    /* 084 */ s32 mUnk_084;
    /* 088 */ s32 mUnk_088;
    /* 08c */ s32 mUnk_08c;
    /* 090 */ u8 mUnk_090[0x830];
} Unk020487c0;

typedef struct Unk02048204 {
    /* 0000 */ u8 mUnk_0000[0xc0];
    /* 00c0 */ Unk020487c0 mUnk_00c0[6];
    /* 3540 */ Unk020487c0 *mUnk_3540;
    /* 3544 */ Unk020487c0 *mUnk_3544;
    /* 3548 */ s32 mUnk_3548;
    /* 354c */ s32 mUnk_354c;
    /* 3550 */ s32 mUnk_3550;
    /* 3554 */ s32 mUnk_3554;
    /* 3558 */ s32 mUnk_3558;
    /* 355c */ s32 mUnk_355c;
    /* 3560 */ s32 mUnk_3560;
    /* 3564 */ s32 mUnk_3564;
    /* 3568 */ s32 mUnk_3568;
    /* 356c */ s32 mUnk_356c;
} Unk02048204;

typedef struct Unk0208b7c4 {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ void (*mUnk_10)(s32 a);
    /* 14 */ void *(*mUnk_14)(void *a, s32 b, void *c);
    /* 18 */ void *mUnk_18;
    /* 1c */ Unk02048ed4 *mUnk_1c;
    /* 20 */ void *mUnk_20;
    /* 24 */ s32 mUnk_24;
    /* 28 */ s32 mUnk_28;
    /* 2c */ s32 mUnk_2c;
    /* 30 */ u16 mUnk_30;
    /* 32 */ u8 mUnk_32[0xe];
    /* 40 */ u8 mUnk_40[0x400];
    union {
        /* 440 */ BlockRequestState mUnk_440;
        /* 440 */ Unk02048120 mUnk_440_a;
        /* 440 */ Unk02048204 mUnk_440_b;
    };
} Unk0208b7c4;

#ifdef __cplusplus
}
#endif
