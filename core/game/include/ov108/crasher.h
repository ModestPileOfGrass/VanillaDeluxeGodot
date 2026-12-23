#pragma once

#include "types.h"
#include "ov000/common.h"

struct ProcessKindRecord;

class Process;

BOOL LoadCrasherFiles(void);

Process *CreateCrasher(void);

extern ProcessKindRecord gCrasherRecord;
extern const s32 gCrasherTargetVelocityXByFacing[2];
extern const s32 gCrasherVelocityXByFacing[2];
extern const ColliderParams gCrasherColliderParams;
