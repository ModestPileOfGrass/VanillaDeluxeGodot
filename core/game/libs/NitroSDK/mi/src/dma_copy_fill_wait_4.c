#include "dma_copy_fill_wait_4.h"
#include "main/halt_with_registers.h"
#include "dma_copy_fill_wait_5.h"

void MIi_CheckDma0SourceAddress(u32 dmaNo, const void *src, u32 size, u32 dir) {
    u32 end;
    u32 srcTop;

    return;  // PORT: the check knows DS addresses only
    if (dmaNo != 0) {
        return;
    }
    end = (u32) src;
    srcTop = end & 0xff000000;
    if (dir != 0) {
        if (dir == 0x800000) {
            end = end - size;
        }
    } else {
        end = end + size;
    }
    if (srcTop == 0x4000000 || srcTop >= 0x8000000 || (end & 0xff000000) == 0x4000000 ||
        (end & 0xff000000) >= 0x8000000) {
        HaltWithRegisters();
    }
}

void MI_WaitDma(u32 dmaNo) {
    u32 enabled;
    vu32 *dmaRegs;

    enabled = OS_DisableInterrupts();
    while (*(vu32 *) (HW_ADDR(0x40000b0) + (dmaNo * 3 + 2) * 4) & 0x80000000) {
    }
    if (dmaNo == 0) {
        *(vu32 *) (HW_ADDR(0x4000000) + dmaNo * 12 + 0xb0) = 0;
        dmaRegs = (vu32 *) (HW_ADDR(0x40000b0) + dmaNo * 12);
        dmaRegs[1] = 0;
        dmaRegs[2] = 0x81400001;
    }
    OS_RestoreInterrupts(enabled);
}
