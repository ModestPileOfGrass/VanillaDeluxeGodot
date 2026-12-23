#pragma once

#include "types.h"

typedef struct TPCalibrateParam TPCalibrateParam;

#ifdef __cplusplus
extern "C" {
#endif

u32 TP_CalcCalibrateParam(TPCalibrateParam *calibrate, u16 rawX1, u16 rawY1, u16 dx1, u16 dy1, u16 rawX2, u16 rawY2,
                          u16 dx2, u16 dy2);

#ifdef __cplusplus
}
#endif

typedef struct TPCalibrateParam TPCalibrateParam;
typedef struct TPData TPData;

#ifdef __cplusplus
extern "C" {
#endif

u32 TP_GetLatestIndexInAuto(void);
void TP_RequestAutoSamplingStartAsync(u32 vcount, u32 frequence, TPData *samplingBufs, u32 bufSize);
void TP_SetCalibrateParam(TPCalibrateParam *param);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TPCalibrateParam {
    /* 00 */ s16 mX0;
    /* 02 */ s16 mY0;
    /* 04 */ s16 mXDotSize;
    /* 06 */ s16 mYDotSize;
} TPCalibrateParam;

BOOL TP_GetUserInfo(TPCalibrateParam *calibrate);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MICWork {
    /* 00 */ vu32 mLock;
    /* 04 */ void (*mCallback)(u32, u32);
    /* 08 */ u32 mCallbackArg;
    /* 0c */ u32 mCommonResult;
    /* 10 */ void (*mFull)(u32, u32);
    /* 14 */ u32 mFullArg;
    /* 18 */ u16 *mDstBuf;
} MICWork;

typedef union Unk0206c200 {
    struct {
        /* 00 */ u16 mUnk_00;
        /* 02 */ u16 mUnk_02;
    };
    struct {
        /* 00 */ u32 mUnk_00_0 : 12;
        /* 00 */ u32 mUnk_00_12 : 12;
        /* 00 */ u32 mUnk_00_24 : 1;
        /* 00 */ u32 mUnk_00_25 : 2;
        /* 00 */ u32 mUnk_00_27 : 5;
    };
} Unk0206c200;

void TP_Init(void);
void TPi_TpCallback(u32 tag, u32 data, u32 err);
void MicWaitBusy(void);
void MicGetResultCallback(u32 a, u32 b);

#ifdef __cplusplus
}
#endif
