#pragma once

#include "types.h"
#include "ov000/common.h"

struct TileBoundsRecord;

#pragma once






















struct NNSG3dRS;

class Process;

struct ProcessKindRecord;

void WriteGasagosoNodeRotationX(NNSG3dRS *nodeCallbackState);

BOOL LoadGasagosoFiles();

Process *CreateGasagoso();

BOOL LoadGasagosoFilesWrapper();

Process *CreateGasagosoCreator();

extern ProcessKindRecord gGasagosoRecord;
extern const s32 gNearRangeByIndex[2];
extern const s32 gMaxLengthSpeed[2];
extern const s32 gFastTargetSpeedByFacing[2];
extern const s32 gMoveTargetSpeedByFacing[2];
extern const s32 gCurveLengthDownPerCall[2];
extern const s32 gLengthAccelPerCall[2];
extern const TileBoundsRecord gGasagosoTopBounds;
extern const TileBoundsRecord gGasagosoSideBounds;
extern const ColliderParams gGasagosoColliderParams;
