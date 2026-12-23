#pragma once

#include "ov054/common.h"
#include "types.h"

class Process;

struct ProcessKindRecord;

extern BoundsRecord gRouletteBlockBoundsRecord;
extern RouletteBlockFn gRouletteBlockBumpUpFuncEntry;
extern RouletteBlockFn gRouletteBlockCycleIconFuncEntry;
extern RouletteBlockFn gRouletteBlockBumpDownFuncEntry;
extern RotatingBlockFn gRotatingBlockRotateFuncEntry;

Process *CreateRouletteBlock(void);

extern const u16 gRouletteBlockImageIndices[8];
extern const s32 gRouletteBlockContentKinds[8];

extern ProcessKindRecord gRouletteBlockRecord;
