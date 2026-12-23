#pragma once
#include "types.h"
#include "main/model_render.h"
#include "main/s16_point_xy.h"
#include "ov000/reactive_object.h"
#include "ov010/bumping_block.h"
#include "ov010/rotated_strip.h"
#include "ov054/surface_waves.h"

class SlotPlayer;

struct Ripple;

typedef struct WaveStrip {
    void Draw(Vector *position, u32 alpha, s32 textureScale);
    void AdvanceImage();
    void ResetImages(TextureHolder *textureHolder, u8 imageFrameCount);
    void CopyImageParams(TextureHolder *textureHolder);
    /* 000 */ s32 mColumnHeights[224];
    /* 380 */ TextureParams mTextureParams;
    /* 388 */ u32 mImageParams[8];
    /* 3a8 */ u32 *mCurrentImageParam;
    /* 3ac */ u8 mImageTimer;
    /* 3ad */ u8 mImageFrameCounts;
    /* 3ae */ u8 pad_3ae[2];
} WaveStrip;

typedef struct WaveParameters {
    /* 00 */ s32 mFirstAngleScale;
    /* 04 */ s32 mSecondAngleScale;
    /* 08 */ s16 mFirstAmplitude;
    /* 0a */ u16 mFirstAnglePerColumn;
    /* 0c */ s16 mSecondAmplitude;
    /* 0e */ u16 mSecondAnglePerColumn;
    /* 10 */ u16 mFirstAnglePerCall;
    /* 12 */ u16 mSecondAnglePerCall;
    /* 14 */ s16 mTextureScale;
    /* 16 */ u8 mImageFrameCounts;
    /* 17 */ u8 mRippleAnglePerCallIndex;
} WaveParameters;

typedef struct SurfaceWaves {
    void AddRipple(s32 posX, u32 amplitudeIndex);
    void Draw(Vector *position, s32 alpha);
    void UpdateColumnHeights(Vector *position, Vector *stripPosition);
    void Advance();
    void SetupRowOrHalt(TextureHolder *textureHolder, u32 rowIndex);
    void ClampColumnHeights();
    void AddSineWaves(s32 positionX);
    /* 000 */ Ripple mRipples[8];
    /* 8c0 */ WaveStrip mStrip;
    /* c70 */ const WaveParameters *mParameters;
    /* c74 */ s32 mHorizontalShift;
    /* c78 */ u16 mFirstAngle;
    /* c7a */ u16 mSecondAngle;
    /* c7c */ u8 mNextRipple;
    /* c7d */ u8 pad_c7d[3];
} SurfaceWaves;

extern SurfaceWaves gSurfaceWaves;
extern const WaveParameters gWaveParameters[3];
extern s32 gSurfaceAlpha;

class Collider;

class Block;

class RouletteBlock;

typedef BOOL (RouletteBlock::*RouletteBlockFn)();

class RouletteBlock : public BumpingBlock {
public:
    RouletteBlock() {}
    virtual ~RouletteBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    BOOL AdvanceCycleIcon();
    void CreateAtPosition();
    BOOL TryResolveContacts();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(RouletteBlockFn *newFuncEntry);

    /* 41c */ Bounds mBounds;
    /* 488 */ RouletteBlockFn *mCurrentFuncEntry;
    /* 48c */ Vector mBoundsScale;
    /* 49c */ Vector mPointValuePos;
    /* 4ac */ PlaneVector mIconScale;
    /* 4b8 */ u16 mIconRow;
    /* 4ba */ u16 mIconIndex;
    /* 4bc */ u16 mIconTimer;
    /* 4be */ u16 mImageIndex;
    /* 4c0 */ u8 mStrikeKind;
    /* 4c1 */ u8 mIsUsed;
    /* 4c2 */ u8 mContentFacing;
    /* 4c3 */ s8 mStrikerSlot;
    /* 4c4 */ s8 mCurrentFuncStep;
    /* 4c5 */ u8 pad_4c5[3];
};

class RotatingBlock;

typedef BOOL (RotatingBlock::*RotatingBlockFn)();

class RotatingBlock : public BumpingBlock {
public:
    RotatingBlock() {}
    virtual ~RotatingBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    BOOL AdvanceRotating();
    BOOL ResolveContacts();
    void DamageSlotPlayer(SlotPlayer *slotPlayer);
    void CreateContent();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(RotatingBlockFn *newFuncEntry);

    /* 41c */ RotatingBlockFn *mCurrentFuncEntry;
    /* 420 */ Bounds mBounds;
    /* 48c */ Vector mBoundsScale;
    /* 49c */ PlaneVector mTilePos;
    /* 4a8 */ u32 mRotationAngle;
    /* 4ac */ s32 mContentIndex;
    /* 4b0 */ u16 mSequenceIndex;
    /* 4b2 */ u16 mLimitIndex;
    /* 4b4 */ u16 mIsReversed;
    /* 4b6 */ u16 mHoldTimer;
    /* 4b8 */ u16 mIsStopped;
    /* 4ba */ u16 mStrikeKind;
    /* 4bc */ s8 mStrikerSlot;
    /* 4bd */ s8 mCurrentFuncStep;
    /* 4be */ u8 pad_4be[2];
};

// Object of kind 0xfc: RotatingBlock::TryInitOnCreate sets mSequenceIndex to 0 for it and to 1 for other kinds.
class RotatingBlockKind252 : public RotatingBlock {
public:
    RotatingBlockKind252() {}
    virtual ~RotatingBlockKind252() {}
};

// Object of kind 0xfd: RotatingBlock::TryInitOnCreate sets mSequenceIndex to 1, as for kind 0xfb.
class RotatingBlockKind253 : public RotatingBlock {
public:
    RotatingBlockKind253() {}
    virtual ~RotatingBlockKind253() {}
};

class FlagToggleBlock;

typedef BOOL (FlagToggleBlock::*FlagToggleBlockFn)();

class FlagToggleBlock : public BumpingBlock {
public:
    FlagToggleBlock() {}
    virtual ~FlagToggleBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    void ToggleFlag();
    BOOL AdvanceTrackFlag();
    BOOL TryStartBump();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(FlagToggleBlockFn *newFuncEntry);

    /* 41c */ Bounds mBounds;
    /* 488 */ FlagToggleBlockFn *mCurrentFuncEntry;
    /* 48c */ u64 mFlagMask;
    /* 494 */ Vector mBoundsScale;
    /* 4a4 */ u16 mFlagIndex;
    /* 4a6 */ u16 mIsFlagSet;
    /* 4a8 */ u16 mSequenceIndex;
    /* 4aa */ u8 mUnk_4aa;
    /* 4ab */ s8 mCurrentFuncStep;
};

class Collider;

struct AnimationHolderPadded {
    /* 00 */ AnimationHolderBase mHolder;
    /* 18 */ u8 pad_18[8];
};

class FlyingRandomBlock;

typedef BOOL (FlyingRandomBlock::*FlyingRandomBlockCurrentFn)(s32);

typedef BOOL (FlyingRandomBlock::*FlyingRandomBlockEndTestFn)();

class FlyingRandomBlock : public ReactiveObject {
public:
    FlyingRandomBlock() {}
    virtual ~FlyingRandomBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    BOOL IsFarFromPlayer();
    BOOL IsFarFromSlotObject();
    BOOL IsFarFromPlayerOrMovingAway();
    BOOL IsReadyToEnd();
    BOOL TryStartStrike(s32 strikeCode);
    BOOL TryCreateContent(s32 strikeCode);
    s32 FindWallSide();
    BOOL AdvanceWavePosition();
    BOOL AdvanceUsedBlock(s32 funcArg);
    void SetupBounds();
    void RefreshContentIndex();
    BOOL AdvanceBumpUp(s32 funcArg);
    BOOL AdvanceFlying(s32 funcArg);
    void AdvanceCurrentFunc(s32 funcArg);
    void SetCurrentFunc(FlyingRandomBlockCurrentFn newFunc, s32 funcArg);
    static FlyingRandomBlockEndTestFn IsFarFromSlotObjectFunc();
    static FlyingRandomBlockCurrentFn AdvanceBumpUpFunc();

    /* 3f4 */ ModelRenderAnimation mPataBlockNsbmdAndNsbca;
    /* 49c */ ModelRender mIHatenaPataNsbmd;
    /* 52c */ ModelRender mIHatenaBlockNsbmd;
    /* 5bc */ AnimationHolderPadded mPataBlockNsbtp;
    /* 5dc */ AnimationHolderPadded mUnk_5dc;
    /* 5fc */ FlyingRandomBlockEndTestFn mEndTestFunc;
    /* 604 */ u8 mUnk_604;
    /* 605 */ s8 mRemovesBoundsOnPause;
    /* 606 */ u8 mUnk_606;
    /* 607 */ u8 pad_607[9];
    /* 610 */ FlyingRandomBlockCurrentFn mCurrentFunc;
    /* 618 */ s8 mCurrentFuncStep;
    /* 619 */ u8 pad_619[3];
    /* 61c */ s32 mSavedVelocityX;
    /* 620 */ Vector mPosBeforeWave;
    /* 630 */ PlaneVector mTilePos;
    /* 63c */ s32 mWaveAngle;
    /* 640 */ s32 mWaveAnglePerCall;
    /* 644 */ s8 mContentIndex;
    /* 645 */ u8 pad_645;
    /* 646 */ s8 mStrikerSlot;
    /* 647 */ s8 mCallbackTimer;
    /* 648 */ s8 mIsDestroyed;
    /* 649 */ s8 mIsInFlaggedTileOrBelowLimit;
    /* 64a */ u8 pad_64a[2];
    /* 64c */ s32 mChildId;
    /* 650 */ s32 mHoldTimer;
    /* 654 */ TileContact mTileContact;
    /* 70c */ Bounds mBounds;
};

class EfWater : public WorldObject {
public:
    EfWater();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual ~EfWater();

    /* 120 */ ModelRenderAnimation mEfWaterNsbmdAndNsbca;
    /* 1c8 */ AnimationHolderPadded mEfWaterNsbma;
};

class ValueGauge;

typedef BOOL (ValueGauge::*ValueGaugeEnterFn)();

typedef void (ValueGauge::*ValueGaugeCreateFn)(Vector *iconPosition, s32 iconIndex);

typedef void (ValueGauge::*ValueGaugeVoidNoArgFn)();

typedef struct GaugeStateEntry {
    /* 00 */ ValueGaugeEnterFn mEnterFunc;
    /* 08 */ ValueGaugeVoidNoArgFn mStateFunc;
} GaugeStateEntry;

#define VALUE_GAUGE_STATE_SLIDE_IN_COLOR_TIMER 0

#define VALUE_GAUGE_STATE_SLIDE_IN 1

#define VALUE_GAUGE_STATE_RISE_TO_SLOT_VALUE 2

#define VALUE_GAUGE_STATE_SLIDE_OUT 3

#define VALUE_GAUGE_STATE_BLINK_ANCHOR 4

#define VALUE_GAUGE_LAUNCH_STATE_FOLLOW_ANCHOR 0

#define VALUE_GAUGE_LAUNCH_STATE_LAUNCH_ICONS 1

class ValueGauge : public EndOnFailedCreateProcess {
public:
    static void *operator new(unsigned long size) {
        return Process::operator new(size);
    }
    static void operator delete(void *memory) {
        Process::operator delete(memory);
    }
    ValueGauge();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual ~ValueGauge();
    void AdvanceLaunchIcons();
    void CreateContentWithVelocityAtIcon(Vector *iconPosition, s32 iconIndex);
    void CreateContentAtIcon(Vector *iconPosition, s32 iconIndex);
    void FillLaunchVelocity(Vector *outVelocity, Vector *iconPosition, s32 iconIndex);
    void AdvanceFollowAnchorOffset();
    void AdvanceBlinkAnchor();
    BOOL EnterBlinkAnchorState();
    void AdvanceSlideOut();
    void AdvanceRiseToSlotValue();
    void AdvanceSlideIn();
    BOOL EnterSlideInState();
    void AdvanceSlideInOnColorTimer();
    BOOL EnterHiddenState();
    void EnterLaunchStateByIndex(s32 launchStateIndex);
    void EnterStateByIndex(s32 stateIndex);
    BOOL TryMarkFullIcons();
    void RefreshCellTiles();
    void ResetCellTiles();
    static ValueGaugeEnterFn EnterBlinkAnchorStateFunc();
    static ValueGaugeVoidNoArgFn AdvanceSlideOutFunc();
    static ValueGaugeVoidNoArgFn AdvanceRiseToSlotValueFunc();
    static ValueGaugeEnterFn EnterSlideInStateFunc();
    static ValueGaugeCreateFn CreateContentAtIconFunc();
    static ValueGaugeVoidNoArgFn AdvanceLaunchIconsFunc();

    /* 5c */ s16 mAnchorPosX;
    /* 5e */ s16 mAnchorPosY;
    /* 60 */ s16 mFillPosX;
    /* 62 */ s16 mFillPosY;
    /* 64 */ S16PointXY mIconPositions[5];
    /* 78 */ s16 mAnchorOffsetY;
    /* 7a */ s16 mIconOffsetY;
    /* 7c */ u8 mAnchorVisible;
    /* 7d */ u8 pad_7d[0x1];
    /* 7e */ u16 mIconMask;
    /* 80 */ s16 mTimer;
    /* 82 */ s16 mDisplayedValue;
    /* 84 */ s16 mDrawnValue;
    /* 86 */ u8 mUnk_86;
    /* 87 */ u8 mUnk_87;
    /* 88 */ s8 mLaunchedIcon;
    /* 89 */ u8 pad_89[0x3];
    /* 8c */ ValueGaugeVoidNoArgFn mStateFunc;
    /* 94 */ ValueGaugeVoidNoArgFn mLaunchStateFunc;
    /* 9c */ ValueGaugeCreateFn mCreateFunc;
};

#define ROPE_CURVE_KIND_MIDPOINT_ENDS 2

#define ROPE_CURVE_KIND_ALL_POINTS 3

extern ValueGauge *gValueGauge;
extern ValueGaugeVoidNoArgFn gGaugeLaunchStateFuncs[2];
extern GaugeStateEntry gGaugeStateFuncs[5];
extern OamSourceEntry *gGaugeCellEntriesPtr;
extern OamSourceEntry *gGaugeAnchorEntriesPtr;
extern OamSourceEntry *gGaugeIconEntriesPtr;
extern OamSourceEntry *gCellTileEntries[];

class ThreePartBandPoint {
public:
    ThreePartBandPoint();
    ~ThreePartBandPoint();

    /* 00 */ PlaneVector mPos;
    /* 0c */ s32 mDistance;
    /* 10 */ u8 mPart;
    /* 11 */ u8 pad_11[3];
};

class ThreePartCurveBand {
public:
    void BuildPointsAndDraw(Vector *pos, PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                            ThreePartBandPoint *bandPoints, s32 totalLength);
    ThreePartBandPoint *AssignParts(ThreePartBandPoint *point, ThreePartBandPoint *bandEnd, s32 totalLength);
    void InsertGapAt(ThreePartBandPoint *first, ThreePartBandPoint *end);
    ThreePartBandPoint *RefreshBandPoints(PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                                          ThreePartBandPoint *bandPoints);
    ThreePartBandPoint *AddPointIfApart(ThreePartBandPoint *next, PlaneVector *pos, ThreePartBandPoint **lastAdded,
                                        s32 distance);
    s32 GetRoundedOffsetOr(PlaneVector *start, PlaneVector *end);
    void FlushAndDraw(Vector *pos, s32 totalLength, s32 pointCount);
    void ResetPointsAndParams();
    PlaneVector *RefreshExtendedPoints(s32 count);
    void RefreshExtendedLengths(s32 count);
    void Draw(Vector *pos, ThreePartBandPoint *point, ThreePartBandPoint *bandPointsEnd);
    void InitPartTextureParams();
    BOOL TryLocateWTutaTexture();

    /* 00 */ TextureHolder mTexture;
    /* 08 */ TextureParams mFirstPartTextureParams;
    /* 10 */ TextureParams mSecondPartTextureParams;
    /* 18 */ TextureParams mThirdPartTextureParams;
    /* 20 */ PlaneVector mCurvePoints[9];
    /* 8c */ s32 mCurveDistances[8];
    /* ac */ ThreePartBandPoint mBandPoints[27];
    /* 2c8 */ PlaneVector mControlPoints[4];
    /* 2f8 */ PlaneVector mExtendedPoints[5];
    /* 334 */ s32 mSegmentLengths[3];
    /* 340 */ s32 mLeadingExtendedLength;
    /* 344 */ s32 mExtendedLengths[3];
};
