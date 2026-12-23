#include "sound_command_queue_3.h"
#include "dma_copy_fill_wait_5.h"

#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"

SNDCommand *AllocCommand(void) {
    u32 s = OS_DisableInterrupts();
    SNDCommand *c = sFreeList;
    SNDCommand *n;

    if (c == 0) {
        OS_RestoreInterrupts(s);
        return 0;
    }
    n = c->mNext;
    sFreeList = n;
    if (n == 0) {
        sFreeListEnd = 0;
    }
    OS_RestoreInterrupts(s);
    return c;
}
