#include "dma_copy_fill_wait_5.h"
#include "interrupt_control.h"
#include "interrupt_control_2.h"
#include "interrupt_control_4.h"
#include "registers.h"

void MIi_FIFOCallback(u32 p) {
    u8 *b;
    u32 a;

    a = MIi_GXDmaParams.mLength;
    if (a == 0) {
        return;
    }
    if (a >= 0x1d8) {
        a = 0x1d8;
    }
    b = MIi_GXDmaParams.mSrc;
    MIi_GXDmaParams.mLength -= a;
    MIi_GXDmaParams.mSrc = b + a;
    if (MIi_GXDmaParams.mLength == 0) {
        OSi_EnterDmaCallback(MIi_GXDmaParams.mDmaNo, MIi_DMACallback, 0);
        StartDmaTransfer(MIi_GXDmaParams.mDmaNo, b, HW_ADDR(0x04000400), 0xc4400000 | (a >> 2));
        OS_ResetRequestIrqMask(0x200000);
        return;
    }
    StartDmaTransfer(MIi_GXDmaParams.mDmaNo, b, HW_ADDR(0x04000400), 0x84400000 | (a >> 2));
    OS_ResetRequestIrqMask(0x200000);
}

// PORT: StartDmaTransfer is in core/platform/sys_memory.cpp.

void MIi_DMACallback(u32 arg) {
    u32 b;
    OS_DisableIrqMask(0x200000);
    reg_G3X_GXSTAT = MIi_GXDmaParams.mFifoCond << 30 | reg_G3X_GXSTAT & ~0xc0000000;
    OS_SetIrqFunction(0x200000, MIi_GXDmaParams.mFifoFunc);
    b = MIi_GXDmaParams.mArg;
    MIi_GXDmaParams.mIsBusy = 0;
    if (MIi_GXDmaParams.mCallback != 0) {
        MIi_GXDmaParams.mCallback(b);
    }
}
