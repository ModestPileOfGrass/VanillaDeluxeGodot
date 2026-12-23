#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"

struct KindTableRecord;

class Process;

class MultiPairScene;

#define MULTI_RISING_TARGET_STATE_GAIN_LOWER 3

#define MULTI_RISING_TARGET_STATE_PENALTY_RISE 4

#define MULTI_RISING_TARGET_STATE_PENALTY_LOWER 6

class MultiRisingTarget {
public:
    MultiRisingTarget();
    ~MultiRisingTarget();
    void EnterPressedState();
    BOOL IsPenaltyPressed(s32 playerIndex);
    BOOL IsGainPressed(s32 playerIndex);
    BOOL IsPressedWithinRadius(s32 playerIndex);
    void Draw();
    void Advance();
    void StartRise(s32 kind);
    void StartParticlesAndScorePopup(s32 playerIndex, s32 scoreChange);
    void Reset(PlaneVector *homePos);

    /* 00 */ PlaneVector mHomePos;
    /* 0c */ PlaneVector mOffset;
    /* 18 */ s32 mStateFrames;
    /* 1c */ s32 mState;
    /* 20 */ PlaneVector mParticlePositions[3];
    /* 44 */ PlaneVector mParticleVelocities[3];
    /* 68 */ s32 mParticleFramesRemaining;
    /* 6c */ PlaneVector mScorePopupPos;
    /* 78 */ s32 mScorePopupFramesRemaining;
    /* 7c */ s32 mPlayerIndex;
    /* 80 */ s32 mScoreChange;
    /* 84 */ s32 mLowerTimer;
    /* 88 */ u8 mIsFast;
    /* 89 */ u8 pad_89[0x3];
};

class MultiParticlePool {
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

class MultiPile {
public:
    MultiPile();
    ~MultiPile();
    void SetDropPosX(s32 dropColumn);
    void AddDrop();
    void Draw();
    void Advance();
    void Clear();

    /* 000 */ PlaneVector mPositions[40];
    /* 1e0 */ PlaneVector mTargetPositions[40];
    /* 3c0 */ PlaneVector mVelocities[40];
    /* 5a0 */ s32 mDropOrderBySlot[40];
    /* 640 */ u8 mActiveFlags[40];
    /* 668 */ u8 mLandedFlags[40];
    /* 690 */ u8 mVanishFlags[40];
    /* 6b8 */ s32 mDropPosX;
    /* 6bc */ s32 mDropCount;
    /* 6c0 */ MultiParticlePool mParticlePool;
};

class MultiPlayerPiles {
public:
    void SetDropPosXForPlayer(s32 playerIndex, s32 dropColumn);
    void AddDropForPlayer(s32 playerIndex);
    void DrawPiles();
    void AdvancePiles();
    void ClearPiles();

    /* 000 */ MultiPile mPiles[4];
};

class MultiRisingTargetScene;

typedef void (MultiRisingTargetScene::*MultiRisingTargetSceneFn)();

class MultiRisingTargetScene : public LiveScene {
public:
    MultiRisingTargetScene() {}
    virtual ~MultiRisingTargetScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void AdvanceTargets();
    void ShowRankAndEnterAdvanceTargets();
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

    /* 0c0 */ EntriesAndCounters mEntriesAndCounters;
    /* 1bc */ MultiRisingTarget mTargets[20];
    /* cac */ MultiPlayerPiles mPlayerPiles;
    /* 3d8c */ s32 mCountdownRemaining;
    /* 3d90 */ s32 mRoundFramesRemaining;
    /* 3d94 */ s32 mEndTimer;
    /* 3d98 */ s32 mResultTimer;
    /* 3d9c */ MultiRisingTargetSceneFn mHandlerFunc;
};

Process *CreateMultiRisingTargetScene(void);

extern s32 gMultiRisingTargetSceneArchiveSlots[];
extern KindTableRecord gMultiRisingTargetSceneRecord;
extern s32 gMultiPenaltyTouchCount;
