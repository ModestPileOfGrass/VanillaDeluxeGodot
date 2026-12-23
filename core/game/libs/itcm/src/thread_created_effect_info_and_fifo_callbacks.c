#include "dma_copy_fill_wait_5.h"

#pragma explicit_zero_data on
s32 sCurEffectInfo = 0;
s32 sIsThreadCreated = 0;
void (*FifoRecvCallbackTable[32])(u32 a, u32 b, u32 c) = {0};
#pragma explicit_zero_data off
