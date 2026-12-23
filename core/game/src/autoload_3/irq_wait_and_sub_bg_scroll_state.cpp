#include "autoload_3/irq_wait_and_sub_bg_scroll_state.h"
#include "thread_scheduler_2.h"

u8 gSuspendedUntilIrqCount;
s32 gIrqCount;
u8 gUnreadSetWithIrqFunction;
void (*gIrqCountCallback)(void);
OSThreadQueue gIrqCountThreadQueue;
OSThreadQueue gNextIrqThreadQueue;
SubBgScrollRequests gSubBgScrollRequests;
