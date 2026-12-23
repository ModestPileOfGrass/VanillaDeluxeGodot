#pragma once

#include "types.h"
#include "ov011/common.h"

struct BoundsRect;
struct PowerRecord;

extern const u32 gTexturePatternFileIdByCharacter[];
extern const s16 gFacingRotationAngles[];
extern const s16 gGiantFacingAngles[];
extern const s16 gDefaultFacingAngles[];
extern const s16 gBlueShellFacingAngles[];
extern const u8 gFacingByHorizontalBits[];
extern const u32 gTexturePatternFileIdByCharacter[];
extern const s32 gSideSigns[];
extern const u32 gDownBitByFacing[];
extern const u32 gTileContactMaskByFacing[];
extern const u32 gSlopeSideKeyMasks[];
extern const u32 gContactFlagByIndex[];
extern const s32 gSignByHorizontalBits[];
extern const BoundsRect gUnscaledViewBounds;
extern const s32 gJumpSpeedAddBySpeedRow[];
extern const PowerRecord gPowerRecordRow4;
extern const PowerRecord gPowerRecordRow0;
extern const PowerRecord gPowerRecordRows1256;
extern const PowerRecord gPowerRecordRow3;

typedef struct AccelerationTable {
    /* 00 */ s32 mDefaultAcceleration;
    /* 04 */ s32 mRunKeyAcceleration;
    /* 08 */ s32 mBelowThresholdAcceleration;
    /* 0c */ s32 mAboveThresholdAcceleration;
    /* 10 */ s32 mBrakeAcceleration;
    /* 14 */ s32 mFlaggedGroundSpeedPerCall;
    /* 18 */ s32 mAgainstFacingAcceleration;
    /* 1c */ s32 mTurnAcceleration;
    /* 20 */ s32 mUnk_20;
    /* 24 */ s32 mUnk_24;
    /* 28 */ s32 mUnk_28;
    /* 2c */ s32 mUnk_2c;
    /* 30 */ s32 mInAirBrakeAcceleration;
    /* 34 */ s32 mUnderSurfaceNoTargetAcceleration;
    /* 38 */ s32 mUnderSurfaceAcceleration;
    /* 3c */ s32 mUnderSurfaceBrakeAcceleration;
    /* 40 */ s32 mBlockedSpeedPerCall;
    /* 44 */ s32 mUnk_44;
    /* 48 */ s32 mAssignedSpeedPerCall;
} AccelerationTable;

extern const AccelerationTable gAccelerationTable;

extern const TexturePatternRow gTexturePatternRowsByCharacter1[];
extern const TexturePatternRow gTexturePatternRowsByCharacter0[];
