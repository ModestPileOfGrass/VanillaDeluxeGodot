#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MI_SendGXCommandAsync(u32 dmaNo, const void *src, u32 commandLength, void (*callback)(u32), u32 arg);

#ifdef __cplusplus
}
#endif
