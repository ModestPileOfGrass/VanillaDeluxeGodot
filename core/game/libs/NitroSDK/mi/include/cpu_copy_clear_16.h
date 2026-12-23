#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void MIi_CpuClear16(u16 data, void *destp, s32 size);
void MIi_CpuCopy16(const void *srcp, void *destp, s32 size);

#ifdef __cplusplus
}
#endif
