#include "cache_all_ops_and_dma_start.h"
#include "registers.h"
#include "autoload_3/reset_and_vram_lock_state.h"
#include "dma_copy_fill_wait_5.h"

void StartDmaTransferAndChannel0Dummy(u32 channelIndex, u32 source, u32 destination, u32 control) {
    u32 e;
    vu32 *f;

    e = OS_DisableInterrupts();
    f = (vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12);
    ((vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12))[0] = source;
    f[1] = destination;
    f[2] = control;
    reg_MI_DMA0SAD;
    reg_MI_DMA0SAD;
    if (channelIndex == 0) {
        f[0] = 0;
        f[1] = 0;
        f[2] = 0x81400001;
    }
    OS_RestoreInterrupts(e);
}

void StartDmaTransferWithoutIrqDisable(u32 channelIndex, u32 source, u32 destination, u32 control) {
    ((vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12))[0] = source;
    ((vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12))[1] = destination;
    ((vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12))[2] = control;
}

void StartDmaTransferAndChannel0DummyWithoutIrqDisable(u32 channelIndex, u32 source, u32 destination, u32 control) {
    vu32 *f;

    f = (vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12);
    ((vu32 *) ((u8 *) &reg_MI_DMA0SAD + channelIndex * 12))[0] = source;
    f[1] = destination;
    f[2] = control;
    reg_MI_DMA0SAD;
    reg_MI_DMA0SAD;
    if (channelIndex == 0) {
        f[0] = 0;
        f[1] = 0;
        f[2] = 0x81400001;
    }
    reg_MI_DMA0SAD;
    reg_MI_DMA0SAD;
}

void WaitForResetThenReadCardAndBoot(void) {
    while (OSi_IsResetOccurred == 0) {
    }
    reg_OS_IME = 0;
    ReadHeaderAndTwoRegionsFromCard();
    OSi_DoBoot();
}

void ReadHeaderAndTwoRegionsFromCard(void) {
    u32 a;
    u32 b;
    u32 c;
    u32 d;
    u32 e;
    u32 f;
    u32 g;
    u32 h;
    u32 i;
    a = *((u32 *) HW_PTR(0x027ffc2c));
    if (a >= 0x8000) {
        ReadCardBlocksToBuffer(a, (u8 *) HW_PTR(0x027ffe00), 0x160);
    }
    b = *((u32 *) HW_PTR(0x027ffe20));
    c = *((u32 *) HW_PTR(0x027ffe28));
    d = *((u32 *) HW_PTR(0x027ffe2c));
    e = *((u32 *) HW_PTR(0x027ffe30));
    f = *((u32 *) HW_PTR(0x027ffe38));
    g = *((u32 *) HW_PTR(0x027ffe3c));
    h = OS_DisableInterrupts();
    DC_StoreAll();
    InvalidateEntireDataCache();
    OS_RestoreInterrupts(h);
    IC_InvalidateAll();
    DC_WaitWriteBufferEmpty();
    b += a;
    e += a;
    if (b < 0x8000) {
        i = 0x8000 - b;
        c += i;
        d -= i;
        b = 0x8000;
    }
    ReadCardBlocksToBuffer(b, (u8 *) c, d);
    ReadCardBlocksToBuffer(e, (u8 *) f, g);
}

void ReadCardBlocksToBuffer(u32 a, u8 *b, s32 c) {
    u32 d;
    s32 e;
    u32 f;
    u32 g;

    d = (*(u32 *) HW_PTR(0x027ffe60) & ~0x07000000) | 0xa1000000;
    e = -(a & 0x1ff);
    while (reg_MI_MCCNT1 & 0x80000000) {
    }
    reg_MI_MCCNT0_B1 = 0x80;
    a += e;
    if (e >= c) {
        return;
    }
    do {
        reg_MI_MCCMD0_B0 = 0xb7;
        reg_MI_MCCMD0_B1 = a >> 24;
        reg_MI_MCCMD0_B2 = a >> 16;
        reg_MI_MCCMD0_B3 = a >> 8;
        reg_MI_MCCMD1_B0 = a;
        reg_MI_MCCMD1_B1 = 0;
        reg_MI_MCCMD1_B2 = 0;
        reg_MI_MCCMD1_B3 = 0;
        reg_MI_MCCNT1 = d;
        do {
            f = reg_MI_MCCNT1;
            if (f & 0x800000) {
                g = reg_MI_MCD1;
                if (e >= 0 && e < c) {
                    *(u32 *) (b + e) = g;
                }
                e += 4;
            }
        } while (f & 0x80000000);
        a += 0x200;
    } while (e < c);
}
