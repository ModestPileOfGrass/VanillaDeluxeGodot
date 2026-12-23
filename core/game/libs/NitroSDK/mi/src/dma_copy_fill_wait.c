#include "dma_copy_fill_wait.h"
#include "dma_copy_fill_wait_5.h"


void MI_StopDma(u32 dmaNo) {
    u32 enabled;
    vu32 *dmaRegs;

    enabled = OS_DisableInterrupts();
    *(vu16 *) (HW_ADDR(0x4000000) + (dmaNo * 6 + 5) * 2 + 0xb0) &= ~0x3a00;
    *(vu16 *) (HW_ADDR(0x4000000) + (dmaNo * 6 + 5) * 2 + 0xb0) &= ~0x8000;
    *(vu16 *) (HW_ADDR(0x4000000) + (dmaNo * 6 + 5) * 2 + 0xb0);
    *(vu16 *) (HW_ADDR(0x4000000) + (dmaNo * 6 + 5) * 2 + 0xb0);
    if (dmaNo == 0) {
        *(vu32 *) (HW_ADDR(0x4000000) + dmaNo * 12 + 0xb0) = 0;
        dmaRegs = (vu32 *) (HW_ADDR(0x40000b0) + dmaNo * 12);
        dmaRegs[1] = 0;
        dmaRegs[2] = 0x81400001;
    }
    OS_RestoreInterrupts(enabled);
}
