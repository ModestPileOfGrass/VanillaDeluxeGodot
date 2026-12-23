#include "sound_command_queue_9.h"
#include "sound_command_queue_7.h"
#include "sound_alarm_and_shared_work_init.h"
#include "dma_copy_fill_wait_5.h"

#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"
#include "autoload_3/sound_shared_work.h"
#include "finished_command_and_player_status.h"
#include "sound_command_queue_4.h"
#include "sound_command_queue_8.h"

void SND_CommandInit(void) {
    SNDCommand *c;
    s32 i;

    InitPXI();
    sFreeList = sCommandArray;
    for (i = 0; i < 255; i++) {
        sCommandArray[i].mNext = &sCommandArray[i + 1];
    }
    sCommandArray[255].mNext = 0;
    sFreeListEnd = &sCommandArray[255];
    sReserveList = 0;
    sReserveListEnd = 0;
    sWaitingCommandListCount = 0;
    sWaitingCommandListQueue = 0;
    sWaitingCommandListQueueWrite = 0;
    sCurrentTag = 1;
    sFinishedTag = 0;
    SNDi_SharedWork = (SNDSharedWork *) sSharedWork;
    SNDi_InitSharedWork((SNDSharedWork *)sSharedWork);
    c = SND_AllocCommand(1);
    if (c == 0) {
        return;
    }
    c->mId = 29;
    c->mArg[0] = (u32) SNDi_SharedWork;
    SND_PushCommand(c);
    SND_FlushCommand(1);
}

SNDCommand *SND_RecvCommandReply(u32 flags) {
    u32 s = OS_DisableInterrupts();
    SNDCommand *n;
    SNDCommand *l;
    s32 i;
    if (flags & 1) {
        if (sFinishedTag == SNDi_GetFinishedCommandTag()) {
            do {
                OS_RestoreInterrupts(s);
                OS_SpinWait(100);
                s = OS_DisableInterrupts();
            } while (sFinishedTag == SNDi_GetFinishedCommandTag());
        }
    } else {
        if (sFinishedTag == SNDi_GetFinishedCommandTag()) {
            OS_RestoreInterrupts(s);
            return 0;
        }
    }
    i = sWaitingCommandListQueue;
    n = sWaitingCommandListQueueRead[i];
    sWaitingCommandListQueue = i + 1;
    if (i + 1 > 8) {
        sWaitingCommandListQueue = 0;
    }
    l = n;
    if (n->mNext != 0) {
        do {
            l = l->mNext;
        } while (l->mNext != 0);
    }
    if (sFreeListEnd != 0) {
        sFreeListEnd->mNext = n;
    } else {
        sFreeList = n;
    }
    sFreeListEnd = l;
    sWaitingCommandListCount = sWaitingCommandListCount - 1;
    sFinishedTag = sFinishedTag + 1;
    OS_RestoreInterrupts(s);
    return n;
}
