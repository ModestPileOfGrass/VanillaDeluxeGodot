#pragma once
#include "types.h"
#include "ov010/animated_model_object.h"

class Hojiro;

typedef BOOL (Hojiro::*GasagosoFn)();

class Collider;

class Hojiro : public AnimatedModelObject {
public:
    Hojiro() {}
    virtual ~Hojiro() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    void PlaceLeftOfViewByPlayerHeight();
    BOOL AdvanceStopThenAccelerate();
    BOOL AdvanceMoveBackAndForth();
    void ReduceAnimationSpeed(s32 speedReduction);
    BOOL AdvanceVelocityAndTryReverse();
    void UpdateCollidersFromAngleZ();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    void StartDefeatedFlight();
    void RemoveSecondColliderIfAny();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(GasagosoFn *newFuncEntry);

    /* 4bc */ Collider mSecondCollider;
    /* 56c */ s32 mColliderOffsetHorizontal;
    /* 570 */ s32 mColliderOffsetVertical;
    /* 574 */ s32 mColliderSizeHorizontal;
    /* 578 */ s32 mColliderSizeVertical;
    /* 57c */ s32 mSecondColliderOffsetHorizontal;
    /* 580 */ s32 mSecondColliderOffsetVertical;
    /* 584 */ s32 mSecondColliderSizeHorizontal;
    /* 588 */ s32 mSecondColliderSizeVertical;
    /* 58c */ GasagosoFn *mCurrentFuncEntry;
    /* 590 */ s32 mStartPosX;
    /* 594 */ s32 mCenterOffsetHorizontalFactor;
    /* 598 */ s32 mCenterOffsetVertical;
    /* 59c */ s32 mAnimationSpeed;
    /* 5a0 */ u32 mTiltAngleZ;
    /* 5a4 */ s32 mKind;
    /* 5a8 */ s32 mSizeKind;
    /* 5ac */ s32 mMoveKind;
    /* 5b0 */ u16 mIsAngleZDecreasing;
    /* 5b2 */ u16 mUnk_5b2;
    /* 5b4 */ u16 mTiltDelayTimer;
    /* 5b6 */ u16 mStep;
    /* 5b8 */ u16 mStopTimer;
    /* 5ba */ u8 mIsTilting;
    /* 5bb */ u8 pad_5bb;
    /* 5bc */ u8 mIsReversingFacing;
    /* 5bd */ u8 mMoveDirection;
    /* 5be */ s8 mCurrentFuncStep;
    /* 5bf */ u8 pad_5bf;
};

extern GasagosoFn gMoveBackAndForthFuncEntry;
extern GasagosoFn gStopThenAccelerateFuncEntry;
