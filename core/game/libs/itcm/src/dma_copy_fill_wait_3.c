#include "dma_copy_fill_wait_3.h"
#include "interrupt_control.h"
#include "dma_copy_fill_wait_4.h"
#include "dma_copy_fill_wait_5.h"
#include "registers.h"

void MI_SendGXCommandAsync(u32 dmaNo, const void *src, u32 commandLength, void (*callback)(u32), u32 arg) {
    u32 f;

    if (commandLength == 0) {
        if (callback != 0) {
            callback(arg);
        }
        return;
    }
    while (MIi_GXDmaParams.mIsBusy != 0) {
    }
    while ((((reg_G3X_GXSTAT & 0x7000000) >> 24) & 2) == 0) {
    }
    MIi_GXDmaParams.mCallback = callback;
    MIi_GXDmaParams.mIsBusy = 1;
    MIi_GXDmaParams.mDmaNo = dmaNo;
    MIi_GXDmaParams.mSrc = src;
    MIi_GXDmaParams.mLength = commandLength;
    MIi_GXDmaParams.mArg = arg;
    MIi_CheckDma0SourceAddress(dmaNo, src, commandLength, 0);
    MI_WaitDma(dmaNo);
    f = OS_DisableInterrupts();
    MIi_GXDmaParams.mFifoCond = (reg_G3X_GXSTAT & 0xc0000000) >> 30;
    MIi_GXDmaParams.mFifoFunc = OS_GetIrqFunction(0x200000);
    reg_G3X_GXSTAT = (reg_G3X_GXSTAT & ~0xc0000000) | 0x40000000;
    OS_SetIrqFunction(0x200000, MIi_FIFOCallback);
    MIi_FIFOCallback(OS_EnableIrqMask(0x200000));
    OS_RestoreInterrupts(f);
}
