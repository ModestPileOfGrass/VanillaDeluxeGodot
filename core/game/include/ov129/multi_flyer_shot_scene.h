#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"

struct KindTableRecord;

class Process;

class MultiPieceScene;

extern const u8 gBonusSparkImageIndices[];
extern const u16 gContactSparkImageFrameCounts[];
extern const u8 gContactSparkImageIndices[];
extern const u8 gBonusPuffImageIndices[];

// ENDING counts the end timer down.
#define MULTI_FLYER_SHOT_SCENE_STATE_SETUP 0

#define MULTI_FLYER_SHOT_SCENE_STATE_PLAY 1

#define MULTI_FLYER_SHOT_SCENE_STATE_ENDING 2

#define MULTI_FLYER_BONUS_INDEX_NONE 255

#define MULTI_FLYER_STATE_ENTER_RANDOM_PATTERN 0

#define MULTI_FLYER_STEP_START 0

#define MULTI_FLYER_SWEEP_STEP_MOVE 1

#define MULTI_FLYER_SWEEP_STEP_PAUSE 2

#define MULTI_FLYER_SWEEP_STEP_UNTIL_OFF_SCREEN 3

#define MULTI_FLYER_ORBIT_STEP_UNTIL_REPEATS_END 1

#define MULTI_FLYER_ORBIT_STEP_UNTIL_OFF_SCREEN 2

#define MULTI_FLYER_WAVE_STEP_UNTIL_OFF_SCREEN 1

#define MULTI_FLYER_WAVE_STEP_REMOVE 2

#define BONUS_FLYER_INDEX_NONE 255

#define FLYER_MARKER_TILT_EASE_INCREASE_ANGLE 1

#define FLYER_MARKER_TILT_EASE_DECREASE_ANGLE 2

#define FLYER_MARKER_TILT_EASE_DONE 3

#define SHOT_STATE_UNTIL_GRABBED_THEN_ENTER_DRAG 0

#define SHOT_STATE_DRAG_THEN_LAUNCH_ON_RELEASE 1

#define SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE 2

#define SHOT_STATE_REMOVE_SHOT 3

#define BONUS_STATE_SHOW_AND_ENTER_FOLLOW 0

#define BONUS_STATE_FOLLOW_FLYER 1

#define BONUS_STATE_FLOAT_AWAY_THEN_ADD_BONUS 2

#define FLYER_MARKER_STATE_FOLLOW_FLYER_TILT 0

class MultiFlyerShotScene;

typedef void (MultiFlyerShotScene::*MultiFlyerShotSceneFn)(s32);

extern const s32 gBonusSparkVelocityXs[];
extern const s32 gBonusSparkVelocityYs[];

struct Bonus {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ s32 mFloatStartPosX;
    /* 10 */ s32 mFloatStartPosY;
    /* 14 */ u16 mPuffFrames;
    /* 16 */ u8 pad_16[0x2];
    /* 18 */ u8 mIsActive;
    /* 19 */ u8 mIsShown;
    /* 1a */ u8 mState;
    /* 1b */ u8 mFlyerIndex;
};

struct BonusSpark {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u8 pad_10[0x2];
    /* 12 */ u16 mImageShownFrames;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mSequenceIndex;
    /* 17 */ u8 mIsGravityUp;
};

struct FlyerShotParticle {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mSpeed;
    /* 0c */ u16 mImageShownFrames;
    /* 0e */ u16 mAngle;
    /* 10 */ u8 mIsActive;
    /* 11 */ union {
        u8 mImageVariant;
        u8 mIsSparkShown;
    };
    /* 12 */ union {
        u8 mIsPuffShown;
        u8 mImageIndex;
    };
    /* 13 */ u8 mSequenceIndex;
};

struct FlyerMarker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mAngle;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mState;
    /* 0e */ u8 mFlyerIndex;
    /* 0f */ u8 mIsShown;
    /* 10 */ u8 mTiltEaseState;
    /* 11 */ u8 pad_11[0x3];
};

struct MultiFlyer {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ u8 pad_0c[0x4];
    /* 10 */ s32 mAmplitude;
    /* 14 */ s32 mCenterPosY;
    /* 18 */ s32 mPlayingSoundId;
    /* 1c */ u16 mTimer;
    /* 1e */ u16 mAngle;
    /* 20 */ u16 mAngleStep;
    /* 22 */ u8 mIsActive;
    /* 23 */ u8 mIsShown;
    /* 24 */ u8 mState;
    /* 25 */ u8 mStep;
    /* 26 */ u8 mDirection;
    /* 27 */ u8 mRepeatsRemaining;
    /* 28 */ u8 mBonusIndex;
    /* 29 */ u8 mMarkerIndex;
    /* 2a */ u8 pad_2a[0x2];
};

struct MultiShot {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ s32 mGrabOffsetX;
    /* 14 */ s32 mGrabOffsetY;
    /* 18 */ s32 mPrevPosX;
    /* 1c */ s32 mPrevPosY;
    /* 20 */ s32 mSpeed;
    /* 24 */ s32 mAcceleration;
    /* 28 */ s32 mScale;
    /* 2c */ s32 mPlayingSoundId;
    /* 30 */ s32 mDragDistance;
    /* 34 */ u16 mAimAngle;
    /* 36 */ u16 mUnk_36;
    /* 38 */ u8 mIsActive;
    /* 39 */ u8 mState;
    /* 3a */ u8 mIsShown;
    /* 3b */ u8 mSentAwayCount;
    /* 3c */ u8 mPlayerIndex;
    /* 3d */ u8 mWasReflected;
    /* 3e */ u8 pad_3e[0x2];
};

struct MultiScorePopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u16 mScore;
    /* 0e */ u16 mTimer;
    /* 10 */ u8 mPlayerIndex;
    /* 11 */ u8 pad_11[0x3];
};

struct MultiBurstEntry {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u16 mScore;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mImageIndex;
    /* 0e */ u8 mIsShown;
    /* 0f */ u8 mPlayerIndex;
    /* 10 */ u8 pad_10[0x4];
};

extern MultiFlyerShotSceneFn gMultiFlyerMarkerStateAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiFlyerWaveStepAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiBonusStateAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiFlyerOrbitStepAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiFlyerStateAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiFlyerSweepStepAdvanceFuncs[];
extern MultiFlyerShotSceneFn gMultiShotStateAdvanceFuncs[];
extern const s32 gSweepRowPosYs[];
extern const s32 gMultiScoreBySentAwayCount[];

class MultiFlyerShotScene : public LiveScene {
public:
    MultiFlyerShotScene() {}
    virtual ~MultiFlyerShotScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void AddBonusSparks(s32 bonusIndex);
    void DrawBonusSparks();
    void AdvanceBonusSparks();
    void ClearBonusSparks();
    void AddContactSparks(s32 firstShotIndex, s32 secondShotIndex);
    void DrawContactSparks();
    void AdvanceContactSparks();
    void ClearContactSparks();
    void AddBonusPuff(s32 bonusIndex);
    void DrawBonusPuffs();
    void AdvanceBonusPuffs();
    void ClearBonusPuffs();
    void AdvanceTiltEase(s32 markerIndex);
    void RefreshTiltEaseState(s32 markerIndex);
    void FollowFlyerAndRefreshTilt2(s32 markerIndex);
    void FollowFlyerAndRefreshTilt(s32 markerIndex);
    void DrawFlyerMarkers();
    void AdvanceFlyerMarkers();
    u8 AddFlyerMarker(s32 flyerIndex);
    void ClearFlyerMarkers();
    void AdvanceBackgroundScroll();
    void ResetBackgroundScroll();
    void AdvanceFloatAwayThenAddBonus(s32 bonusIndex);
    void AdvanceFollowFlyer(s32 bonusIndex);
    void ShowAndEnterFollowState(s32 bonusIndex);
    void StartBonusFloatAway(s32 flyerIndex, s32 bonusIndex);
    void RemoveBonusOfFlyer(s32 flyerIndex, s32 bonusIndex);
    void AddScorePopup(s32 popupHorizontal, s32 popupVertical, s32 score, u8 playerIndex);
    void DrawBonuses();
    void AdvanceBonuses();
    u8 AddBonus(s32 flyerIndex);
    void ClearBonuses();
    void DrawSecondsRemaining();
    void AdvanceSecondsRemaining();
    void StartCountdown();
    void ResetCountdown();
    void RemoveFlyer(s32 flyerIndex);
    void AdvanceWaveUntilOffscreen(s32 flyerIndex);
    void StartWave(s32 flyerIndex);
    void AdvanceWave(s32 flyerIndex);
    void AdvanceOrbitUntilOffscreen(s32 flyerIndex);
    void AdvanceOrbitUntilRepeatsEnd(s32 flyerIndex);
    void StartOrbit(s32 flyerIndex);
    void AdvanceOrbit(s32 flyerIndex);
    void AdvanceSweepUntilOffscreen(s32 flyerIndex);
    void AdvanceSweepPause(s32 flyerIndex);
    void AdvanceSweepMove(s32 flyerIndex);
    void StartSweep(s32 flyerIndex);
    void AdvanceSweep(s32 flyerIndex);
    void EnterRandomPatternState(s32 flyerIndex);
    void RemoveFlyerAndAddBurstIfShotNear(s32 flyerIndex);
    void DrawFlyers();
    void AdvanceFlyers();
    void StartFlyerWhenBelowLimit();
    void ClearFlyers();
    void DrawBursts();
    void AdvanceBurstsThenAddScore();
    void AddBurst(s32 burstHorizontal, s32 burstVertical, s32 playerIndex, s32 score);
    void EnterEndStateWhenSecondsRunOut();
    void DrawScorePopups();
    void AdvanceScorePopups();
    void ClearBandNearFixedPointOrReflected(s32 playerIndex);
    void PlotBg2Block(s32 plotHorizontal, s32 pixelRow, s32 colorIndex, s32 playerIndex);
    void RefreshBandLinesIfBandShot(s32 shotIndex);
    void RefreshBandLines(s32 shotIndex);
    void ClearShotFlags();
    void DrawThrownShots();
    void AdvanceThrownShots();
    void AdvanceUntilGrabbedThenEnterDrag(s32 shotIndex);
    void AdvanceDragThenLaunchOnRelease(s32 shotIndex);
    void AdvanceFlightThenEnterRemove(s32 shotIndex);
    void RemoveShot(s32 shotIndex);
    void ReflectOffOtherFlyingShots(s32 shotIndex);
    void AddShotWhenTimerEnds();
    void ResetPoolsAndTimers();
    void SetCounterLayout();

    /* c0 */ MultiScorePopup mScorePopups[10];
    /* 188 */ MultiShot mShots[48];
    /* d88 */ MultiBurstEntry mBursts[10];
    /* e50 */ MultiFlyer mFlyers[10];
    /* 1008 */ Bonus mBonuses[8];
    /* 10e8 */ FlyerMarker mFlyerMarkers[10];
    /* 11b0 */ FlyerShotParticle mBonusPuffs[64];
    /* 16b0 */ FlyerShotParticle mContactSparks[64];
    /* 1bb0 */ s32 mBackgroundScroll;
    /* 1bb4 */ s32 mBackgroundScrollPerCall;
    /* 1bb8 */ BonusSpark mBonusSparks[40];
    /* 1f78 */ EntriesAndCounters mEntriesAndCounters;
    /* 2074 */ s32 mState;
    /* 2078 */ s32 mBandLineError;
    /* 207c */ u16 mEndTimer;
    /* 207e */ u16 mNextShotTimers[2];
    /* 2082 */ u16 mHasAddedShot;
    /* 2084 */ u16 mFlyerTimer;
    /* 2086 */ u8 mBandShotNumbers[2];
    /* 2088 */ u8 mSecondsRemaining;
    /* 2089 */ u8 mSecondFrames;
    /* 208a */ u8 mIsCountdownShown;
    /* 208b */ u8 mIsCountdownStarted;
};

Process *CreateMultiFlyerShotScene(void);

extern s32 gMultiFlyerShotSceneArchiveSlots[];
extern KindTableRecord gMultiFlyerShotSceneRecord;
