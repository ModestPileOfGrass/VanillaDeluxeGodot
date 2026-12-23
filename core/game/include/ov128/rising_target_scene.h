#pragma once

#include "types.h"
#include "ov128/common.h"

#define RISING_TARGET_STATE_GAIN_RISE 1

#define RISING_TARGET_STATE_GAIN_PRESSED 3

#define RISING_TARGET_STATE_PENALTY_RISE 4

#define RISING_TARGET_STATE_PENALTY_PRESSED 6

class RisingTarget {
public:
    ~RisingTarget();
    void EnterPressedState();
    BOOL IsPenaltyPressed(s32 touchIndex);
    BOOL IsGainPressed(s32 touchIndex);
    BOOL IsPressedWithinRadius(s32 touchIndex);
    void Draw();
    void Advance();
    BOOL TryStartRise(s32 kind);
    void StartParticlesAndScorePopup(s32 touchIndex, s32 scoreChange);
    void Reset(PlaneVector *homePos);
    RisingTarget();

    /* 00 */ PlaneVector mHomePos;
    /* 0c */ PlaneVector mOffset;
    /* 18 */ s32 mStateFrames;
    /* 1c */ s32 mState;
    /* 20 */ PlaneVector mParticlePositions[3];
    /* 44 */ PlaneVector mParticleVelocities[3];
    /* 68 */ s32 mParticleFramesRemaining;
    /* 6c */ PlaneVector mScorePopupPos;
    /* 78 */ s32 mScorePopupFramesRemaining;
    /* 7c */ s32 mUnk_7c;
    /* 80 */ s32 mScoreChange;
    /* 84 */ s32 mLowerTimer;
    /* 88 */ u8 mIsFast;
    /* 89 */ u8 pad_89[0x3];
};

class ParticlePool {
public:
    void Draw();
    void Advance();
    void AddBurst(PlaneVector *burstPos);
    void Clear();

    /* 000 */ PlaneVector mPositions[40];
    /* 1e0 */ PlaneVector mVelocities[40];
    /* 3c0 */ s32 mLifeFrames[40];
    /* 460 */ s32 mImageIndices[40];
    /* 500 */ u8 mActiveFlags[40];
    /* 528 */ u16 mAngles[40];
};

class Pile {
public:
    void SetDropPosX(s32 dropColumn);
    void AddDrop();
    void Draw();
    void Advance();
    void Clear();

    /* 000 */ PlaneVector mPositions[40];
    /* 1e0 */ PlaneVector mTargetPositions[40];
    /* 3c0 */ PlaneVector mVelocities[40];
    /* 5a0 */ s32 mUnk_5a0[40];
    /* 640 */ u8 mActiveFlags[40];
    /* 668 */ u8 mLandedFlags[40];
    /* 690 */ u8 mVanishFlags[40];
    /* 6b8 */ s32 mDropPosX;
    /* 6bc */ s32 mDropCount;
    /* 6c0 */ ParticlePool mParticlePool;
};

class RisingTargetScene;

struct KindTableRecord;

typedef void (RisingTargetScene::*RisingTargetSceneFn)();

extern KindTableRecord gRisingTargetSceneRecord;

class RisingTargetScene : public ValueTableScene {
public:
    virtual ~RisingTargetScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void AdvanceTargets();
    void ReportScoreAndEnterAdvanceTargets();
    void AdvanceResultTimer();
    void StartResultTimer();
    void AdvanceEndTimer();
    void StartEndTimer();
    void AdvanceRound();
    void StartRound();
    void AdvanceCountdown();
    void StartCountdown();
    void DrawSecondsRemaining();
    void DrawCountdown();

    /* 2520 */ RisingTarget mTargets[20];
    /* 3010 */ Pile mPile;
    /* 3c48 */ s32 mCountdownRemaining;
    /* 3c4c */ s32 mRoundFramesRemaining;
    /* 3c50 */ s32 mEndTimer;
    /* 3c54 */ s32 mResultTimer;
    /* 3c58 */ s32 mScore;
    /* 3c5c */ s32 mShownTopValue;
    /* 3c60 */ RisingTargetSceneFn mHandlerFunc;
};

class Process;

Process *CreateRisingTargetScene();
