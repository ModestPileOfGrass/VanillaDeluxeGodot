#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OSThread OSThread;

typedef struct OSThreadQueue {
    /* 00 */ OSThread *mHead;
    /* 04 */ OSThread *mTail;
} OSThreadQueue;

extern OSThreadQueue OSi_IrqThreadQueue;

// A mutex: its thread queue, the holder, the lock count and the links into the mutex queue of the holder thread.
typedef struct OSMutex {
    /* 00 */ OSThreadQueue mQueue;
    /* 08 */ OSThread *mHolder;
    /* 0c */ u32 mLockCount;
    /* 10 */ struct OSMutex *mNext;
    /* 14 */ struct OSMutex *mPrev;
} OSMutex;

// Head and tail of the mutexes a thread holds.
typedef struct OSMutexQueue {
    /* 00 */ OSMutex *mHead;
    /* 04 */ OSMutex *mTail;
} OSMutexQueue;

typedef struct OSThread {
    /* 00 */ u32 mCpsr;
    /* 04 */ u32 mR0;
    /* 08 */ u32 mR1;
    /* 0c */ u32 mR2;
    /* 10 */ u32 mR3;
    /* 14 */ u32 mR4;
    /* 18 */ u32 mR5;
    /* 1c */ u32 mR6;
    /* 20 */ u32 mR7;
    /* 24 */ u32 mR8;
    /* 28 */ u32 mR9;
    /* 2c */ u32 mR10;
    /* 30 */ u32 mR11;
    /* 34 */ u32 mR12;
    /* 38 */ u8 *mSp;
    /* 3c */ void (*mLr)(void);
    /* 40 */ u32 mPcPlus4;
    /* 44 */ u8 *mSpSvc;
    /* 48 */ u8 mCpContext[0x1c];
    /* 64 */ u32 mState;
    /* 68 */ OSThread *mNext;
    /* 6c */ u32 mId;
    /* 70 */ u32 mPriority;
    /* 74 */ u32 mProfiler;
    /* 78 */ OSThreadQueue *mQueue;
    /* 7c */ OSThread *mLinkPrev;
    /* 80 */ OSThread *mLinkNext;
    /* 84 */ OSMutex *mMutex;
    /* 88 */ OSMutexQueue mMutexQueue;
    /* 90 */ u8 *mStackTop;
    /* 94 */ u8 *mStackBottom;
    /* 98 */ u32 mStackWarningOffset;
    /* 9c */ OSThreadQueue mJoinQueue;
    /* a4 */ u8 mSpecific[0xc];
    /* b0 */ u32 mAlarmForSleep;
    /* b4 */ void (*mDestructor)(u32);
    /* b8 */ u32 mUnk_b8;
    /* bc */ u32 mUnk_bc;
} OSThread;

typedef struct OSThreadInfo {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ OSThread *mUnk_04;
    /* 08 */ OSThread *mUnk_08;
    /* 0c */ void (*mUnk_0c)(OSThread *, OSThread *);
} OSThreadInfo;

u32 OS_GetThreadParameter(OSThread *a);
void OS_SetThreadParameter(OSThread *a, u32 b);
void OS_SetThreadDestructor(OSThread *thread, void (*dtor)(u32));
u32 OS_EnableScheduler(void);
u32 OS_DisableScheduler(void);
void *OS_SetSwitchThreadCallback(void *callback);
u32 OS_GetThreadPriority(OSThread *thread);
s32 OS_SetThreadPriority(OSThread *thread, u32 prio);
void OS_SetThreadStackWarningOffset(OSThread *a, u32 b);
s32 OS_GetStackStatus(OSThread *a);
void OS_WakeupThreadDirect(OSThread *thread);
void OS_SleepThread(OSThreadQueue *queue);
s32 OS_IsThreadTerminated(OSThread *thread);
void OS_JoinThread(OSThread *thread);
void OSi_ExitThread_Destroy(void);
void OSi_ExitThread(u32 arg);
void OSi_ExitThread_ArgSpecified(OSThread *thread, u32 arg);
void OS_ExitThread(void);
void OS_CreateThread(OSThread *thread, void (*func)(u32), u32 arg, u8 *stack, u32 stackSize, u32 prio);
void OS_InitThread(void);
void OSi_RemoveThreadFromList(OSThread *thread);
void OSi_InsertThreadToList(OSThread *thread);

#ifdef __cplusplus
}
#endif
