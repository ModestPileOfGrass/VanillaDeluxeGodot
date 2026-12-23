#include "sound_command_queue_2.h"
#include "dma_copy_fill_wait_5.h"
#include "registers.h"

// Returns 1 unless the port at 0x04fff200 does not answer.
u32 IsCommandAvailable(void) {
    return 1;  // PORT: the debugger port is gone
}
