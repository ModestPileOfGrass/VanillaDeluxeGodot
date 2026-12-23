#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct BoundsRect;
struct TileBoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gJugemRecord;

class Collider;

class Jugem;

class SlotPlayer;

extern const ColliderParams gJugemColliderParams;
extern const ColliderParams gJugemDefeatedColliderParams;
extern const BoundsRect gJugemPartBounds[2];
extern const s16 gJugemFacingAngleY[2];
extern const TileBoundsRecord gJugemFollowTileBounds;

typedef BOOL (Jugem::*JugemFn)(s32);

extern const s32 gJugemTargetVelocityX[2];

#define JUGEM_FOLLOW_MODE_NEAREST_SLOT 2

// Jugem: the stem of the five files /enemy/jugem.nsbca, jugem_body.nsbmd, jugem_cloud.nsbca, jugem_cloud.nsbmd and
// jugem_wait.nsbtp this object loads.
class Jugem : public ReactiveObject {
public:
    Jugem() {}
    virtual ~Jugem() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToStomp();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    BOOL HideBodyAndIsEveryPartOutside();
    SlotPlayer *FindFollowedPlayer(s32 followMode, s32 *horizontalOffset, s32 *verticalOffset);
    BOOL AdvanceCarryRider(s32 funcArgument);
    void SteerFromRiderKeys(SlotPlayer *rider);
    void ClampToViewAndLimits();
    BOOL AdvanceEmptyCloud(s32 funcArgument);
    BOOL UpdateCloudLifetime();
    void StartBodyFall();
    BOOL AdvanceCreateAndThrow(s32 funcArgument);
    void SetThrownVelocity(ReactiveObject *togezo);
    BOOL AdvanceFollowPlayer(s32 funcArgument);
    void RefreshTargetVelocity(s32 slot);
    BOOL AdvanceGrowIn(s32 funcArgument);
    BOOL AdvanceFlyOff(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(JugemFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mJugemCloudAndBodyNsbmdAndNsbca[2];
    /* 544 */ AnimationHolder mJugemWaitNsbtp;
    /* 570 */ JugemFn mCurrentFunc;
    /* 578 */ JugemFn mPrevFunc;
    /* 580 */ ColliderParams mColliderParams;
    /* 59c */ Vector mThrowNodePos;
    /* 5ac */ s32 mCarriedObjectId;
    /* 5b0 */ s32 mCreatorObjectId;
    /* 5b4 */ Vector mBodyPos;
    /* 5c4 */ Rotation mRotationAtBodyFall;
    /* 5d0 */ s32 mBodyVelocityY;
    /* 5d4 */ s32 mLifetimeRemaining;
    /* 5d8 */ u16 mTimer;
    /* 5da */ u16 mBlinkFrames;
    /* 5dc */ u16 mFollowMode;
    /* 5de */ s8 mOutsideViewFlags;
    /* 5df */ s8 mCurrentFuncStep;
    /* 5e0 */ u8 mDefeatFlags;
    /* 5e1 */ u8 mHiddenPartFlags;
    /* 5e2 */ s8 mRiderSlot;
    /* 5e3 */ u8 mTargetReachedCount;
};
