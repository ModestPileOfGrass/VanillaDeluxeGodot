#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02072498B {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ s32 mUnk_10;
    /* 14 */ u32 *mUnk_14;
    /* 18 */ u8 *mUnk_18;
} Unk02072498B;

typedef struct Unk02072498S {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u8 mUnk_02;
    /* 03 */ u8 mUnk_03;
    /* 04 */ s16 mUnk_04;
    /* 06 */ s16 mUnk_06;
    /* 08 */ u8 mUnk_08[2];
    /* 0a */ s16 mUnk_0a;
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d;
    /* 0e */ u8 mUnk_0e[2];
    /* 10 */ u32 mUnk_10;
    /* 14 */ u32 mUnk_14;
    /* 18 */ u8 mUnk_18[8];
    /* 20 */ void *mUnk_20;
    /* 24 */ Unk02072498B mUnk_24;
    /* 40 */ u8 mUnk_40[40];
} Unk02072498S;

typedef struct Unk02072498E {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ union {
        void (*mUnk_cb)(struct Unk02072498E *a);
        u32 mUnk_w;
    } mUnk_10;
    /* 14 */ union {
        struct {
            u32 mUnk_14;
            u32 mUnk_18;
            void *mUnk_1c;
            s16 mUnk_20;
        } a;
        struct {
            s16 mUnk_14;
            s16 mUnk_16;
            s16 mUnk_18;
        } b;
        struct {
            u8 mUnk_14[9];
            u8 mUnk_1d;
        } c;
        struct {
            u32 mUnk_14;
            u32 mUnk_18;
            u8 mUnk_1c[64];
            u8 mUnk_5c[64];
        } d;
    } mUnk_14;
} Unk02072498E;

typedef struct Unk02072498 {
    /* 000 */ Unk02072498E mUnk_00;
    /* 09c */ Unk02072498E mUnk_9c;
    /* 138 */ Unk02072498E mUnk_138;
    /* 1d4 */ Unk02072498S mUnk_1d4[16];
} Unk02072498;

s32 WBTi_CheckRequest(Unk02072498 *transfer, u8 *buffer, s32 bufferSize);
s32 ReplyToBlockNodeRequestAlways(Unk02072498 *a, s32 b, u8 *c, s32 d);
s32 ReplyToBlockNodeRequest(Unk02072498 *a, s32 b, u8 *c, s32 d);
s32 ReplyToBlockDataRequest(Unk02072498 *a, s32 b, u8 *c, s32 d);
s32 ReplyToBytesPacket(Unk02072498 *a, s32 b, u8 *c, s32 d);
s32 ReplyToNoMissingChunk(Unk02072498 *a, s32 b, u8 *c, s32 d);
s32 ReplyToBlockCountRequest(Unk02072498 *a, s32 b, u8 *c, s32 d);

#ifdef __cplusplus
}
#endif
