#pragma once

#include "types.h"
#include "wireless_link_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0204baf0 {
    /* 00 */ u8 mUnk_00[2];
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u8 mUnk_06[2];
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[6];
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
} Unk0204baf0;

u32 TryEndParentKeySharingAndMp(void);
u32 TryStartParentKeySharing(void);
void ProcessParentSharingMessage(WirelessMessage *a);
u32 TryStartParentMp(void);
void ProcessStartParentMessage(Unk0204baf0 *a);
u32 TryStartParent(void);
void ProcessSetParentWepKeyMessage(WirelessMessage *a);
u32 TrySetParentWepKey(void);
void ProcessSetParentParameterMessage(WirelessMessage *a);
u32 TrySetParentParameter(void);
void RecordFirstWirelessResult(s32 result);
void SetWirelessState(s32 state);
void ForwardFreeToCurrentHeap(void *a);
void *AllocBufferFromCurrentHeap(u32 a);
void *ForwardAllocFromCurrentHeap(u32 a);
void FreeToCurrentHeapViaWrapper(void *a);
void *AllocFromCurrentHeapViaAllocFromHeap(u32 a);
u32 ReadBackupBlockWithFallback(u8 *buffer, u32 size, u32 blockNumber);

#ifdef __cplusplus
}
#endif
