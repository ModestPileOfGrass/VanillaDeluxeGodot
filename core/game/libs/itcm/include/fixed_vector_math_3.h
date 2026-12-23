#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 FX_Div(s32 numer, s32 denom);
s64 FX_InvFx64c(s32 a, s32 b);
s32 FX_Inv(s32 denom);

#ifdef __cplusplus
}
#endif
