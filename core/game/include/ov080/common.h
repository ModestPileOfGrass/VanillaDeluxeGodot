#pragma once
#include "types.h"
#include "ov010/animated_model_object.h"
#include "ov010/hanging_strip.h"

class Gasagoso;

typedef BOOL (Gasagoso::*GasagosoFn)();

class Process;

class Collider;

// Gasagoso is a Japanese word for the sound of rustling.
class Gasagoso : public AnimatedModelObject {
public:
    static GasagosoFn HandlerFor(s32 use);
    virtual ~Gasagoso() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual BOOL AdvanceSoundStartedFlightState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void NotifyBeforeDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc callback);
    void SetRenderObjectUser(void *userPtr);
    BOOL AdvanceSquashThenEnd();
    BOOL AdvanceReverseFacingToMove();
    BOOL AdvanceSlowToStop();
    BOOL AdvanceMoveFast();
    BOOL AdvanceJump();
    BOOL AdvanceReverseFacingToJump();
    BOOL AdvanceMoveOnGround();
    void UpdateMoveSound();
    BOOL AdvanceDropToGround();
    BOOL AdvanceLengthDownToStart();
    BOOL AdvanceSpinWithOscillation();
    BOOL TryAdvanceLengthOscillation(s32 tableIndex);
    BOOL AdvanceCountdownThenCurve();
    BOOL AdvanceNearOrLengthDown();
    BOOL AdvanceUntilSlotObjectNear();
    BOOL AdvanceUntilSlotObjectClose();
    BOOL IsSlotObjectNear();
    void AdvanceCurveLengthDown();
    BOOL TryFinishRotationsAfterDrop();
    BOOL TryStartCurveLengthDown();
    void UpdateColliderByHeight();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(GasagosoFn *newFuncEntry);

    /* 4bc */ TipCurveStrip mCurve;
    /* 5a0 */ s32 mColliderOffsetHorizontal;
    /* 5a4 */ s32 mColliderOffsetVertical;
    /* 5a8 */ s32 mColliderSizeHorizontal;
    /* 5ac */ s32 mColliderSizeVertical;
    /* 5b0 */ Vector mInitialCurvePos;
    /* 5c0 */ GasagosoFn *mCurrentFuncEntry;
    /* 5c4 */ s32 mNearRangeIndex;
    /* 5c8 */ s32 mAnimationSpeed;
    /* 5cc */ s32 mCurveLength;
    /* 5d0 */ s32 mMaxCurveLength;
    /* 5d4 */ s32 mInitialCurveLength;
    /* 5d8 */ s32 mCurveLengthSpeed;
    /* 5dc */ s32 mLastSoundFramePos;
    /* 5e0 */ s16 mNodeRotationX;
    /* 5e2 */ u16 mReverseTimer;
    /* 5e4 */ u16 mIsAtWall;
    /* 5e6 */ u16 mWallTimer;
    /* 5e8 */ u16 mCurveLengthDownIndex;
    /* 5ea */ u16 mSquashTimer;
    /* 5ec */ u16 mKind;
    /* 5ee */ u16 mCurveLengthDownProgress;
    /* 5f0 */ u16 mIsFirstLengthDone;
    /* 5f2 */ u16 mHoldTimer;
    /* 5f4 */ s16 mTargetRotationX;
    /* 5f6 */ s16 mTargetRotationY;
    /* 5f8 */ u16 mContactTimer;
    /* 5fa */ s16 mSpinSpeed;
    /* 5fc */ u16 mUnk_5fc;
    /* 5fe */ u16 mIsInactive;
    /* 600 */ u16 mHasDropped;
    /* 602 */ u16 mIsColliderAdded;
    /* 604 */ u8 mWasNear;
    /* 605 */ u8 mIsLengthIncreasing;
    /* 606 */ u8 mRotationDoneFlags;
    /* 607 */ s8 mCurrentFuncStep;
};

class Collider;

extern GasagosoFn gUntilSlotObjectCloseFuncEntry;
extern GasagosoFn gSquashThenEndFuncEntry;
extern GasagosoFn gReverseFacingToMoveFuncEntry;
extern GasagosoFn gSlowToStopFuncEntry;
extern GasagosoFn gMoveFastFuncEntry;
extern GasagosoFn gJumpFuncEntry;
extern GasagosoFn gReverseFacingToJumpFuncEntry;
extern GasagosoFn gMoveOnGroundFuncEntry;
extern GasagosoFn gDropToGroundFuncEntry;
extern GasagosoFn gLengthDownToStartFuncEntry;
extern GasagosoFn gSpinWithOscillationFuncEntry;
extern GasagosoFn gCountdownThenCurveFuncEntry;
extern GasagosoFn gNearOrLengthDownFuncEntry;
extern GasagosoFn gUntilSlotObjectNearFuncEntry;
