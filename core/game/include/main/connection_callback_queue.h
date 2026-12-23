#pragma once

#include "types.h"

struct OamSourceEntry;

class Heap;

struct ParticipantInfo;

#define CALLBACK_QUEUE_ENTRY_COUNT 4

#define CALLBACK_QUEUE_ENTRY_STATUS_FREE 0

#define CALLBACK_QUEUE_ENTRY_STATUS_QUEUED 1

#define CALLBACK_QUEUE_ENTRY_STATUS_CALLBACK_RAN 2

struct CallbackQueueEntry {
    /* 00 */ u64 mStartTick;
    /* 08 */ void (*mCallback)(s32);
    /* 0c */ s32 mCallbackArgument;
    /* 10 */ s32 mTimeLimit;
// Status: 0 when free, 1 when queued, 2 after its callback has run.
    /* 14 */ s32 mStatus;
};

// CallbackQueue: four entries, filled from mQueueIndex and run from mRunIndex, both wrapping at 4.
struct CallbackQueue {
    /* 00 */ CallbackQueueEntry mEntries[CALLBACK_QUEUE_ENTRY_COUNT];
    /* 60 */ s32 mQueueIndex;
    /* 64 */ s32 mRunIndex;
};

class InitializedCallbackQueue : public CallbackQueue {
public:
    InitializedCallbackQueue();
};

struct ParentSessionInfo {
    /* 00 */ u32 mUnk_00;
    /* 04 */ const u16 *mUnk_04;
    /* 08 */ const u16 *mUnk_08;
    /* 0c */ const char *mUnk_0c;
    /* 10 */ const char *mUnk_10;
    /* 14 */ u32 mUnk_14;
    /* 18 */ u32 mUnk_18;
    /* 1c */ u8 mLanguage;
    /* 1d */ u8 mSelectedCharacter;
    /* 1e */ u8 mUnk_1e[0x1e];
};

#define CONNECTION_STATE_PARENT_SESSION_STEP 1

#define CONNECTION_STATE_FAKE_SCAN 2

#define CONNECTION_STATE_PARTICIPANT_CONNECTION 3

#define CONNECTION_STATE_PARENT_ENTRY 4

#define CONNECTION_STATE_EXCHANGE_UNTIL_LEVEL 5

#define CONNECTION_STATE_EXCHANGE_BY_REQUEST 6

#define CONNECTION_STATE_STAGE_EXCHANGE 7

#define CONNECTION_STATE_NOP_HANDLER 8

#define CONNECTION_STATE_SHUT_DOWN 9

// Values of gConnectionStep while gConnectionState is CONNECTION_STATE_PARENT_SESSION_STEP.
#define PARENT_SESSION_RESET_WHEN_DONE 2

// Values of gConnectionStep while gConnectionState is CONNECTION_STATE_PARENT_ENTRY.
#define PARENT_ENTRY_EXCHANGE_PARTICIPANT_INFO 2

#define REGION_CODE_J 0x4a

#define REGION_CODE_E 0x45

#define REGION_CODE_U 0x55

extern u8 gConnectionState;

extern u8 gConnectionLevel;

extern u8 gPresentParticipantCount;

extern u8 gParticipantCountThreshold;

extern u8 gIsMultiBootOrFakeScan;

extern u8 gConnectionStep;

extern u8 gConnectionInitBits;

extern u8 gMaxParticipantCount;

extern u8 gRequestedStage;

extern u8 gUnreadConnection;

extern u16 gStatusBits;

extern u16 gByteExchangeSeed;

extern u16 gConnectionTimeoutCounter;

extern u8 gMultiBootDataBytes[];

extern u8 *gParticipantFlags;

extern void (*gLinkLevelOamCallback)(u32, u32);

extern u8 gLanguage;

extern u8 gOwnParticipantIndex;

extern u8 gIsRecordExchangeStarted;

extern u8 gCurrentStage;

extern s8 gRegionCode;

void AdvanceParentSessionByStep(void);

void AdvanceFakeScanConnection(void);

void AdvanceParticipantConnection(void);

void NopConnectionStateHandler(void);

BOOL TryStartParentSessionWithInfo(ParentSessionInfo *parentInfo);

BOOL TryCreateMessageThread(void);

BOOL IsTimeLimitExceeded(CallbackQueueEntry *entry);

void ClearEntryCallbackAndStatus(CallbackQueue *callbackQueue, s32 entryIndex);

void InitCallbackQueue(CallbackQueue *callbackQueue);

void SuspendThenUpdateSoundRequest(void);

void AddLinkLevelSubOamEntry(u32 tile, u32 palette);

BOOL DoesParentGgidMatchAnyInfo(void);

BOOL SetGgidAndTryStartParentSession(u8 selectedCharacter);

BOOL SetGgidAndTryStartParentEntry(void);

BOOL SetGgidAndTryCreateMessageThread(void);

void RegisterMessageScreenCallbacks(void);

ParentSessionInfo *GetParentSessionInfoForRegionCode(void);

u32 GetGgidForRegionCode(void);

void RegisterConnectionCallbacks(void (*waitLoopCallback)(void), void (*shutDownCallback)(void),
                                 void (*linkLevelOamCallback)(u32, u32));

void UpdateSoundRequest(void);

void AdvanceConnection(void);

void WriteOwnRecordAndExchangeBytes(void);

void InitConnectionState(u32 startArgumentPlusOne);

extern char gIplNewMarioNclPath[28];

extern char gIplNewMarioNcgPath[28];

extern u16 gNewKanaSuperMarioBrosText[16];

extern u16 gNewSuperMarioBrosText[22];

extern u16 gNewSuperMarioBrosUpperText[22];

extern ParentSessionInfo gParentSessionInfoRegion45;

extern ParentSessionInfo gParentSessionInfoRegion4a;

extern OamSourceEntry gLinkLevelOamEntry;

extern ParentSessionInfo gParentSessionInfoOtherRegion;

extern u16 gKanaStarCoinText[40];

extern u16 gRepeatedD7Text[62];

extern u16 gGrabAndStealBigStarsText[66];

extern u8 gMessageThreadBusy;

extern u8 gMessageThreadCreated;

extern u8 gUnreadClearedByConnectionInitFirst;

extern u8 gUnreadIsWindowActive;

extern u8 gUnreadClearedByConnectionInitSecond;

extern u8 gUnreadConnectionInitOne;

extern u8 gParentStartArgument;

extern u16 gUnreadConnectionInitZero;

extern u32 gSessionGgid;

extern void (*gWaitLoopCallback)(void);

extern void (*gShutDownCallback)(void);

extern ParticipantInfo *gParticipantInfos;

extern u32 gRandomCallerAddress;

extern void (*gLinkLevelOamCallback)(u32 tileIndex, u32 paletteIndex);

extern Heap *gMessageThreadHeap;

extern u8 *gMessageThreadStack;

void AdvanceConnection(void);
