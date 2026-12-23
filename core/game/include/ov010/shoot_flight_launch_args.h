#pragma once

#include "types.h"

struct ShootFlightLaunchArgs;

struct ShootFlightLaunchArgs {
    /* 00 */ s32 mSpeed;
    /* 04 */ s32 mUseVerticalHold;
    /* 08 */ u16 mAngleX;
    /* 0a */ s16 mAngleY;
    /* 0c */ s16 mVerticalHoldFrameCount;
};
