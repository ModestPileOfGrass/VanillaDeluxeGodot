#pragma once

#include "types.h"



struct ExchangeHandler {
    /* 00 */ void (*mReceiveFunc)(u32 participantIndex, u32 userData);
    /* 04 */ u32 mUserData;
    /* 08 */ u8 *mBuffers[4];
    /* 18 */ u8 mBufferSize;
    /* 19 */ u8 pad_19[3];
};

struct MessageQueueEntry {
    /* 00 */ u8 *mDataPtr;
    /* 04 */ u8 mBytesRemaining;
    /* 05 */ u8 mHandlerIndex;
    /* 06 */ u8 pad_06[2];
};

#define MESSAGE_BYTE_STATE_LENGTH 1

#define MESSAGE_BYTE_STATE_DATA 2

class MessageQueue {
public:
    MessageQueue();
    virtual ~MessageQueue();
    u8 PopMessageByte();
    BOOL PushMessage(u32 handlerIndex, u32 bufferSize, u8 *dataPtr);
    void ResetQueue();

    /* 0x04 */ MessageQueueEntry mEntries[4];
    /* 0x24 */ u8 mWriteIndex;
    /* 0x25 */ u8 mReadIndex;
    /* 0x26 */ u8 mPopState;
    /* 0x27 */ u8 pad_27;
};

class ReservedByte {
public:
    ReservedByte();
    virtual ~ReservedByte();

    /* 0x04 */ s32 mReservedByteIndex;
};

extern u16 gExchangeHandlerMask;

extern u32 gParticipantMasks[4];

extern u8 gSendBytes[32];

extern u32 gReservedMask;

extern u8 gOwnSyncFlags;

extern u8 gRandomSeedSyncState;

// Value of gRandomSeedSyncState once own payload byte 40 is set: waits for every participant, then takes the seed from
// the first.
#define RANDOM_SEED_SYNC_STATE_RECEIVE_SEED 2

extern u8 gReceiveStates[4];

extern u8 gReceiveHandlerIndices[4];

extern u8 gReceivedByteCounts[4];

extern u8 gReceiveLengths[4];

extern u8 gRandomAdvanceCount;

void operator delete(void *memory);

BOOL TrySendExchangeMessage(u32 handlerIndex, u32 bufferSize, u8 *dataPtr);

void ClearExchangeHandlerSlot(u32 handlerIndex);

s32 RegisterExchangeHandler(u8 **buffers, u8 bufferSize, void (*receiveFunc)(u32, u32), u32 userData);

u32 GetParticipantFourBytes(u32 participant, u32 byteIndex);

u32 GetParticipantByte(u32 participant, u32 byteIndex);

void SetFourBytes(u32 index, u32 value);

void SetByte(u32 index, u32 value);

void ClearReservedBytes(u32 index, u32 mask);

s32 ReserveBytes(u32 mask);

BOOL AdvanceRandomSeedSync(void);

BOOL DoesEveryParticipantHavePayloadBits(u32 byteIndex, u32 mask);

void ReceiveMessageByte(u32 participant, u32 value);

void ReadExchangeBytes(void);

void WriteExchangeBytes(void);

void ResetByteExchange(void);

void InitByteExchange(void);

void ResetHeapAndLoadFixedSeqs(void);


// Values of MessageQueue.mPopState and of gReceiveStates: the byte read or written next is the handler index, then the
// length, then the data bytes.
#define MESSAGE_BYTE_STATE_HANDLER_INDEX 0

extern MessageQueue gSendQueue;

struct ExchangeHandler;
extern ExchangeHandler gExchangeHandlers[4];
