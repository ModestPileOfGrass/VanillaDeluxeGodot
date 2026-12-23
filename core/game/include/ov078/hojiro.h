#pragma once

#include "types.h"
#include "ov000/common.h"

struct ProcessKindRecord;

class Process;

BOOL LoadHojiroFiles();

Process *CreateHojiro();

extern ProcessKindRecord gHojiroRecord;
extern const s16 gAngleYPerCallByFacing[2];
extern const s16 gAngleYLimitByFacing[2];
extern const s16 gAngleZPerCallByMoveKind[4];
extern const s16 gAngleZLimitByMoveKind[4];
extern const s32 gHojiroSpeedPerCallByMoveKind[2];
extern const s32 gHojiroCapVelocityXUnchangedByFacing[2];
extern const s32 gAccelerateStartVelocityXKind1[2];
extern const s32 gAccelerateStartVelocityXKind0[2];
extern const s32 gAccelerateStartVelocityXOtherKind[2];
extern const s32 gInitialVelocityXByFacing[2];
extern const s32 gHojiroStartVelocityXKind1ByFacing[2];
extern const s32 gHojiroStartVelocityXKind2ByFacing[2];
extern const s32 gHojiroStartVelocityXKind0ByFacing[2];
extern const s32 gDefeatedVelocityXByOppositeFacing[2];
extern const s32 gAccelerateSpeedPerCallByKind[2];
extern const s32 gReverseMoveParams[4];
extern const ColliderParams gHojiroLargeColliderParams;
extern const ColliderParams gHojiroSmallColliderParams;
