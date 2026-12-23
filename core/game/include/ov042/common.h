#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

typedef struct TileBoundsValues {
    /* 00 */ s32 mFlags;
    /* 04 */ s32 mFirst;
    /* 08 */ s32 mSecond;
} TileBoundsValues;
extern const TileBoundsValues gTogezoUndersideBounds;
extern const TileBoundsValues gTogezoTopBounds;
extern const TileBoundsValues gTogezoSideBounds;
extern const TileBoundsValues gPaipoUndersideBounds;
extern const TileBoundsValues gPaipoTopBounds;
extern const TileBoundsValues gPaipoSideBounds;

extern const ColliderParams gColliderParams;
extern const s16 gSlideVelocityXByFacing[2];
struct YawByFacing {
    s16 mYawByFacing[2];
};
extern const YawByFacing gEndYawByFacing;
extern const s16 gYawPerCallByParamBitAndFacing[2][2];
extern const s16 gVelocityXByParamBitAndFacing[2][2];

class Togezo;
typedef BOOL (Togezo::*TogezoFn)();

class Collider;

// Togezo is the Japanese name of the Spiny; toge is Japanese for a spike.
class Togezo : public ReactiveObject {
public:
    Togezo() {}
    virtual ~Togezo() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual BOOL AdvanceBeingCarriedState();
    virtual BOOL AdvanceThrownReverseKeepSpeedState();
    virtual BOOL AdvanceSlideState();
    virtual void AdvanceVisualsAfterMove();
    virtual void StartBeingThrown();
    virtual void StopBeingThrown();
    virtual void StartBeingCarried();
    virtual void StopBeingCarried();
    virtual void StartSlideFromStriker(SlotPlayer *striker);
    virtual void StartSlide();
    virtual void StopSlide();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveEnemyContact(Collider *ownCollider, ReactiveObject *otherObject);
    virtual void ResolveContactWithPlayer(Collider *ownCollider, SlotPlayer *otherObject);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    BOOL TryResolveContactAndSetFacing(SlotPlayer *otherObject);
    BOOL SetCurrentFunc(TogezoFn newFunc);
    void ResetToKindZero();
    BOOL AdvanceRotatePitchUp();
    BOOL AdvanceRotatePitchDown();
    BOOL AdvanceFlipFacingAndRotateYaw();
    BOOL AdvanceUpsideDownPitchAndFunc();
    BOOL AdvanceRecoveryCountdown();
    BOOL AdvanceMoveAlongCeiling();
    BOOL AdvanceUpsideDownUntilRecovered();
    BOOL AdvanceMoveUntilWallOrTile();
    BOOL AdvanceRollAndReflect();
    BOOL AdvanceUntilNotCarried();
    TogezoFn HandlerFor(s32 use);

    /* 3f4 */ ModelRenderAnimation mTogezoNsbmdAndNsbca;
    /* 49c */ ModelRender mPaipoNsbmd;
    /* 52c */ ModelRender mTogezoShellNsbmd;
    /* 5bc */ TogezoFn mCurrentFunc;
    /* 5c4 */ TogezoFn mPrevFunc;
    /* 5cc */ ColliderParams mColliderParams;
    /* 5e8 */ s32 mFirstCarrierObjectId;
    /* 5ec */ s32 mSecondCarrierObjectId;
    /* 5f0 */ TileBoundsRecord mUndersideBounds;
    /* 5fc */ TileBoundsRecord mTopBounds;
    /* 608 */ TileBoundsRecord mSideBounds;
    /* 614 */ s32 mUnk_614;
    /* 618 */ u16 mRecoveryHoldRemaining;
    /* 61a */ u8 pad_61a[0x2];
    /* 61c */ s32 mCounter;
    /* 620 */ u8 mFlaggedTileEntrancesRemaining;
    /* 621 */ u8 mHasUsedSavedFacing;
    /* 622 */ u8 mIsFlippingFacing;
    /* 623 */ u8 mIsInFlaggedTileOrBelowLimit;
    /* 624 */ u8 mWasInFlaggedTileOrBelowLimit;
    /* 625 */ u8 mSavedFacing;
    /* 626 */ u8 mIsUpsideDown;
    /* 627 */ u8 mIsCarried;
    /* 628 */ u8 mModelKind;
    /* 629 */ s8 mCurrentFuncStep;
    /* 62a */ u8 mIsHidden;
    /* 62b */ u8 mHasEnteredMoveAlongCeiling;
    /* 62c */ u8 mTimer;
    /* 62d */ u8 pad_62d[0x3];
};
