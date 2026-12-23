#include "thread_sync_and_console_info_7.h"
#include "thread_scheduler.h"
#include "thread_scheduler_3.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/thread_and_vram_state.h"
#include "thread_scheduler_2.h"

void OS_LockMutex(OSMutex *mutex) {
    u32 b = OS_DisableInterrupts();
    OSThread *c = OSi_ThreadInfo.mUnk_04;

    while (1) {
        if (mutex->mHolder == 0) {
            mutex->mHolder = c;
            mutex->mLockCount = mutex->mLockCount + 1;
            OSi_EnqueueTail(c, mutex);
            break;
        }
        if (mutex->mHolder == c) {
            mutex->mLockCount = mutex->mLockCount + 1;
            break;
        }
        c->mMutex = mutex;
        OS_SleepThread((OSThreadQueue *) mutex);
        c->mMutex = 0;
    }
    OS_RestoreInterrupts(b);
}

void OS_UnlockMutex(OSMutex *mutex) {
    u32 b = OS_DisableInterrupts();
    OSThread *c = OSi_ThreadInfo.mUnk_04;

    if (mutex->mHolder == c) {
        mutex->mLockCount = mutex->mLockCount - 1;
        if (mutex->mLockCount == 0) {
            OSi_DequeueItem(c, mutex);
            mutex->mHolder = 0;
            OS_WakeupThread((OSThreadQueue *)mutex);
        }
    }
    OS_RestoreInterrupts(b);
}

void OSi_UnlockAllMutex(OSThread *thread) {
    OSMutex *b;

    while (thread->mMutexQueue.mHead != 0) {
        b = OSi_RemoveMutexLinkFromQueue(&thread->mMutexQueue);
        b->mLockCount = 0;
        b->mHolder = 0;
        OS_WakeupThread((OSThreadQueue *)b);
    }
}

s32 OS_TryLockMutex(OSMutex *mutex) {
    u32 b = OS_DisableInterrupts();
    OSThread *c = OSi_ThreadInfo.mUnk_04;
    s32 d;

    if (mutex->mHolder == 0) {
        mutex->mHolder = c;
        mutex->mLockCount = mutex->mLockCount + 1;
        OSi_EnqueueTail(c, mutex);
        d = 1;
    } else if (mutex->mHolder == c) {
        mutex->mLockCount = mutex->mLockCount + 1;
        d = 1;
    } else {
        d = 0;
    }
    OS_RestoreInterrupts(b);
    return d;
}

void OSi_EnqueueTail(OSThread *thread, OSMutex *mutex) {
    OSMutex *c = thread->mMutexQueue.mTail;

    if (c == 0) {
        thread->mMutexQueue.mHead = mutex;
    } else {
        c->mNext = mutex;
    }
    mutex->mPrev = c;
    mutex->mNext = 0;
    thread->mMutexQueue.mTail = mutex;
}

void OSi_DequeueItem(OSThread *thread, OSMutex *mutex) {
    OSMutex *c = mutex->mNext;
    OSMutex *d = mutex->mPrev;

    if (c == 0) {
        thread->mMutexQueue.mTail = d;
    } else {
        c->mPrev = d;
    }
    if (d == 0) {
        thread->mMutexQueue.mHead = c;
    } else {
        d->mNext = c;
    }
}
