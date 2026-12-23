#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NeighborSlopeRule {
    /* 00 */ s32 mSplitPosX;
    /* 04 */ u8 mMatchShape;
    /* 05 */ u8 mReplacementShape;
    /* 06 */ u8 pad_6[2];
} NeighborSlopeRule;

extern const NeighborSlopeRule gNeighborSlopeRules[8][2];
// PORT: gTileMapView is declared with C++ linkage in the other headers.

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
#endif
