#pragma once

#include "types.h"
#include "main/model_render.h"
#include "main/plane_vector.h"

BOOL LoadRopeNsbtx(void);

class Rope {
public:
    void Draw(Vector *translation);
    void InitTextureParams();
    void UpdateCurve();
    void ClampThicknesses();
    void UpdateThicknesses();
    s32 ComputeThickness(s32 denom, s32 numer);
    BOOL TryLocateRopeTexture();

    /* 00 */ TextureHolder mTexture;
    /* 08 */ s32 mTexImageParam;
    /* 0c */ s32 mTexPlttBase;
    /* 10 */ PlaneVector mControlPoints[4];
    /* 40 */ PlaneVector mCurvePoints[15];
    /* f4 */ s32 mThicknesses[15];
    /* 130 */ PlaneVector *mCurveEnd;
    /* 134 */ u8 mCurveKind;
};
