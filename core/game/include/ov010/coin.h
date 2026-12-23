#pragma once

#include "types.h"
#include "ov010/scrolling_quad_grid.h"

struct ProcessKindRecord;

extern ProcessKindRecord gCoinRecord;

class ReactiveObject;

class PlaneVector;

class Vector;

class Coin;

struct TileBoundsRecord;

class Process;

class Coin : public ReactiveObject {
public:
    static void TakeOnUndersideContact(Coin *self, ReactiveObject *other);
    Coin() {}
    virtual ~Coin() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual void AdvanceVisualsAfterMove();
    virtual s32 Release();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void RequestEndOnEvent(SlotPlayer *taker);
    void SetCreatorId(s32 creatorId);
    void StartDropFall(s32 facing, u8 unusedIndex);
    void DrawExtraEntry();
    BOOL SetCurrentFunc(CoinFn *newFuncEntry);
    void InitPulseAndExtraScale();
    BOOL AdvanceFallToFacingSide();
    BOOL AdvanceCollectedThenAddCoin();
    BOOL AdvanceMoveThenFall();
    BOOL AdvanceUntilCreatorGone();
    BOOL AdvanceAngledMoveWithTrail();
    BOOL AdvanceStraightMove();
    BOOL AdvanceDropFall();
    BOOL AdvanceScatterThenSlide();
    BOOL AdvanceScatter();
    BOOL AdvanceStationary();
    void AdvanceExtraScale();
    void AdvancePulseScale();
    void AdvanceDrawFrameAndFlicker();
    void AdvanceLifeTimerAndBlink();
    BOOL TryEndIfCollected();
    void AdvanceCurrentFuncOrDefault();

    /* 3f4 */ s32 mCreatorId;
    /* 3f8 */ Vector mTrailPos;
    /* 408 */ Vector mTilePos;
    /* 418 */ PlaneVector mPulseScale;
    /* 424 */ PlaneVector mExtraScale;
    /* 430 */ CoinFn *mCurrentFuncEntry;
    /* 434 */ Vector mUnk_434;
    /* 444 */ Bounds mBounds;
    /* 4b0 */ s32 mExtraScalePerCall;
    /* 4b4 */ u32 mScatterMask;
    /* 4b8 */ u32 mScatterSubtract;
    /* 4bc */ u32 mScatterThreshold;
    /* 4c0 */ s32 mKind;
    /* 4c4 */ s32 mDepthIndex;
    /* 4c8 */ u16 mMoveTimer;
    /* 4ca */ u16 mLifeTimer;
    /* 4cc */ u16 mBlinkTimer;
    /* 4ce */ u16 mHidden;
    /* 4d0 */ u16 mLandingCount;
    /* 4d2 */ u16 mEndDelayTimer;
    /* 4d4 */ u16 mCollisionTimer;
    /* 4d6 */ u16 mCollisionActive;
    /* 4d8 */ u8 mExtraScaleEnabled;
    /* 4d9 */ u8 mFlickerIndex;
    /* 4da */ u8 mTrailRemaining;
    /* 4db */ u8 mAngleIndex;
    /* 4dc */ u8 mSkipBlockBump;
    /* 4dd */ u8 mPulseGrowing;
    /* 4de */ u8 mExtraScaleState;
    /* 4df */ u8 mDrawPulsed;
    /* 4e0 */ u8 mDrawFrameIndex;
    /* 4e1 */ u8 mDrawFrameTimer;
    /* 4e2 */ u8 pad_4e2[0x4e3 - 0x4e2];
    /* 4e3 */ s8 mSlotIndex;
    /* 4e4 */ s8 mCurrentFuncStep;
};

extern CoinFn gDropFallFuncEntry;

extern const s32 gDropVelocityXByFacing[2];

extern const s32 gStraightVelocityXByFacing[2];

extern const s32 gSideVelocityXByFacing[2];

extern const s16 gMoveAngleByIndex[4];

extern const s32 gScatterMaskByLevel[3];

extern const s32 gScatterThresholdByLevel[3];

extern const TileBoundsRecord gCoinUndersideBounds;

extern const s32 gTrailOffsetYByCount[3];

extern const TileBoundsRecord gCoinTopBounds;

extern const TileBoundsRecord gCoinSideBounds;

extern const s32 gScatterSubtractByLevel[3];

extern const s32 gTrailOffsetXByCount[3];

extern const s32 gLandingVelocityY[4];

extern const s32 gSlideSpeedBySlope[5];

extern const s32 gContentVelocityY[5];

extern const s32 gContentVelocityX[5];

extern const s32 gScatterVelocityYByRandom[8];

struct BoundsRecord;

extern BoundsRecord gCoinBoundsRecord;

class RotatingPlatform;

typedef BOOL (RotatingPlatform::*RotatingPlatformFn)();

Process *CreateCoin(void);

extern CoinFn gMoveThenFallFuncEntry;

extern CoinFn gAngledMoveWithTrailFuncEntry;

extern CoinFn gUntilCreatorGoneFuncEntry;

extern CoinFn gStraightMoveFuncEntry;

extern CoinFn gCollectedThenAddCoinFuncEntry;

extern CoinFn gScatterThenSlideFuncEntry;

extern CoinFn gScatterFuncEntry;

extern CoinFn gStationaryFuncEntry;

extern CoinFn gFallToFacingSideFuncEntry;
