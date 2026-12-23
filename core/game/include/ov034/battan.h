#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct TileBoundsRecord;

struct ColliderParams;

extern const ColliderParams gBattanColliderParams;

class Process;

class Battan;

BOOL LoadBattanFiles(void);

Process *CreateBattan(void);

struct ProcessKindRecord;

class Battan;

typedef BOOL (Battan::*BattanFn)();

#define BATTAN_TILT_ANGLE_FAR_ENOUGH 0x3000

#define BATTAN_TILT_ANGLE_LIMIT 0x4000

// Battan is a Japanese word for the sound of something dropping or slamming flat.
class Battan : public AnimatedModelObject {
public:
    static BattanFn AdvanceJumpThenTiltAndShakeFunc();
    Battan() {}
    virtual ~Battan() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void NudgeUpLight();
    BOOL AdvanceCreateCoinsThenRequestEnd();
    BOOL AdvanceResetYawAndTiltBackToZero();
    BOOL AdvanceTiltedTimerAlternateYaw();
    BOOL AdvanceTiltToLimitAndShakeSlots();
    BOOL AdvanceJumpThenTiltAndShake();
    BOOL AdvanceUntilPlayerNear();
    BOOL AdvanceTiltBackToZero();
    BOOL AdvanceTiltedTimerAlternateDrawYaw();
    BOOL AdvanceTiltToLimitAndCreateEmitters();
    BOOL AdvanceJumpThenTiltToLimit();
    BOOL AdvanceMoveFastUntilPlayerNear();
    BOOL AdvanceFlipFacingAndRotateYaw();
    BOOL AdvancePatrolFlipOrMoveFast();
    BOOL IsTileEmptyAtFacingSide(const TileBoundsRecord *tileBoundsRecord);
    void StartWalkSoundAtAnimationFrames();
    BOOL ResolveTiltedSlotContacts();
    BOOL ResolveTiltedContactWithSlot(s32 slot);
    BOOL ResolveSlotContacts();
    BOOL ResolveSlotContactsAndFlipFacing();
    BOOL ResolveContactWithSlot(s32 slot);
    void BurstAddScoreAndHideForSlot(s32 slot);
    void CreateEmittersAtOffsetPosition();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(BattanFn *newFuncEntry);

    /* 4bc */ s32 mUprightCollider[4];
    /* 4cc */ s32 mTiltedCollider[4];
    /* 4dc */ s32 mTiltedColliderMirror[4];
    /* 4ec */ BattanFn *mCurrentFuncEntry;
    /* 4f0 */ s32 mUnk_4f0;
    /* 4f4 */ s32 mInitialY;
    /* 4f8 */ u32 mCreateParams;
    /* 4fc */ s32 mKind;
    /* 500 */ s32 mStartsStill;
    /* 504 */ s16 mDrawYawOffset;
    /* 506 */ u16 mUnk_506;
    /* 508 */ u16 mPatrolFrames;
    /* 50a */ u8 pad_50a[2];
    /* 50c */ u16 mIsTiltedFarEnough;
    /* 50e */ u8 pad_50e[2];
    /* 510 */ u16 mAlternateIndex;
    /* 512 */ u16 mAlternateFrames;
    /* 514 */ u16 mCoinCreateCount;
    /* 516 */ u16 mIsFastAfterFlip;
    /* 518 */ s8 mCurrentFuncStep;
    /* 519 */ u8 pad_519[3];
};

extern const s16 gBattanAlternateYawStep[];
extern const s32 gBattanFastVelocityByFacing[];
extern const s32 gBattanVelocityByFacing[];
extern const s32 gBattanTileOffsetXByFacing[];
extern const s32 gBattanCoinOffsetXByFacing[];
extern const s32 gBattanPlayerDistanceByIndex[];
extern const TileBoundsRecord gBattanTopBounds;
extern BattanFn gFlipFacingAndRotateYawFuncEntry;
extern BattanFn gTiltedTimerAlternateYawFuncEntry;
extern BattanFn gCreateCoinsThenRequestEndFuncEntry;
extern BattanFn gResetYawAndTiltBackToZeroFuncEntry;
extern BattanFn gTiltToLimitAndShakeSlotsFuncEntry;
extern BattanFn gJumpThenTiltAndShakeFuncEntry;
extern BattanFn gBattanUntilPlayerNearFuncEntry;
extern BattanFn gTiltBackToZeroFuncEntry;
extern BattanFn gTiltedTimerAlternateDrawYawFuncEntry;
extern BattanFn gPatrolFlipOrMoveFastFuncEntry;
extern BattanFn gTiltToLimitAndCreateEmittersFuncEntry;
extern BattanFn gJumpThenTiltToLimitFuncEntry;
extern BattanFn gMoveFastUntilPlayerNearFuncEntry;
extern const TileBoundsRecord gBattanSideBounds;
extern ProcessKindRecord gBattanRecord;
