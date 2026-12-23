#pragma once

#include "types.h"

typedef struct MtxFx33 MtxFx33;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_RotX33_(MtxFx33 *dst, s32 b, s32 c);
void MTX_RotY33_(MtxFx33 *dst, s32 b, s32 c);
void MTX_RotZ33_(struct MtxFx33 *dst, s32 sinVal, s32 cosVal);

#ifdef __cplusplus
}
#endif
