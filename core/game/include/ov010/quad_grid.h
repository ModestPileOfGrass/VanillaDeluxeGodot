#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/rotated_strip.h"

class QuadGrid;

struct TextureSource {
    /* 00 */ u32 mFileId;
    /* 04 */ u32 mTextureIndex;
    /* 08 */ u16 mPlttBaseOffset;
    /* 0a */ u8 pad_0a[2];
};

extern const TextureSource gTextureSourceTable[];
extern TextureParams gTextureParamTable[];

class PartQuadBar;
typedef void (PartQuadBar::*PartQuadBarFn)(Vector *, u16);

class PartQuadBar {
public:
    void SetupLengthAndParts(s32 length, u32 setIndex, u32 shapeBits, u32 firstPartKind, u32 lastPartKind,
                             u32 reversed);
    void SetupPartTextureParams(u32 setIndex, u32 singleBit, u32 horizontalBit, u32 firstPartKind, u32 lastPartKind);
    void DrawDoubleHorizontal(Vector *pos, u16 angle);
    void DrawDoubleVertical(Vector *pos, u16 angle);
    void DrawSingleHorizontal(Vector *pos, u16 angle);
    void DrawSingleVertical(Vector *pos, u16 angle);
    void DrawTexturedQuad(PlaneVector *pos, TextureParams *textureParams, s32 centerWidth, s32 centerHeight,
                          PlaneVector *textureOffset);

    /* 000 */ TextureParams mTextureParams[0x38];
    /* 1c0 */ TextureParams *mPartTextureParams[6];
    /* 1d8 */ TextureParams **mPartTextureParamsEnd;
    /* 1dc */ PartQuadBarFn mDrawFunc;
    /* 1e4 */ s32 mLength;
    /* 1e8 */ u8 mShapeBits;
    /* 1e9 */ u8 mFirstPartKind;
    /* 1ea */ u8 mLastPartKind;
    /* 1eb */ u8 mReversed;
};

class TiledPartQuadBar;
typedef BOOL (TiledPartQuadBar::*TiledPartQuadBarFn)(s32);

#define TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X 0
#define TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_X 1
#define TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_Y 2
#define TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_Y 3

class TiledPartQuadBar : public ReactiveObject {
public:
    virtual ~TiledPartQuadBar() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void RequestEndOnEvent(SlotPlayer *other);
    BOOL AdvanceMoveAndShorten(s32 handlerArg);
    BOOL AdvanceEndTimerAlternateOffset(s32 handlerArg);
    BOOL AdvanceRotateAndAccelerate(s32 handlerArg);
    BOOL SetCurrentFunc(TiledPartQuadBarFn newFunc, s32 funcArgument);

    /* 3f4 */ PartQuadBar mPartQuadBar;
    /* 5e0 */ Bounds mBounds;
    /* 64c */ Vector mInitialPos;
    /* 65c */ Vector mHomePos;
    /* 66c */ s32 mDrawOffsetX;
    /* 670 */ s32 mOffsetTileCount;
    /* 674 */ TiledPartQuadBarFn mCurrentFunc;
    /* 67c */ s16 mCurrentFuncStep;
    /* 67e */ u8 pad_67e[2];
    /* 680 */ s32 mLengthInTiles;
    /* 684 */ s32 mSplitTileCount;
    /* 688 */ u32 mSetIndex;
    /* 68c */ s32 mKind;
    /* 690 */ s32 mDirection;
    /* 694 */ u32 mSlotIndex;
    /* 698 */ u32 mHalfTileBit;
    /* 69c */ s32 mShortenAmount;
    /* 6a0 */ s32 mEndTimer;
    /* 6a4 */ Vector mAcceleration;
    /* 6b4 */ u8 pad_6b4[4];
};

void DrawQuadGrid(TextureParams **cells, Vector *pos, Vector *viewCenterOffset, u32 alpha, u16 rotationAngle);
void FillQuadGridWithEntry(QuadGrid *owner, s32 entryHandle);
void InitTextureParamTable(QuadGrid *owner);
s32 ComputeWeightedSum(s32 firstValue, s32 middleValue, s32 lastValue, s64 firstWeight, s64 middleWeight,
                       s64 lastWeight);
s64 GetCurveWeightLast(s32 curveParam);
s64 GetCurveWeightMiddle(s32 curveParam);
s64 GetCurveWeightFirst(s32 curveParam);
s32 ComputeAngleFromSineRatio(s32 numerator, s32 denominator);

void ResetTextureMatrix(void);
void SetDifAmbAndSpeEmi(void);
