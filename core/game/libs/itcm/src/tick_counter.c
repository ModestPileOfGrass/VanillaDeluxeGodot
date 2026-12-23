#include "tick_counter.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/tick_counter_state.h"
#include "registers.h"

u64 OS_GetTick(void) {
    volatile Unk01ffa9a0 a;
    u32 c;

    c = OS_DisableInterrupts();
    a.mUnk_00 = reg_OS_TM0CNT_L;
    a.mUnk_04 = OSi_TickCounter & 0xffffffffffffULL;
    if ((reg_OS_IF & 8) != 0 && (a.mUnk_00 & 0x8000) == 0) {
        a.mUnk_04 += 1;
    }
    OS_RestoreInterrupts(c);
    return (a.mUnk_04 << 16) | a.mUnk_00;
}
