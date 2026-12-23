#pragma once

#include "types.h"
#include "ov042/killer.h"

struct ProcessKindRecord;

extern ProcessKindRecord gObjRotCannonRecord;

class SlotPlayer;

class Killer;

class ObjRotCannon;

typedef BOOL (ObjRotCannon::*ObjRotCannonFn)(s32);

class MagKiller : public Killer {
public:
    MagKiller() {}
    virtual ~MagKiller() {}
};

class ObjRotCannon : public ReactiveObject {
public:
    ObjRotCannon() {}
    virtual ~ObjRotCannon() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    BOOL SetCurrentFunc(ObjRotCannonFn newFunc, s32 segmentIndex);
    void AdvanceCurrentFunc(s32 segmentIndex);
    BOOL AdvanceFallWithSpin(s32 segmentIndex);
    BOOL AdvanceFlipFacingAndRotate(s32 segmentIndex);
    BOOL AdvanceCreateShotThenRotate(s32 segmentIndex);
    static BOOL LoadObjRotCannonFiles();

    /* 3f4 */ Bounds mBounds;
    /* 460 */ u8 mFollowerMask;
    /* 461 */ u8 mSegmentCount;
    /* 462 */ u8 mRotationDirectionMask;
    /* 463 */ u8 mHasPlayerContact;
    /* 464 */ u8 mBelowScreenMask;
    /* 465 */ u8 mSegmentMask;
    /* 466 */ u8 pad_466[2];
    /* 468 */ Vector mFallPositions[8];
    /* 4e8 */ Vector mFallVelocities[8];
    /* 568 */ ModelRender mModels[2];
    /* 688 */ ObjRotCannonFn mCurrentFuncs[8];
    /* 6c8 */ BoundsRecord mBoundsRecord;
    /* 6e4 */ s16 mPitchAngles[8];
    /* 6f4 */ s16 mYawAngles[8];
    /* 704 */ u8 mShotTimers[8];
    /* 70c */ u8 mRotateTimers[8];
    /* 714 */ s8 mCurrentFuncSteps[8];
};

void FlagSideContactAndFallOnGiant(ObjRotCannon *column, SlotPlayer *touchingObject);

void FlagContactAndFallOnGiant(ObjRotCannon *column, SlotPlayer *touchingObject);

extern const s16 gObjRotCannonYawByFacing[2];

extern const s32 gFallStartVelocityY[8];

extern const s32 gFallYawPerCall[8];

extern const s32 gFallPitchPerCall[8];

extern const s32 gFallStartVelocityX[8];

Process *CreateObjRotCannon();
