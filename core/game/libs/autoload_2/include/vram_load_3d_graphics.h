#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02084418 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
} Unk02084418;

void GX_EndLoadTexPltt(void);
void GX_LoadTexPltt(const void *src, u32 offset, u32 size);
void GX_BeginLoadTexPltt(void);
void GX_EndLoadTex(void);
void GX_LoadTex(const void *src, u32 offset, u32 size);
void GX_BeginLoadTex(void);
void GX_SendFifo48B(const void *pSrc, void *pDest);
s32 GetIrqStackErrorNumber(void);
void OS_SetIrqStackChecker(void);
void OSi_EnterTimerCallback(s32 timerNo, void (*callback)(u32), s32 arg);

#ifdef __cplusplus
}
#endif
