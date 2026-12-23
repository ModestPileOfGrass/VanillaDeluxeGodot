#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0As);
void GX_DispOn(void);

#ifdef __cplusplus
}
#endif
