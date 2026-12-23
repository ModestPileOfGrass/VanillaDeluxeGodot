#include "sound_command_queue_7.h"
#include "sound_command_queue_9.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"

#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"
#include "arm_fifo_messaging.h"
#include "sound_command_queue_4.h"

void SND_PushCommand(SNDCommand *command) {
    u32 s = OS_DisableInterrupts();

    if (sReserveListEnd == 0) {
        sReserveListEnd = command;
        sReserveList = command;
    } else {
        sReserveListEnd->mNext = command;
        sReserveListEnd = command;
    }
    command->mNext = 0;
    OS_RestoreInterrupts(s);
}

u32 SND_FlushCommand(u32 flags) {
    u32 s = OS_DisableInterrupts();
    if (sReserveList == 0) {
        OS_RestoreInterrupts(s);
        return 1;
    }
    if (sWaitingCommandListCount >= 8) {
        if (!(flags & 1)) {
            OS_RestoreInterrupts(s);
            return 0;
        }
        do {
            SND_RecvCommandReply(1);
        } while (sWaitingCommandListCount >= 8);
    }
    DC_FlushRange(sCommandArray, 0x1800);
    if (PXI_SendWordByFifo(7, (u32) sReserveList, 0) < 0) {
        if (!(flags & 1)) {
            OS_RestoreInterrupts(s);
            return 0;
        }
        if (PXI_SendWordByFifo(7, (u32) sReserveList, 0) < 0) {
            do {
                OS_RestoreInterrupts(s);
                OS_SpinWait(100);
                s = OS_DisableInterrupts();
            } while (PXI_SendWordByFifo(7, (u32) sReserveList, 0) < 0);
        }
    }
    if (flags & 2) {
        RequestCommandProc();
    }
    sWaitingCommandListQueueRead[sWaitingCommandListQueueWrite] = sReserveList;
    sWaitingCommandListQueueWrite++;
    if (sWaitingCommandListQueueWrite > 8) {
        sWaitingCommandListQueueWrite = 0;
    }
    sReserveList = 0;
    sReserveListEnd = 0;
    sWaitingCommandListCount++;
    sCurrentTag++;
    OS_RestoreInterrupts(s);
    return 1;
}
