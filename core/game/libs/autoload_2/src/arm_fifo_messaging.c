#include "arm_fifo_messaging.h"
#include "dma_copy_fill_wait_5.h"
#include "registers.h"
#include "wireless_system_commands.h"
#include "fifo_callback_and_command_translation.h"

s32 PXI_IsCallbackReady(s32 fifotag, s32 proc) {
    OSSystemWork *systemWork;

    systemWork = SYSTEM_WORK_PTR;
    return TEST_BIT(systemWork->mPxiHandleChecker[proc], fifotag);
}

// PORT: core/platform/sys_services.cpp. data keeps all 32 bits, because it can be a PC pointer.
void hw_pxi_send(u32 tag, u32 data, u32 err);

// Packs fifotag (5 bits), err (1 bit) and data (26 bits) into one word and writes it to the send FIFO.
// Returns -1 when the FIFO error flag is set (cleared here), -2 when the send FIFO is full, 0 on success.
s32 PXI_SendWordByFifo(s32 fifotag, u32 data, s32 err) {
    u32 enabled;

    // PORT: the FIFO is a queue in core/platform that never fails.
    enabled = OS_DisableInterrupts();
    hw_pxi_send(fifotag, data, err);
    OS_RestoreInterrupts(enabled);
    return 0;
}

void PXI_Init(void) {
    PXI_InitFifo();
}
