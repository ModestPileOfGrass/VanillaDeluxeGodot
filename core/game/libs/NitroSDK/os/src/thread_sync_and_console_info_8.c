#include "thread_sync_and_console_info_8.h"
#include "thread_scheduler_2.h"

// Clears OSMutex.mQueue, OSMutex.mHolder and OSMutex.mLockCount.
void OS_InitMutex(OSMutex *mutex) {
    mutex->mQueue.mTail = 0;
    mutex->mQueue.mHead = mutex->mQueue.mTail;
    mutex->mHolder = 0;
    mutex->mLockCount = 0;
}
