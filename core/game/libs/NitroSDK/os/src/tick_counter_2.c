#include "tick_counter_2.h"
#include "registers.h"

u64 hw_ticks(void);

u32 OS_GetTickLo(void) {
    u32 timerCounter;
    timerCounter = (u16) hw_ticks();  // PORT: was timer 0
    return timerCounter;
}
