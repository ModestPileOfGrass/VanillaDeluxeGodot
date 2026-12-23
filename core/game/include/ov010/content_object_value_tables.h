#pragma once

#include "types.h"

extern const u8 gPowerByTableIndex[8];

extern const u16 gTileTrailValues[2];

extern const s32 gRunSpeedByFacing[2];

extern const s32 gContentVelocityXBySide[2];

extern const s32 gMotionDirectionOffsetY[4];

struct OamSourceEntry;

extern const u16 gCoinFrameIndices[];

extern const u16 gTileTrailFrameIndices[];

extern const u8 gDrawToggleValues[];

extern OamSourceEntry *gContentObjectFrameEntries[];

extern OamSourceEntry *gImageEntries[];

extern const s32 gFastRunSpeedByFacing[2];
