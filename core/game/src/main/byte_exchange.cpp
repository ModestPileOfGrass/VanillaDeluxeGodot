#include "main/byte_exchange.h"
#include "types.h"
#include "main/second_startup_screen.h"
#include "main/common.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/vector.h"
#include "main/wireless_connection_stages.h"
#include "main/save_blocks.h"
#include "parent_start_and_heap_forwarding.h"
#include "particle_system.h"

u16 gExchangeHandlerMask = 1;  // PORT: C++ linkage, as in the header

static inline BOOL IsConnectionActive() {
    return gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN;
}

static inline BOOL IsConnectionActiveNotNopHandler() {
    return IsConnectionActive() && gConnectionState != CONNECTION_STATE_NOP_HANDLER;
}

void ResetHeapAndLoadFixedSeqs(void) {
    RestoreSoundHeapBaseState();
    gIsPlayerHeapCreated = 0;
    if (gEntryMenuCycleValue != -2) {
        LoadSeqAndSaveHeapState(5);
        LoadSeqAndSaveHeapState(2);
        LoadSeqAndSaveHeapState(3);
        LoadSeqAndSaveHeapState(29);
    }
    ResetSoundState();
}

MessageQueue::MessageQueue() {
    ResetQueue();
}

MessageQueue::~MessageQueue() {}

void MessageQueue::ResetQueue() {
    s32 i;

    for (i = 0; i < 4; i++) {
        mEntries[i].mHandlerIndex = 0;
    }
    mWriteIndex = 0;
    mReadIndex = 0;
    mPopState = 0;
}

BOOL MessageQueue::PushMessage(u32 handlerIndex, u32 bufferSize, u8 *dataPtr) {
    MessageQueueEntry *entry;
    MessageQueueEntry *entries;
    BOOL isSlotFree;
    u8 writeIndex;

    writeIndex = mWriteIndex;
    isSlotFree = mEntries[writeIndex].mHandlerIndex == 0;
    if (isSlotFree) {
        entries = mEntries;
        entries[writeIndex].mDataPtr = dataPtr;
        entry = &entries[writeIndex];
        entry->mBytesRemaining = bufferSize;
        entry->mHandlerIndex = handlerIndex;
        mWriteIndex++;
        if (mWriteIndex >= 4) {
            mWriteIndex = 0;
        }
        return TRUE;
    }
    return FALSE;
}

u8 MessageQueue::PopMessageByte() {
    u8 resultByte;
    u8 isSlotEmpty;
    u8 state;
    u8 readIndex;
    MessageQueueEntry *entry;
    isSlotEmpty = 0;
    resultByte = 0;
    state = mPopState;
    switch (state) {
        case MESSAGE_BYTE_STATE_HANDLER_INDEX:
            readIndex = mReadIndex;
            readIndex = (u8) readIndex;
            isSlotEmpty = mEntries[readIndex].mHandlerIndex == 0;
            if (!isSlotEmpty) {
                readIndex = mReadIndex;
                resultByte = mEntries[readIndex].mHandlerIndex;
                mPopState++;
            }
            break;

        case MESSAGE_BYTE_STATE_LENGTH:
            resultByte = mEntries[mReadIndex].mBytesRemaining;
            mPopState = state + 1;
            break;

        case MESSAGE_BYTE_STATE_DATA:
            entry = &mEntries[mReadIndex];
            resultByte = *entry->mDataPtr;
            entry->mBytesRemaining--;
            if (entry->mBytesRemaining == 0) {
                entry->mHandlerIndex = 0;
                mReadIndex++;
                if (mReadIndex >= 4) {
                    mReadIndex = 0;
                }
                mPopState = 0;
            } else {
                entry->mDataPtr++;
            }
            break;
    }

    return resultByte;
}

void InitByteExchange(void) {
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 32; i++) {
        gSendBytes[i] = 0;
    }
    for (j = 0; j < 4; j++) {
        gParticipantMasks[j] = 0;
    }
    gExchangeHandlerMask = 1;
    for (k = 0; k < 4; k++) {
        gExchangeHandlers[k].mReceiveFunc = NULL;
        gExchangeHandlers[k].mUserData = 0;
        for (i = 0; i < 4; i++) {
            gExchangeHandlers[k].mBuffers[i] = NULL;
        }
    }
    gRandomSeedSyncState = 0;
    gOwnSyncFlags = 0;
    SetRandomSeed(&gByteExchangeRandomState, ComputeLowEntropySeed());
}

void ResetByteExchange(void) {
    s32 i;
    s32 j;

    gSendQueue.ResetQueue();
    for (i = 0; i < 32; i++) {
        gSendBytes[i] = 0;
    }
    for (j = 0; j < 4; j++) {
        gReceiveLengths[j] = 0;
        gReceivedByteCounts[j] = 0;
        gReceiveHandlerIndices[j] = 0;
        gReceiveStates[j] = 0;
    }
    gOwnSyncFlags = 0;
    gRandomSeedSyncState = 0;
}

void WriteExchangeBytes(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        if (gReservedMask & (1 << i)) {
            SetOwnPayloadByte(i, gSendBytes[i]);
        } else {
            SetOwnPayloadByte(i, gSendQueue.PopMessageByte());
        }
    }
    SetOwnPayloadByte(32, gReservedMask & 0xff);
    SetOwnPayloadByte(33, (gReservedMask >> 8) & 0xff);
    SetOwnPayloadByte(34, (gReservedMask >> 16) & 0xff);
    SetOwnPayloadByte(35, (gReservedMask >> 24) & 0xff);
    SetOwnPayloadByte(41, gOwnSyncFlags);
}

void ReadExchangeBytes(void) {
    s32 i;
    u32 mask;
    s32 j;
    u32 maskByte0;
    u32 maskByte1;
    u32 maskByte3;
    u32 maskByte2;

    for (i = 0; i < 4; i++) {
        maskByte0 = GetParticipantPayloadByte(i, 32);
        maskByte1 = GetParticipantPayloadByte(i, 33);
        maskByte3 = GetParticipantPayloadByte(i, 35);
        maskByte2 = GetParticipantPayloadByte(i, 34);
        mask = maskByte0 | ((maskByte3 << 24) | (maskByte2 << 16) | (maskByte1 << 8));
        gParticipantMasks[i] = mask;
        for (j = 0; j < 32; j++) {
            if (!(mask & (1 << j))) {
                ReceiveMessageByte(i, GetParticipantPayloadByte(i, j));
            }
        }
    }
}

void ReceiveMessageByte(u32 participant, u32 value) {
    u8 *stateByte;
    u8 *buffer;
    u32 handlerIndex;
    void (*callback)(u32 participant, u32 value);
    stateByte = &gReceiveStates[participant];
    switch (*stateByte) {
        case MESSAGE_BYTE_STATE_HANDLER_INDEX:
            if (value == 0) {
                return;
            }
            if (value >= 4) {
                return;
            }
            if (!(gExchangeHandlerMask & 1 << value)) {
                return;
            }
            gReceiveHandlerIndices[participant] = value;
            (*stateByte)++;
            break;

        case MESSAGE_BYTE_STATE_LENGTH:
            gReceiveLengths[participant] = value;
            gReceivedByteCounts[participant] = 0;
            (*stateByte)++;
            break;

        case MESSAGE_BYTE_STATE_DATA:
            buffer = gExchangeHandlers[gReceiveHandlerIndices[participant]].mBuffers[participant];
            if (buffer != NULL) {
                buffer[gReceivedByteCounts[participant]] = value;
            }
            gReceivedByteCounts[participant]++;
            if (gReceivedByteCounts[participant] >= gReceiveLengths[participant]) {
                handlerIndex = gReceiveHandlerIndices[participant];
                callback = gExchangeHandlers[handlerIndex].mReceiveFunc;
                if (callback != NULL) {
                    callback(participant, gExchangeHandlers[handlerIndex].mUserData);
                }
                *stateByte = 0;
            }
            break;
    }
}

void SetOwnSyncBit(u32 bit) {
    gOwnSyncFlags = gOwnSyncFlags | (1 << bit);
}

void ClearOwnSyncBit(u32 bit) {
    gOwnSyncFlags = gOwnSyncFlags & ~(1 << bit);
}

BOOL DoesEveryParticipantHaveSyncBit(u32 bit) {
    return DoesEveryParticipantHavePayloadBits(41, (u8) (1 << bit));
}

BOOL DoesEveryParticipantHavePayloadBits(u32 byteIndex, u32 mask) {
    s32 participant;
    u8 unusedByte;
    u32 unusedWord;
    u32 isConnected;
    u32 isModeTwo;

    isConnected = IsConnectionActiveNotNopHandler();
    if (isConnected) {
        isModeTwo = gConnectionLevel == 2 ? 1 : 0;
        if (!isModeTwo) {
            return FALSE;
        }
        for (participant = 0; participant < 4; participant++) {
            if (gParticipantFlags[(u8) participant] & 2) {
                if (!(mask & GetParticipantPayloadByte(participant, byteIndex))) {
                    return FALSE;
                }
            }
        }
    } else {
        if (!(mask & GetParticipantPayloadByte(gOwnParticipantIndex, byteIndex))) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL AdvanceRandomSeedSync(void) {
    u32 seedWord;
    u32 receivedSeed;
    u32 isDone;
    u32 unusedWord;
    u32 isConnected;
    u32 isModeTwo;
    u8 unusedByte;
    u32 firstByte;
    u32 secondByte;
    u32 thirdByte;
    u32 fourthByte;

    isConnected = IsConnectionActiveNotNopHandler();
    if (!isConnected) {
        gRandomSeedSyncState = 0;
        return TRUE;
    }
    switch (gRandomSeedSyncState) {
        case 0:
            gRandomSeedSyncState = 1;
        case 1:
            isModeTwo = gConnectionLevel == 2 ? 1 : 0;
            if (!isModeTwo) {
                return FALSE;
            }
            if (GetParticipantPayloadByte(0, 40) == 0) {
                if (IsMultiBootParentActive()) {
                    gRandomAdvanceCount++;
                    seedWord = AdvanceRandomState(&gByteExchangeRandomState.mStateWord);
                    SetOwnPayloadByte(36, seedWord & 0xff);
                    SetOwnPayloadByte(37, (seedWord >> 8) & 0xff);
                    SetOwnPayloadByte(38, (seedWord >> 16) & 0xff);
                    SetOwnPayloadByte(39, (seedWord >> 24) & 0xff);
                }
                SetOwnPayloadByte(40, 1);
                gRandomSeedSyncState = RANDOM_SEED_SYNC_STATE_RECEIVE_SEED;
            }
            break;
        case RANDOM_SEED_SYNC_STATE_RECEIVE_SEED:
            if (DoesEveryParticipantHavePayloadBits(40, 255)) {
                firstByte = GetParticipantPayloadByte(0, 36);
                secondByte = GetParticipantPayloadByte(0, 37);
                fourthByte = GetParticipantPayloadByte(0, 39);
                thirdByte = GetParticipantPayloadByte(0, 38);
                receivedSeed = firstByte | ((fourthByte << 24) | (thirdByte << 16) | (secondByte << 8));
                SetRandomSeed(&gByteExchangeRandomState, receivedSeed);
                gRandomAdvanceCount = 0;
                SetOwnPayloadByte(40, 0);
                gRandomSeedSyncState = 0;
            }
            break;
    }
    isDone = gRandomSeedSyncState == 0 ? 1 : 0;
    return isDone;
}

s32 ReserveBytes(u32 mask) {
    s32 i;
    u32 shifted;

    for (i = 0; i < 32; i++) {
        shifted = mask << i;
        if (!(gReservedMask & shifted)) {
            gReservedMask |= shifted;
            return i;
        }
    }
    return -1;
}

void ClearReservedBytes(u32 index, u32 mask) {
    gReservedMask &= ~(mask << index);
    gSendBytes[index] = 0;
}

void SetByte(u32 index, u32 value) {
    gSendBytes[index] = value;
}

void SetFourBytes(u32 index, u32 value) {
    gSendBytes[index] = value;
    gSendBytes[index + 1] = value >> 8;
    gSendBytes[index + 2] = value >> 16;
    gSendBytes[index + 3] = value >> 24;
}

u32 GetParticipantByte(u32 participant, u32 byteIndex) {
    if (!((1 << byteIndex) & gParticipantMasks[participant])) {
        return 0;
    }
    return GetParticipantPayloadByte(participant, byteIndex);
}

u32 GetParticipantFourBytes(u32 participant, u32 byteIndex) {
    u32 value;

    if (!((15 << byteIndex) & gParticipantMasks[participant])) {
        return 0;
    }
    value = GetParticipantPayloadByte(participant, byteIndex);
    value |= GetParticipantPayloadByte(participant, byteIndex + 1) << 8;
    value |= GetParticipantPayloadByte(participant, byteIndex + 2) << 16;
    value |= GetParticipantPayloadByte(participant, byteIndex + 3) << 24;
    return value;
}

s32 RegisterExchangeHandler(u8 **buffers, u8 bufferSize, void (*receiveFunc)(u32, u32), u32 userData) {
    s32 i;
    s32 j;

    for (i = 1; i < 4; i++) {
        if (gExchangeHandlerMask & (1 << i)) {
            continue;
        }
        gExchangeHandlerMask |= 1 << i;
        for (j = 0; j < 4; j++) {
            gExchangeHandlers[i].mBuffers[j] = buffers[j];
        }
        gExchangeHandlers[i].mReceiveFunc = receiveFunc;
        gExchangeHandlers[i].mUserData = userData;
        gExchangeHandlers[i].mBufferSize = bufferSize;
        return i;
    }
    return -1;
}

void ClearExchangeHandlerSlot(u32 handlerIndex) {
    gExchangeHandlerMask = gExchangeHandlerMask & ~(1 << handlerIndex);
}

BOOL TrySendExchangeMessage(u32 handlerIndex, u32 bufferSize, u8 *dataPtr) {
    if (!(gExchangeHandlerMask & (1 << handlerIndex))) {
        return FALSE;
    }
    return gSendQueue.PushMessage(handlerIndex, bufferSize, dataPtr);
}

ReservedByte::ReservedByte() {
    mReservedByteIndex = ReserveBytes(1);
    SetByte(mReservedByteIndex, 0);
}

ReservedByte::~ReservedByte() {
    ClearReservedBytes(mReservedByteIndex, 1);
}

ReservedFourBytes::ReservedFourBytes() {
    mReservedByteIndex = ReserveBytes(15);
    SetFourBytes(mReservedByteIndex, 0);
}

ReservedFourBytes::~ReservedFourBytes() {
    ClearReservedBytes(mReservedByteIndex, 15);
}

ValueExchange::ValueExchange() {
    mIsRegistered = 0;
}

ValueExchange::~ValueExchange() {
    s32 i;

    if (mIsRegistered != 0) {
        for (i = 0; i < 4; i++) {
            ClearExchangeHandlerSlot(mHandlerIndex);
            ForwardFreeToCurrentHeap(mParticipantBuffers[i]);
        }
    }
}

inline RandomState::RandomState() {
    SetRandomSeed(this, 1);
}

u32 gParticipantMasks[4];
RandomState gByteExchangeRandomState;
MessageQueue gSendQueue;
u8 gReceiveHandlerIndices[4];
ExchangeHandler gExchangeHandlers[4];
u8 gOwnSyncFlags;
u8 gRandomSeedSyncState;
u8 gReceiveLengths[4];
u8 gReceiveStates[4];
u32 gReservedMask;
u8 gRandomAdvanceCount;
u8 gSendBytes[32];
u8 gReceivedByteCounts[4];
