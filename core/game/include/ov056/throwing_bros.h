#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

struct NNSG3dRS;

// NNSG3dRS.mC[1] value for which AllKindsWriteNodeRotationY writes the overridden node angle.
#define THROWING_BROS_ANGLE_OVERRIDE_NODE 2

class Process;

void AllKindsWriteNodeRotationY(NNSG3dRS *renderState);

BOOL AllKindsLoadFilesAndTexPlttBase(void);

Process *CreateBoomerangBros(void);

Process *CreateFireBros(void);

Process *CreateThrowingBros(void);

extern ProcessKindRecord gThrowingBrosRecord;
extern ProcessKindRecord gFireBrosRecord;
extern ProcessKindRecord gBoomerangBrosRecord;

class Collider;

class ThrowingBros;

typedef BOOL (ThrowingBros::*ThrowingBrosFn)();

class ThrowingBros : public AnimatedModelObject {
public:
    ThrowingBros() {}
    virtual ~ThrowingBros() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToStomp();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    virtual void NotifyBeforeDraw();
    virtual void RefreshNodePositionsAfterDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderHandler);
    void SetRenderObjectUser(void *user);
    BOOL AdvanceMoveAndThrowBoomerangs();
    void UpdateMoveAndAddPendingThrow(s32 horizontalVelocity);
    void UpdateHaltSideways();
    BOOL AdvanceJumpAndThrowKindThree();
    BOOL AdvanceJumpAndThrowHammers();
    void AdvanceRotationToFacing();
    void AdvanceNodeAngle();
    s32 FindPendingThrow();
    s32 TakeDueThrow();
    void UpdateThrowTimers();
    void AddPendingThrow(s32 delay);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(ThrowingBrosFn *newFuncEntry);

    /* 4bc */ ModelRender mProjectileModel;
    /* 54c */ ThrowingBrosFn *mCurrentFuncEntry;
    /* 550 */ Vector mThrowNodePos;
    /* 560 */ Vector mProjectilePos;
    /* 570 */ Rotation mProjectileRotation;
    /* 57c */ s32 mNodeAngleAccumulated;
    /* 580 */ s16 mNodeAngle;
    /* 582 */ u16 mBackAndForthFrames;
    /* 584 */ u16 mRiseTimer;
    /* 586 */ u16 mJumpTimer;
    /* 588 */ u16 mActionFrames;
    /* 58a */ u16 mThrowHoldTimer;
    /* 58c */ u16 mPaletteIndex;
    /* 58e */ u16 mBroKind;
    /* 590 */ u16 mCycleIndex;
    /* 592 */ u16 mIsPeriodicJumping;
    /* 594 */ u16 mThrowTimers[3];
    /* 59a */ u16 mUnk_59a[3];
    /* 5a0 */ u16 mIsRotatingToFacing;
    /* 5a2 */ u16 mIsNodeAngleOverridden;
    /* 5a4 */ u16 mNodeAngleStep;
    /* 5a6 */ u16 mThrowStep;
    /* 5a8 */ u16 mThrowsRemaining;
    /* 5aa */ u8 mHandlerFrames;
    /* 5ab */ s8 mCurrentFuncStep;
};

class FireBros : public ThrowingBros {
public:
    FireBros() {}
    virtual ~FireBros() {}
};

class BoomerangBros : public ThrowingBros {
public:
    BoomerangBros() {}
    virtual ~BoomerangBros() {}
};

extern u16 gAllKindsPaletteBase;
extern const s16 gProjectileAngleZByFacing[2];
extern const u16 gRiseTimerByIndex[2];
extern const s16 gProjectileAngleYByFacing[2];
extern const u16 gPaletteOffsetByIndex[4];
extern const s32 gProjectileOffsetXByFacing[2];
extern const s32 gProjectileOffsetZByFacing[2];
extern const s32 gJumpVelocityByIndex[2];
extern const TileBoundsRecord gAllKindsTopBounds;
extern const TileBoundsRecord gAllKindsSideBounds;
extern const ColliderParams gAllKindsColliderParams;
extern ThrowingBrosFn gJumpAndThrowHammersFuncEntry;
extern ThrowingBrosFn gMoveAndThrowBoomerangsFuncEntry;
extern ThrowingBrosFn gJumpAndThrowKindThreeFuncEntry;
