#pragma once

#include "types.h"

typedef struct CARDRomStat CARDRomStat;
typedef struct CARDiCommon CARDiCommon;

#ifdef __cplusplus
extern "C" {
#endif

s32 CARDi_ReadFromCache(CARDRomStat *romStat);
s32 CARDi_Request(CARDiCommon *common, u32 reqType, s32 retryCount);
void CARDi_TaskThread(void *arg);
void CARDi_OnFifoRecv(u32 tag, u32 data, s32 err);
void CARDi_SendtoPxi(u32 data, u32 wait);
void CARDi_CheckPulledOutCore(u32 id);

#ifdef __cplusplus
}
#endif
