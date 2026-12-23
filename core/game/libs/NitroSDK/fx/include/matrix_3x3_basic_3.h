#pragma once

#include "types.h"

typedef struct MtxFx33 MtxFx33;

#ifdef __cplusplus
extern "C" {
#endif

#define MUL_Q12_TRUNC(a, b) ((s32) ((s64) (a) * (b) >> 12))

#define DOT3_Q12(leftFirst, rightFirst, leftSecond, rightSecond, leftThird, rightThird)                            \
    (((s64) (leftFirst) * (rightFirst) + (s64) (leftSecond) * (rightSecond) + (s64) (leftThird) * (rightThird)) >> 12)

void MTX_MultVec33(const Vec3 *vec, const MtxFx33 *mtx, Vec3 *dst);
void MTX_Concat33(const MtxFx33 *lhs, const MtxFx33 *rhs, MtxFx33 *ab);
void MTX_RotAxis33(MtxFx33 *dst, const Vec3 *vec, s32 sinVal, s32 cosVal);
void MTX_ScaleApply33(const MtxFx33 *src, MtxFx33 *dst, s32 scaleX, s32 scaleY, s32 scaleZ);

#ifdef __cplusplus
}
#endif
