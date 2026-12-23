#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void FX_InvAsync(s32 denom);
s32 FX_GetDivResult(void);
s64 FX_GetDivResultFx64c(void);

#ifdef __cplusplus
}
#endif
