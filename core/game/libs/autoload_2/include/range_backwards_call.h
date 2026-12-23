#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void CallOnRangeBackwards(u32 a, u32 b, u32 c, void (*d)(u32));

#ifdef __cplusplus
}
#endif
