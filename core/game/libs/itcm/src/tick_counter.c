#include "tick_counter.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/tick_counter_state.h"
#include "registers.h"

// PORT: the tick comes from the picture and line counters of core/platform, not from a hardware timer.
u64 hw_ticks(void);

u64 OS_GetTick(void) {
    return hw_ticks();
}
