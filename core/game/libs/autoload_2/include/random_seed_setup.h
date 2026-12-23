#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 ComputeLowEntropySeed(void);
void SetRandomSeed(void *state, u32 seed);

#ifdef __cplusplus
}
#endif
