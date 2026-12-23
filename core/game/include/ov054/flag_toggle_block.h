#pragma once

#include "ov054/common.h"
#include "types.h"

class Process;

struct ProcessKindRecord;

extern BoundsRecord gFlagToggleBlockBoundsRecord;
extern FlagToggleBlockFn gFlagToggleBlockBumpDownFuncEntry;
extern FlagToggleBlockFn gFlagToggleBlockBumpUpFuncEntry;
extern FlagToggleBlockFn gFlagToggleBlockTrackFlagFuncEntry;

Process *CreateFlagToggleBlock(void);

extern const u8 gFlagToggleBlockImageIndices[4];

extern ProcessKindRecord gFlagToggleBlockRecord;
