#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MI_WaitDma(u32 dmaNo);
void MIi_CheckDma0SourceAddress(u32 dmaNo, const void *src, u32 size, u32 dir);

#ifdef __cplusplus
}
#endif
