#include "dma_copy_fill_wait_2.h"
#include "main/halt_with_registers.h"
#include "registers.h"

void MIi_CheckAnotherAutoDMA(u32 dmaNo, u32 dmaType) {
    s32 channel;
    u32 *control;
    u32 timing;
    u32 value;

    control = (u32 *) &reg_MI_DMA0CNT;
    for (channel = 0; channel < 3; channel++, control += 3) {
        if (channel == dmaNo) {
            continue;
        }
        value = *control;
        if ((value & 0x80000000) == 0) {
            continue;
        }
        timing = value & 0x38000000;
        if (timing == dmaType) {
            continue;
        }
        if (timing == 0x8000000 && dmaType == 0x10000000) {
            continue;
        }
        if (timing == 0x10000000 && dmaType == 0x8000000) {
            continue;
        }
        if (timing == 0x18000000 || timing == 0x20000000 || timing == 0x28000000 || timing == 0x30000000 ||
            timing == 0x38000000 || timing == 0x8000000 || timing == 0x10000000) {
            HaltWithRegisters();
        }
    }
}
