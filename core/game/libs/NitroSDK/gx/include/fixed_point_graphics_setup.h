#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void GXx_SetMasterBrightness_(vu16 *reg, s32 brightness);
void GXS_SetGraphicsMode(u32 bgMode);

#ifdef __cplusplus
}
#endif
