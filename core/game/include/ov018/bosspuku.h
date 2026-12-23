#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Bosspuku;

class SlotPlayer;

typedef BOOL (Bosspuku::*BosspukuFn)(s32);

class SurfaceJumper;

class Collider;

// Values of mDefeatStep. The first two steps wait for an animation to end.
#define BOSSPUKU_DEFEAT_FIRST_ANIMATION_END 0

#define BOSSPUKU_DEFEAT_SECOND_ANIMATION_END 1

#define BOSSPUKU_DEFEAT_FALL 2

#define BOSSPUKU_DEFEAT_FALL_AFTER_KEY 3

#define BOSSPUKU_FOG_STATE_NONE 0

#define BOSSPUKU_FOG_STATE_PULSE_RAISE 1

#define BOSSPUKU_FOG_STATE_PULSE_LOWER 2

#define BOSSPUKU_FOG_STATE_RAISE_TO_FULL 3

#define BOSSPUKU_FOG_STATE_HOLD_AFTER_FULL 4

class Process;

class Bosspuku : public ReactiveObject {
public:
    Bosspuku() {}
    virtual ~Bosspuku() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToProjectile();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    void RefreshNodeOffsetPosition();
    void UpdateFlash();
    void UpdateChildCreation();
    void FinishActorAction(s32 actorIndex);
    BOOL AdvanceActionOrder(s32 actorIndex);
    void ClearChild(s32 childIndex);
    SurfaceJumper *CreateChild(s32 childIndex);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL AdvanceDefeatFog(s32 funcArgument);
    void StartDefeatFog();
    void StartFogPulseOnAnimationEnd();
    void StartFallOnAnimationEnd();
    void ReduceDefeatFallVelocity();
    void AdvanceFogTableAndDefeatEmitters();
    BOOL AdvanceDefeatSquash(s32 funcArgument);
    BOOL AdvanceJumpArc(s32 funcArgument);
    BOOL AdvanceDiveThenRise(s32 funcArgument);
    BOOL AdvanceMoveBetweenLimits(s32 funcArgument);
    BOOL AdvanceUntilBitSet(s32 funcArgument);
    BOOL SetCurrentFunc(BosspukuFn newFunc, s32 funcArgument);
    void AddDamageAndStartHurt(s32 amount);
    static BOOL LoadBosspukuFiles();

    /* 3f4 */ ModelRenderAnimation mBosspukuNsbmdAndNsbca;
    /* 49c */ AnimationHolder mBosspukuNsbtp;
    /* 4c8 */ Vector mChildCreatePos;
    /* 4d8 */ Vector mNodeOffsetPosition;
    /* 4e8 */ s32 mViewLeftX;
    /* 4ec */ s32 mViewRightX;
    /* 4f0 */ Process *mFirstChild;
    /* 4f4 */ Process *mSecondChild;
    /* 4f8 */ Process *mThirdChild;
    /* 4fc */ s32 mFirstChildId;
    /* 500 */ s32 mSecondChildId;
    /* 504 */ s32 mThirdChildId;
    /* 508 */ s32 mFirstDefeatEmitterEntry;
    /* 50c */ s32 mSecondDefeatEmitterEntry;
    /* 510 */ s32 mUnk_510;
    /* 514 */ s32 mColliderOffsetX;
    /* 518 */ s32 mColliderOffsetY;
    /* 51c */ s32 mColliderHalfWidth;
    /* 520 */ s32 mColliderHalfHeight;
    /* 524 */ s32 mKnockBackTimer;
    /* 528 */ s32 mChildCreateTimer;
    /* 52c */ s32 mActionOrderTimer;
    /* 530 */ BosspukuFn mCurrentFunc;
    /* 538 */ s16 mCurrentFuncStep;
    /* 53a */ s16 mDefeatStep;
    /* 53c */ s16 mFlashRemaining;
    /* 53e */ u16 mDamage;
    /* 540 */ u8 mFogState;
    /* 541 */ u8 pad_541[1];
    /* 542 */ u8 mFogPulseTimer;
    /* 543 */ u8 mUnk_543;
    /* 544 */ u8 mFogPulseCount;
    /* 545 */ u8 mFogTableByte;
    /* 546 */ u8 pad_546[2];
    /* 548 */ u32 mFogTable[8];
    /* 568 */ u8 pad_568[1];
    /* 569 */ u8 mActorActive[4];
    /* 56d */ u8 mActionOrder[4];
    /* 571 */ u8 mChildCreated[4];
    /* 575 */ u8 mActionOrderIndex;
    /* 576 */ u8 mFlashToggle;
    /* 577 */ u8 pad_577;
    /* 578 */ u8 mUnk_578;
    /* 579 */ u8 mUnk_579;
    /* 57a */ u8 mChildCreateStage;
    /* 57b */ u8 mAnimationKind;
    /* 57c */ u8 mPreviousAnimationKind;
    /* 57d */ u8 mGiantContactHandled;
    /* 57e */ u8 mDrawScaleOverride;
    /* 57f */ u8 mSquashFrames;
    /* 580 */ Vector mSquashScale;
    /* 590 */ u8 mDefeatTimerRunning;
    /* 591 */ u8 pad_591[3];
    /* 594 */ s32 mDefeatFrames;
    /* 598 */ s32 mFogStartAdjustment;
};

extern const s32 gBosspukuKnockBackSpeed[2];

extern const u16 gBosspukuJumpVelocities[4];

extern const s32 gBosspukuActionTimerMinimums[3];

extern const TileBoundsRecord gBosspukuBoundsRecord;

extern const Vec3 gNodeOffset;

extern const s32 gBosspukuScoreKindByDamageLevel[4];

extern const s32 gBosspukuFogStartAdjustments[11];

extern const s32 gBosspukuMoveVelocityByLevel[3][2];

extern const ColliderParams gBosspukuColliderParams;

extern const u8 gBosspukuActionOrders[8][4];

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

s32 LoadKoopaKeyNsbmd(void);

s32 LoadPukupukuFiles(void);

extern ProcessKindRecord gBosspukuRecord;

Process *CreateBosspuku(void);
