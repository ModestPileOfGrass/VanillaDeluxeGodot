#pragma once

#include "types.h"
#include "card_removal_handling.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0206fae4 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ u32 mUnk_04[63];
} Unk0206fae4;

s32 WMi_CheckIdle(void);
s32 WMi_CheckInitialized(void);
WMArm9Buf *WMi_GetSystemWork(void);
s32 WMi_SendCommandDirect(void *data, u32 length);
s32 WMi_SendCommand(u32 id, u16 paramNum, ...);
Unk0206fae4 *WmGetCommandBuffer4Arm7(void);
void WMi_SetCallbackTable(u32 id, void (*callback)(void *));
s32 WM_Finish(void);
s32 WmInitCore(void *wmSysBuf, u16 dmaNo, u32 bufSize);
s32 WM_Init(void *wmSysBuf, u16 dmaNo);
u16 WM_GetNextTgid(void);

#ifdef __cplusplus
}
#endif
