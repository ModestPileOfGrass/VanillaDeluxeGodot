#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

class Vector;
struct TileBoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gBombheiRecord;

class Bombhei;

typedef BOOL (Bombhei::*BombheiFn)(s32);

class Collider;

// Bombhei: hei is Japanese for a soldier, so a bomb soldier.
class Bombhei : public ReactiveObject {
public:
    virtual ~Bombhei() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceBeingCarriedState();
    virtual BOOL AdvanceThrownReverseKeepSpeedState();
    virtual void AdvanceVisualsAfterMove();
    virtual void StartBeingThrown();
    virtual void StopBeingThrown();
    virtual void StartBeingCarried();
    virtual void StopBeingCarried();
    virtual s32 ReactToHazard();
    virtual void ReactToProjectile();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *other);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *other);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    BOOL AdvanceSlideAndHalveAtWalls(s32 handlerArg);
    BOOL AdvanceMoveAndCountFuse(s32 handlerArg);
    BOOL AdvanceFlipFacingAndRotate(s32 handlerArg);
    BOOL AdvanceMoveUntilWall(s32 handlerArg);
    BOOL ResetStateValueAndStartExplode();
    BOOL SetCurrentFunc(BombheiFn newFunc, s32 funcArgument);
    BOOL AdvanceMoveFromParamVelocity(s32 funcArgument);
    BOOL AdvanceWhileCarried(s32 funcArgument);
    BOOL AdvanceExplodeAndBreakTiles(s32 funcArgument);
    BOOL AdvanceMoveAndReverseAtWalls(s32 funcArgument);
    void SetFacingAndPushVelocity();
    BOOL TryExpireFuse();
    void AdvanceCurrentFunc(s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mBombheiNsbmdAndNsbca;
    /* 49c */ BombheiFn mCurrentFunc;
    /* 4a4 */ BombheiFn mPrevFunc;
    /* 4ac */ s32 mCarrierObjectId;
    /* 4b0 */ u16 mExplosionFrames;
    /* 4b2 */ u16 mFuseTimer;
    /* 4b4 */ s8 mLastPlayerSlot;
    /* 4b5 */ u8 mColliderStartTimer;
    /* 4b6 */ s8 mCurrentFuncStep;
    /* 4b7 */ u8 mIsCarried;
    /* 4b8 */ u8 mHasLanded;
    /* 4b9 */ u8 mHasCreatorBit;
    /* 4ba */ u8 mStartTimer;
};

Bombhei *CreateBombheiByKind(Vector *position, s32 kind);

void ResolveSlidingContact(Collider *ownCollider, Collider *otherCollider);

void ResolveMovingContact(Collider *ownCollider, Collider *otherCollider);

void ResolveExplosionContact(Collider *ownCollider, Collider *otherCollider);

extern const u8 gTransientInitByteByTileValue[4];

extern const s16 gPushVelocityXByFacing[2];

extern const TileBoundsRecord gBombheiUndersideBounds;

extern const TileBoundsRecord gBombheiTopBounds;

extern const TileBoundsRecord gBombheiSideBounds;

extern const s32 gStartVelocityXByKind[4];

extern const s32 gStartVelocityYByKind[4];

extern const ColliderParams gBombheiColliderParams;

extern const u16 gExplosionTileOffsets[18];

BOOL LoadBombheiFiles();

Process *CreateBombhei();

extern const s16 gMoveVelocityXByFacing[2];

extern const s16 gYawPerCallByFacing[2];
