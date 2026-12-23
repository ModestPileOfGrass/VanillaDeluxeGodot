#pragma once

#include "types.h"
#include "ov010/segment_chain.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

class ReactiveObject;

struct ChainSegment;

class PlaneVector;

class Vector;

class Process;

struct TextureParams;

struct QuadPoint {
    /* 00 */ u16 mX;
    /* 02 */ u16 mY;
};

struct ChainParams {
    /* 00 */ u16 mLaunchSpeed;
    /* 02 */ u16 mTargetAngle;
    /* 04 */ s16 mFacingAngle;
    /* 06 */ u8 mVerticalHoldFrameCount;
    /* 07 */ u8 pad_07;
};

class SegmentChain;

typedef BOOL (SegmentChain::*SegmentChainFn)(s32);

class SegmentChain : public ReactiveObject {
public:
    SegmentChain() {}
    virtual ~SegmentChain();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateSegmentsAndOffsets();
    void UpdateTiltAngle();
    BOOL AdvanceAngleToTarget();
    BOOL TryFindCarried();
    void SetParamsFromLowBits();
    BOOL AdvanceAngleToUpright(s32 funcArgument);
    BOOL AdvanceSquashShrink(s32 funcArgument);
    BOOL AdvanceSquashGrowth(s32 funcArgument);
    BOOL AdvanceUntilZoomMatchesMinCalls(s32 funcArgument);
    BOOL AdvanceCarryToTargetAngle(s32 funcArgument);
    BOOL AdvanceCarryUntilTimer(s32 funcArgument);
    BOOL AdvanceUntilCarriedBitSet(s32 funcArgument);
    BOOL AdvanceUntilCarriedFound(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(SegmentChainFn newFunc, s32 funcArgument);

    /* 3f4 */ Vector mCarryOffset;
    /* 404 */ PlaneVector mTipOffset;
    /* 410 */ SlotPlayer *mCarried;
    /* 414 */ s32 mSquashAmount;
    /* 418 */ Bounds mBounds;
    /* 484 */ TextureParams mTextureParams[6];
    /* 4b4 */ ChainSegment mSegments[5];
    /* 4dc */ u16 mTargetAngle;
    /* 4de */ s16 mTiltAngle;
    /* 4e0 */ s16 mAngle;
    /* 4e2 */ u8 mCarriedSlot;
    /* 4e3 */ u8 pad_4e3;
    /* 4e4 */ const ChainParams *mParams;
    /* 4e8 */ SegmentChainFn mCurrentFunc;
    /* 4f0 */ s8 mCurrentFuncStep;
    /* 4f1 */ u8 mTimer;
    /* 4f2 */ u8 pad_4f2[2];
};

class CarryingSegmentChain : public SegmentChain {
public:
    virtual ~CarryingSegmentChain() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
};

struct ProcessKindRecord;

extern ProcessKindRecord gCarryingSegmentChainRecord;

struct NinePartQuad {
    void DrawLeftMargin();
    void DrawRightMargin();
    void DrawBottomMargin();
    void DrawTopMargin();
    void DrawCenter();
    void DrawVerticalEdges();
    void DrawHorizontalEdges();
    void DrawCorners();
    void DrawTexturedQuad(TextureParams *textureParams, s32 startV, s32 endV, s32 uExtent, s16 upperY, s16 lowerY,
                          s16 leftX, s16 rightX);
    void RefreshVertexCoords(s32 centerWidth, s32 centerHeight);
    void RefreshExtents(s32 centerWidth, s32 centerHeight);
    void SetupTextureParams();
    void SetupSize(s32 centerWidth, s32 centerHeight, s32 marginBits);
    BOOL TryLocateAllTextures();
    /* 00 */ TextureHolder mTextureParts[5];
    /* 28 */ TextureParams mTextureParams[13];
    /* 90 */ s32 mMarginTopY;
    /* 94 */ s32 mOuterTopY;
    /* 98 */ s32 mCenterTopY;
    /* 9c */ s32 mCenterBottomY;
    /* a0 */ s32 mOuterBottomY;
    /* a4 */ s32 mMarginBottomY;
    /* a8 */ s16 mMarginLeftX;
    /* aa */ s16 mOuterLeftX;
    /* ac */ s16 mCenterLeftX;
    /* ae */ s16 mCenterRightX;
    /* b0 */ s16 mOuterRightX;
    /* b2 */ s16 mMarginRightX;
    /* b4 */ s32 mCenterWidthExtent;
    /* b8 */ s32 mCenterHeightExtent;
    /* bc */ s32 mOuterWidthExtent;
    /* c0 */ s32 mOuterHeightExtent;
    /* c4 */ u8 mCenterWidth;
    /* c5 */ u8 mCenterHeight;
    /* c6 */ u8 mMarginBits;
    /* c7 */ u8 pad_c7;
};

void DrawNinePartQuad(NinePartQuad *ninePartQuad, Vector *pos);

extern const ChainParams gChainParams[4];

Process *CreateCarryingSegmentChain(void);
