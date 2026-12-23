#pragma once

#include "types.h"

struct NNSG3dRS;
class Process;
class PlaneVector;
class Vector;

#pragma once

struct ProcessKindRecord;

void ApplyNodeAngles(NNSG3dRS *nodeCallbackState);
BOOL LoadWTurntableNsbmd(void);
Process *CreateWTurntable(void);
void DrawVertexStrip(u16 *bottomCoord, Vector *pos, PlaneVector *controlPoints, PlaneVector *controlPointsEnd,
                     PlaneVector *curvePoints);
void SetVertexCoord(u16 *outCoord, s32 value);

Process *CreateDippingSurface(void);

extern ProcessKindRecord gWTurntableRecord;
