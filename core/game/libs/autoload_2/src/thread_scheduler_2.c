#include "thread_scheduler_2.h"
#include "wireless_system_commands.h"
#include "thread_scheduler_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "interrupt_table_entry_nop.h"
#include "dma_copy_fill_wait_5.h"

extern u8 gWordBase[];
#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"
#include "autoload_3/main_thread_and_idle_thread_stack.h"
#include "thread_scheduler.h"
#include "thread_sync_and_console_info_7.h"

struct OSThreadQueue;
#include "main/halt_with_registers.h"

void OSi_InsertThreadToList(OSThread *thread) {
    OSThread *b;
    OSThread *c = 0;
    OSThread *d = OSi_ThreadInfo.mUnk_08;
    OSThread *e;
    b = d;
    while (b != 0 && b->mPriority < thread->mPriority) {
        e = b->mNext;
        c = b;
        b = e;
    }

    if (c == 0) {
        thread->mNext = d;
        OSi_ThreadInfo.mUnk_08 = thread;
    } else {
        thread->mNext = c->mNext;
        c->mNext = thread;
    }
}

void OSi_RemoveThreadFromList(OSThread *thread) {
    OSThread *b = 0;
    OSThread *c = OSi_ThreadInfo.mUnk_08;

    while (c != 0 && c != thread) {
        b = c;
        c = c->mNext;
    }
    if (b == 0) {
        OSi_ThreadInfo.mUnk_08 = thread->mNext;
    } else {
        b->mNext = thread->mNext;
    }
}

enum { SDK_SYS_STACKSIZE = 0 };  // PORT: was a linker symbol
enum { SDK_IRQ_STACKSIZE = 0x600 };  // PORT: was a linker symbol

void OS_InitThread(void) {
    u8 *t;
    u8 *e;
    if (OSi_IsThreadInitialized != 0) {
        return;
    }
    OSi_IsThreadInitialized = 1;
    OSi_CurrentThreadPtr = &OSi_ThreadInfo.mUnk_04;
    OSi_LauncherThread.mPriority = 16;
    OSi_LauncherThread.mId = 0;
    OSi_LauncherThread.mState = 1;
    OSi_LauncherThread.mNext = 0;
    OSi_LauncherThread.mProfiler = 0;
    OSi_ThreadInfo.mUnk_08 = &OSi_LauncherThread;
    OSi_ThreadInfo.mUnk_04 = &OSi_LauncherThread;
    e = (s32) SDK_SYS_STACKSIZE <= 0
            ? (u8 *) gWordBase + 0x840 - (s32) SDK_SYS_STACKSIZE  // PORT: was 0x027e0840
            : (u8 *) ((u32) gWordBase + 0x3f80 - (u32) SDK_IRQ_STACKSIZE) - (s32) SDK_SYS_STACKSIZE;
    t = (u8 *) ((u32) gWordBase + 0x3f80 - (u32) SDK_IRQ_STACKSIZE);
    OSi_LauncherThread.mStackBottom = t;
    OSi_LauncherThread.mStackTop = e;
    OSi_LauncherThread.mStackWarningOffset = 0;
    ((u32 *) t)[-1] = 0xfddb597d;
    *(u32 *) OSi_LauncherThread.mStackTop = 0x7bf9dd5b;
    OSi_LauncherThread.mJoinQueue.mTail = 0;
    OSi_LauncherThread.mJoinQueue.mHead = 0;
    OSi_ThreadInfo.mUnk_00 = 0;
    OSi_ThreadInfo.mUnk_02 = 0;
    ((OSSystemWork *) HW_PTR(0x027ffc00))->mUnk_3a0 = &OSi_ThreadInfo;
    OS_SetSwitchThreadCallback(0);
    OS_CreateThread(&OSi_IdleThread, (void (*)(u32)) OSi_IdleThreadProc, 0, OSi_IdleThreadStack + sizeof(OSi_IdleThreadStack),
                    sizeof(OSi_IdleThreadStack), 31);
    OSi_IdleThread.mPriority = 32;
    OSi_IdleThread.mState = 1;
}

void OS_CreateThread(OSThread *thread, void (*func)(u32), u32 arg, u8 *stack, u32 stackSize, u32 prio) {
    u32 g;
    u8 *h;
    u32 r;

    g = OS_DisableInterrupts();
    r = OSi_GetUnusedThreadId();
    thread->mPriority = prio;
    thread->mId = r;
    thread->mState = 0;
    thread->mProfiler = 0;
    OSi_InsertThreadToList(thread);
    thread->mStackBottom = stack;
    h = stack - stackSize;
    thread->mStackTop = h;
    thread->mStackWarningOffset = 0;
    *(u32 *) (thread->mStackBottom - 4) = 0xfddb597d;
    *(u32 *) thread->mStackTop = 0x7bf9dd5b;
    thread->mJoinQueue.mTail = 0;
    thread->mJoinQueue.mHead = thread->mJoinQueue.mTail;
    ThreadInitContext(thread, func, stack - 4);
    thread->mR0 = arg;
    thread->mLr = OS_ExitThread;
    MIi_CpuClear32(0, h + 4, stackSize - 8);
    thread->mMutex = 0;
    thread->mMutexQueue.mHead = 0;
    thread->mMutexQueue.mTail = 0;
    OS_SetThreadDestructor(thread, 0);
    thread->mQueue = 0;
    thread->mLinkNext = 0;
    thread->mLinkPrev = thread->mLinkNext;
    MIi_CpuClear32(0, thread->mSpecific, 12);
    thread->mAlarmForSleep = 0;
    OS_RestoreInterrupts(g);
}

void OS_ExitThread(void) {
    OS_DisableInterrupts();
    OSi_ExitThread_ArgSpecified(OSi_ThreadInfo.mUnk_04, 0);
}

void OSi_ExitThread_ArgSpecified(OSThread *thread, u32 arg) {
    if (OSi_StackForDestructor != 0) {
        ThreadInitContext(thread, OSi_ExitThread, OSi_StackForDestructor);
        thread->mR0 = arg;
        thread->mCpsr |= 0x80;
        thread->mState = 1;
        OS_LoadContext((u8 *)thread);
    } else {
        OSi_ExitThread(arg);
    }
}

void OSi_ExitThread(u32 arg) {
    OSThread *b = *OSi_CurrentThreadPtr;
    void (*c)(u32) = b->mDestructor;

    if (c != 0) {
        b->mDestructor = 0;
        c(arg);
        OS_DisableInterrupts();
    }
    OSi_ExitThread_Destroy();
}

void OSi_ExitThread_Destroy(void) {
    OSThread *a = *OSi_CurrentThreadPtr;

    OS_DisableScheduler();
    OSi_UnlockAllMutex(a);
    if (a->mQueue != 0) {
        OSi_RemoveSpecifiedLinkFromQueue(a->mQueue, a);
    }
    OSi_RemoveThreadFromList(a);
    a->mState = 2;
    OS_WakeupThread(&a->mJoinQueue);
    OS_EnableScheduler();
    OSi_RescheduleThread();
    HaltWithRegisters();
}

void OS_JoinThread(OSThread *thread) {
    u32 b = OS_DisableInterrupts();

    if (thread->mState != 2) {
        OS_SleepThread(&thread->mJoinQueue);
    }
    OS_RestoreInterrupts(b);
}

s32 OS_IsThreadTerminated(OSThread *thread) {
    return thread->mState == 2;
}

void OS_SleepThread(OSThreadQueue *queue) {
    u32 b = OS_DisableInterrupts();
    OSThread *c = *OSi_CurrentThreadPtr;

    if (queue != 0) {
        c->mQueue = queue;
        OSi_InsertLinkToQueue(queue, c);
    }
    c->mState = 0;
    OSi_RescheduleThread();
    OS_RestoreInterrupts(b);
}

void OS_WakeupThreadDirect(OSThread *thread) {
    u32 b = OS_DisableInterrupts();

    thread->mState = 1;
    OSi_RescheduleThread();
    OS_RestoreInterrupts(b);
}

s32 OS_GetStackStatus(OSThread *a) {
    u8 *b = a->mStackTop;

    if (*(u32 *) b != 0x7bf9dd5b) {
        return 1;
    }
    if (a->mStackWarningOffset != 0 && *(u32 *) (b + a->mStackWarningOffset) != 0x597dfbd9) {
        return 2;
    }
    if (*(u32 *) (a->mStackBottom - 4) != 0xfddb597d) {
        return 3;
    }
    return 0;
}

void OS_SetThreadStackWarningOffset(OSThread *a, u32 b) {
    a->mStackWarningOffset = b;
    if (b != 0) {
        *(u32 *) (a->mStackTop + b) = 0x597dfbd9;
    }
}

s32 OS_SetThreadPriority(OSThread *thread, u32 prio) {
    OSThread *c = OSi_ThreadInfo.mUnk_08;
    OSThread *d = 0;
    u32 e = OS_DisableInterrupts();

    while (c != 0 && c != thread) {
        d = c;
        c = c->mNext;
    }
    if (c == 0 || c == &OSi_IdleThread) {
        OS_RestoreInterrupts(e);
        return 0;
    }
    if (c->mPriority != prio) {
        if (d == 0) {
            OSi_ThreadInfo.mUnk_08 = thread->mNext;
        } else {
            d->mNext = thread->mNext;
        }
        thread->mPriority = prio;
        OSi_InsertThreadToList(thread);
        OSi_RescheduleThread();
    }
    OS_RestoreInterrupts(e);
    return 1;
}

u32 OS_GetThreadPriority(OSThread *thread) {
    return thread->mPriority;
}

void *OS_SetSwitchThreadCallback(void *callback) {
    u32 b = OS_DisableInterrupts();
    void *c = OSi_ThreadInfo.mUnk_0c;

    OSi_ThreadInfo.mUnk_0c = (void (*)(OSThread *, OSThread *)) callback;
    OS_RestoreInterrupts(b);
    return c;
}

u32 OS_DisableScheduler(void) {
    u32 a;
    u32 b;
    u32 c = OS_DisableInterrupts();

    a = OSi_RescheduleCount;
    if (a < 0xffffffff) {
        b = a;
        OSi_RescheduleCount = a + 1;
    }
    OS_RestoreInterrupts(c);
    return b;
}

u32 OS_EnableScheduler(void) {
    u32 a;
    u32 b;
    u32 c = OS_DisableInterrupts();

    b = 0;
    a = OSi_RescheduleCount;
    if (a != 0) {
        b = a;
        OSi_RescheduleCount = a - 1;
    }
    OS_RestoreInterrupts(c);
    return b;
}

void OS_SetThreadDestructor(OSThread *thread, void (*dtor)(u32)) {
    thread->mDestructor = dtor;
}

void OS_SetThreadParameter(OSThread *a, u32 b) {
    a->mUnk_b8 = b;
}

u32 OS_GetThreadParameter(OSThread *a) {
    return a->mUnk_b8;
}
