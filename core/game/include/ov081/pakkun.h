#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadPakkunFiles(void);

Process *CreateLargePakkun(void);

Process *CreateSmallPakkun(void);

extern ProcessKindRecord gSmallPakkunRecord;
extern ProcessKindRecord gLargePakkunRecord;

class ReactiveObject;

class Pakkun;

typedef BOOL (Pakkun::*PakkunFn)(s32);

class Pakkun : public ReactiveObject {
public:
    virtual ~Pakkun() {}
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
    BOOL AdvanceShrinkCreateThenEnd(s32 funcArgument);
    BOOL AdvanceFaceUntilAnimationEnds(s32 argument);
    BOOL AdvanceRotateAndAddProjectile(s32 funcArgument);
    void RefreshColliderNodePosition();
    void RefreshNodeOffsetPosition();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(PakkunFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mPakkunNsbmdAndNsbca;
    /* 49c */ PakkunFn mCurrentFunc;
    /* 4a4 */ Collider mSecondCollider;
    /* 554 */ ColliderParams mColliderParams;
    /* 570 */ Vector mNodeOffsetPosition;
    /* 580 */ Vector mColliderNodePosition;
    /* 590 */ u8 pad_590;
    /* 591 */ u8 mCreateRemaining;
    /* 592 */ u8 mHasProjectileContact;
    /* 593 */ u8 mIsOutsideView;
    /* 594 */ u8 mProjectileContactCount;
    /* 595 */ s8 mCurrentFuncStep;
    /* 596 */ u8 pad_596[2];
};

extern const ColliderParams gPakkunColliderParams;
extern const TileBoundsRecord gPakkunBoundsRecord;
extern const Vec3 gPakkunNodePositionOffset;
extern const Vec3 gPakkunColliderNodeOffset;
extern const s16 gPakkunAngleYPerCallByFacing[2];
extern const s16 gAngleYStopByFacing[2];
