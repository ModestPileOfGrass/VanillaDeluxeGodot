#pragma once

#include "types.h"
#include "ov010/rotated_strip.h"
#include "main/model_render.h"

class PlaneVector;

class Process;

void LoadIYukiYukaNsbtx(void);

BOOL LoadIYukiYukaNsbtxWrapper(void);

Process *CreateSinkingSurface(void);

class SurfaceDrawer : public TextureHolder {
public:
    void DrawSurface(Vector *position, PlaneVector *drawPoints, PlaneVector *drawPointsEnd, PlaneVector *curvePoints);
    void InitTextureParams();
    void DrawRightCap(s32 endPosition, s32 endHeight);
    void DrawLeftCap(s32 endPosition, s32 endHeight);
    void DrawStripAlongCurve(PlaneVector *pointPtr, PlaneVector *pointsEnd);
    BOOL TryLocateIYukiYukaTexture();

    /* 08 */ TextureParams mStripParams;
    /* 10 */ TextureParams mLeftCapParams;
    /* 18 */ TextureParams mRightCapParams;
};
