#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef u32 OSIntrMode;

void MI_StopDma(u32 dmaNo);

#ifdef __cplusplus
}
#endif
