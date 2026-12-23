#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// callbacks declare fewer or different parameter types.
typedef void (*PXIFifoCallback)();

void RequestCommandProc(void);
void InitPXI(void);
s32 SND_CountWaitingCommand(void);

#ifdef __cplusplus
}
#endif
