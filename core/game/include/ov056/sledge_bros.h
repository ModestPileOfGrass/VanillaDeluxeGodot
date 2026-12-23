#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

#pragma once




























class Process;

struct ProcessKindRecord;

BOOL LoadSledgeBrosFiles(void);

Process *CreateSledgeBros(void);

extern ProcessKindRecord gSledgeBrosRecord;

class Collider;

class SledgeBros;

typedef BOOL (SledgeBros::*SledgeBrosFn)();

class SledgeBros : public AnimatedModelObject {
public:
    static SledgeBrosFn HandlerFor(s32 use);
    SledgeBros() {}
    virtual ~SledgeBros() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToGiantContact();
    virtual void ReactToSpinJumpContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void RefreshNodePositionsAfterDraw();
    void ClearCapturedSlots();
    void CaptureSlot(s32 slotIndex);
    void AdvanceRotationToFacing();
    void CreateProjectile();
    void UpdateThrow();
    void AdvanceThrow();
    void AdvanceCurrentFuncOrDefault();
    BOOL AdvanceLandingAnimation();
    BOOL AdvanceJump();
    BOOL AdvanceAnimationThenJump();
    BOOL AdvanceThrowThenJump();
    BOOL AdvanceBackAndForth();
    BOOL SetCurrentFunc(SledgeBrosFn *newFuncEntry);

    /* 4ba */ u8 pad_4ba[2];
    /* 4bc */ Collider mSecondCollider;
    /* 56c */ s32 mColliderOffsetX;
    /* 570 */ s32 mColliderOffsetY;
    /* 574 */ s32 mColliderHalfWidth;
    /* 578 */ s32 mColliderHalfHeight;
    /* 57c */ ModelRender mProjectileModel;
    /* 60c */ SledgeBrosFn *mCurrentFuncEntry;
    /* 610 */ FixedTileBoundsRecord mTileBoundsRecord;
    /* 620 */ Vector mThrowNodePos;
    /* 630 */ Vector mProjectilePos;
    /* 640 */ Vector mColliderNodePos;
    /* 650 */ Vector mProjectileScale;
    /* 660 */ Rotation mProjectileRotation;
    /* 66c */ Rotation mUnk_66c;
    /* 678 */ s32 mProjectileUniformScale;
    /* 67c */ u8 pad_67c[6];
    /* 682 */ u16 mProjectileHoldTimer;
    /* 684 */ u16 mCycleIndex;
    /* 686 */ u16 mCycleTimer;
    /* 688 */ u16 mUnk_688;
    /* 68a */ u16 mIsThrowing;
    /* 68c */ u16 mIsRotatingToFacing;
    /* 68e */ u16 mCaptureTimer;
    /* 690 */ u16 mThrowStep;
    /* 692 */ u16 mJumpKind;
    /* 694 */ u16 mIsActionPending;
    /* 696 */ s8 mCapturedSlots[2];
    /* 698 */ s8 mCurrentFuncStep;
    /* 699 */ u8 pad_699[3];
};

extern SledgeBrosFn gBackAndForthFuncEntry;
extern SledgeBrosFn gThrowThenJumpFuncEntry;
extern SledgeBrosFn gLandingAnimationFuncEntry;
extern SledgeBrosFn gSledgeBrosJumpFuncEntry;
extern SledgeBrosFn gAnimationThenJumpFuncEntry;
extern const ColliderParams gMainColliderParams;
extern const ColliderParams gSecondColliderParams;
