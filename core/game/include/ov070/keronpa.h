#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

Process *CreateKeronpa(void);

extern ProcessKindRecord gKeronpaRecord;

class Collider;

class Keronpa;

typedef BOOL (Keronpa::*KeronpaFn)(s32);

// Keronpa: the stem of the file /enemy/keronpa.nsbca this object loads.
class Keronpa : public ReactiveObject {
public:
    virtual ~Keronpa() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    BOOL AdvanceFall(s32 funcArgument);
    BOOL AdvanceBurst(s32 funcArgument);
    BOOL AdvanceShootSegment(s32 funcArgument);
    BOOL AdvanceChase(s32 funcArgument);
    void UpdateChaseVelocity();
    u16 RefreshAimAngle();
    void WriteOffsetToNearestPlayer(PlaneVector *offset);
    void InitTrail();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(KeronpaFn newFunc, s32 funcArgument);
    KeronpaFn GetAdvanceShootSegmentFromDrawObject();  // PORT: by value, was a reference to a temporary
    KeronpaFn GetAdvanceChaseFromAdvanceShootSegment();  // PORT: by value, was a reference to a temporary
    KeronpaFn GetAdvanceShootSegmentFromAdvanceChase();  // PORT: by value, was a reference to a temporary

    /* 3f4 */ ModelRenderAnimation mKeronpaNsbmdAndNsbca;
    /* 49c */ ModelRender mKeronpaBodyNsbmd;
    /* 52c */ AnimationHolderBase mKeronpaBodyNsbtp;
    /* 544 */ u8 pad_544[8];
    /* 54c */ PlaneVector mTrail[64];
    /* 84c */ KeronpaFn mCurrentFunc;
    /* 854 */ u16 mAimAngle;
    /* 856 */ s8 mCurrentFuncStep;
    /* 857 */ u8 mSegmentsRemaining;
    /* 858 */ u8 mTrailIndex;
    /* 859 */ u8 mSegmentSpacing;
    /* 85a */ u8 mTimer;
    /* 85b */ u8 mBodyPatternFrames;
};

extern const ColliderParams gKeronpaColliderParams;
