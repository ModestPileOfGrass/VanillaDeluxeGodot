#pragma once

#include "types.h"

typedef struct CARDiCommon CARDiCommon;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CARDRomStat {
    /* 00 */ void (*mReadFunc)(struct CARDRomStat *a);
    /* 04 */ u32 mCtrl;
    /* 08 */ u32 mCachePage;
    /* 0c */ u8 mDummy[0x14];
    /* 20 */ u32 mCacheBuf[128];
} CARDRomStat;

u32 CARD_IsEnabled(void);
void CARDi_InitCommon(void);
void CARDi_UnlockResource(u32 owner, u32 target);
void CARDi_LockResource(u32 owner, u32 target);
void CARDi_SetTask(void (*task)(void *task));
void CARDi_IdentifyBackupCore(s32 a);
s32 CARD_IdentifyBackup(s32 type);
u32 CARD_GetBackupTotalSize(void);
s32 CARDi_RequestStreamCommand(u32 src, u32 dst, u32 len, u32 callback, void *callbackArg, s32 isAsync, u32 reqType,
                               u32 reqRetry, u32 reqMode);
void CARDi_RequestStreamCommandCore(CARDiCommon *common);
void (*CARDi_GetRomAccessor(void))(CARDRomStat *a);
s32 CARD_WaitRomAsync(void);
void CARD_Init(void);
void CARDi_ReadRom(u32 dma, u32 src, u32 dst, u32 len, void (*callback)(void *dma), void *callbackArg, s32 isAsync);
void CARDi_ReadRomSyncCore(void *taskCommon);
u32 CARDi_ReadRomIDCore(void);
void CARDi_ReadCard(CARDRomStat *romStat);
u32 CARDi_TryReadCardDma(CARDRomStat *romStat);
void CARDi_OnReadCard(void);
void CARDi_SetCardDma(void);

#ifdef __cplusplus
}
#endif
