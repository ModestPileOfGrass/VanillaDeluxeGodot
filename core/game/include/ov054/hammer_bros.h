#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ColliderParams;

struct TileBoundsRecord;

struct ProcessKindRecord;

extern const ColliderParams gHammerBrosColliderParams;

void HammerBrosWriteNodeRotationY(NNSG3dRS *renderState);

extern const TileBoundsRecord gHammerBrosUndersideBounds;
extern const s16 gHammerBrosProjectileAngleYByFacing[2];
extern const u16 gHammerBrosRiseTimerByIndex[4];
extern const s32 gHammerBrosJumpVelocityByIndex[3];
extern const TileBoundsRecord gHammerBrosTopBounds;
extern const TileBoundsRecord gHammerBrosSideBounds;
extern const u16 gHammerBrosPaletteOffsetByIndex[2];
extern const s32 gHammerBrosThrowOffsetXByFacing[2];
extern const s32 gHammerBrosThrowOffsetZByFacing[2];
extern ProcessKindRecord gHammerBrosRecord;

class Process;

class HammerBros;

void NopCourseScene(void);

BOOL LoadHammerBrosFilesAndTexPlttBase(void);

Process *CreateHammerBros(void);

void ReleaseFilesAndCombineCourseBits(void);

class Collider;

class HammerBros;

typedef BOOL (HammerBros::*HammerBrosFn)();

extern HammerBrosFn gHammerBrosFuncEntry;

class HammerBros : public AnimatedModelObject {
public:
    HammerBros() {}
    virtual ~HammerBros() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void StartKnockedUpward();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void NotifyBeforeDraw();
    virtual void RefreshNodePositionsAfterDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback);
    void SetRenderObjectUser(void *user);
    BOOL AdvanceJumpAndThrowHammers();
    void AdvanceRotationToFacing();
    void RefreshFacing();
    void AdvanceNodeAngle();
    s32 FindPendingThrow();
    s32 TakeDueThrow();
    void UpdateThrowTimers();
    void AddPendingThrow(s32 initialTimer);
    void CreateRandomContent();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(HammerBrosFn *newFuncEntry);

    /* 4bc */ ModelRender mProjectileModel;
    /* 54c */ HammerBrosFn *mCurrentFuncEntry;
    /* 550 */ Vector mThrowNodePos;
    /* 560 */ Vector mProjectilePos;
    /* 570 */ Rotation mProjectileRotation;
    /* 57c */ s32 mNodeAngleAccumulated;
    /* 580 */ u8 pad_580[4];
    /* 584 */ s32 mUpperLimit;
    /* 588 */ s32 mLowerLimit;
    /* 58c */ s32 mIsHighJump;
    /* 590 */ s16 mNodeAngle;
    /* 592 */ u16 mBackAndForthFrames;
    /* 594 */ u16 mJumpTimer;
    /* 596 */ u8 pad_596[2];
    /* 598 */ u16 mThrowHoldTimer;
    /* 59a */ u16 mPaletteIndex;
    /* 59c */ u8 pad_59c[6];
    /* 5a2 */ u16 mThrowTimers[3];
    /* 5a8 */ u8 pad_5a8[6];
    /* 5ae */ u16 mIsRotatingToFacing;
    /* 5b0 */ u16 mIsNodeAngleOverridden;
    /* 5b2 */ u16 mNodeAngleStep;
    /* 5b4 */ u16 mDropKind;
    /* 5b6 */ u16 mThrowStep;
    /* 5b8 */ u16 mThrowsRemaining;
    /* 5ba */ u16 mRiseTimer;
    /* 5bc */ s8 mUnk_5bc;
    /* 5bd */ s8 mCurrentFuncStep;
    /* 5be */ u8 pad_5be[2];
};

extern u16 gHammerBrosTexPlttBase;
