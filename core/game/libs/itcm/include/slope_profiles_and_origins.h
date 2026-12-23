#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TopSlopeProfile {
    /* 00 */ s32 mLeftDepth;
    /* 04 */ s32 mDepthSlope;
    /* 08 */ s32 mUnk_08;
} TopSlopeProfile;

typedef struct SlopeOrigin {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
} SlopeOrigin;

typedef struct SlopeAngles {
    /* 00 */ s16 mAngle;
    /* 02 */ s16 mNegatedAngle;
} SlopeAngles;

extern const SlopeOrigin gSlopeOrigins[19];

#ifdef __cplusplus
}
#endif
