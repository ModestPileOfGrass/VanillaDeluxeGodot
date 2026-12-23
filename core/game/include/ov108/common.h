#pragma once
#include "types.h"
#include "ov010/animated_model_object.h"

class Crasher;

typedef BOOL (Crasher::*PendulumChainFn)();

class Collider;

class Crasher : public AnimatedModelObject {
public:
    Crasher() {}
    virtual ~Crasher() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void NudgeUpLight();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceStompedState();
    BOOL AdvanceApproachVelocityState();
    BOOL AdvanceJumpState();
    BOOL AdvanceOscillateThenJumpOrFlip();
    BOOL AdvanceFlipFacingState();
    BOOL AdvanceMoveByFacingState();
    BOOL AdvancePendingRotation();
    BOOL AdvanceAnimationSpeed(s32 speedAddend);
    BOOL IsEndBoundsOutsideView();
    void UpdateSoundByAnimationFrame();
    void StartAnimationAndClearAngleY();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(PendulumChainFn *newFuncEntry);
    BOOL IsCurrentFuncEntry(PendulumChainFn *funcEntry);

    /* 4bc */ s32 mColliderOffsetX;
    /* 4c0 */ s32 mColliderOffsetY;
    /* 4c4 */ s32 mColliderHalfWidth;
    /* 4c8 */ s32 mColliderHalfHeight;
    /* 4cc */ PendulumChainFn *mCurrentFuncEntry;
    /* 4d0 */ TileBoundsRecord mTopBounds;
    /* 4dc */ s32 mTopBoundsThird;
    /* 4e0 */ TileBoundsRecord mUndersideBounds;
    /* 4ec */ TileBoundsRecord mSideBounds;
    /* 4f8 */ s32 mSideBoundsThird;
    /* 4fc */ s32 mAnimationSpeed;
    /* 500 */ s32 mPatrolCenterX;
    /* 504 */ s32 mSoundTimer;
    /* 508 */ u16 mUnk_508;
    /* 50a */ u16 mOscillateProgress;
    /* 50c */ u8 pad_50c[2];
    /* 50e */ u16 mIsRotationPending;
    /* 510 */ u16 mNextStateTimer;
    /* 512 */ u16 mStepTimer;
    /* 514 */ u16 mStep;
    /* 516 */ u16 mStompCount;
    /* 518 */ u16 mSideContactPauseTimer;
    /* 51a */ u16 mFogTimer;
    /* 51c */ u8 pad_51c[2];
    /* 51e */ u16 mUnk_51e;
    /* 520 */ u8 pad_520[2];
    /* 522 */ u16 mUnk_522;
    /* 524 */ u16 mFacingDelayTimer;
    /* 526 */ u16 mStompedTimer;
    /* 528 */ u8 mUnk_528;
    /* 529 */ s8 mCurrentFuncStep;
};

extern PendulumChainFn gCrasherDefaultFuncEntry;
extern PendulumChainFn gCrasherStompedFuncEntry;
extern PendulumChainFn gCrasherApproachVelocityFuncEntry;
extern PendulumChainFn gCrasherJumpFuncEntry;
extern PendulumChainFn gCrasherOscillateJumpFlipFuncEntry;
extern PendulumChainFn gCrasherFlipFacingFuncEntry;
