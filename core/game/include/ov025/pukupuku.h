#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct TileBoundsRecord;

class Process;

struct ProcessKindRecord;

Process *CreateCoinTrailPukupuku(void);

Process *CreatePukupuku(void);

extern ProcessKindRecord gPukupukuRecord;
extern ProcessKindRecord gCoinTrailPukupukuRecord;

class Collider;

class Pukupuku;

typedef BOOL (Pukupuku::*PukupukuFn)();

class Pukupuku : public AnimatedModelObject {
public:
    Pukupuku() {}
    virtual ~Pukupuku() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToStomp();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void NotifyBeforeDraw();
    void RequestEndTrailCoins();
    void AdvanceTrailCoinsAndMarkDefeated();
    BOOL AdvanceAccelerateAndBob();
    BOOL AdvanceUntilSlotObjectNear();
    BOOL AdvanceHop();
    BOOL AdvanceCrawl();
    BOOL AdvanceChaseSlotObject();
    BOOL AdvanceBobAndRotateToVelocity();
    void SetupSpin();
    BOOL AdvanceRotateToFacing();
    void SetFrameSpeedByUzuContact();
    void StartDropTrailCoins();
    BOOL TryClampPosY();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(PukupukuFn *newFuncEntry);

    /* 4bc */ s32 mTrailCoinIds[5];
    /* 4d0 */ PukupukuFn *mCurrentFuncEntry;
    /* 4d4 */ Vector mUnk_4d4;
    /* 4e4 */ s32 mInitialY;
    /* 4e8 */ s32 mCrawlSpeed;
    /* 4ec */ s32 mPosXHistory[256];
    /* 8ec */ s32 mPosYHistory[256];
    /* cec */ s32 mUnk_cec[5];
    /* d00 */ s32 mUnk_d00[5];
    /* d14 */ u32 mVariant;
    /* d18 */ s32 mSurfaceOffsetIndex;
    /* d1c */ s32 mCrawlSideIndex;
    /* d20 */ s32 mBobKind;
    /* d24 */ s32 mUnk_d24;
    /* d28 */ u32 mSpinAngle;
    /* d2c */ u16 mHistoryIndex;
    /* d2e */ u16 mCoinHistoryOffsets[5];
    /* d38 */ u16 mIsRotatingToFacing;
    /* d3a */ u16 mUnk_d3a;
    /* d3c */ u16 mTexPlttIndex;
    /* d3e */ u16 mHasUzuContact;
    /* d40 */ u16 mIsSpinning;
    /* d42 */ u8 mRotationQuadrant;
    /* d43 */ u8 mHasCoinTrail;
    /* d44 */ u8 mUnk_d44[5];
    /* d49 */ s8 mCurrentFuncStep;
    /* d4a */ u8 mCoinsRemaining;
    /* d4b */ u8 mChaseStep;
    /* d4c */ u8 mBobTableIndex;
    /* d4d */ u8 mChaseDelayTimer;
    /* d4e */ u8 mHasResetDefeatFlight;
    /* d4f */ u8 pad_d4f;
};

// CoinTrailPukupuku: the Pukupuku of kind 0x1e; its variant is 4 or 5, so it makes five coins and moves them.
class CoinTrailPukupuku : public Pukupuku {
public:
    CoinTrailPukupuku() {}
    virtual ~CoinTrailPukupuku() {}
};

BOOL LoadPukupukuFilesAndTexPlttBase(void);

extern const u8 gPukupukuCrawlSides[];
extern const s16 gPukupukuAngleYByFacing[];
extern const u16 gPukupukuTexPlttOffsets[];
extern const s16 gPukupukuRotateYawPerCallByFacing[];
extern const s32 gPukupukuBobStepY[];
extern const s32 gPukupukuBobNonzeroVelocityXByFacing[];
extern const s32 gPukupukuBobKindZeroStepY[];
extern const s32 gPukupukuChaseRangeXByFacing[];
extern const s32 gPukupukuBobLimitY[];
extern const s32 gPukupukuHopCreateVelocityXByFacing[];
extern const s32 gPukupukuTargetVelocityXByFacing[];
extern const s32 gPukupukuBobKindNonzeroStepY[];
extern const s32 gPukupukuVelocityXByFacing[];
extern const s32 gPukupukuBobKindNonzeroEndY[];
extern const s32 gPukupukuBobKindZeroEndY[];
extern const u16 gPukupukuCoinHistoryOffsets[];
extern const s32 gPukupukuSurfaceHeightOffsets[];
extern const s32 gPukupukuCrawlStartOffsetY[];
extern const TileBoundsRecord gPukupukuCrawlTileBounds;
extern const s32 gPukupukuCrawlStartOffsetX[];
extern const ColliderParams gPukupukuColliderParams[];
extern u16 gPukupukuTexPlttBase;
extern PukupukuFn gPukupukuHopFuncEntry;
extern PukupukuFn gPukupukuUntilNearFuncEntry;
extern PukupukuFn gPukupukuChaseFuncEntry;
extern PukupukuFn gPukupukuCrawlFuncEntry;
extern PukupukuFn gPukupukuBobFuncEntry;
extern PukupukuFn gPukupukuAccelerateFuncEntry;
