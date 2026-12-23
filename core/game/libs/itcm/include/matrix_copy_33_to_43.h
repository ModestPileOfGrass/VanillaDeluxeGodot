#pragma once

#include "types.h"

struct MtxFx33;
struct MtxFx43;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Copy33To43_(const MtxFx33 *src, MtxFx43 *dst);

#ifdef __cplusplus
}
#endif
