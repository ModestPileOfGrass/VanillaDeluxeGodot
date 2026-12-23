#pragma once

#include "types.h"

struct MtxFx43;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Scale43_(MtxFx43 *dst, s32 scaleX, s32 scaleY, s32 scaleZ);
void MTX_RotX43_(MtxFx43 *dst, s32 sinVal, s32 cosVal);
void MTX_RotY43_(MtxFx43 *dst, s32 sinVal, s32 cosVal);
void MTX_RotZ43_(MtxFx43 *dst, s32 sinVal, s32 cosVal);

#ifdef __cplusplus
}
#endif
