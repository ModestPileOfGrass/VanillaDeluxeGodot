#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gSurfaceJumperRecord;

class Collider;

class SurfaceJumper;

typedef BOOL (SurfaceJumper::*SurfaceJumperFn)(s32);

extern const s16 gSurfaceJumperJumpAngleYByFacing[2];
extern const s32 gSurfaceJumperMoveVelocityByFacing[2];
extern const s32 gSurfaceJumperSpeedPerCallByLevel[3];
extern const s32 gSurfaceJumperAngleYStepByLevel[3];
extern const TileBoundsRecord gSurfaceJumperTileBounds;
extern const s32 gSurfaceJumperDiveAccelerations[3];
extern const u16 gSurfaceJumperJumpVelocities[4][2];
extern const s32 gSurfaceJumperMoveVelocitiesByLevel[3][2];
extern const u16 gSurfaceJumperNonChildVelocities[8];
extern const ColliderParams gSurfaceJumperColliderParams;

class SurfaceJumper : public ReactiveObject {
public:
    SurfaceJumper() {}
    virtual ~SurfaceJumper() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToProjectile();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *ownCollider, SlotPlayer *otherObject);
    void AdvanceCurrentFunc(s32 funcArg);
    BOOL AdvanceClearChildAndEnd(s32 funcArgument);
    BOOL AdvanceDefeatedFall(s32 defeatKind);
    BOOL AdvanceJumpArc(s32 funcArgument);
    BOOL AdvanceDiveThenRise(s32 funcArgument);
    BOOL AdvanceMoveBelowSurface(s32 funcArgument);
    BOOL SetCurrentFunc(SurfaceJumperFn newFunc, s32 funcArg);

    /* 3f4 */ ModelRenderAnimation mPukupukuNsbmdAndNsbca;
    /* 49c */ s32 mBosspukuId;
    /* 4a0 */ s32 mActorIndex;
    /* 4a4 */ s32 mIsBosspukuChild;
    /* 4a8 */ s32 mViewLeftX;
    /* 4ac */ s32 mViewRightX;
    /* 4b0 */ s32 mSavedVelocityX;
    /* 4b4 */ SurfaceJumperFn mCurrentFunc;
    /* 4bc */ s16 mCurrentFuncStep;
    /* 4be */ u8 pad_4be[2];
    /* 4c0 */ u16 mLevel;
    /* 4c2 */ u16 mUnk_4c2;
    /* 4c4 */ u8 pad_4c4;
    /* 4c5 */ u8 mUnk_4c5;
    /* 4c6 */ u8 mDefeatKind;
    /* 4c7 */ u8 pad_4c7;
};

Process *CreateSurfaceJumper();
