#pragma once

#include "types.h"
#include "ov010/koopa_troopa.h"

struct ProcessKindRecord;

extern ProcessKindRecord gGoombaRecord;

extern ProcessKindRecord gParagoombaRecord;

extern ProcessKindRecord gSmallGoombaRecord;

struct BoundsRect;

struct ColliderParams;

class ReactiveObject;

class Goomba;

class Collider;

class SlotPlayer;

struct TileBoundsRecord;

class Process;

class Goomba : public ReactiveObject {
public:
    virtual ~Goomba() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceToTarget(s32 funcArgument);
    BOOL AdvanceReverseFlipSequence(s32 funcArgument);
    BOOL AdvanceFacingMove(s32 funcArgument);
    BOOL AdvanceFallUntilGround(s32 funcArgument);
    BOOL AdvanceSpinFall(s32 funcArgument);
    BOOL AdvanceRemoveAfterTimer(s32 funcArgument);
    BOOL AdvanceStopFlipSequence(s32 funcArgument);
    BOOL AdvanceDefaultMove(s32 funcArgument);
    BOOL AdvanceDrawIndex();
    void AdvanceStepsToLanding();
    BOOL TrySetVelocityY(s32 velocityVertical);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(GoombaFn newFunc, s32 funcArgument);
    static GoombaFn HandlerFor(s32 use);
    virtual BOOL AdvanceDefeatedFlightState();
    virtual void ReactToStomp();
    virtual void NudgeUpLight();
    virtual BOOL TryClaimContactFromPlayer(Collider *collider, Collider *otherCollider);
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *other);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *other);
    virtual void StartPlayerStompJump(SlotPlayer *player, s32 inputAmount);

    /* 3f4 */ GoombaFn mCurrentFunc;
    /* 3fc */ s32 mColliderX;
    /* 400 */ s32 mColliderY;
    /* 404 */ s32 mColliderWidth;
    /* 408 */ s32 mColliderHeight;
    /* 40c */ TileBoundsRecordMember mFallingTopBounds;
    /* 418 */ u8 pad_418[4];
    /* 41c */ s32 mTargetX;
    /* 420 */ s32 mTargetY;
    /* 424 */ u8 pad_424[4];
    /* 428 */ s32 mIsSetup;
    /* 42c */ s16 mEndTimer;
    /* 42e */ u8 pad_42e[0x434 - 0x42e];
    /* 434 */ u16 mHasWings;
    /* 436 */ u8 pad_436[0x43c - 0x436];
    /* 43c */ u16 mUnk_43c;
    /* 43e */ u8 pad_43e[0x440 - 0x43e];
    /* 440 */ u16 mSequenceKind;
    /* 442 */ u16 mSequenceIndex;
    /* 444 */ u16 mDrawIndex;
    /* 446 */ u16 mSequenceFrames;
    /* 448 */ u16 mIsClearingWings;
    /* 44a */ u16 mClearWingsCount;
    /* 44c */ u16 mClearWingsTimer;
    /* 44e */ u16 mFacingFrames;
    /* 450 */ u16 mGroundContactCount;
    /* 452 */ u16 mIsSmall;
    /* 454 */ u16 mSkipMove;
    /* 456 */ u16 mDirection;
    /* 458 */ u8 mStep;
    /* 459 */ u8 mHidden;
    /* 45a */ s8 mCurrentFuncStep;
    /* 45b */ u8 pad_45b;
};

class Paragoomba : public Goomba {
public:
    virtual ~Paragoomba() {}
};

class SmallGoomba : public Goomba {
public:
    virtual ~SmallGoomba() {}
};

Process *CreateSmallGoomba(void);

Process *CreateParagoomba(void);

Process *CreateGoomba(void);

extern const s16 gProjectileDirectionAngles[2];

extern const s32 gDiagonalVelocityYs[2];

extern const s32 gKindThreeVelocityXs[2];

extern const s32 gDiagonalVelocityXs[2];

extern const s32 gSlotKindVelocityXs[2];

extern const TileBoundsRecord gProjectileTopBounds;

extern const TileBoundsRecord gProjectileUndersideBounds;

extern const TileBoundsRecord gProjectileSideBounds;

extern const BoundsRect gProjectileBoundsRect;

extern const ColliderParams gOverlapColliderParams;

extern const ColliderParams gSlotColliderParams;

extern const s32 gSlopeVelocityXs[5][2];

extern const s32 gSlopeVelocityYs[5][2];

extern const s32 gKindThreeSlopeVelocityXs[5][2];

extern const s32 gKindThreeSlopeVelocityYs[5][2];
