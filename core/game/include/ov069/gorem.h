#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"
#include "main/second_startup_screen.h"

class SlotPlayer;
struct AngleLineRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gGoremRecord;

class Collider;

class Gorem;

#define GOREM_REMOVE_ALL_HEADS_GIANT 1

#define GOREM_REMOVE_ALL_HEADS_BLUE_SHELL_SLIDE 2

typedef BOOL (Gorem::*GoremFn)();

// Gorem: gorem is the Japanese spelling of golem (gooremu), the stem of the /enemy/gorem*.nsb* files.
class Gorem : public AnimatedModelObject {
public:
    static GoremFn HandlerFor(s32 use);
    virtual ~Gorem() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual void ReactToProjectile();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadValue);
    virtual void RefreshNodePositionsAfterDraw();
    BOOL AdvanceHoldAfterHeadRemoved();
    BOOL AdvanceReverseAnimation();
    BOOL AdvanceRotateToZero();
    BOOL AdvanceFlipFacingAndRotate();
    BOOL AdvanceStride();
    BOOL AdvanceHoldThenMatchFacing();
    BOOL AdvanceLandAnimation();
    BOOL AdvanceLeap();
    BOOL AdvanceCrouchThenLeap();
    BOOL AdvanceWhilePlayerNear();
    BOOL AdvanceUntilPlayerNear();
    void StartMoveAwayFromPlayerOnContact();
    void EnterCrouchStateOnContact();
    void CreateLandingEmitterIfAirborne();
    BOOL TryBoostOnContact(s32 applyBoost);
    BOOL IsPlayerContactRecent();
    BOOL IsPlayerNear(s32 rangeHorizontal, s32 rangeVertical);
    BOOL AdvanceRotationIfRotating();
    void RefreshHeadBoundsFromNode();
    void RefreshHeadBoundsFixed();
    void EndIfPlayerCrushes();
    void RemoveHeadOnRequest();
    void CreateDropFromIndex();
    void RemoveAllHeads();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(GoremFn *newFuncEntry);

    /* 4bc */ ModelRender mGoremHead1Nsbmd;
    /* 54c */ AnimationHolder mGoremNsbtp;
    /* 578 */ AnimationHolder mGoremHeadNsbtp;
    /* 5a4 */ AngleLine mAngleLine;
    /* 614 */ u8 pad_614[8];
    /* 61c */ Bounds mHeadBounds;
    /* 688 */ BoundsRecord mHeadBoundsRecord;
    /* 6a4 */ FixedTileBoundsRecord mColliderBox;
    /* 6b4 */ FixedTileBoundsRecord mSideBounds;
    /* 6c4 */ Vector mNodePos;
    /* 6d4 */ GoremFn *mCurrentFuncEntry;
    /* 6d8 */ s32 mHeadOffsetY;
    /* 6dc */ s32 mLastFootstepFrame;
    /* 6e0 */ s32 mDropIndex;
    /* 6e4 */ s32 mUnk_6e4;
    /* 6e8 */ u16 mPlayerContactResolved;
    /* 6ea */ u16 mRemoveAllHeadsRequested;
    /* 6ec */ u16 mRemoveHeadRequest;
    /* 6ee */ u16 mRemoveHeadTimer;
    /* 6f0 */ u16 mStrideTimer;
    /* 6f2 */ u16 mHoldTimer;
    /* 6f4 */ u16 mNearSwitchTimer;
    /* 6f6 */ u16 mAnimationHoldTimer;
    /* 6f8 */ u16 mHeadsRemaining;
    /* 6fa */ u16 mRotatingToLimit;
    /* 6fc */ u16 mUnk_6fc;
    /* 6fe */ u16 mPlayerContactTimer;
    /* 700 */ u16 mAirborne;
    /* 702 */ u16 mIsLeapForced;
    /* 704 */ s8 mCurrentFuncStep;
    /* 705 */ u8 pad_705[3];
};

void RequestRemoveAllHeadsOnContact(Gorem *gorem, SlotPlayer *slotPlayer);
void RequestRemoveHeadOnContact(Gorem *gorem, SlotPlayer *slotPlayer);

BOOL LoadGoremFiles();

Process *CreateGorem();

extern GoremFn gLeapFuncEntry;
extern GoremFn gCrouchThenLeapFuncEntry;
extern GoremFn gWhilePlayerNearFuncEntry;
extern GoremFn gUntilPlayerNearFuncEntry;
extern GoremFn gHoldAfterHeadRemovedFuncEntry;
extern GoremFn gReverseAnimationFuncEntry;
extern GoremFn gRotateToZeroFuncEntry;
extern GoremFn gFlipFacingAndRotateFuncEntry;
extern GoremFn gStrideFuncEntry;
extern GoremFn gHoldThenMatchFacingFuncEntry;
extern GoremFn gLandAnimationFuncEntry;
extern const s32 gLeapSpeedX[2];
extern const s32 gStrideSpeedX[2];
extern const s32 gMoveAwayRangeX[2];
extern const s32 gDropKindByIndex[5];
extern const s32 gGoremNodeHeadBoundsOffsetsY[5];
extern const s32 gGoremFixedHeadBoundsOffsetsY[5];
extern AngleLineRecord gGoremAngleLineRecord;
extern const s32 gGoremTopBounds[2];
extern const ColliderParams gGoremColliderParams;
