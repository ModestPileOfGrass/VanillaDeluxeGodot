#include "sound_command_queue_5.h"
#include "dma_copy_fill_wait_5.h"

#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"

s32 SND_GetCurrentCommandTag(void) {
    u32 r;
    u32 s = OS_DisableInterrupts();

    if (sReserveList == 0) {
        r = sFinishedTag;
    } else {
        r = sCurrentTag;
    }
    OS_RestoreInterrupts(s);
    return r;
}

u32 SND_IsFinishedCommandTag(u32 tag) {
    u32 r;
    u32 s = OS_DisableInterrupts();
    u32 t = sFinishedTag;

    if (tag > t) {
        if ((tag - t) < 0x80000000) {
            r = 0;
        } else {
            r = 1;
        }
    } else {
        r = (t - tag) < 0x80000000;
    }
    OS_RestoreInterrupts(s);
    return r;
}

s32 SND_CountFreeCommand(void) {
    s32 n;
    SNDCommand *p;
    u32 s = OS_DisableInterrupts();

    n = 0;
    p = sFreeList;
    while (p != 0) {
        n++;
        p = p->mNext;
    }
    OS_RestoreInterrupts(s);
    return n;
}

s32 SND_CountReservedCommand(void) {
    s32 n;
    SNDCommand *p;
    u32 s = OS_DisableInterrupts();

    n = 0;
    p = sReserveList;
    while (p != 0) {
        n++;
        p = p->mNext;
    }
    OS_RestoreInterrupts(s);
    return n;
}
