#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// The running state of a hash: five mWords, the bit count (mBitCountLow, mBitCountHigh), the number of buffered bytes
// (mBufferLen) and the 64-byte mMessageBlock they sit in.
typedef struct DGTHash2Context {
    /* 00 */ u32 mWords[5];
    /* 14 */ u32 mBitCountLow;
    /* 18 */ u32 mBitCountHigh;
    /* 1c */ int mBufferLen;
    /* 20 */ u8 mMessageBlock[0x40];
    /* 60 */ u8 mUnk_60[8];
} DGTHash2Context;

void DGT_Hash2CalcHmac(u8 *digest, const u8 *binPtr, u32 binLen, const u8 *keyPtr, s32 keyLen);
void DGTi_Hash2ProcessMessageBlock(DGTHash2Context *ctx, u8 *source, int length);

#ifdef __cplusplus
}
#endif

typedef struct DGTHash2Context DGTHash2Context;

#ifdef __cplusplus
extern "C" {
#endif

extern void (*DGTi_Hash2ProcessMessageBlockFunc)(DGTHash2Context *, u8 *, int);

void DGT_Hash2GetDigest(DGTHash2Context *ctx, u8 *digest, ...);
void DGT_Hash2SetSource(DGTHash2Context *ctx, const u8 *input, u32 length);

#ifdef __cplusplus
}
#endif

typedef struct DGTHash2Context DGTHash2Context;

#ifdef __cplusplus
extern "C" {
#endif

void DGT_Hash2Reset(DGTHash2Context *ctx);

#ifdef __cplusplus
}
#endif

typedef struct DGTHash2Context DGTHash2Context;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TPData {
    /* 00 */ s16 mX;
    /* 02 */ s16 mY;
    /* 04 */ u16 mTouch;
    /* 06 */ u16 mValidity;
} TPData;

typedef struct Unk02096178Calib {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ s32 mUnk_10;
    /* 14 */ s32 mUnk_14;
} Unk02096178Calib;

typedef struct TouchPanelSamplingState {
    /* 00 */ void (*mUnk_00)(u32, u32, u32);
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ TPData *mUnk_10;
    /* 14 */ u16 mUnk_14;
    /* 16 */ u8 mUnk_16[2];
    /* 18 */ Unk02096178Calib mUnk_18;
    /* 30 */ u16 mUnk_30;
    /* 32 */ vu16 mUnk_32;
    /* 34 */ vu16 mUnk_34;
    /* 36 */ vu16 mUnk_36;
} TouchPanelSamplingState;

u32 DGT_SetOverlayTableMode(u32 flag);
void DGTi_hash2_arm4_small(DGTHash2Context *a, u8 *b, int c);
u32 TP_CheckError(u32 commandFlgs);
void TP_WaitBusy(u32 commandFlgs);
void TP_GetCalibratedPoint(TPData *disp, TPData *raw);

#ifdef __cplusplus
}
#endif
