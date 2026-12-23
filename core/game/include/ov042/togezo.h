#pragma once

#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov042/common.h"

class Vector;
struct TileBoundsRecord;
struct YawByFacing;

struct ProcessKindRecord;

Togezo *CreateWithMaskedParam(Vector *pos, u32 param);

BOOL LoadTogezoPaipoAndShellFiles(void);

extern ProcessKindRecord gTogezoRecord;

extern ProcessKindRecord gCeilingTogezoRecord;

extern const TileBoundsRecord gCeilingSlideTopBounds;

extern const YawByFacing gStartYawByFacing;

extern const u16 gRecoveryPitchOffsets[2];

extern const s16 gLandedVelocityXByFacing[2];

extern const s32 gMinReflectSpeedByParamBit[2];

extern const s32 gReflectFactorByParamBit[2];

Process *CreateCeilingTogezo(void);

Process *CreateTogezo(void);
