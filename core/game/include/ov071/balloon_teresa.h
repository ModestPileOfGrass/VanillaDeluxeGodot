#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

class WorldObject;

struct ProcessKindRecord;

class Process;

BOOL LoadBalloonTeresaObjVramFiles(void);

BOOL LoadBalloonTeresaFiles(void);

Process *CreateModelBalloonTeresa(void);

Process *CreateBalloonTeresa(void);

extern ProcessKindRecord gBalloonTeresaRecord;
extern ProcessKindRecord gModelBalloonTeresaRecord;

class Collider;

class BalloonTeresa;

typedef BOOL (BalloonTeresa::*BalloonTeresaFn)();

// BalloonTeresa: teresa is the Japanese name of the Boo.
class BalloonTeresa : public AnimatedModelObject {
public:
    virtual ~BalloonTeresa() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL TryRequestEndOutOfEndBounds();
    BOOL AdvanceGrowWhileApproaching();
    BOOL AdvanceShrinkOnFlag();
    BOOL AdvanceApproachSlotObject();
    void UpdateApproachInsideRect();
    void UpdateApproachSlotObject();
    void UpdateScaleAndCollider(s32 scaleRequest);
    BOOL AdvanceTowardSlotObject();
    void UpdateGrowSound();
    void UpdateShrinkSound();
    void UpdateShrinkEmitters();
    void UpdateGrowEmitters();
    BOOL TryClampPosIntoConfineRect();
    BOOL IsObjectInConfineRect(WorldObject *object);
    BOOL TryFinishRotation();
    BOOL IsInsideViewBounds();
    void SkipApproachIfSeqVariablePositive();
    void AdvanceImageSequence();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(BalloonTeresaFn *newFuncEntry);

    /* 4bc */ AnimationHolder mBalloonTeresaNsbtp;
    /* 4e8 */ s32 mColliderOffsetHorizontal;
    /* 4ec */ s32 mColliderOffsetVertical;
    /* 4f0 */ s32 mColliderSizeHorizontal;
    /* 4f4 */ s32 mColliderSizeVertical;
    /* 4f8 */ Vector mNodeOffset;
    /* 508 */ Vector mUnk_508;
    /* 518 */ Vector mShrinkEmitterPos;
    /* 528 */ Vector mGrowEmitterPos;
    /* 538 */ Vector mUnk_538;
    /* 548 */ BalloonTeresaFn *mCurrentFuncEntry;
    /* 54c */ s32 mUnk_54c;
    /* 550 */ s32 mUniformScale;
    /* 554 */ s32 mSineOffset;
    /* 558 */ s32 mGrowSoundTimer;
    /* 55c */ u8 pad_55c[4];
    /* 560 */ s32 mKind;
    /* 564 */ s32 mUsesModel;
    /* 568 */ u32 mSpeedTableIndex;
    /* 56c */ s32 mCreationParamNibble;
    /* 570 */ s32 mIsConfinedToRect;
    /* 574 */ s32 mFirstShrinkEmitterHandle;
    /* 578 */ s32 mSecondShrinkEmitterHandle;
    /* 57c */ s32 mFirstGrowEmitterHandle;
    /* 580 */ s32 mSecondGrowEmitterHandle;
    /* 584 */ s32 mThirdGrowEmitterHandle;
    /* 588 */ s32 mFourthGrowEmitterHandle;
    /* 58c */ s32 mUnk_58c;
    /* 590 */ s32 mUnk_590;
    /* 594 */ s16 mSineAngle;
    /* 596 */ u16 mUnk_596;
    /* 598 */ u16 mSequenceKind;
    /* 59a */ u16 mShrinkSoundTimer;
    /* 59c */ u16 mSequenceIndex;
    /* 59e */ u16 mImageIndex;
    /* 5a0 */ u16 mImageShownFrames;
    /* 5a2 */ u16 mIsRotating;
    /* 5a4 */ u16 mIsApproachSkipped;
    /* 5a6 */ u16 mRotateTimer;
    /* 5a8 */ u16 mStopTimer;
    /* 5aa */ u8 mTargetOffsetIndex;
    /* 5ab */ u8 mStopKind;
    /* 5ac */ u8 mConfineRectId;
    /* 5ad */ s8 mCurrentFuncStep;
    /* 5ae */ u8 pad_5ae[2];
};

// ModelBalloonTeresa: the BalloonTeresa of kind 0x2a; creation takes the branch that sets mUsesModel to 1.
class ModelBalloonTeresa : public BalloonTeresa {
public:
    virtual ~ModelBalloonTeresa() {}
};

extern const ColliderParams gBalloonTeresaColliderParams;
extern const s32 gTargetOffsetByIndex[];
extern const s32 gMaxSpeedVertical[];
extern const s32 gAccelPerCallHorizontal[];
extern const s32 gAccelPerCallHorizontalDiagonal[];
extern const s32 gMaxSpeedHorizontal[];
extern const s32 gMaxSpeedHorizontalDiagonal[];
extern const s32 gAccelPerCallVertical[];
extern const s16 gRotationPerCallSlow[];
extern const s16 gRotationLimitFast[];
extern const s16 gRotationPerCallFast[];
extern const s16 gRotationLimitSlow[];
extern const u16 gImageSequenceNormal[];
extern const u16 gImageSequenceRotate[];
extern BalloonTeresaFn gBalloonTeresaGrowFuncEntry;
extern BalloonTeresaFn gBalloonTeresaDefaultFuncEntry;
extern BalloonTeresaFn gBalloonTeresaShrinkFuncEntry;
