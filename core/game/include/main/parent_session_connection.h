#pragma once

#include "types.h"

struct ParticipantInfo;

void ClearEntryResetStagesExchangeUntilLevel(void);
u8 *GetParentEntryId(u32 entryIndex);
ParticipantInfo *GetParentEntryInfo(u32 entryIndex);
void StartParentSessionStepTimer(void);
BOOL TryStartFakeScanConnection(void);
void AdvanceParticipantConnection(void);
void NopConnectionStateHandler(void);
void AdvanceFakeScanConnection(void);
void AdvanceParentSessionByStep(void);
void CopyChildInfoAndCountParticipants(void);
BOOL TryCreateMessageThread(void);
