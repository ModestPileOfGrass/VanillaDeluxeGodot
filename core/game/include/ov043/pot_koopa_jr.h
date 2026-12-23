#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

struct TileBoundsRecord;

// Values of mStep in AdvancePotSequence.
#define POT_KOOPA_JR_POT_SOUND_THEN_ANIMATION 0

#define POT_KOOPA_JR_POT_COUNT_RESTARTS 1

#define POT_KOOPA_JR_POT_EXPAND_UNTIL_END 2

#define POT_KOOPA_JR_POT_UNTIL_END_BREAK_POT 3

extern const u8 gBoneModelIndex[8];
extern const TileBoundsRecord gTopBounds;
extern const s16 gBoneStartRotation[7][3];

void ResetFollowXAndHoldTimer(void);
void ClearShakesWrapper(void);

extern ProcessKindRecord gKindRecord116;

class Process;

extern const u8 gTiltCounts[4];
extern const u8 gTiltTimers[4];
extern const s16 gTiltAmplitude[4];
extern const s16 gTiltCenterAngle[4];

BOOL LoadThirdKindFiles();

BOOL LoadKoopaJrFilesAndObjVramFiles(void);

BOOL LoadPotKoopaJrFiles(void);

Process *CreatePotKoopaJr(void);

class PotKoopaJr;

typedef BOOL (PotKoopaJr::*PotKoopaJrFn)(s32);

extern const s32 gBonePeakHeight[7];
extern const s32 gBoneFrameCounts[8];
extern const s32 gBoneStartOffset[7][3];

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

class ParabolaSet {
public:
    ParabolaSet();
    ~ParabolaSet();
    BOOL AdvanceParabola(Vector *position, s32 index);
    void ResetParabola(Vector *targetPtr, Vector *startPtr, s32 index, s32 peakHeight, s32 frameCount);

    /* 00 */ Vector mTarget;
    /* 10 */ s32 mHeightFactor[7];
    /* 2c */ s32 mLastHeight[7];
    /* 48 */ s32 mHorizontalSpeedPerCall[7];
    /* 64 */ s32 mVerticalSpeedPerCall[7];
    /* 80 */ s32 mFrameCounts[7];
    /* 9c */ s32 mElapsedFrames[7];
};

class PotKoopaJr : public ReactiveObject {
public:
    PotKoopaJr() {}
    virtual ~PotKoopaJr() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceTiltBonesUntilPlayerNear(s32 funcArgument);
    void RefreshNodePosition();
    BOOL AdvanceCurrentFunc(s32 funcArgument);
    BOOL AdvanceCreateKoopaJr(s32 funcArgument);
    BOOL AdvanceUntilSignaled(s32 funcArgument);
    BOOL AdvanceRotateToSecondAngle(s32 funcArgument);
    BOOL AdvanceAnimationBeforeSecondAngle(s32 funcArgument);
    BOOL AdvancePotSequence(s32 funcArgument);
    BOOL AdvanceRotateToFirstAngle(s32 funcArgument);
    BOOL AdvanceFlyBones(s32 funcArgument);
    BOOL AdvanceAnimationBeforeFlyBones(s32 funcArgument);
    BOOL SetCurrentFunc(PotKoopaJrFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mPotModel;
    /* 49c */ ModelRenderAnimation mKoopaJrModel;
    /* 544 */ ModelRenderAnimation mUnk_544;
    /* 5ec */ ModelRender mBoneModels[5];
    /* 8bc */ AnimationHolderBase mKoopaJrNsbva;
    /* 8d4 */ u8 pad_8d4[8];
    /* 8dc */ ParabolaSet mBoneParabolas;
    /* 994 */ Vector mNodePosition;
    /* 9a4 */ s32 mNodeEmitterEntry;
    /* 9a8 */ s32 mFirstEmitterEntry;
    /* 9ac */ s32 mSecondEmitterEntry;
    /* 9b0 */ u16 mNodeEmitterFrames;
    /* 9b2 */ u8 pad_9b2[2];
    /* 9b4 */ Vector mKoopaJrPos;
    /* 9c4 */ Rotation mKoopaJrRotation;
    /* 9d0 */ Vector mKoopaJrScale;
    /* 9e0 */ s32 mVisibilityFrame;
    /* 9e4 */ Vector mBonePositions[7];
    /* a54 */ Rotation mBoneRotations[7];
    /* aa8 */ Vector mBoneTarget;
    /* ab8 */ PotKoopaJrFn mCurrentFunc;
    /* ac0 */ s16 mCurrentFuncStep;
    /* ac2 */ s16 mStep;
    /* ac4 */ s16 mStateCounter;
    /* ac6 */ s16 mUnk_ac6;
    /* ac8 */ u8 mTiltIndex;
    /* ac9 */ u8 mPrevTiltIndex;
    /* aca */ u8 mTimer;
    /* acb */ u8 mTiltCount;
    /* acc */ u8 mPotHidden;
    /* acd */ u8 mSignaled;
    /* ace */ u8 mBonesShown;
    /* acf */ u8 pad_acf[1];
};
