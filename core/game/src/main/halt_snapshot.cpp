#include "main/halt_snapshot.h"
#include "arm_fifo_messaging.h"
#include "autoload_3/halt_thread_state.h"
#include "autoload_3/halt_screen_state.h"
#include "autoload_3/main_thread_and_idle_thread_stack.h"

void StoreSnapshotAndRunHaltScreen(u32 *registerSnapshot, void *unusedArgument) {
    gRegisterSnapshot = registerSnapshot;
    RunHaltScreenLoop(registerSnapshot);
}

void SendPxiWordWithRetry(s32 data, s32 waitArgument) {
    s32 tagFourteen;
    s32 zeroValue;

    if (PXI_SendWordByFifo(14, data, 0) == 0) {
        return;
    }
    tagFourteen = 14;
    zeroValue = 0;
    do {
        SVC_WaitByLoop(waitArgument);
    } while (PXI_SendWordByFifo(tagFourteen, data, zeroValue) != 0);
}

extern "C" void hw_panic(const char *text, ...);  // PORT

void HaltWithSnapshot(u32 *registerSnapshot) {
    // PORT: the original stops for good here, for example when memory runs out. Here that would freeze the whole program
    // without a word, so it ends like a crash, with a report.
    hw_panic("the game stopped itself");
    OS_DisableInterrupts();
    SendPxiWordWithRetry(1, 1);
    if (gHaltLatch == 0) {
        gHaltLatch = 1;
        StoreSnapshotAndRunHaltScreen(registerSnapshot, &OSi_LauncherThread);
    }
    while (gHaltLatch != 0) {
        OS_DisableInterrupts();
        OS_Halt();
    }
}

void HaltWithRegisters(void) {
    HaltWithStackSnapshot();
}

void HaltSkippingHaltScreen(void) {
    gHaltLatch = 1;
    HaltWithSnapshot(NULL);
}
