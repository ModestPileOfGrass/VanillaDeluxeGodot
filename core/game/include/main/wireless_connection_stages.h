#pragma once

#include "types.h"
#include "thread_scheduler_2.h"
#include "thread_sync_and_console_info_6.h"
#include "wireless_enable_and_fake_parent.h"
#include "file_archive_access.h"
#include "random_seed_setup.h"

class RandomState;

struct OSThread;
struct OSMutex;
struct ParticipantRecord;
struct ParentEntry;

struct CallbackQueue;
class MutexHolder;
class InitializedCallbackQueue;

struct NickName {
    /* 00 */ u16 mGlyphCodes[10];
};

// ParticipantInfo: nickname, address and flags of one participant; the table holds one 30-byte entry each.
struct ParticipantInfo {
    void RenderTextToObjVram(s32 destination, s32 slot, s32 alignment, u8 maskSelect);
    void RenderTextToTiles(u8 *tiles, s32 widthTiles, u32 alignment, u32 maskSelect);
    /* 00 */ u8 mFavoriteColorAndParticipantIndex;
    /* 01 */ u8 mNickNameLength;
    /* 02 */ NickName mNickName;
    /* 16 */ u8 mMacAddress[6];
    /* 1c */ u8 mIsMultiBootChild;
    /* 1d */ u8 mIsFilled;
};

// Values of SharedRecord::mPayloadCode.
#define RECORD_PAYLOAD_PARTICIPANT_INFO 1
#define RECORD_PAYLOAD_EXCHANGE_UNTIL_LEVEL 2
#define RECORD_PAYLOAD_EXCHANGE_NO_REQUEST 3
#define RECORD_PAYLOAD_REQUEST_FIRST_STAGE 0x13
#define RECORD_PAYLOAD_REQUEST_SECOND_STAGE 0x23
#define RECORD_PAYLOAD_REQUEST_OTHER_STAGE 0x33

// SharedRecord: 62 bytes sent and received per participant; from offset 8 a ParticipantInfo or exchange bytes.
struct SharedRecord {
    /* 00 */ u16 mRandomSeed;
    /* 02 */ u16 mDownBits;
    /* 04 */ u8 mPayloadCode;
    /* 05 */ u8 mTouchDown;
    /* 06 */ u8 mTouchX;
    /* 07 */ u8 mTouchY;
    /* 08 */ union {
        ParticipantInfo mInfo;
        u8 mBytes[0x36];
    } mPayload;
};

// TouchData: the touch x, y and down value of one record, handed to the touch records by value.
struct TouchData {
    /* 00 */ u16 mX;
    /* 02 */ u16 mY;
    /* 04 */ u16 mDown;
    /* 06 */ u16 mUnreadMissingRecordCode;
};

extern RandomState gByteExchangeRandomState;
extern OSMessage gMessageThreadQueueBuffer[];
extern MutexHolder gMutexHolder;
extern OSMessageQueue gMessageThreadQueue;
extern SharedRecord gOwnParticipantRecord;
extern InitializedCallbackQueue gCallbackQueue;
extern OSThread gMessageThread;
extern u8 gParentId[6];
extern void *gLinkLevelTiles[4][2];
extern u16 gConnectionObjPalette[16];

BOOL DoesEveryParticipantHaveSyncBit(u32 bit);
void ClearOwnSyncBit(u32 bit);
void SetOwnSyncBit(u32 bit);
s32 IsCallbackEntryDone(CallbackQueue *queue, s32 entryIndex);
s32 IsEveryCallbackEntryDone(CallbackQueue *queue);
s32 QueueCallback(CallbackQueue *callbackQueue, void (*callback)(s32), s32 callbackArgument, s32 timeLimit);
void RunQueuedCallback(CallbackQueue *callbackQueue);
void StartConnectionState(u8 connectionState);

void ResetConnectionStateAndParentId(void);
void *FindParentEntry(u8 parentIndex);
u32 TryEntryToParent(u32 parentIndex);
void SetOwnIndexLevelAndExchangeUntilLevel(void);
void ClearOwnPayloadAndStartState6(void);
void RunMessageThread(u32 entryArgument);
void CreateMessageThread(void);
void DeleteMessageThread(void);
s32 RunOrQueueCallbackWithStage(void (*callbackFunction)(s32), s32 callbackArgument, s32 timeLimit, u32 stage);
BOOL IsQueuedCallbackDone(s32 entryIndex);
void RequestStageUnlessInStage2(u32 stage);
void ResetStagesIfChildAndThreadFlagOff(void);
void RequestSecondStageFromFirst(void);
void RequestStage(u32 stage);
void SetStageAndStartConnectionState(u32 stage);
void ResetStages(void);
BOOL IsAnyParticipantMultiBootChild(void);
u32 ComputeParentGgid(void);
SharedRecord *FindParticipantRecordOrOwn(u32 participantIndex);
u32 GetParticipantPayloadCode(u32 participantIndex);
u32 GetParticipantRandomSeed(u32 participantIndex);
void SetOwnPayloadByte(u32 byteIndex, u32 value);
u32 GetParticipantPayloadByte(u32 participantIndex, u32 byteIndex);
void UploadObjTilePair(void *vramBase, const void *firstTile, const void *secondTile, u32 tileIndex, u8 isSubDisplay);
void UploadObjPltt(u32 unusedTileIndex, u32 paletteIndex, u32 isSubDisplay);
void DrawLinkLevelTiles(u32 tileIndex, u32 paletteIndex, u8 isSubDisplay);
u32 GetParticipantDownBits(u32 participantIndex);
TouchData GetParticipantTouch(u32 participantIndex);
void SetOwnSyncBitWrapper(u32 bit);
void ClearOwnSyncBitWrapper(u32 bit);
s32 DoesAllHaveSyncBitWrapper(u32 bit);
void ClearOwnUnreadPayloadByte(void);
void InitByteExchangeRandomState(void);
BOOL AdvanceRandomSeedSyncWrapper(void);

struct OSMutex;
struct ParticipantRecord;

extern void (*gWaitLoopCallback)(void);
extern s32 gSeedMatchCount;

extern "C" {}

void ShutDownConnection(void);
void WriteParticipantInfo(ParticipantInfo *participantInfo);
void ResetConnectionAndParticipants(BOOL writeOwnInfo);
BOOL TryDisableWirelessOutsideConnection(void);
BOOL TryEnableWirelessOutsideConnection(void);
BOOL TryStartParentEntry(void);
void CheckParticipantsAndSeeds(void);
void UpdateParticipantFlagsAndCount(void);
u32 ExchangeAndReadParticipantRecords(u8 payloadCode);
void AdvanceConnectionStageExchange(void);
void AdvanceConnectionParentEntry(void);
