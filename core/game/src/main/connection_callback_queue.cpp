#include "main/connection_callback_queue.h"
#include "main/second_startup_screen.h"
#include "thread_sync_and_console_info_8.h"
#include "main/text_reader_and_canvas.h"
#include "main/sound_requests.h"
#include "types.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/wireless_connection_stages.h"
#include "main/byte_exchange.h"
#include "reset_interrupts_halt_5.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "scanned_parent_and_mp_flag.h"
#include "parent_start_and_heap_forwarding.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "tick_counter.h"

char gIplNewMarioNcgPath[28] = "/ipl/d_2d_new_mario_ncg.bin";  // PORT: C++ linkage, as in the header
char gIplNewMarioNclPath[28] = "/ipl/d_2d_new_mario_ncl.bin";  // PORT: C++ linkage, as in the header
u16 gNewKanaSuperMarioBrosText[16] =  // PORT: C++ linkage, as in the header
    L"New\x30b9\x30fc\x30d1\x30fc\x30de\x30ea\x30aa\x30d6\x30e9\x30b6\x30fc\x30ba";
u16 gNewSuperMarioBrosText[22] = L"New Super Mario Bros.";  // PORT: C++ linkage, as in the header
u16 gNewSuperMarioBrosUpperText[22] = L"New SUPER MARIO BROS.";  // PORT: C++ linkage, as in the header
ParentSessionInfo gParentSessionInfoRegion45 = {  // PORT: C++ linkage, as in the header
    0,
    gNewSuperMarioBrosUpperText,
    gRepeatedD7Text,
    gIplNewMarioNcgPath,
    gIplNewMarioNclPath,
    0x800055,
    2,
    0,
    0,
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
ParentSessionInfo gParentSessionInfoRegion4a = {  // PORT: C++ linkage, as in the header
    0,
    gNewKanaSuperMarioBrosText,
    gKanaStarCoinText,
    gIplNewMarioNcgPath,
    gIplNewMarioNclPath,
    0x42,
    2,
    0,
    0,
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
ParentSessionInfo gParentSessionInfoOtherRegion = {  // PORT: C++ linkage, as in the header
    0,
    gNewSuperMarioBrosText,
    gGrabAndStealBigStarsText,
    gIplNewMarioNcgPath,
    gIplNewMarioNclPath,
    0x400150,
    2,
    0,
    0,
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
u16 gKanaStarCoinText[40] =  // PORT: C++ linkage, as in the header
    L"\x3064\x304e\x3064\x304e\x3068\x3000\x3042\x3089\x308f\x308c\x308b\x3000\x30b9"
    L"\x30bf\x30fc\x30b3\x30a4\x30f3\n\x3042\x3064\x3081\x3066\x3000\x3046\x3070\x3063"
    L"\x3066\x3000\x3057\x3087\x3046\x308a\x3092\x3081\x3056\x305b\xff01\xff01";
u16 gRepeatedD7Text[62] = L"\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7"  // PORT: C++ linkage, as in the header
                                     L"\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\n\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7"
                                     L"\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7\xd7"
                                     L"\xd7";
u16 gGrabAndStealBigStarsText[66] = L"Grab and steal as many Big Stars as you\ncan from your bro to win!";  // PORT: C++ linkage, as in the header
OamSourceEntry gLinkLevelOamEntry = {0x40000000, 0xffff0000};  // PORT: C++ linkage, as in the header

u8 gUnreadClearedByConnectionInitFirst;
u8 gConnectionInitBits;
u8 gRequestedStage;
u8 gLanguage;
u8 gIsMultiBootOrFakeScan;
u8 gUnreadClearedByConnectionInitSecond;
u8 gConnectionLevel;
u8 gUnreadIsWindowActive;
u8 gMaxParticipantCount;
u8 gPresentParticipantCount;
u8 gMessageThreadCreated;
u8 gParticipantCountThreshold;
u8 gUnreadConnection;
u8 gOwnParticipantIndex;
u8 gParentStartArgument;
u8 gConnectionState;
u8 gCurrentStage;
u8 gUnreadConnectionInitOne;
u8 gIsRecordExchangeStarted;
u8 gMessageThreadBusy;
u8 gConnectionStep;
u16 gStatusBits;
u16 gByteExchangeSeed;
u16 gConnectionTimeoutCounter;
u16 gUnreadConnectionInitZero;
void (*gShutDownCallback)(void);
Heap *gMessageThreadHeap;
u8 *gMessageThreadStack;
u8 gMultiBootDataBytes[4];
ParticipantInfo *gParticipantInfos;
u32 gSessionGgid;
u8 *gParticipantFlags;
u32 gRandomCallerAddress;
void (*gWaitLoopCallback)(void);
void (*gLinkLevelOamCallback)(u32 tileIndex, u32 paletteIndex);

class MutexHolder {
public:
    OSMutex mMutex;
    MutexHolder();
    ~MutexHolder();
};

inline MutexHolder::MutexHolder() {
    OS_InitMutex(&mMutex);
}

inline InitializedCallbackQueue::InitializedCallbackQueue() {
    InitCallbackQueue(this);
}

static inline BOOL IsCallbackQueueEntryFree(CallbackQueueEntry *callbackQueueEntry) {
    BOOL isEntryFree = FALSE;
    if (callbackQueueEntry->mCallback == NULL && callbackQueueEntry->mStatus == CALLBACK_QUEUE_ENTRY_STATUS_FREE) {
        isEntryFree = TRUE;
    }
    return isEntryFree;
}

static inline Unk02044444 ComputeTouchByValue(void) {
    Unk02044444 touch;
    ComputeTouch(&touch);
    return touch;
}

static inline BOOL IsValueTwo(s32 value) {
    return value == 2;
}

void ValueExchange::SetupBuffersAndHandler(u8 bufferSize, void (*receiveFunc)(s32, ValueExchangeScreen *),
                                           void *userData) {
    s32 i;

    if (mIsRegistered != 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        mParticipantBuffers[i] = (u8 *) AllocBufferFromCurrentHeap(bufferSize);
    }
    mHandlerIndex =
        RegisterExchangeHandler(mParticipantBuffers, bufferSize, (void (*)(u32, u32)) receiveFunc, (u32) userData);
    mMessageSize = bufferSize;
    mIsRegistered = 1;
}

BOOL ValueExchange::TrySendValue(s32 *valuePtr) {
    u8 connectionState;
    BOOL y;
    if (mIsRegistered == 0) {
        return FALSE;
    }
    y = (connectionState = gConnectionState) != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN &&
        connectionState != 8;
    if (y) {
        return TrySendExchangeMessage(mHandlerIndex, mMessageSize, (u8 *) valuePtr);
    }
    return FALSE;
}

u32 GetGgidForRegionCode(void) {
    switch (gRegionCode) {
        case REGION_CODE_J:
            return 0x42;
        case REGION_CODE_E:
            return 0x800055;
        case REGION_CODE_U:
            break;
    }
    return 0x400150;
}

ParentSessionInfo *GetParentSessionInfoForRegionCode(void) {
    switch (gRegionCode) {
        case REGION_CODE_J:
            return &gParentSessionInfoRegion4a;
        case REGION_CODE_E:
            return &gParentSessionInfoRegion45;
        case REGION_CODE_U:
            break;
    }
    return &gParentSessionInfoOtherRegion;
}

void RegisterMessageScreenCallbacks(void) {
    RegisterConnectionCallbacks(SuspendThenUpdateSoundRequest, RunMessageScreenWithLcdAndSound,
                                AddLinkLevelSubOamEntry);
}

BOOL SetGgidAndTryCreateMessageThread(void) {
    gSessionGgid = GetGgidForRegionCode();
    return TryCreateMessageThread();
}

BOOL SetGgidAndTryStartParentEntry(void) {
    gSessionGgid = GetGgidForRegionCode();
    return TryStartParentEntry();
}

BOOL SetGgidAndTryStartParentSession(u8 selectedCharacter) {
    gSessionGgid = GetGgidForRegionCode();
    ParentSessionInfo *parentInfo = GetParentSessionInfoForRegionCode();
    parentInfo->mSelectedCharacter = selectedCharacter;
    return TryStartParentSessionWithInfo(parentInfo);
}

BOOL DoesParentGgidMatchAnyInfo(void) {
    u32 parentGgid = ComputeParentGgid();

    if (parentGgid == 0x42 || parentGgid == 0x400150 || parentGgid == 0x800055) {
        return TRUE;
    }
    return FALSE;
}

void AddLinkLevelSubOamEntry(u32 tile, u32 palette) {
    gLinkLevelOamEntry.mTileBits = tile | (palette << 12);
    AddSubOamEntriesWithScale(&gLinkLevelOamEntry, 2, 0xae, 0x10, 0, 0, NULL, 0, NULL, 0);
}

void SuspendThenUpdateSoundRequest(void) {
    SuspendUntilNextIrq();
    UpdateSoundRequest();
}

MutexHolder::~MutexHolder() {}

void InitCallbackQueue(CallbackQueue *callbackQueue) {
    s32 i;

    for (i = 0; i < CALLBACK_QUEUE_ENTRY_COUNT; i++) {
        callbackQueue->mEntries[i].mCallback = NULL;
        callbackQueue->mEntries[i].mStatus = CALLBACK_QUEUE_ENTRY_STATUS_FREE;
    }
    callbackQueue->mQueueIndex = 0;
    callbackQueue->mRunIndex = 0;
}

s32 QueueCallback(CallbackQueue *callbackQueue, void (*callback)(s32), s32 callbackArgument, s32 timeLimit) {
    CallbackQueueEntry *entry = &callbackQueue->mEntries[callbackQueue->mQueueIndex];
    s32 entryIndex = -1;
    u32 isFree = IsCallbackQueueEntryFree(entry);
    if (isFree) {
        entry->mCallback = callback;
        entry->mCallbackArgument = callbackArgument;
        entry->mTimeLimit = timeLimit;
        entry->mStartTick = 0;
        entry->mStatus = CALLBACK_QUEUE_ENTRY_STATUS_QUEUED;
        entryIndex = callbackQueue->mQueueIndex;
        callbackQueue->mQueueIndex = entryIndex + 1;
        if (callbackQueue->mQueueIndex >= CALLBACK_QUEUE_ENTRY_COUNT) {
            callbackQueue->mQueueIndex = 0;
        }
    }
    return entryIndex;
}

void RunQueuedCallback(CallbackQueue *callbackQueue) {
    CallbackQueueEntry *entry = &callbackQueue->mEntries[callbackQueue->mRunIndex];
    void (*entryCallback)(s32);

    if (entry->mStatus == CALLBACK_QUEUE_ENTRY_STATUS_QUEUED) {
        entryCallback = entry->mCallback;
    } else {
        entryCallback = NULL;
    }
    if (entryCallback == NULL) {
        return;
    }
    entry->mStartTick = OS_GetTick();
    entryCallback(callbackQueue->mEntries[callbackQueue->mRunIndex].mCallbackArgument);
    callbackQueue->mEntries[callbackQueue->mRunIndex].mStatus = CALLBACK_QUEUE_ENTRY_STATUS_CALLBACK_RAN;
    callbackQueue->mRunIndex = callbackQueue->mRunIndex + 1;
    if (callbackQueue->mRunIndex >= CALLBACK_QUEUE_ENTRY_COUNT) {
        callbackQueue->mRunIndex = 0;
    }
}

void ClearEntryCallbackAndStatus(CallbackQueue *callbackQueue, s32 entryIndex) {
    callbackQueue->mEntries[entryIndex].mCallback = NULL;
    callbackQueue->mEntries[entryIndex].mStatus = CALLBACK_QUEUE_ENTRY_STATUS_FREE;
}

// TRUE for an empty entry or a status 2 entry (cleared here); otherwise FALSE, after setting bit 0x8000 of gStatusBits
// when the entry's time limit is exceeded.
BOOL IsCallbackEntryDone(CallbackQueue *queue, s32 entryIndex) {
    CallbackQueueEntry *queueEntry = &queue->mEntries[entryIndex];
    if (IsCallbackQueueEntryFree(&queue->mEntries[entryIndex])) {
        return TRUE;
    }
    if (IsValueTwo(queue->mEntries[entryIndex].mStatus)) {
        ClearEntryCallbackAndStatus(queue, entryIndex);
        return TRUE;
    }
    if (IsTimeLimitExceeded(&queue->mEntries[entryIndex]) != 0) {
        gStatusBits |= 0x8000;
    }
    return FALSE;
}

// Runs the entry test on all four entries, without stopping at the first miss.
BOOL IsEveryCallbackEntryDone(CallbackQueue *queue) {
    BOOL isEveryEntryDone = TRUE;
    s32 i;

    for (i = 0; i < CALLBACK_QUEUE_ENTRY_COUNT; i++) {
        if (IsCallbackEntryDone(queue, i) == 0) {
            isEveryEntryDone = FALSE;
        }
    }
    return isEveryEntryDone;
}

BOOL IsTimeLimitExceeded(CallbackQueueEntry *entry) {
    u64 elapsedTicks;

    if (entry->mStartTick != 0) {
        elapsedTicks = OS_GetTick() - entry->mStartTick;
        if ((elapsedTicks << 6) / 0x1ff6210 > entry->mTimeLimit) {
            return TRUE;
        }
    }
    return FALSE;
}

void InitConnectionState(u32 startArgumentPlusOne) {
    Unk02044444 touch;
    OwnerInfo ownerInfo;
    InitParentSessionState(0x1ff621);
    InitByteExchange();
    gStatusBits = 0;
    gByteExchangeSeed = 0;
    gMaxParticipantCount = 4;
    gConnectionTimeoutCounter = 0;
    gUnreadConnectionInitZero = 0;
    gConnectionState = 0;
    gConnectionStep = 0;
    gConnectionLevel = 0;
    gParentStartArgument = startArgumentPlusOne - 1;
    gPresentParticipantCount = 1;
    gParticipantCountThreshold = 0;
    gOwnParticipantIndex = 0;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gIsMultiBootOrFakeScan = 1;
        MI_CpuCopy8(GetBootDataPointerIfMultiBootChild(), gMultiBootDataBytes, 2);
        gLanguage = gMultiBootDataBytes[0];
    } else {
        gIsMultiBootOrFakeScan = 0;
        MI_CpuFill8(gMultiBootDataBytes, 0, 2);
        OS_GetOwnerInfo(&ownerInfo);
        gLanguage = ownerInfo.mLanguage;
    }
    gIsRecordExchangeStarted = 0;
    gCurrentStage = 0;
    gRequestedStage = 0;
    gUnreadClearedByConnectionInitFirst = 0;
    gUnreadIsWindowActive = 0;
    gUnreadConnectionInitOne = 1;
    gUnreadConnection = 0;
    gUnreadClearedByConnectionInitSecond = 0;
    gParticipantInfos = (ParticipantInfo *) AllocFromCurrentHeapEx(gMaxParticipantCount * 30, 32);
    MI_CpuFill8(gParticipantInfos, 0, gMaxParticipantCount * 30);
    gParticipantFlags = (u8 *) AllocFromCurrentHeapEx(gMaxParticipantCount, 4);
    MI_CpuFill8(gParticipantFlags, 0, gMaxParticipantCount);
    MI_CpuFill8(&gOwnParticipantRecord, 0, sizeof(SharedRecord));
    gOwnParticipantRecord.mPayloadCode = 0;
    gOwnParticipantRecord.mDownBits = GetInputDown();
    touch = ComputeTouchByValue();
    gOwnParticipantRecord.mTouchDown = touch.mUnk_04;
    gConnectionInitBits |= 2;
    gOwnParticipantRecord.mTouchX = touch.mUnk_00;
    gOwnParticipantRecord.mTouchY = touch.mUnk_02;
}

void RegisterConnectionCallbacks(void (*waitLoopCallback)(void), void (*shutDownCallback)(void),
                                 void (*linkLevelOamCallback)(u32, u32)) {
    u16 connectionState = gConnectionState;
    BOOL y = FALSE;
    BOOL x = (u16) connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN;
    if (x && (u16) connectionState != 8) {
        y = TRUE;
    }
    if (y) {
        return;
    }
    gWaitLoopCallback = waitLoopCallback;
    gShutDownCallback = shutDownCallback;
    gLinkLevelOamCallback = linkLevelOamCallback;
    gConnectionInitBits |= 4;
}

void WriteOwnRecordAndExchangeBytes(void) {
    if ((gConnectionInitBits & 2) == 0) {
        return;
    }
    gByteExchangeSeed++;
    WriteExchangeBytes();
    gOwnParticipantRecord.mRandomSeed = gByteExchangeSeed;
    switch (gConnectionState) {
        case CONNECTION_STATE_PARTICIPANT_CONNECTION:
        case CONNECTION_STATE_PARENT_ENTRY:
            WriteParticipantInfo(&gOwnParticipantRecord.mPayload.mInfo);
            OS_GetMacAddress(gOwnParticipantRecord.mPayload.mInfo.mMacAddress);
            gOwnParticipantRecord.mPayload.mInfo.mIsMultiBootChild = ConnectionMB_IsMultiBootChild();
            break;
    }
    gOwnParticipantRecord.mPayloadCode = 0;
}

void AdvanceConnection(void) {
    u8 payloadCode;
    u32 exchangeResult;
    Unk02044444 touch;

    gOwnParticipantRecord.mDownBits = GetInputDown();
    touch = ComputeTouchByValue();
    gOwnParticipantRecord.mTouchDown = touch.mUnk_04;
    gOwnParticipantRecord.mTouchX = touch.mUnk_00;
    gOwnParticipantRecord.mTouchY = touch.mUnk_02;
    switch (gConnectionState) {
        case 0:
            break;
        case CONNECTION_STATE_PARENT_SESSION_STEP:
            AdvanceParentSessionByStep();
            break;
        case CONNECTION_STATE_FAKE_SCAN:
            AdvanceFakeScanConnection();
            break;
        case CONNECTION_STATE_PARTICIPANT_CONNECTION:
            AdvanceParticipantConnection();
            break;
        case CONNECTION_STATE_PARENT_ENTRY:
            AdvanceConnectionParentEntry();
            break;
        case CONNECTION_STATE_EXCHANGE_UNTIL_LEVEL:
            ExchangeAndReadParticipantRecords(RECORD_PAYLOAD_EXCHANGE_UNTIL_LEVEL);
            CheckParticipantsAndSeeds();
            if (IsValueTwo(gConnectionLevel)) {
                ClearOwnPayloadAndStartState6();
            }
            break;
        case CONNECTION_STATE_EXCHANGE_BY_REQUEST:
            if (gRequestedStage == 1) {
                payloadCode = RECORD_PAYLOAD_REQUEST_FIRST_STAGE;
            } else if (gRequestedStage == 2) {
                payloadCode = RECORD_PAYLOAD_REQUEST_SECOND_STAGE;
            } else {
                payloadCode = RECORD_PAYLOAD_EXCHANGE_NO_REQUEST;
            }
            exchangeResult = ExchangeAndReadParticipantRecords(payloadCode);
            CheckParticipantsAndSeeds();
            if (exchangeResult & 2) {
                SetStageAndStartConnectionState(CONNECTION_STATE_PARENT_SESSION_STEP);
            } else if (exchangeResult & 4) {
                SetStageAndStartConnectionState(CONNECTION_STATE_FAKE_SCAN);
            }
            break;
        case CONNECTION_STATE_STAGE_EXCHANGE:
            AdvanceConnectionStageExchange();
            break;
        case CONNECTION_STATE_NOP_HANDLER:
            NopConnectionStateHandler();
            break;
    }
    ReadExchangeBytes();
    switch (gConnectionState) {
        case 0:
        case CONNECTION_STATE_NOP_HANDLER:
        case CONNECTION_STATE_SHUT_DOWN:
            return;
    }
    if (gConnectionLevel >= 1) {
        u8 *participantFlags = gParticipantFlags;
        if ((*participantFlags & 1) == 0) {
            gStatusBits |= 0x10;
        } else if ((participantFlags[gOwnParticipantIndex] & 1) == 0) {
            gStatusBits |= 0x20;
        }
        if (IsWirelessState8To10() != 0) {
            if (gCurrentStage != 0) {
                gStatusBits |= 0x2000;
            }
        }
    }
    if ((gStatusBits & ~4) == 0) {
        return;
    }
    if (gConnectionState == CONNECTION_STATE_PARENT_SESSION_STEP) {
        AdvanceMultiBootParentSession(6);
    } else if (IsFakeScanActive() != 0) {
        TryEndFakeScanAndFreeBuffer();
    } else {
        TryShutDownWireless();
    }
    DeleteMessageThread();
    gConnectionState = CONNECTION_STATE_SHUT_DOWN;
    if (gShutDownCallback != NULL) {
        gShutDownCallback();
    }
}

s32 gSeedMatchCount;
OSMessage gMessageThreadQueueBuffer[5];
MutexHolder gMutexHolder;
OSMessageQueue gMessageThreadQueue;
SharedRecord gOwnParticipantRecord __attribute__((aligned(32)));
InitializedCallbackQueue gCallbackQueue;
OSThread gMessageThread;
