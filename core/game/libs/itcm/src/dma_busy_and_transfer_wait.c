#include "dma_busy_and_transfer_wait.h"
#include "dma_copy_fill_wait_2.h"
#include "dma_copy_fill_wait_4.h"
#include "dma_copy_fill_wait_5.h"

void WaitAndStartDmaTransfer(u32 a, const void *b, void *c, u32 d) {
    MIi_CheckAnotherAutoDMA(a, 0x10000000);
    MIi_CheckDma0SourceAddress(a, b, d, 0);
    if (d == 0) {
        return;
    }
    MI_WaitDma(a);
    StartDmaTransfer(a, b, (u32)c, 0x92600000 | (d >> 1));
}

u32 MI_IsDmaBusy(u32 a) {
    return (*(vu32 *) (HW_ADDR(0x4000000) + (a * 3 + 2) * 4 + 0xb0) & 0x80000000) >> 31;
}
