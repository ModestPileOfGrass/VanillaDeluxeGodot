#include "thread_scheduler_3.h"
#include "thread_scheduler_2.h"

// Takes the first mutex out of queue and returns it, or returns 0 when the queue is empty.
OSMutex *OSi_RemoveMutexLinkFromQueue(OSMutexQueue *queue) {
    OSMutex *mutex;
    OSMutex *next;

    mutex = queue->mHead;
    if (mutex != 0) {
        next = mutex->mNext;
        queue->mHead = next;
        if (next != 0) {
            next->mPrev = 0;
        } else {
            queue->mTail = 0;
        }
    }
    return mutex;
}
