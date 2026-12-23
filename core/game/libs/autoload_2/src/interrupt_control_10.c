#include "vram_load_3d_graphics.h"
#include "interrupt_control_4.h"
#include "dma_copy_fill_wait_6.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "interrupt_control.h"
#include "vram_bank_display_setup_4.h"

#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"

void OSi_EnterTimerCallback(s32 timerNo, void (*callback)(u32), s32 arg) {
    (OSi_IrqCallbackInfo + 4)[timerNo].mFunc = callback;
    (OSi_IrqCallbackInfo + 4)[timerNo].mArg = arg;
    OS_EnableIrqMask(1 << (timerNo + 3));
    (OSi_IrqCallbackInfo + 4)[timerNo].mEnable = 1;
}

enum { SDK_IRQ_STACKSIZE = 0x600 };  // PORT: was a linker symbol

void OS_SetIrqStackChecker(void) {
    *(u32 *) ((u32) gWordBase + 0x3000 + 0xf7c) = 0xfddb597d;
    *(u32 *) ((u32) gWordBase + 0x3f80 - (u32) SDK_IRQ_STACKSIZE) = 0x7bf9dd5b;
}

s32 GetIrqStackErrorNumber(void) {
    u32 *p = (u32 *) ((u32) gWordBase + 0x3f80 - (u32) SDK_IRQ_STACKSIZE);

    if (*p != 0x7bf9dd5b) {
        return 1;
    }
    if (gIrqStackCheckOffset != 0 && *(u32 *) (gIrqStackCheckOffset + (u32) p) != 0x597dfbd9) {
        return 2;
    }
    if (*(u32 *) ((u32) gWordBase + 0x3000 + 0xf7c) != 0xfddb597d) {
        return 3;
    }
    return 0;
}
