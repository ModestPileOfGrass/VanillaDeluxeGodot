#pragma once

#include "types.h"
#include "thread_scheduler_2.h"

struct ParentEntry;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0208c3c0 {
    /* 000 */ u8 mUnk_000[0x400];
    /* 400 */ OSThread mUnk_400;
    /* 4c0 */ u32 mUnk_4c0;
    /* 4c4 */ vu32 mUnk_4c4;
} Unk0208c3c0;

void AddScannedParentDescription(ParentEntry *a);
u32 GetMpParameterFlag(void);
u32 TrySetMpParameterRaisingFlag(void);
void SetMpParameterFlagIfSecondHalfwordZero(u16 *a);
u32 TrySetMpParameterClearingFlag(void);
void ClearMpParameterFlagIfSecondHalfwordZero(u16 *a);
void InitParentSessionState(u64 a);
u32 TryMeasureChannelAndShutDown(void);
u32 TryInitWirelessWithTimeout(s32 a);
u32 HasChildWithMacAddress(u8 *a);
void DiscardBlockSessionState(void);
void *AllocOrFreeBlockSessionBuffer(void *a, s32 b, void *c);
void ProcessIndicationMessage(u16 *a);
void WorkerBlockReadLoop(void *a);
void SetBlockSessionMask3550SansBitZero(u32 a);
u32 GetBlockSessionMask3558OrZero(void);
u32 GetBlockSessionState(void);

#ifdef __cplusplus
}
#endif
