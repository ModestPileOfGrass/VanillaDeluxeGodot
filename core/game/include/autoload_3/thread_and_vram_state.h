#pragma once

#include "types.h"

typedef struct OSThread OSThread;
typedef struct OSThreadInfo OSThreadInfo;

extern u32 sSubBGExtPltt;
extern u32 OSi_IsThreadInitialized;
extern OSThread **OSi_CurrentThreadPtr;
extern void (*OSi_SystemCallbackInSwitchThread)(OSThread *, OSThread *);
extern u32 OSi_ThreadIdCount;
extern u32 OSi_RescheduleCount;
extern u8 *OSi_StackForDestructor;
extern u32 gLockInitialized;
extern s32 gIrqStackCheckOffset;
extern u32 sTexLCDCBlk2;
extern u32 sTex;
extern u32 gTextureLoadBankMask;
extern u32 gTexturePaletteLoadBankMask;
extern u32 sTexPltt;
extern u32 sTexLCDCBlk1;
extern u32 sBGExtPltt;
extern u32 gBgExtPaletteLoadBase;
extern u32 gBgExtPaletteLoadBaseOffset;
extern u32 sOBJExtPltt;
extern u32 gObjExtPaletteLoadBase;
extern OSThreadInfo OSi_ThreadInfo;
extern OSThread OSi_IdleThread;
