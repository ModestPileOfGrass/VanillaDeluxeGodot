// Interrupts and threads. The SDK's own scheduler and handler table are used as they are; this file replaces the
// parts that were assembly. A context switch is a switch between Windows fibers.
//
// Time works like this: the game runs until all its threads sleep. The SDK's idle thread then calls OS_Halt, which
// gives control back to the host (hw_step). The host moves the clock and the screen on, raises interrupts and lets
// the game run again. An interrupt is served when the game turns interrupts on again or in OS_Halt.
#include "platform.h"
#include "types.h"
#include "registers.h"
#include "thread_scheduler_2.h"
#include "thread_scheduler_4.h"
#include "interrupt_table_entry_nop.h"
#include "autoload_3/thread_and_vram_state.h"

extern "C" void (*gWordBase[0x1000])(void);
extern "C" OSThreadQueue OSi_IrqThreadQueue;

static u32 sIrqOff = 0x80;  // bit 7 of the CPU status: 0x80 = interrupts off
static BOOL sInIrq;
static HostFiber *sGameFiber;  // the stack that gave control back to the host
static HostFiber *sFirstFiber;  // the stack of main()
uint32_t hw_idle_yields;

// The fiber of a thread is kept in the place where its registers were saved.
#define THREAD_FIBER(context) (*(HostFiber **) &((OSThread *) (context))->mR4)
#define THREAD_ENTRY(context) (*(void (**)(u32)) &((OSThread *) (context))->mPcPlus4)

enum { MAX_THREADS = 64 };
static struct {
    OSThread *thread;
    HostFiber *fiber;
} sThreads[MAX_THREADS];

extern "C" {

// ---------------------------------------------------------------- interrupt switch of the CPU
u32 OS_DisableInterrupts(void) {
    u32 old = sIrqOff;
    sIrqOff = 0x80;
    return old;
}

u32 OS_EnableInterrupts(void) {
    u32 old = sIrqOff;
    sIrqOff = 0;
    irq_poll();
    return old;
}

u32 OS_RestoreInterrupts(u32 state) {
    u32 old = sIrqOff;
    sIrqOff = state & 0x80;
    irq_poll();
    return old;
}

u32 OS_DisableInterrupts_IrqAndFiq(void) { return OS_DisableInterrupts(); }
u32 OS_RestoreInterrupts_IrqAndFiq(u32 state) { return OS_RestoreInterrupts(state); }
u32 EnableIrqAndFiq(void) { return OS_EnableInterrupts(); }
u32 OS_GetProcMode(void) { return sInIrq ? 18 : 31; }
u32 OS_GetCpsrIrq(void) { return sIrqOff; }

// ---------------------------------------------------------------- threads
static void thread_main(void *p) {
    OSThread *t = (OSThread *) p;
    sIrqOff = t->mCpsr & 0x80;
    irq_poll();
    THREAD_ENTRY(t)(t->mR0);
    t->mLr();  // OS_ExitThread
}

void ThreadInitContext(OSThread *thread, void (*func)(u32), u8 *stack) {
    s32 slot = -1;
    for (s32 i = 0; i < MAX_THREADS; i++) {
        if (sThreads[i].thread == thread) {
            slot = i;
            break;
        }
        if (slot < 0 && sThreads[i].thread == NULL) slot = i;
    }
    if (slot < 0) hw_panic("too many game threads");
    if (sThreads[slot].fiber != NULL) host_fiber_delete(sThreads[slot].fiber);  // an ended thread's stack
    thread->mCpsr = 0x1f;
    thread->mSp = stack;
    THREAD_ENTRY(thread) = func;
    THREAD_FIBER(thread) = host_fiber_create(thread_main, thread);
    sThreads[slot].thread = thread;
    sThreads[slot].fiber = THREAD_FIBER(thread);
}

// Remembers the running stack. Always returns 0: OS_LoadContext comes back to its caller instead.
int OS_SaveContext(u8 *context) {
    THREAD_FIBER(context) = host_fiber_current();
    ((OSThread *) context)->mCpsr = 0x1f | sIrqOff;
    return 0;
}

// Runs the thread of context. Returns when somebody switches back to the caller's thread.
void OS_LoadContext(u8 *context) {
    u32 irqOff = sIrqOff;
    host_fiber_switch(THREAD_FIBER(context));
    sIrqOff = irqOff;
}

// ---------------------------------------------------------------- serving interrupts
void irq_raise(uint32_t mask) { reg_OS_IF |= mask; }

// The tail of the original interrupt handler: wakes the threads that wait for any interrupt, then switches to the
// first ready thread if a handler asked for it.
static void after_handler(void) {
    OSThread *t = OSi_IrqThreadQueue.mHead;
    if (t != NULL) {
        while (t != NULL) {
            OSThread *next = t->mLinkNext;
            t->mState = 1;
            t->mQueue = NULL;
            t->mLinkPrev = NULL;
            t->mLinkNext = NULL;
            t = next;
        }
        OSi_IrqThreadQueue.mHead = NULL;
        OSi_IrqThreadQueue.mTail = NULL;
        OSi_ThreadInfo.mUnk_00 = 1;
    }
    if (OSi_ThreadInfo.mUnk_00 == 0) return;
    OSi_ThreadInfo.mUnk_00 = 0;
    OSThread *ready = OSi_ThreadInfo.mUnk_08;
    while (ready != NULL && (u16) ready->mState != 1) ready = ready->mNext;
    OSThread *current = OSi_ThreadInfo.mUnk_04;
    if (ready == NULL || ready == current) return;
    if (OSi_ThreadInfo.mUnk_0c != NULL) OSi_ThreadInfo.mUnk_0c(current, ready);
    OSi_ThreadInfo.mUnk_04 = ready;
    OS_SaveContext((u8 *) current);
    OS_LoadContext((u8 *) ready);
}

// The 3D command queue is always empty here, so its interrupt ("less than half full" or "empty") stays due as long as
// it is switched on in GXSTAT.
static u32 requested(void) {
    u32 mode = reg_G3X_GXSTAT >> 30;
    return reg_OS_IE & (reg_OS_IF | (mode == 1 || mode == 2 ? 0x200000 : 0));
}

void irq_poll(void) {
    while (!sInIrq && sIrqOff == 0 && (reg_OS_IME & 1) != 0) {
        u32 due = requested();
        if (due == 0) return;
        u32 number = __builtin_ctz(due);
        reg_OS_IF &= ~(1u << number);
        sInIrq = TRUE;
        sIrqOff = 0x80;
        ((void (*)(u32)) gWordBase[number])(0);
        sInIrq = FALSE;
        after_handler();
        sIrqOff = 0;
    }
}

// ---------------------------------------------------------------- host and game
int game_is_running(void) { return host_fiber_current() != NULL; }

void game_start(void (*entry)(void *)) {
    for (s32 i = 0; i < MAX_THREADS; i++) {
        host_fiber_delete(sThreads[i].fiber);
        sThreads[i].fiber = NULL;
        sThreads[i].thread = NULL;
    }
    sIrqOff = 0x80;
    sInIrq = FALSE;
    // The first thread's stack. The SDK's record for it is OSi_LauncherThread.
    host_fiber_delete(sFirstFiber);
    sFirstFiber = host_fiber_create(entry, NULL);
    sGameFiber = sFirstFiber;
}

void game_shutdown(void) {
    for (s32 i = 0; i < MAX_THREADS; i++) {
        host_fiber_delete(sThreads[i].fiber);
        sThreads[i].fiber = NULL;
        sThreads[i].thread = NULL;
    }
    host_fiber_delete(sFirstFiber);
    sFirstFiber = sGameFiber = NULL;
}

void game_run(void) {
    if (game_is_running() || sGameFiber == NULL) return;
    host_fiber_switch(sGameFiber);
}

// Game side: gives control to the host until the next event.
void hw_wait_vblank(void) {
    if (!game_is_running()) return;
    hw_idle_yields++;
    sGameFiber = host_fiber_current();
    host_fiber_switch(NULL);
}

void hw_irq(uint32_t mask) {
    irq_raise(mask);
    if (game_is_running()) {
        irq_poll();
    } else if ((reg_OS_IE & mask) != 0) {
        game_run();
    }
}

void OS_Halt(void) {
    if (requested() == 0) hw_wait_vblank();
    irq_poll();
}

void SVC_Halt(void) { OS_Halt(); }

// Waiting loops. The awaited thing usually came with the last interrupt. If the loop goes on, time must pass.
static void wait_a_moment(void) {
    static u32 count, frame;
    irq_poll();
    if (frame != hw_frame) {
        frame = hw_frame;
        count = 0;
    }
    if (++count < 200) return;
    count = 0;
    hw_wait_vblank();
    irq_poll();
}

void OS_SpinWait(u32 cycles) { wait_a_moment(); }
void SVC_WaitByLoop(s32 count) { wait_a_moment(); }
void hw_busy_wait(void) { wait_a_moment(); }

}  // extern "C"
