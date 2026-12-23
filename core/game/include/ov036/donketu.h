#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Donketu;

typedef BOOL (Donketu::*DonketuFn)();

class Collider;

class Donketu : public AnimatedModelObject {
public:
    static DonketuFn AdvanceUntilFirstTimerEndsFunc();
    Donketu() {}
    virtual ~Donketu() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToMovingPlayer();
    virtual void ReactToRecordedContact();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceRemoveColliderRotateXThenEnd();
    BOOL AdvanceTimerThenEnterByPlayer();
    BOOL AdvanceSlideUntilVelocityZero();
    BOOL AdvanceFlipFacingAndSetColliderBox();
    BOOL AdvanceApproachZeroVelocityX();
    BOOL AdvanceAccelerateInFacing();
    BOOL AdvanceJumpUntilGround();
    BOOL AdvanceFlipFacingAndRotateYaw();
    BOOL AdvanceMoveUntilEdgeOrWall();
    BOOL AdvanceUntilFirstTimerEnds();
    BOOL IsNearestInRangeWithTopContact();
    BOOL RequestEndIfOutsideEndBounds();
    void NopDonketu();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(DonketuFn *newFuncEntry);

    /* 4bc */ s32 mColliderOffsetHorizontal;
    /* 4c0 */ s32 mColliderOffsetVertical;
    /* 4c4 */ s32 mColliderSizeHorizontal;
    /* 4c8 */ s32 mColliderSizeVertical;
    /* 4cc */ DonketuFn *mCurrentFuncEntry;
    /* 4d0 */ DonketuFn *mSavedFuncEntry;
    /* 4d4 */ s32 mAnimationSpeed;
    /* 4d8 */ s32 mInitialY;
    /* 4dc */ s32 mNearDistanceX;
    /* 4e0 */ s32 mLandVelocityX;
    /* 4e4 */ s32 mLandSpeedPerCall;
    /* 4e8 */ s32 mSlideSpeedPerCall;
    /* 4ec */ u16 mContactKind;
    /* 4ee */ u16 mIsBlocked;
    /* 4f0 */ u16 mFlipDelayTimer;
    /* 4f2 */ u16 mStopDelayTimer;
    /* 4f4 */ u16 mHoldTimer;
    /* 4f6 */ u16 mTimer;
    /* 4f8 */ u8 mSavedSurfaceFlag;
    /* 4f9 */ u8 mJumpSurfaceFlag;
    /* 4fa */ s8 mCurrentFuncStep;
    /* 4fb */ u8 pad_4fb;
};

extern const s32 gDonketuAccelTargetXByFacing[2];

extern const s32 gDonketuMoveVelocityXByFacing[2];

extern const s32 gDonketuSpeedPerCallBySurfaceFlag[2];

extern const TileBoundsRecord gDonketuTopBounds;

extern const TileBoundsRecord gDonketuSideBounds;

extern const ColliderParams gDonketuColliderParams;

extern DonketuFn gDonketuInitialFuncEntry;

extern DonketuFn gDonketuDefaultFuncEntry;

extern DonketuFn gUnreadRemoveColliderRotateXThenEnd;

extern DonketuFn gDonketuTimerThenEnterFuncEntry;

extern DonketuFn gDonketuSlideUntilZeroFuncEntry;

extern DonketuFn gDonketuFlipFacingAndBoxFuncEntry;

extern DonketuFn gDonketuApproachZeroVelocityXFuncEntry;

extern DonketuFn gDonketuAccelerateInFacingFuncEntry;

extern DonketuFn gDonketuJumpUntilGroundFuncEntry;

extern DonketuFn gDonketuHandler;

extern ProcessKindRecord gDonketuRecord;

class Process;

BOOL LoadDonketuFiles();

Process *CreateDonketu();
