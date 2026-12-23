#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

extern const s32 gPartTextureOffsets[3];

BOOL LoadTextureById(u32 fileId);

void LoadWTutaNsbtx(void);

class CurveBand {
public:
    void InitDrawParams(u8 halfWidth, s32 textureHeight, u32 textureFlags, s32 primitiveType);
    s32 ComputeOffsetAndRoundedOr(PlaneVector *start, PlaneVector *end, PlaneVector *offsetOut);
    BOOL TryLocateTextureById(u32 fileId);
    void BuildPointsAndDraw(Vector *pos, PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                            BandPoint *bandPoints, s32 startDistance);
    BandPoint *RefreshBandPoints(PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths, BandPoint *bandPoints,
                                 s32 startDistance);
    void Draw(Vector *pos, BandPoint *point, BandPoint *bandPointsEnd);

    /* 00 */ TextureHolder mTexture;
    /* 08 */ s32 mPrimitiveType;
    /* 0c */ TextureParams mTextureParams;
    /* 14 */ s32 mTextureHeight;
    /* 18 */ s8 mHalfWidth;
    /* 19 */ u8 pad_19[3];
    /* 1c */ PlaneVector mCurvePoints[9];
    /* 88 */ s32 mCurveDistances[8];
};

// A curve band that holds its own band points and builds its control points from extended points.
class ExtendedCurveBand : public CurveBand {
public:
    void FlushAndDraw(Vector *pos, s32 pointCount);
    void ResetPointsAndParams(u8 halfWidth, s32 textureHeight);
    PlaneVector *RefreshExtendedPoints(s32 count);
    void RefreshExtendedLengths(s32 count);

    /* a8 */ BandPoint mBandPoints[25];
    /* 238 */ PlaneVector mControlPoints[4];
    /* 268 */ PlaneVector mExtendedPoints[5];
    /* 2a4 */ s32 mSegmentLengths[3];
    /* 2b0 */ s32 mLeadingExtendedLength;
    /* 2b4 */ s32 mExtendedLengths[3];
};

// ThreePartBandPoint.mPart: which of the three part textures (mFirstPartTextureParams, mSecondPartTextureParams,
// mThirdPartTextureParams) the point is drawn with.
#define THREE_PART_BAND_PART_FIRST 0

#define THREE_PART_BAND_PART_SECOND 1

#define THREE_PART_BAND_PART_THIRD 2
