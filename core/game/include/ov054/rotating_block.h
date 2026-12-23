#pragma once

#include "types.h"
#include "ov054/common.h"

struct ProcessKindRecord;

struct BoundsRecord;

extern const u16 gRotatingBlockBumpBreakVariants[2];

extern const u32 gRotatingBlockAngleLimits[2];

extern const s32 gRotatingBlockImageIndices[3];

extern const s32 gRotatingBlockContentKinds[4];

extern ProcessKindRecord gRotatingBlockRecord;

extern ProcessKindRecord gRotatingBlockSequence0Record;

extern ProcessKindRecord gRotatingBlockKind253Record;

extern BoundsRecord gRotatingBlockBoundsRecord;

class Process;

extern RotatingBlockFn gRotatingBlockBumpUpFuncEntry;

extern RotatingBlockFn gRotatingBlockBumpDownFuncEntry;

Process *CreateRotatingBlockKind253(void);

Process *CreateRotatingBlockKind252(void);

Process *CreateRotatingBlock(void);
