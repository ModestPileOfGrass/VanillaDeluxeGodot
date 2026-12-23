#pragma once

#include "types.h"

class Rotation;

BOOL UpdateFrameCycles(void);

extern const u8 gHoldFrameCounts[4];
extern const u8 gQuarterFrameCounts[4];
extern Rotation gSpinRotation;
extern Rotation gQuarterRotation;
extern u8 gHoldTimer;
extern u8 gCycleFrames;
extern u8 gQuarterTimer;
