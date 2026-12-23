#include "coop.h"  // PORT: coop
#include "main/wireless_connection_stages.h"
#include "main/connection_callback_queue.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/byte_exchange.h"
#include "reset_interrupts_halt_5.h"
#include "wireless_system_commands.h"
#include "thread_sync_and_console_info_7.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/link_level_tiles.h"
#include "registers.h"
#include "types.h"
#include "autoload_2/vector.h"
#include "main/display_and_geometry_init.h"
#include "vram_load_2d_graphics.h"
#include "thread_sync_and_console_info_6.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "scanned_parent_and_mp_flag.h"

void AdvanceConnectionParentEntry(void) {
    u32 exchangeResult;
    u32 participantMask;
    s32 i;

    switch (gConnectionStep) {
        case 0:
            if (gIsMultiBootOrFakeScan != 0) {
                if (TryEntryToParent(4) == 0) {
                    gConnectionTimeoutCounter++;
                    if (gConnectionTimeoutCounter > 180) {
                        gStatusBits = 1;
                    }
                }
            }
            break;
        case 1:
            if (IsBlockSessionUnusedOrStateTwo()) {
                gConnectionStep = PARENT_ENTRY_EXCHANGE_PARTICIPANT_INFO;
                gOwnParticipantIndex = GetOwnParticipantIndex();
                ResetStages();
            } else {
                gConnectionTimeoutCounter--;
                if (gConnectionTimeoutCounter == 0) {
                    gStatusBits = 0x2000;
                }
            }
            break;
        case PARENT_ENTRY_EXCHANGE_PARTICIPANT_INFO:
            exchangeResult = ExchangeAndReadParticipantRecords(RECORD_PAYLOAD_PARTICIPANT_INFO);
            if (!(exchangeResult & 16)) {
                UpdateParticipantFlagsAndCount();
                if (exchangeResult & 1) {
                    SetOwnIndexLevelAndExchangeUntilLevel();
                } else if (!(*gParticipantFlags & 1)) {
                    if (gIsMultiBootOrFakeScan != 0) {
                        gStatusBits |= 2;
                    }
                }
            }
            break;
    }
    if (gIsMultiBootOrFakeScan == 0) {
        return;
    }
    participantMask = GetParticipantBitMask();
    for (i = 0; i < gMaxParticipantCount; i++) {
        if (participantMask & (1 << i)) {
            gParticipantFlags[i] |= 4;
        } else if (gParticipantFlags[i] & 4) {
            gStatusBits = 8;
        }
    }
}

void AdvanceConnectionStageExchange(void) {
    u32 exchangeResult;
    u8 requestedStage;
    u8 payloadCode;

    switch (gConnectionStep) {
        case 0:
            requestedStage = gRequestedStage;
            if (requestedStage == 0) {
                gConnectionStep = 1;
            } else {
                if (requestedStage == 1) {
                    payloadCode = RECORD_PAYLOAD_REQUEST_FIRST_STAGE;
                } else if (requestedStage == 2) {
                    payloadCode = RECORD_PAYLOAD_REQUEST_SECOND_STAGE;
                } else {
                    payloadCode = RECORD_PAYLOAD_REQUEST_OTHER_STAGE;
                }
                exchangeResult = ExchangeAndReadParticipantRecords(payloadCode);
                CheckParticipantsAndSeeds();
                break;
            }
        case 1:
            exchangeResult = ExchangeAndReadParticipantRecords(RECORD_PAYLOAD_REQUEST_OTHER_STAGE);
            CheckParticipantsAndSeeds();
            break;
    }
    if (exchangeResult & 8) {
        if (ConnectionMB_IsMultiBootChild() == 0) {
            ResetStages();
        }
        SetOwnIndexLevelAndExchangeUntilLevel();
        return;
    }
    if (exchangeResult & 4) {
        OS_LockMutex((struct OSMutex *) &gMutexHolder);
        if (gCurrentStage == 1) {
            gCurrentStage = 2;
            gIsRecordExchangeStarted = 0;
            gConnectionLevel = 1;
        }
        OS_UnlockMutex((struct OSMutex *) &gMutexHolder);
    }
}

u32 ExchangeAndReadParticipantRecords(u8 payloadCode) {
    u32 resultBits;
    u8 i;
    SharedRecord *record;
    u8 payloadCode51Count;
    u8 j;

    gOwnParticipantRecord.mPayloadCode = payloadCode;
    resultBits = 0;
    if (gCurrentStage == 2) {
        if (ConnectionMB_IsMultiBootChild() != 0) {
            return 0;
        }
    }
    while (TryShareParticipantRecords(&gOwnParticipantRecord) == 0) {
        if (IsWirelessState8To10()) {
            for (i = 0; i < gMaxParticipantCount; i++) {
                gParticipantFlags[i] &= ~1;
            }
            if (gIsMultiBootOrFakeScan == 0) {
                if (gConnectionLevel < 1) {
                    gStatusBits = 4;
                    return 0;
                }
            }
            gStatusBits = 0x4000;
            return 0;
        }
        if (gCurrentStage == 2) {
            return 0;
        }
        if (gIsMultiBootOrFakeScan != 0) {
            if (gConnectionLevel < 1) {
                return 16;
            }
        }
        gWaitLoopCallback();
        UpdateSleep();
    }
    payloadCode51Count = 0;
    for (j = 0; j < gMaxParticipantCount; j++) {
        record = (SharedRecord *) FindParticipantRecord(j);
        if (record != NULL) {
            switch (record->mPayloadCode) {
                case RECORD_PAYLOAD_EXCHANGE_UNTIL_LEVEL:
                    if (j == 0) {
                        if (gConnectionState == CONNECTION_STATE_PARENT_ENTRY) {
                            if (gConnectionStep == PARENT_ENTRY_EXCHANGE_PARTICIPANT_INFO) {
                                resultBits |= 1;
                            }
                        }
                    }
                    break;
                case RECORD_PAYLOAD_PARTICIPANT_INFO: {
                    ParticipantInfo *info = &gParticipantInfos[j];
                    info->mFavoriteColorAndParticipantIndex = record->mPayload.mInfo.mFavoriteColorAndParticipantIndex;
                    info->mNickNameLength = record->mPayload.mInfo.mNickNameLength;
                    info->mNickName = record->mPayload.mInfo.mNickName;
                    MI_CpuCopy8(record->mPayload.mInfo.mMacAddress, gParticipantInfos[j].mMacAddress,
                                sizeof(gParticipantInfos[j].mMacAddress));
                    gParticipantInfos[j].mIsMultiBootChild = record->mPayload.mInfo.mIsMultiBootChild;
                    gParticipantInfos[j].mIsFilled = 1;
                    break;
                }
                case RECORD_PAYLOAD_EXCHANGE_NO_REQUEST:
                    break;
                case RECORD_PAYLOAD_REQUEST_FIRST_STAGE:
                    resultBits |= 2;
                    break;
                case RECORD_PAYLOAD_REQUEST_SECOND_STAGE:
                    resultBits |= 4;
                    break;
                case RECORD_PAYLOAD_REQUEST_OTHER_STAGE:
                    payloadCode51Count++;
                    break;
            }
            gParticipantFlags[j] |= 1;
        } else {
            gParticipantFlags[j] &= ~1;
        }
    }
    if (payloadCode51Count == gPresentParticipantCount) {
        resultBits |= 8;
    }
    return resultBits;
}

void UpdateParticipantFlagsAndCount(void) {
    u8 presentCount;
    u8 i;

    presentCount = 0;
    for (i = 0; i < gMaxParticipantCount; i++) {
        if (IsParticipantPresent(i) && gParticipantInfos[i].mIsFilled != 0) {
            gParticipantFlags[i] |= 2;
            presentCount++;
        } else {
            gParticipantFlags[i] &= ~2;
        }
    }
    if (presentCount >= 1) {
        gPresentParticipantCount = presentCount;
        return;
    }
    gPresentParticipantCount = 1;
    gParticipantFlags[gOwnParticipantIndex] |= 2;
}

void CheckParticipantsAndSeeds(void) {
    u8 i;
    u8 participantFlagByte;
    BOOL isConnectionLevelTwo;
    s32 firstSeed;
    BOOL allRecordsMatch;
    u8 participantIndex;
    for (i = 0; i < gMaxParticipantCount; i++) {
        participantFlagByte = gParticipantFlags[i];
        if (participantFlagByte & 2 && !(participantFlagByte & 1)) {
            gStatusBits |= 0x100 << i;
            return;
        }
    }

    isConnectionLevelTwo = gConnectionLevel == 2;
    if (isConnectionLevelTwo) {
        if (gIsRecordExchangeStarted != 0) {
            firstSeed = GetParticipantRandomSeed(0);
            for (i = 1; i < gMaxParticipantCount; i++) {
                if (gParticipantFlags[i] & 2) {
                    if (firstSeed != GetParticipantRandomSeed(i)) {
                        gStatusBits |= 0x80;
                    }
                }
            }

        } else {
            gConnectionLevel = 1;
        }
    } else {
        if (gIsRecordExchangeStarted == 0) {
            return;
        }
        if (GetParticipantPayloadCode(0) != 2) {
            return;
        }
        firstSeed = GetParticipantRandomSeed(0);
        allRecordsMatch = TRUE;
        for (participantIndex = 1; participantIndex < gMaxParticipantCount; participantIndex++) {
            if (gParticipantFlags[participantIndex] & 2) {
                if (firstSeed != GetParticipantRandomSeed(participantIndex) ||
                    GetParticipantPayloadCode(participantIndex) != 2) {
                    allRecordsMatch = FALSE;
                    break;
                }
            }
        }

        if (allRecordsMatch) {
            gSeedMatchCount++;
            if (gSeedMatchCount >= 3) {
                gConnectionLevel = 2;
                gSeedMatchCount = 0;
            }
        } else {
            gSeedMatchCount = 0;
            gByteExchangeSeed = firstSeed;
        }
    }
}

void StartConnectionState(u8 connectionState) {
    gConnectionState = connectionState;
    gConnectionStep = 0;
    gConnectionTimeoutCounter = 0;
}

BOOL TryStartParentEntry(void) {
    BOOL isInitBitsSix;
    u8 connectionState;
    BOOL isStateNotZeroOrShutDown;

    isInitBitsSix = gConnectionInitBits == 6;
    if (!isInitBitsSix) {
        return FALSE;
    }
    isStateNotZeroOrShutDown = FALSE;
    connectionState = gConnectionState;
    if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
        isStateNotZeroOrShutDown = TRUE;
    }
    if (isStateNotZeroOrShutDown) {
        if (connectionState != CONNECTION_STATE_FAKE_SCAN) {
            return FALSE;
        }
    }
    TryDisableWirelessOutsideConnection();
    if (ConnectionMB_IsMultiBootChild() != 0) {
        BootInfo *bootInfo = &SYSTEM_WORK_PTR->mWmBootBuf;
        isInitBitsSix = bootInfo->mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;
        MI_CpuCopy8((isInitBitsSix ? bootInfo->mParentBssDesc : NULL) + 4, gParentId, sizeof(gParentId));
    }
    if (TryStartParentScan(gSessionGgid, gParentId) != 0) {
        ResetConnectionAndParticipants(FALSE);
        StartConnectionState(CONNECTION_STATE_PARENT_ENTRY);
        if (gIsMultiBootOrFakeScan != 0) {
            gCurrentStage = 2;
        }
        CreateMessageThread();
        return TRUE;
    }
    return FALSE;
}

BOOL TryEnableWirelessOutsideConnection(void) {
    BOOL isStateNotZeroOrShutDown = FALSE;
    u8 connectionState = gConnectionState;
    if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
        isStateNotZeroOrShutDown = TRUE;
    }
    if (!isStateNotZeroOrShutDown) {
        if (IsWirelessEnabled() == 0) {
            return TryInitAndEnableWireless();
        }
    }
    return TRUE;
}

BOOL TryDisableWirelessOutsideConnection(void) {
    BOOL isStateNotZeroOrShutDown = FALSE;
    u8 connectionState = gConnectionState;
    if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
        isStateNotZeroOrShutDown = TRUE;
    }
    if (!isStateNotZeroOrShutDown) {
        if (IsWirelessEnabled() != 0) {
            return TryDisableAndFinishWireless();
        }
    }
    return TRUE;
}

void ResetConnectionAndParticipants(BOOL writeOwnInfo) {
    gStatusBits = 0;
    gByteExchangeSeed = 0;
    gPresentParticipantCount = 1;
    gOwnParticipantIndex = 0;
    gIsRecordExchangeStarted = 0;
    gCurrentStage = 0;
    gRequestedStage = 0;
    if (writeOwnInfo) {
        WriteParticipantInfo(gParticipantInfos);
        OS_GetMacAddress(gParticipantInfos->mMacAddress);
        gParticipantInfos->mIsMultiBootChild = 0;
        gParticipantInfos->mIsFilled = 1;
        MI_CpuFill8(gParticipantInfos + 1, 0, (gMaxParticipantCount - 1) * 30);
    } else {
        MI_CpuFill8(gParticipantInfos, 0, gMaxParticipantCount * 30);
    }
    MI_CpuFill8(gParticipantFlags, 0, gMaxParticipantCount);
    MI_CpuFill8(&gOwnParticipantRecord, 0, 62);
    ResetByteExchange();
}

void WriteParticipantInfo(ParticipantInfo *participantInfo) {
    OwnerInfo ownerInfo;

    OS_GetOwnerInfo(&ownerInfo);
    participantInfo->mFavoriteColorAndParticipantIndex =
        (participantInfo->mFavoriteColorAndParticipantIndex & ~0xf) | (ownerInfo.mFavoriteColor & 0xf);
    participantInfo->mFavoriteColorAndParticipantIndex =
        (participantInfo->mFavoriteColorAndParticipantIndex & ~0xf0) | ((gOwnParticipantIndex & 0xf) << 4);
    participantInfo->mNickNameLength = ownerInfo.mNickNameLength;
    MI_CpuCopy8(ownerInfo.mNickName, &participantInfo->mNickName, 20);
}

void ShutDownConnection(void) {
    u8 connectionState;

    connectionState = gConnectionState;
    if (connectionState == 0) {
        return;
    }
    if (connectionState == CONNECTION_STATE_PARENT_SESSION_STEP) {
        gConnectionStep = PARENT_SESSION_RESET_WHEN_DONE;
        gConnectionTimeoutCounter = 300;
        return;
    }
    if (connectionState == CONNECTION_STATE_FAKE_SCAN) {
        TryEndFakeScanAndFreeBuffer();
    } else if (connectionState == CONNECTION_STATE_NOP_HANDLER) {
        gConnectionStep = 3;
        gConnectionTimeoutCounter = 300;
        return;
    } else {
        TryShutDownWireless();
    }
    DeleteMessageThread();
    ResetConnectionStateAndParentId();
}

static inline BOOL IsOwnConnectionActiveNotNopHandler(void) {
    BOOL isConnectionActiveNotNopHandler = FALSE;
    BOOL isStateNotZeroOrNine = FALSE;

    if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
        isStateNotZeroOrNine = TRUE;
    }
    if (isStateNotZeroOrNine && gConnectionState != CONNECTION_STATE_NOP_HANDLER) {
        isConnectionActiveNotNopHandler = TRUE;
    }
    return isConnectionActiveNotNopHandler;
}

u8 gParentId[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
void *gLinkLevelTiles[4][2] = {{gLinkLevel0Tiles0, gLinkLevel0Tiles1},
                               {gLinkLevel1Tiles0, gLinkLevel1Tiles1},
                               {gLinkLevel2Tiles0, gLinkLevel2Tiles1},
                               {gLinkLevel3Tiles0, gLinkLevel3Tiles1}};

void ResetConnectionStateAndParentId(void) {
    OwnerInfo ownerInfo;

    gConnectionState = 0;
    gConnectionStep = 0;
    gConnectionLevel = 0;
    gIsMultiBootOrFakeScan = 0;
    gPresentParticipantCount = 1;
    gParticipantCountThreshold = 0;
    gOwnParticipantIndex = 0;
    MI_CpuFill8(gParentId, 0xff, sizeof(gParentId));
    MI_CpuFill8(gParticipantFlags, 0, gMaxParticipantCount);
    gUnreadConnection = 0;
    OS_GetOwnerInfo(&ownerInfo);
    gLanguage = ownerInfo.mLanguage;
}

void *FindParentEntry(u8 parentIndex) {
    ParentEntry *parentEntry;

    if (parentIndex >= 4) {
        return NULL;
    }
    if (IsFakeScanActive()) {
        parentEntry = RefreshFakeParentTables();
    } else {
        parentEntry = GetParentEntries();
    }
    parentEntry += parentIndex;
    if (parentEntry->mUnk_00 == 0) {
        return NULL;
    }
    return parentEntry;
}

u32 TryEntryToParent(u32 parentIndex) {
    ParentEntry *parentEntries;
    u8 i;

    if (IsFakeScanActive()) {
        parentEntries = RefreshFakeParentTables();
    } else {
        parentEntries = GetParentEntries();
    }
    if (parentIndex >= 4) {
        for (i = 0; i < 4; i++) {
            if (parentEntries[i].mUnk_00 != 0) {
                parentIndex = i;
                break;
            }
        }
        if (parentIndex >= 4) {
            return 0;
        }
    }
    if (IsFakeScanActive()) {
        if (!TryEntryToFakeParent((void *) parentIndex)) {
            return 0;
        }
        MI_CpuCopy8(parentEntries[parentIndex].mUnk_04, gParentId, sizeof(gParentId));
        gConnectionStep = 1;
        return 1;
    }
    if (!TryConnectToParentEntryOrShutDown(parentIndex)) {
        gStatusBits = 1;
        return 0;
    }
    gConnectionStep = 1;
    gConnectionTimeoutCounter = 0x1a4;
    return 1;
}

void SetOwnIndexLevelAndExchangeUntilLevel(void) {
    gOwnParticipantIndex = GetOwnParticipantIndex();
    gConnectionLevel = 1;
    gIsRecordExchangeStarted = 1;
    StartConnectionState(CONNECTION_STATE_EXCHANGE_UNTIL_LEVEL);
}

void ClearOwnPayloadAndStartState6(void) {
    MI_CpuFill8(gOwnParticipantRecord.mPayload.mBytes, 0, sizeof(gOwnParticipantRecord.mPayload));
    StartConnectionState(CONNECTION_STATE_EXCHANGE_BY_REQUEST);
}

void RunMessageThread(u32 entryArgument) {
    OSMessage message;

    while (1) {
        if (!OS_ReceiveMessage(&gMessageThreadQueue, &message, 0)) {
            if (gMessageThreadBusy != 0) {
                OS_LockMutex((struct OSMutex *) &gMutexHolder);
                gMessageThreadBusy = 0;
                ResetStagesIfChildAndThreadFlagOff();
                OS_UnlockMutex((struct OSMutex *) &gMutexHolder);
            }
            OS_ReceiveMessage(&gMessageThreadQueue, &message, 1);
        }
        gMessageThreadBusy = 1;
        if (message == (OSMessage) 1) {
            RunQueuedCallback(&gCallbackQueue);
        } else if (message == (OSMessage) 2) {
            return;
        }
    }
}

void CreateMessageThread(void) {
    OS_InitMessageQueue(&gMessageThreadQueue, gMessageThreadQueueBuffer, 5);
    gMessageThreadHeap = gCurrentHeap;
    gMessageThreadStack = (u8 *) AllocFromHeapExWrapper(gCurrentHeap, 0x1000, -4);
    OS_CreateThread(&gMessageThread, (void (*)(u32)) RunMessageThread, 0, gMessageThreadStack + 0x1000, 0x1000, 15);
    OS_SetThreadStackWarningOffset(&gMessageThread, 1024);
    SetThreadHeap(&gMessageThread, gCurrentHeap);
    OS_WakeupThreadDirect(&gMessageThread);
    gMessageThreadCreated = 1;
}

void DeleteMessageThread(void) {
    if (gMessageThreadCreated == 0) {
        return;
    }
    OS_JamMessage(&gMessageThreadQueue, (OSMessage) 2, 1);
    while (OS_IsThreadTerminated(&gMessageThread) == 0) {
    }
    if (gMessageThreadStack != NULL) {
        FreeToHeapWrapper(gMessageThreadHeap, gMessageThreadStack);
        gMessageThreadStack = NULL;
    }
    gMessageThreadBusy = 0;
    gMessageThreadCreated = 0;
}

s32 RunOrQueueCallbackWithStage(void (*callbackFunction)(s32), s32 callbackArgument, s32 timeLimit, u32 stage) {
    s32 entryIndex;
    BOOL isConnectionActiveNotNopHandler = IsOwnConnectionActiveNotNopHandler();
    if (!isConnectionActiveNotNopHandler) {
        callbackFunction(callbackArgument);
        return 1;
    }
    entryIndex = QueueCallback(&gCallbackQueue, callbackFunction, callbackArgument, timeLimit);
    if (entryIndex >= 0) {
        RequestStage(stage);
        OS_SendMessage(&gMessageThreadQueue, (OSMessage) 1, 0);
    }
    return entryIndex;
}

BOOL IsQueuedCallbackDone(s32 entryIndex) {
    if (entryIndex >= 0) {
        return IsCallbackEntryDone(&gCallbackQueue, entryIndex);
    }
    if (IsEveryCallbackEntryDone(&gCallbackQueue) && gMessageThreadBusy == 0) {
        return TRUE;
    }
    return FALSE;
}

void RequestStageUnlessInStage2(u32 stage) {
    BOOL isConnectionActiveNotNopHandler = IsOwnConnectionActiveNotNopHandler();
    if (!isConnectionActiveNotNopHandler) {
        return;
    }
    if (gCurrentStage == 2) {
        return;
    }
    RequestStage(stage);
}

void ResetStagesIfChildAndThreadFlagOff(void) {
    if (gMessageThreadBusy != 0) {
        return;
    }
    if (!ConnectionMB_IsMultiBootChild()) {
        return;
    }
    ResetStages();
}

void RequestSecondStageFromFirst(void) {
    OS_LockMutex((struct OSMutex *) &gMutexHolder);
    if (gCurrentStage == 1) {
        RequestStage(2);
    }
    OS_UnlockMutex((struct OSMutex *) &gMutexHolder);
}

void RequestStage(u32 stage) {
    if (!ConnectionMB_IsMultiBootChild()) {
        return;
    }
    if ((u8) (gConnectionState + 250) <= 1) {
        gRequestedStage = stage;
    }
}

void SetStageAndStartConnectionState(u32 stage) {
    if (stage == gCurrentStage) {
        return;
    }
    if (IsMultiBootParentActive()) {
        TrySetMpParameterRaisingFlag();
    }
    gCurrentStage = stage;
    if (stage == 2) {
        gIsRecordExchangeStarted = 0;
        gConnectionLevel = 1;
    }
    StartConnectionState(CONNECTION_STATE_STAGE_EXCHANGE);
}

void ResetStages(void) {
    if (IsMultiBootParentActive()) {
        TrySetMpParameterClearingFlag();
    }
    gCurrentStage = 0;
    gRequestedStage = 0;
}

BOOL IsAnyParticipantMultiBootChild(void) {
    s32 i;
    u8 maxParticipantCount;
    ParticipantInfo *entry;
    for (i = 0, maxParticipantCount = gMaxParticipantCount; i < maxParticipantCount; i++) {
        entry = &gParticipantInfos[i];
        if (entry->mIsMultiBootChild != 0) {
            return TRUE;
        }
    }

    return FALSE;
}

u32 ComputeParentGgid(void) {
    u8 *parentBssDesc;
    BootInfo *bootInfo = &SYSTEM_WORK_PTR->mWmBootBuf;
    BOOL isMultiBootChild = bootInfo->mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;

    if (isMultiBootChild) {
        parentBssDesc = bootInfo->mParentBssDesc;
    } else {
        parentBssDesc = NULL;
    }
    return parentBssDesc[15] << 24 | parentBssDesc[14] << 16 | parentBssDesc[13] << 8 | parentBssDesc[12];
}

SharedRecord *FindParticipantRecordOrOwn(u32 participantIndex) {
    BOOL isConnectionActiveNotNopHandler = IsOwnConnectionActiveNotNopHandler();
    if (isConnectionActiveNotNopHandler) {
        SharedRecord *participantRecord = (SharedRecord *) FindParticipantRecord((u16) participantIndex);
        if (participantRecord) {
            return participantRecord;
        }
        if (participantIndex == gOwnParticipantIndex) {
            return &gOwnParticipantRecord;
        }
        return NULL;
    }
    if (participantIndex == gOwnParticipantIndex) {
        return &gOwnParticipantRecord;
    }
    return NULL;
}

u32 GetParticipantPayloadCode(u32 participantIndex) {
    SharedRecord *record = FindParticipantRecordOrOwn(participantIndex);

    if (record != NULL) {
        return record->mPayloadCode;
    }
    return 0;
}

u32 GetParticipantRandomSeed(u32 participantIndex) {
    SharedRecord *record = FindParticipantRecordOrOwn(participantIndex);

    if (record != NULL) {
        return record->mRandomSeed;
    }
    return 0;
}

void SetOwnPayloadByte(u32 byteIndex, u32 value) {
    gOwnParticipantRecord.mPayload.mBytes[byteIndex] = value;
}

u32 GetParticipantPayloadByte(u32 participantIndex, u32 byteIndex) {
    SharedRecord *record = FindParticipantRecordOrOwn(participantIndex);

    if (record != NULL && (record->mPayloadCode & 0xf) == 3) {
        return record->mPayload.mBytes[byteIndex];
    }
    return 0;
}

void UploadObjTilePair(void *vramBase, const void *firstTile, const void *secondTile, u32 tileIndex, u8 isSubDisplay) {
    u32 objMappingBits;
    u8 *destination;
    u32 tileStride;

    if (isSubDisplay) {
        objMappingBits = reg_GXS_DB_DISPCNT & 0x300010;
    } else {
        objMappingBits = reg_GX_DISPCNT & 0x300010;
    }
    if (objMappingBits == 0) {
        destination = (u8 *) vramBase + tileIndex * 32;
        MIi_CpuCopyFast(firstTile, destination, 0x40);
        MIi_CpuCopyFast(secondTile, destination + 0x400, 0x40);
        return;
    }
    switch (objMappingBits) {
        case 0x100010:
            tileStride = 64;
            break;
        case 0x200010:
            tileStride = 128;
            break;
        case 0x300010:
            tileStride = 256;
            break;
        default:
            tileStride = 32;
            break;
    }
    destination = (u8 *) vramBase + tileStride * tileIndex;
    MIi_CpuCopyFast(firstTile, destination, 0x40);
    MIi_CpuCopyFast(secondTile, destination + 0x40, 0x40);
}

void UploadObjPltt(u32 unusedTileIndex, u32 paletteIndex, u32 isSubDisplay) {
    BOOL isConnectionActiveNotNopHandler = IsOwnConnectionActiveNotNopHandler();
    if (!isConnectionActiveNotNopHandler && !IsWirelessEnabled()) {
        return;
    }
    if (isSubDisplay != 0) {
        GXS_LoadOBJPltt(&gConnectionObjPalette[9], paletteIndex * 32 + 0x12, 14);
    } else {
        GX_LoadOBJPltt(&gConnectionObjPalette[9], paletteIndex * 32 + 0x12, 14);
    }
}

void DrawLinkLevelTiles(u32 tileIndex, u32 paletteIndex, u8 isSubDisplay) {
    u32 linkLevel;

    if (!(gConnectionInitBits & 2)) {
        return;
    }
    BOOL isConnectionActiveNotNopHandler = IsOwnConnectionActiveNotNopHandler();
    if (!isConnectionActiveNotNopHandler && !IsWirelessEnabled()) {
        return;
    }
    linkLevel = GetLinkLevel();
    if (linkLevel > 3) return;  // PORT: coop, no antenna picture
    UploadObjTilePair(isSubDisplay ? SUB_OBJ_VRAM_PTR : OBJ_VRAM_PTR,  // PORT: same type on both sides
                      gLinkLevelTiles[linkLevel][0],
                      gLinkLevelTiles[linkLevel][1], tileIndex, isSubDisplay);
    gLinkLevelOamCallback(tileIndex, paletteIndex);
}

u32 GetParticipantDownBits(u32 participantIndex) {
    if (coop_campaign()) return coop_buttons(participantIndex);  // PORT: coop
    SharedRecord *record = FindParticipantRecordOrOwn(participantIndex);

    if (record != NULL) {
        return record->mDownBits;
    }
    return 0;
}

TouchData GetParticipantTouch(u32 participantIndex) {
    TouchData touchData;
    SharedRecord *record = FindParticipantRecordOrOwn(participantIndex);
    SharedRecord coopRecord;  // PORT: coop
    if (coop_campaign()) record = coop_touch(participantIndex, &coopRecord) ? &coopRecord : NULL;
    if (record != NULL) {
        touchData.mDown = record->mTouchDown;
        touchData.mX = record->mTouchX;
        touchData.mY = record->mTouchY;
        touchData.mUnreadMissingRecordCode = 0;
    } else {
        touchData.mDown = 0;
        touchData.mX = 0xff;
        touchData.mY = 0xff;
        touchData.mUnreadMissingRecordCode = 3;
    }
    return touchData;
}

void SetOwnSyncBitWrapper(u32 bit) {
    SetOwnSyncBit(bit);
}

void ClearOwnSyncBitWrapper(u32 bit) {
    ClearOwnSyncBit(bit);
}

s32 DoesAllHaveSyncBitWrapper(u32 bit) {
    return DoesEveryParticipantHaveSyncBit(bit);
}

void ClearOwnUnreadPayloadByte(void) {
    SetOwnPayloadByte(42, 0);
}

void InitByteExchangeRandomState(void) {
    SetRandomSeed(&gByteExchangeRandomState, gByteExchangeSeed + coop_seed());  // PORT: coop, the number of turns so far
    gRandomAdvanceCount++;
    AdvanceRandomState(&gByteExchangeRandomState.mStateWord);
    gRandomAdvanceCount = 0;
}

BOOL AdvanceRandomSeedSyncWrapper(void) {
    return AdvanceRandomSeedSync();
}
