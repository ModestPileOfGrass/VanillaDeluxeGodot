#pragma once

#include "types.h"

typedef struct MtxFx43 MtxFx43;
typedef struct MtxFx44 MtxFx44;

#ifdef __cplusplus
extern "C" {
#endif

void G3i_LookAt_(const Vec3 *camPos, const Vec3 *camUp, const Vec3 *target, int draw, MtxFx43 *mtx);
void G3i_OrthoW_(s32 top, s32 bottom, s32 left, s32 right, s32 nearPlane, s32 farPlane, s32 scaleW, int draw,
                 MtxFx44 *mtx);

#ifdef __cplusplus
}
#endif
