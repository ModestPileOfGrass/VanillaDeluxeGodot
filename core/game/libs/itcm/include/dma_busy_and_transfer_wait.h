#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 MI_IsDmaBusy(u32 a);
void WaitAndStartDmaTransfer(u32 a, const void *b, void *c, u32 d);

#ifdef __cplusplus
}
#endif
