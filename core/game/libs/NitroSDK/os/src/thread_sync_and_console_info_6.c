#include "thread_sync_and_console_info_6.h"
#include "thread_scheduler_2.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_5.h"

void OS_InitMessageQueue(OSMessageQueue *queue, OSMessage *messages, s32 count) {
    queue->mFullWaiters.mTail = 0;
    queue->mFullWaiters.mHead = queue->mFullWaiters.mTail;
    queue->mEmptyWaiters.mTail = 0;
    queue->mEmptyWaiters.mHead = queue->mEmptyWaiters.mTail;
    queue->mBuffer = messages;
    queue->mCapacity = count;
    queue->mHeadIndex = 0;
    queue->mCount = 0;
}

BOOL OS_SendMessage(OSMessageQueue *queue, OSMessage message, s32 flags) {
    u32 enabled;

    enabled = OS_DisableInterrupts();
    if (queue->mCapacity <= queue->mCount) {
        do {
            if ((flags & 1) == 0) {
                OS_RestoreInterrupts(enabled);
                return 0;
            }
            OS_SleepThread(&queue->mFullWaiters);
        } while (queue->mCapacity <= queue->mCount);
    }
    queue->mBuffer[(queue->mHeadIndex + queue->mCount) % queue->mCapacity] = message;
    queue->mCount = queue->mCount + 1;
    OS_WakeupThread(&queue->mEmptyWaiters);
    OS_RestoreInterrupts(enabled);
    return 1;
}

// Removes the first message, stores it to *message when message is not 0 and wakes the senders. When the queue is
// empty, waits for a message if bit 0 of flags is set, else returns 0.
BOOL OS_ReceiveMessage(OSMessageQueue *queue, OSMessage *message, s32 flags) {
    u32 enabled;

    enabled = OS_DisableInterrupts();
    if (queue->mCount == 0) {
        do {
            if ((flags & 1) == 0) {
                OS_RestoreInterrupts(enabled);
                return 0;
            }
            OS_SleepThread(&queue->mEmptyWaiters);
        } while (queue->mCount == 0);
    }
    if (message != 0) {
        *message = queue->mBuffer[queue->mHeadIndex];
    }
    queue->mHeadIndex = (queue->mHeadIndex + 1) % queue->mCapacity;
    queue->mCount = queue->mCount - 1;
    OS_WakeupThread(&queue->mFullWaiters);
    OS_RestoreInterrupts(enabled);
    return 1;
}

// Puts message at the front of the queue and wakes the receivers. When it is full, waits for room if bit 0 of flags is
// set, else returns 0.
BOOL OS_JamMessage(OSMessageQueue *queue, OSMessage message, s32 flags) {
    u32 enabled;

    enabled = OS_DisableInterrupts();
    if (queue->mCapacity <= queue->mCount) {
        do {
            if ((flags & 1) == 0) {
                OS_RestoreInterrupts(enabled);
                return 0;
            }
            OS_SleepThread(&queue->mFullWaiters);
        } while (queue->mCapacity <= queue->mCount);
    }
    queue->mHeadIndex = (queue->mHeadIndex + queue->mCapacity - 1) % queue->mCapacity;
    queue->mBuffer[queue->mHeadIndex] = message;
    queue->mCount = queue->mCount + 1;
    OS_WakeupThread(&queue->mEmptyWaiters);
    OS_RestoreInterrupts(enabled);
    return 1;
}
