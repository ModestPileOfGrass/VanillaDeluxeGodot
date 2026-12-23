#include "sound_command_queue_8.h"
#include "sound_command_queue_7.h"
#include "sound_command_queue_9.h"
#include "sound_command_requests.h"
#include "sound_command_queue_4.h"
#include "sound_command_queue_3.h"
#include "sound_command_queue_2.h"

// Returns a record from the free list. When there is none and flags bit 0 is set, it flushes or collects replies until
// one is free; without the bit it returns 0.
SNDCommand *SND_AllocCommand(u32 flags) {
    SNDCommand *allocated;

    if (IsCommandAvailable() == 0) {
        return 0;
    }
    allocated = AllocCommand();
    if (allocated != 0) {
        return allocated;
    }
    if ((flags & 1) == 0) {
        return 0;
    }
    if (SND_CountWaitingCommand() > 0) {
        while (SND_RecvCommandReply(0) != 0) {
        }
        allocated = AllocCommand();
        if (allocated != 0) {
            return allocated;
        }
    } else {
        SND_FlushCommand(1);
    }
    RequestCommandProc();
    do {
        SND_RecvCommandReply(1);
        allocated = AllocCommand();
    } while (allocated == 0);
    return allocated;
}
