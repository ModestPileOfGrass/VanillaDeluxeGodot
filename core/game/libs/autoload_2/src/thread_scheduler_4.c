#include "thread_scheduler_4.h"

#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"
#include "thread_scheduler_2.h"

// Adds 1 to the thread id counter and returns the new value.
u32 OSi_GetUnusedThreadId(void) {
    OSi_ThreadIdCount = OSi_ThreadIdCount + 1;
    return OSi_ThreadIdCount;
}

void OSi_InsertLinkToQueue(OSThreadQueue *queue, OSThread *thread) {
    OSThread *c = queue->mHead;
    OSThread *d;

    while (c != 0 && c->mPriority <= thread->mPriority) {
        if (c == thread) {
            return;
        }
        c = c->mLinkNext;
    }
    if (c == 0) {
        d = queue->mTail;
        if (d == 0) {
            queue->mHead = thread;
        } else {
            d->mLinkNext = thread;
        }
        thread->mLinkPrev = d;
        thread->mLinkNext = 0;
        queue->mTail = thread;
    } else {
        d = c->mLinkPrev;
        if (d == 0) {
            queue->mHead = thread;
        } else {
            d->mLinkNext = thread;
        }
        thread->mLinkPrev = d;
        thread->mLinkNext = c;
        c->mLinkPrev = thread;
    }
}

OSThread *OSi_RemoveSpecifiedLinkFromQueue(OSThreadQueue *queue, OSThread *thread) {
    OSThread *c = queue->mHead;
    OSThread *d = c;
    OSThread *e;

    while (d != 0) {
        e = d->mLinkNext;
        if (d == thread) {
            OSThread *f = d->mLinkPrev;

            if (c == d) {
                queue->mHead = e;
            } else {
                f->mLinkNext = e;
            }
            if (queue->mTail == d) {
                queue->mTail = f;
            } else {
                e->mLinkPrev = f;
            }
            break;
        }
        d = e;
    }
    return d;
}
