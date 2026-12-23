#pragma once

#include "types.h"

// Sine and cosine pairs: 4096 entries of (sin, cos) in 1.12 fixed point, indexed by angle >> 4.
extern const s16 FX_SinCosTable_[];

static inline s16 FX_SinIdx(int idx) {
    return FX_SinCosTable_[(idx >> 4) * 2];
}

static inline s16 FX_CosIdx(int idx) {
    return FX_SinCosTable_[(idx >> 4) * 2 + 1];
}

static inline s32 ComputeFixed12ProductForSineTable(s32 value, s32 factor) {
    return (s32) (((s64) value * factor + 0x800) >> 12);
}

static inline s32 LookupSine(u16 angle) {
    return FX_SinCosTable_[(angle >> 4) * 2];
}

static inline s32 LookupCosine(u16 angle) {
    return FX_SinCosTable_[(angle >> 4) * 2 + 1];
}

static inline void WriteScaledRotationMatrix(s32 *matrix, u16 angle, s32 scale) {
    matrix[0] = ComputeFixed12ProductForSineTable(LookupCosine(angle), scale);
    matrix[1] = ComputeFixed12ProductForSineTable(LookupSine(angle), scale);
    matrix[2] = -ComputeFixed12ProductForSineTable(LookupSine(angle), scale);
    matrix[3] = ComputeFixed12ProductForSineTable(LookupCosine(angle), scale);
}
