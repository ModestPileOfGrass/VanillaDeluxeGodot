#include "main/parent_session_connection.h"
#include "main/connection_callback_queue.h"
#include "main/wireless_connection_stages.h"
#include "cpu_clear_copy_fill_bytes.h"

static inline BOOL IsConnectionInitBitsSet(void) {
    return gConnectionInitBits == 6;
}

static inline BOOL IsConnectionActive(void) {
    BOOL result = FALSE;
    if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
        result = TRUE;
    }
    return result;
}

void AdvanceParentSessionByStep(void) {
    u32 advanceResult;

    switch (gConnectionStep) {
        case 0:
            advanceResult = AdvanceMultiBootParentSession(2);
            CopyChildInfoAndCountParticipants();
            if (advanceResult == 0) {
                gStatusBits = 0x1000;
            }
            break;
        case 1:
            advanceResult = AdvanceMultiBootParentSession(3);
            CopyChildInfoAndCountParticipants();
            if (advanceResult == 5) {
                gParticipantCountThreshold = gPresentParticipantCount;
                TryCreateMessageThread();
            } else if (advanceResult == 0) {
                gStatusBits = 0x1000;
            }
            break;
        case PARENT_SESSION_RESET_WHEN_DONE:
            if (AdvanceMultiBootParentSession(6) == 0) {
                ResetConnectionStateAndParentId();
            }
            break;
    }
    if (gConnectionState == CONNECTION_STATE_PARENT_SESSION_STEP &&
        (gConnectionStep == 1 || gConnectionStep == PARENT_SESSION_RESET_WHEN_DONE)) {
        if (--gConnectionTimeoutCounter == 0) {
            gStatusBits = 0x1000;
        }
    }
}

void AdvanceFakeScanConnection(void) {
    if (gConnectionStep != 1) {
        return;
    }
    if (IsFakeChildState11() != 0) {
        TryEndFakeScanAndFreeBuffer();
        TryStartParentEntry();
    } else if (IsFakeChildStateOneOfFour() != 0) {
        gStatusBits = 4;
    }
}

void AdvanceParticipantConnection(void) {
    u32 participantBits;
    s32 participantBitCount;
    s32 participantIndex;

    if ((ExchangeAndReadParticipantRecords(RECORD_PAYLOAD_PARTICIPANT_INFO) & 0x10) == 0) {
        UpdateParticipantFlagsAndCount();
        if (gIsMultiBootOrFakeScan != 0 && gPresentParticipantCount >= gParticipantCountThreshold) {
            ClearEntryResetStagesExchangeUntilLevel();
        }
    }
    if (gIsMultiBootOrFakeScan == 0) {
        return;
    }
    participantBits = GetParticipantBitMask();
    participantBitCount = 0;
    for (participantIndex = 0; participantIndex < gMaxParticipantCount; participantIndex++) {
        if (participantBits & (1 << participantIndex)) {
            participantBitCount++;
            gParticipantFlags[participantIndex] |= 4;
        } else if (gParticipantFlags[participantIndex] & 4) {
            gStatusBits = 8;
        }
    }
    if (gConnectionStep != 1) {
        return;
    }
    if (participantBitCount < gParticipantCountThreshold) {
        gConnectionTimeoutCounter++;
        if (gConnectionTimeoutCounter > 600) {
            gStatusBits = 8;
        }
    } else {
        gConnectionStep = 0;
    }
}

void NopConnectionStateHandler(void) {}

void CopyChildInfoAndCountParticipants(void) {
    u8 participantCount;
    u8 childIndex;
    ParticipantInfo *childInfo;
    ParticipantInfo *participant;

    participantCount = 1;
    for (childIndex = 1; childIndex < gMaxParticipantCount; childIndex++) {
        childInfo = (ParticipantInfo *) FindChildRecordUnlessStage0Or1(childIndex);
        if (childInfo != NULL) {
            gParticipantFlags[childIndex] |= 2;
            participant = &gParticipantInfos[childIndex];
            gParticipantInfos[childIndex].mFavoriteColorAndParticipantIndex =
                childInfo->mFavoriteColorAndParticipantIndex;
            participant->mNickNameLength = childInfo->mNickNameLength;
            participant->mNickName = childInfo->mNickName;
            MI_CpuCopy8(FindChildMacAddressUnlessStage0Or1(childIndex), &gParticipantInfos[childIndex].mMacAddress, 6);
            gParticipantInfos[childIndex].mIsFilled = 1;
            participantCount++;
        } else {
            gParticipantFlags[childIndex] &= ~2;
            gParticipantInfos[childIndex].mIsFilled = 0;
        }
    }
    gPresentParticipantCount = participantCount;
}

BOOL TryCreateMessageThread(void) {
    if (!IsConnectionInitBitsSet()) {
        return FALSE;
    }
    if (IsConnectionActive() && gConnectionState != CONNECTION_STATE_PARENT_SESSION_STEP) {
        return FALSE;
    }
    TryDisableWirelessOutsideConnection();
    WriteParticipantInfo(gParticipantInfos);
    gParticipantInfos->mIsFilled = 1;
    if (TryStartParentWithUserGameInfo(gSessionGgid, gParentStartArgument,
                                       (u32) (gParticipantInfos->mIsFilled ? gParticipantInfos : NULL), 30) != 0) {
        ResetConnectionAndParticipants(1);
        gParticipantFlags[0] |= 2;
        gOwnParticipantIndex = 0;
        StartConnectionState(CONNECTION_STATE_PARTICIPANT_CONNECTION);
        if (gIsMultiBootOrFakeScan != 0) {
            gCurrentStage = 2;
            gConnectionStep = 1;
        }
        CreateMessageThread();
        return TRUE;
    }
    gParticipantInfos->mIsFilled = 0;
    return FALSE;
}

BOOL TryStartParentSessionWithInfo(ParentSessionInfo *parentInfo) {
    if (!IsConnectionInitBitsSet()) {
        return FALSE;
    }
    if (IsConnectionActive()) {
        return FALSE;
    }
    TryDisableWirelessOutsideConnection();
    parentInfo->mLanguage = gLanguage;
    if (TryStartMultiBootParentSession(gSessionGgid, (u32) parentInfo) == 0) {
        return FALSE;
    }
    ResetConnectionAndParticipants(1);
    gOwnParticipantIndex = 0;
    gIsMultiBootOrFakeScan = 1;
    StartConnectionState(CONNECTION_STATE_PARENT_SESSION_STEP);
    gParticipantFlags[0] |= 2;
    return TRUE;
}

BOOL TryStartFakeScanConnection(void) {
    if (!IsConnectionInitBitsSet()) {
        return FALSE;
    }
    if (IsConnectionActive()) {
        return FALSE;
    }
    TryDisableWirelessOutsideConnection();
    if (TryStartFakeScan(gSessionGgid) == 0) {
        return FALSE;
    }
    ResetConnectionAndParticipants(0);
    gIsMultiBootOrFakeScan = 1;
    StartConnectionState(CONNECTION_STATE_FAKE_SCAN);
    return TRUE;
}

void StartParentSessionStepTimer(void) {
    if (gConnectionState != CONNECTION_STATE_PARENT_SESSION_STEP) {
        return;
    }
    if (gConnectionStep == 0) {
        gConnectionStep = 1;
        gConnectionTimeoutCounter = 3600;
    }
}

ParticipantInfo *GetParentEntryInfo(u32 entryIndex) {
    u8 *parentEntry = (u8 *) FindParentEntry(entryIndex);
    ParticipantInfo *infoRecord;

    if (parentEntry != NULL) {
        if (IsFakeScanActive() == 0) {
            infoRecord = (ParticipantInfo *) (parentEntry + 0x50);
        } else {
            infoRecord = (ParticipantInfo *) ((u8 *) GetFakeParentGameInfoTable() + entryIndex * 0x4c0 + 0x220);
        }
        if (infoRecord->mNickNameLength != 0) {
            return infoRecord;
        }
    }
    return NULL;
}

u8 *GetParentEntryId(u32 entryIndex) {
    u8 *parentEntry = (u8 *) FindParentEntry(entryIndex);

    if (parentEntry != NULL) {
        return parentEntry + 4;
    }
    return NULL;
}

void ClearEntryResetStagesExchangeUntilLevel(void) {
    if (IsMultiBootParentActive() == 0) {
        return;
    }
    TryClearEntryFlag();
    ResetStages();
    SetOwnIndexLevelAndExchangeUntilLevel();
}
