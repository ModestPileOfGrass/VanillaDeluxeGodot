#pragma once

#include "types.h"
#include "ov054/common.h"
#include "ov107/pendulum_chain.h"

struct ProcessKindRecord;

class Process;

BOOL LoadWTutaFile(void);

Process *CreateWTuta(void);

extern ProcessKindRecord gWTutaRecord;

class Vector;

class PlaneVector;

// WTuta: tuta is the Japanese word for ivy (file /enemy/W_tuta.nsbtx).
class WTuta : public PendulumChain {
public:
    virtual ~WTuta() {}
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual void ResetPointsAndLengths();
    virtual void SetPointOffset(PlaneVector *planeVector, s32 pointIndex);
    virtual void SetSegmentLength(s32 length, s32 segmentIndex);
    virtual void DrawThroughPoints(Vector *pos, s32 pointCount);

    /* 784 */ ThreePartCurveBand mWTutaDrawer;
};
