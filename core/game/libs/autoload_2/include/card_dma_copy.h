#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MIi_CardDmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size);

#ifdef __cplusplus
}
#endif
