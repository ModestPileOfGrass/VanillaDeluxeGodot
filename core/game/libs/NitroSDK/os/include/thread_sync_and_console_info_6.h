#pragma once

#include "types.h"
#include "thread_scheduler_2.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void *OSMessage;

typedef struct OSMessageQueue {
    /* 00 */ OSThreadQueue mFullWaiters;
    /* 08 */ OSThreadQueue mEmptyWaiters;
    /* 10 */ OSMessage *mBuffer;
    /* 14 */ s32 mCapacity;
    /* 18 */ s32 mHeadIndex;
    /* 1c */ s32 mCount;
} OSMessageQueue;

BOOL OS_JamMessage(OSMessageQueue *queue, OSMessage message, s32 flags);
BOOL OS_ReceiveMessage(OSMessageQueue *queue, OSMessage *message, s32 flags);
BOOL OS_SendMessage(OSMessageQueue *queue, OSMessage message, s32 flags);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitMessageQueue(OSMessageQueue *queue, OSMessage *messages, s32 count);

#ifdef __cplusplus
}
#endif
