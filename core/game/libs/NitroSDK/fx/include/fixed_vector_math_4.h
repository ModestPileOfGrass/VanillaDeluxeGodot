#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DOT3_Q12_ROUNDED(leftFirst, rightFirst, leftSecond, rightSecond, leftThird, rightThird)                    \
    (((s64) (leftFirst) * (rightFirst) + (s64) (leftSecond) * (rightSecond) + (s64) (leftThird) * (rightThird) +       \
      0x800) >>                                                                                                        \
     12)

// Three halfword components.
typedef struct Vec3s16 {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    /* 04 */ s16 z;
} Vec3s16;

void VEC_Fx16Normalize(const Vec3s16 *src, Vec3s16 *dst);
void VEC_Normalize(const Vec3 *src, Vec3 *dst);
s32 VEC_Mag(const Vec3 *vec);
void VEC_Fx16CrossProduct(const Vec3s16 *firstVec, const Vec3s16 *secondVec, Vec3s16 *result);
void VEC_CrossProduct(const Vec3 *firstVec, const Vec3 *secondVec, Vec3 *result);
s32 VEC_Fx16DotProduct(const Vec3s16 *firstVec, const Vec3s16 *secondVec);
s32 VEC_DotProduct(const Vec3 *firstVec, const Vec3 *secondVec);
void VEC_Subtract(const Vec3 *firstVec, const Vec3 *secondVec, Vec3 *difference);
void VEC_Add(const Vec3 *firstVec, const Vec3 *secondVec, Vec3 *sum);

#ifdef __cplusplus
}
#endif
