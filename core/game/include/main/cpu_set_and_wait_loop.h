#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SVC_CpuSet(void *a, void *b, u32 c);
void SVC_WaitByLoop(s32 a);

#ifdef __cplusplus
}
#endif
