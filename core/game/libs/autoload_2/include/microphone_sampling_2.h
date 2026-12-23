#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

BOOL MicStopAutoSampling(void);
BOOL MicStartAutoSampling(void *buf, u32 size, u32 span, u8 flags);

#ifdef __cplusplus
}
#endif
