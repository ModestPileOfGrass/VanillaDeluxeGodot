#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Sanbo;

typedef BOOL (Sanbo::*SanboFn)(s32);

extern const s16 gSanboVelocityXBySegmentCount[9][2];

extern const s32 gSegmentVelocityOffsets[9][2];

class Sanbo : public ReactiveObject {
public:
    Sanbo() {}
    virtual ~Sanbo() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual BOOL AdvanceSoundStartedFlightState();
    virtual void UpdateScalePulse();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToSpinJumpContact();
    virtual void ReactToBlueShellSlide();
    BOOL IsSegmentOutOfBounds(s32 segmentIndex);
    BOOL TrySetContactSegment(Collider *collider);
    s8 ComputeSegmentIndexOfCollider(Collider *collider);
    void RemoveContactSegmentOrDefeat();
    void StartSoundStartedFlight();
    void StartDefeatedFlight();
    BOOL AdvanceMoveSwayAndFall(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(SanboFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mSegmentModels[9];
    /* 904 */ Vector mSegmentOffsets[9];
    /* 994 */ Collider mSegmentColliders[9];
    /* fc4 */ SanboFn mCurrentFunc;
    /* fcc */ SanboFn mPrevFunc;
    /* fd4 */ ColliderParams mColliderParams;
    /* ff0 */ u16 mRemovedSegmentBits;
    /* ff2 */ u16 mOutOfBoundsMask;
    /* ff4 */ u16 mFallingMask;
    /* ff6 */ u16 mAllSegmentsMask;
    /* ff8 */ u8 mWasOnGround;
    /* ff9 */ u8 mSegmentCount;
    /* ffa */ s8 mCurrentFuncStep;
    /* ffb */ s8 mContactSegmentIndex;
    /* ffc */ PlaneVector mSegmentVelocities[9];
    /* 1068 */ s32 mSegmentLandingY[9];
    /* 108c */ u8 mUnk_108c[9];
    /* 1095 */ u8 mSegmentSwayFrames[9];
    /* 109e */ s16 mSegmentAngleY[9];
};

extern ProcessKindRecord gSanboRecord;

class Process;

class FSnake;

typedef BOOL (FSnake::*FSnakeFn)(s32);

extern const s16 gSanboAngleYTargetBySign[2];

extern const TileBoundsRecord gSanboTopBounds;

extern const TileBoundsRecord gSanboSideBounds;

extern const ColliderParams gSanboColliderParams;

BOOL LoadSanboFiles(void);

Process *CreateSanbo(void);

void ResolveSegmentContact(Collider *ownCollider, Collider *otherCollider);
