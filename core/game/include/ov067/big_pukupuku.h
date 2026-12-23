#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ProcessKindRecord;

class Process;

BOOL LoadBigPukupukuFilesAndTexPlttBase(void);

Process *CreateBigPukupuku(void);

extern ProcessKindRecord gBigPukupukuRecord;

class Collider;

class BigPukupuku;

typedef BOOL (BigPukupuku::*BigPukupukuFn)();

class BigPukupuku : public AnimatedModelObject {
public:
    BigPukupuku() {}
    virtual ~BigPukupuku() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void NotifyBeforeDraw();
    BOOL AdvanceUntilNearestInBoxThenChase();
    BOOL AdvanceVelocityYFromTablesAndMove();
    BOOL ClampHeightToLimit();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(BigPukupukuFn *newFuncEntry);

    /* 4bc */ BigPukupukuFn *mCurrentFuncEntry;
    /* 4c0 */ s32 mVariant;
    /* 4c4 */ s32 mBobKind;
    /* 4c8 */ s32 mIndexBitIndex;
    /* 4cc */ u16 mPaletteIndex;
    /* 4ce */ u8 mChaseState;
    /* 4cf */ u8 mBobTableIndex;
    /* 4d0 */ u8 mTimer;
    /* 4d1 */ s8 mCurrentFuncStep;
    /* 4d2 */ u8 pad_4d2[2];
};

extern const u16 gBigPukupukuTexPlttOffsets[2];
extern const s16 gBigPukupukuAngleYByFacing[2];
extern const s32 gBigPukupukuCornerOffsetXByFacing[2];
extern const s32 gBobVelocityLimitsKindZero[2];
extern const s32 gBobVelocityStepsKindZero[2];
extern const s32 gBigPukupukuVelocityYIncrements[2];
extern const s32 gBigPukupukuVelocityXByFacing[2];
extern const s32 gBigPukupukuHorizontalVelocities[2];
extern const s32 gBobVelocityLimitsKindNonzero[2];
extern const ColliderParams gBigPukupukuColliderParams;
extern u16 gBigPukupukuTexPlttBase;
extern BigPukupukuFn gVelocityYFromTablesFuncEntry;
extern BigPukupukuFn gBigPukupukuHandler;
