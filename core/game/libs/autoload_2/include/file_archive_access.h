#pragma once

#include "types.h"

struct ParentEntry;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ParticipantRecord {
    /* 00 */ u8 mUnk_00[0x3e];
} ParticipantRecord;

extern u16 gFakeScanState;

u32 TryStartFakeScan(u32 a);
u32 GetFakeChildState(void);
void SetFakeChildState(u32 state);
u32 GetFakeScanState(void);
void SetFakeScanState(u16 state);
u8 *FindChildMacAddressUnlessStage0Or1(u32 a);
void *GetBootDataPointerIfMultiBootChild(void);
u8 *FindChildRecordUnlessStage0Or1(u32 a);
u32 AdvanceMultiBootParentSession(u32 a);
u32 TryStartMultiBootParentSession(u32 a, u32 b);
u32 TryClearEntryFlag(void);
u32 IsWirelessState8To10(void);
u32 GetLinkLevel(void);
u32 GetParticipantCount(void);
u32 IsParticipantPresent(u32 a);
u32 IsMultiBootParentInactive(void);
u32 IsMultiBootParentActive(void);
u32 ConnectionMB_IsMultiBootChild(void);
u32 TryShutDownWireless(void);
ParticipantRecord *FindParticipantRecord(u32 a);
u32 TryShareParticipantRecords(void *a);
u32 IsBlockSessionUnusedOrStateTwo(void);
u32 TryConnectToParentEntryOrShutDown(u32 a);
ParentEntry *GetParentEntries(void);
u32 TryStartParentScan(u32 a, u8 *b);

u16 GetIndexBitMask(void);
u16 GetConnectMessageValue(void);
u32 GetParticipantBitMask(void);
u16 GetOwnParticipantIndex(void);
u32 TryStartParentWithUserGameInfo(u32 a, u8 b, u32 c, u16 d);
void JoinBlockReadThread(void);
void StartBlockReadThread(void);
void WakeBlockReadThread(void);
void StopBlockSession(void);
void StartBlockSessionRoleAndSendMp(void);
void SendMpDataToPort(void);
void SendNextPendingBlockMessage(void);
void SetParentStateThreeDropStageOneChildren(void);
void EndConnectionByConnectionKind(void);
void ResetWirelessOrSetStateTen(void);
BOOL TryResetWireless(void);
BOOL TryEndChildMp(void);
BOOL TryEndChildKeySharingAndMp(void);
BOOL TryStartConnect(void);
BOOL TrySetChildWepKey(void);

#ifdef __cplusplus
}
#endif
