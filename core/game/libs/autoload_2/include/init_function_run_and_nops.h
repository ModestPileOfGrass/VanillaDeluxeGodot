#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 NopAlwaysBitThirtyUncalled(void);
u32 NopAlwaysZeroUncalled(void);
void NopBeforeRunInitFunction(void);

#ifdef __cplusplus
}
#endif
