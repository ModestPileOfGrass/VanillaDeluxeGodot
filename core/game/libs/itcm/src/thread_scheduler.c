#include "thread_scheduler.h"
#include "interrupt_table_entry_nop.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/thread_and_vram_state.h"
#include "thread_scheduler_2.h"

void ClearFirstWord(OSThreadQueue *a) {
    a->mHead = 0;
}

OSThread *OS_SelectThread(void) {
    OSThread *a;

    a = OSi_ThreadInfo.mUnk_08;
    while (a != 0 && a->mState != 1) {
        a = a->mNext;
    }
    return a;
}

void OSi_RescheduleThread(void) {
    OSThread *a;
    OSThread *b;
    OSThreadInfo *c;

    c = &OSi_ThreadInfo;
    if (OSi_RescheduleCount != 0) {
        return;
    }
    if (c->mUnk_02 != 0 || OS_GetProcMode() == 18) {
        c->mUnk_00 = 1;
        return;
    }
    a = *OSi_CurrentThreadPtr;
    b = OS_SelectThread();
    if (a == b) {
        return;
    }
    if (b == 0) {
        return;
    }
    if (a->mState != 2) {
        if (OS_SaveContext((u8 *) a) != 0) {
            return;
        }
    }
    if (OSi_SystemCallbackInSwitchThread != 0) {
        OSi_SystemCallbackInSwitchThread(a, b);
    }
    if (c->mUnk_0c != 0) {
        c->mUnk_0c(a, b);
    }
    OSi_ThreadInfo.mUnk_04 = b;
    OS_LoadContext((u8 *) b);
}

// Takes the first thread out of queue and returns it, or returns 0 when the queue is empty.
OSThread *OSi_RemoveLinkFromQueue(OSThreadQueue *queue) {
    OSThread *thread;
    OSThread *next;

    thread = queue->mHead;
    if (thread != 0) {
        next = thread->mLinkNext;
        queue->mHead = next;
        if (next != 0) {
            next->mLinkPrev = 0;
        } else {
            queue->mTail = 0;
            thread->mQueue = 0;
        }
    }
    return thread;
}

void OS_WakeupThread(OSThreadQueue *queue) {
    u32 b;
    OSThread *c;

    b = OS_DisableInterrupts();
    if (queue->mHead != 0) {
        while (queue->mHead != 0) {
            c = OSi_RemoveLinkFromQueue(queue);
            c->mState = 1;
            c->mQueue = 0;
            c->mLinkPrev = c->mLinkNext = 0;
        }
        queue->mTail = 0;
        queue->mHead = queue->mTail;
        OSi_RescheduleThread();
    }
    OS_RestoreInterrupts(b);
}
