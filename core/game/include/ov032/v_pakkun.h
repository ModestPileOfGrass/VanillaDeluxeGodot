#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class VPakkun;

typedef BOOL (VPakkun::*VPakkunFn)(s32);

class VPakkun : public ReactiveObject {
public:
    VPakkun() {}
    virtual ~VPakkun() {}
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
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToSpinJumpContact();
    virtual void ReactToBlueShellSlide();
    void CreateCoinWithTableVelocity();
    void UpdateNodeAngleToNearest();
    void RefreshTargetFacing();
    void RefreshNodeOffsetPositions();
    void AddProjectile();
    BOOL AdvanceRotateToFacing();
    void RefreshFacingAndYaw();
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(VPakkunFn newFunc, s32 funcArgument);
    BOOL AdvanceBurstAndRequestEnd(s32 funcArgument);
    BOOL AdvanceReverseMoveAndAnimation(s32 funcArgument);
    BOOL AdvanceRotateAndAddProjectiles(s32 funcArgument);
    BOOL AdvanceForwardMoveAndAnimation(s32 funcArgument);
    BOOL AdvanceHoldThenForwardMove(s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mVPakkunNsbmdAndNsbca;
    /* 49c */ VPakkunFn mCurrentFunc;
    /* 4a4 */ Vector mProjectilePos;
    /* 4b4 */ Vector mColliderNodePos;
    /* 4c4 */ PlaneVector mCoinPos;
    /* 4d0 */ PlaneVector mTileCheckPos;
    /* 4dc */ Collider mSecondCollider;
    /* 58c */ s32 mHomeCoord;
    /* 590 */ s16 mTimer;
    /* 592 */ s16 mHasAddedProjectile;
    /* 594 */ s16 mNodeAngleX;
    /* 596 */ u8 mVariant;
    /* 597 */ u8 mNearestSide;
    /* 598 */ u8 mKindIndex;
    /* 599 */ u8 mIsOutsideView;
    /* 59a */ u8 mTargetFacing;
    /* 59b */ s8 mCurrentFuncStep;
};

void WriteVPakkunNodeRotationX(NNSG3dRS *renderState);

extern const s16 gVPakkunTimerFrameCounts[];

extern const s16 gVPakkunAngleYPerCall[];

extern const s16 gVPakkunAngleYTargets[];

extern const s16 gVPakkunAngleZByKindIndex[];

extern const s32 gVPakkunAnimationIndices[];

extern const s32 gVPakkunMoveVelocities[];

extern const Vec3 gVPakkunLocalPoint;

extern const s32 gVPakkunCoinOffsetsX[];

extern const s32 gVPakkunCoinOffsetsY[];

extern const s32 gVPakkunSecondColliderOffsetsX[];

extern const s32 gVPakkunCoinVelocityXByKind[];

extern const s32 gVPakkunSecondColliderOffsetsY[];

extern const s32 gVPakkunCenterOffsetsY[];

extern const s32 gVPakkunTileCheckOffsetsX[];

extern const s32 gVPakkunTileCheckOffsetsY[];

extern const s32 gVPakkunCenterOffsetsX[];

extern const s32 gVPakkunCoinVelocityYByKind[];

extern const ColliderParams gVPakkunColliderParams;

extern const s16 gVPakkunNodeAngleXTargets[];

extern ProcessKindRecord gKindRecord23;

extern ProcessKindRecord gKindRecord24;

extern ProcessKindRecord gKindRecord25;

extern ProcessKindRecord gKindRecord26;

class Process;

BOOL LoadVPakkunFiles(void);

Process *CreateVPakkunKind26(void);

Process *CreateVPakkun(void);

Process *CreateVPakkunKind24(void);

Process *CreateVPakkunKind23(void);
