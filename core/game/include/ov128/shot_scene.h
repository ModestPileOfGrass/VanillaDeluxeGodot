#pragma once

#include "types.h"
#include "ov128/common.h"
#include "card_removal_handling.h"
#include "game_info_block_types.h"
#include "block_session_buffer_and_receive.h"

struct KindTableRecord;

extern KindTableRecord gShotSceneRecord;

class Process;

class PieceScene;

#define MOVER_CYCLE_COUNT_LIMIT 2

#define BURST_ENTRY_KIND_ALTERNATE_IMAGES 2

#define DRAG_SHOT_STATE_UNTIL_GRABBED 0

#define DRAG_SHOT_STATE_DRAG_THEN_LAUNCH 1

#define DRAG_SHOT_STATE_FLIGHT 2

#define DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN 4

#define FALLER_ENTRY_STATE_TIMER_THEN_START_FALL 0

#define FALLER_ENTRY_STATE_ACCELERATING_FALL 3

#define FALLER_ENTRY_STATE_ANGLE_TO_MOVE_ANGLE 4

#define FALLER_ENTRY_STATE_SPINNING_AWAY 5

#define FALLER_ENTRY_STATE_TIMER_THEN_BURST 6

#define FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X 0

#define FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X 1

#define FALLER_ENTRY_STEP_ACCELERATE_NEGATIVE_X 2

#define MOVER_STATE_START_IN_RANDOM_DIRECTION 0

#define MOVER_STATE_LEFT_THEN_RIGHT 1

#define MOVER_STATE_RIGHT_THEN_LEFT 2

#define MOVER_STATE_CYCLE_THEN_RESTART 3

#define FLYER_STATE_TIMER_THEN_ENTER 0

#define FLYER_STATE_DESCEND_AND_SWEEP 1

#define FLYER_STATE_SWEEP 2

#define FLYER_STATE_TIMER_THEN_SWEEP 3

#define FLYER_STATE_UNTIL_OFF_SCREEN 4

#define SCROLL_STATE_TIMER_THEN_START 0

#define SCROLL_STATE_UNTIL_TOP 1

#define SCROLL_STATE_UNTIL_X_LIMIT 2

#define SCROLL_STATE_DOWN_THEN_RESTART 3

class ShotScene;

typedef void (ShotScene::*ShotSceneFn)(s32);

struct Rocker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 pad_08[0x8];
    /* 10 */ u16 mAngle;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mIsAngleDecreasing;
    /* 17 */ u8 pad_17[0x1];
};

struct Scroll {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mTimer;
    /* 12 */ u8 mIsActive;
    /* 13 */ u8 mState;
};

struct FallerEntry {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ s32 mDrawOffsetX;
    /* 14 */ s32 mDrawOffsetY;
    /* 18 */ s32 mDrawOffsetLength;
    /* 1c */ s32 mPlayingSoundId;
    /* 20 */ s32 mScale;
    /* 24 */ u16 mAngle;
    /* 26 */ u16 mMoveAngle;
    /* 28 */ u16 mTimer;
    /* 2a */ u8 pad_2a[0x2];
    /* 2c */ u8 mIsActive;
    /* 2d */ u8 mIsShown;
    /* 2e */ u8 pad_2e[0x1];
    /* 2f */ u8 mState;
    /* 30 */ u8 mHasStarted;
    /* 31 */ u8 mStep;
    /* 32 */ u8 pad_32[0x1];
    /* 33 */ u8 mImageIndex;
    /* 34 */ u8 mTargetIndex;
    /* 35 */ u8 mIsEnterSoundDone;
    /* 36 */ u8 mLevel;
    /* 37 */ u8 pad_37[0x1];
};

struct ScorePopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mScore;
    /* 0a */ u16 mTimer;
};

struct Flyer {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ s32 mPlayingSoundId;
    /* 14 */ u16 mTimer;
    /* 16 */ u8 mIsActive;
    /* 17 */ u8 mIsShown;
    /* 18 */ u8 mState;
    /* 19 */ u8 mDirection;
    /* 1a */ u8 mSweepsRemaining;
    /* 1b */ u8 pad_1b[0x1];
};

struct Mover {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u8 mUnk_12;
    /* 13 */ u8 mState;
    /* 14 */ union {
        u8 mIsEndless;
        u8 mTurnPhase;
    };
    /* 15 */ u8 mImageIndex;
    /* 16 */ u8 mSequenceIndex;
    /* 17 */ u8 mIsActive;
    /* 18 */ u8 mIsShown;
    /* 19 */ u8 mStartedMovingRight;
    /* 1a */ u8 mCycleCount;
    /* 1b */ u8 pad_1b[0x1];
};

struct DragShot {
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
    /* 28 */ s32 mPlayingSoundId;
    /* 2c */ s32 mDragDistance;
    /* 30 */ u16 mAngle;
    /* 32 */ u16 mTimer;
    /* 34 */ u8 mIsActive;
    /* 35 */ u8 mState;
    /* 36 */ u8 mIsShown;
    /* 37 */ u8 mSentAwayCount;
};

struct BurstEntry {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u16 mScore;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mImageIndex;
    /* 0e */ u8 mIsShown;
    /* 0f */ u8 mKind;
    /* 10 */ u8 mTargetNumber;
    /* 11 */ u8 pad_11[0x3];
};

struct Target {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 mIsAlive;
    /* 09 */ u8 mIsShown;
    /* 0a */ u8 mImageIndex;
    /* 0b */ u8 pad_0b[0x1];
};

extern ShotSceneFn gMoverStateAdvanceFuncs[];

extern ShotSceneFn gFallerStateAdvanceFuncs[];

extern ShotSceneFn gScrollStateAdvanceFuncs[];

extern const u8 gMoverCycleFrameCounts[];

extern const u8 gMoverCycleImages[];

extern const u8 gMoverRightLimitImages[];

extern const u8 gMoverRightImages[];

extern const u8 gMoverLeftLimitImages[];

extern const u8 gMoverLeftImages[];

extern const s32 gMoverRightLimits[];

extern const s32 gMoverLeftLimits[];

extern const s32 gMoverDirectionStates[];

extern const s32 gMoverStartX[];

extern const s32 gSoundIdBySentAwayCount[];

extern u16 gScoreBySentAwayCount[];

extern ShotSceneFn gFlyerStateAdvanceFuncs[];

extern const s32 gTargetX[];

extern ShotSceneFn gShotStateAdvanceFuncs[];

extern const s32 gFallerColumnX[];

extern u8 gSideEntryFlagsByLevel[];

#define SHOT_SCENE_STATE_RESET_THEN_ENTER_SHOTS 0

#define SHOT_SCENE_STATE_SHOTS_FALLERS_AND_FLYER 1

#define SHOT_SCENE_STATE_TIMER_THEN_START_STATE 2

class ShotScene : public ValueTableScene {
public:
    virtual ~ShotScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void DrawRockers();
    void AdvanceRockers();
    void AddRockers();
    void ClearRockers();
    void AdvanceScrollDownThenRestart(s32 scrollIndex);
    void AdvanceScrollUntilXLimit(s32 scrollIndex);
    void AdvanceScrollUntilTop(s32 scrollIndex);
    void AdvanceScrollTimerThenStart(s32 scrollIndex);
    void AdvanceScrollAndRockers();
    void ResetScroll();
    void ClearScrollActive();
    void DrawTargets();
    void ResetTargets();
    void ClearTargets();
    void DrawFlyer();
    void StartFallerBurstsIfShotNearFlyer(s32 flyerIndex);
    void AdvanceFlyerUntilOffscreen(s32 flyerIndex);
    void AdvanceFlyerTimerThenSweep(s32 flyerIndex);
    void AdvanceFlyerSweep(s32 flyerIndex);
    void AdvanceFlyerDescendAndSweep(s32 flyerIndex);
    void AdvanceFlyerTimerThenEnter(s32 flyerIndex);
    void AdvanceFlyer();
    void StartFlyerIfNoneStarted();
    void DrawBursts();
    void AdvanceBursts();
    void AddBurst(s32 pointX, s32 pointY, s32 kind, s32 score, s32 targetNumber);
    void StartEndStateIfNoTargetAlive();
    void DrawLatestValue();
    void DrawTopValue();
    void DrawScorePopups();
    void AdvanceScorePopups();
    void AddScorePopupAndAddToScore(s32 burstIndex, u16 score);
    void ClearLineShotIfNearFixedPoint();
    void PlotBg2Block(s32 pixelColumn, s32 pixelRow, s32 colorIndex);
    void DrawLinesToShot();
    void DrawMovers();
    void StartMoversCycle(s32 isEndless);
    void AdvanceMoverCycleThenRestart(s32 moverIndex);
    void AdvanceMoverRightThenLeft(s32 moverIndex);
    void AdvanceMoverLeftThenRight(s32 moverIndex);
    void StartMoverInRandomDirection(s32 moverIndex);
    void AdvanceMovers();
    void ResetMovers();
    void DrawFallers();
    void RemoveFallerIfOutOfBounds(s32 fallerIndex);
    void RemoveFallerAndBurstIfNearTarget(s32 fallerIndex);
    void AimFallerAtRandomTarget(s32 fallerIndex);
    void StartFallerEnterSound(s32 fallerIndex);
    void AdvanceFallerTimerThenBurst(s32 fallerIndex);
    void AdvanceFallerSpinningAway(s32 fallerIndex);
    void AdvanceFallerAngleTowardMoveAngle(s32 fallerIndex);
    void AdvanceFallerAcceleratingFall(s32 fallerIndex);
    void AdvanceFallerSidewaysFall(s32 fallerIndex);
    void AdvanceFallerStraightFall(s32 fallerIndex);
    void AdvanceFallerTimerThenStartFall(s32 fallerIndex);
    void AdvanceFallers();
    void SendFallerAwayIfNearShot(s32 fallerIndex);
    void AdvanceFallerTimerAndAddFaller();
    void ClearAllShots();
    void DrawShots();
    void AdvanceShots();
    void IncrementIfZero();
    void AdvanceShotUntilGrabbed(s32 shotIndex);
    void AdvanceShotDragThenLaunch(s32 shotIndex);
    void AdvanceShotFlight(s32 shotIndex);
    void AdvanceShotAlongAngleThenClear(s32 shotIndex);
    void ClearShotActiveAndShown(s32 shotIndex);
    void AddShotAfterDelay();
    void ResetPoolsAndCounters();
    static ShotSceneFn HandlerFor(s32 use);

    /* 2520 */ FallerEntry mFallers[30];
    /* 2bb0 */ ScorePopup mScorePopups[30];
    /* 2d18 */ Rocker mRockers[3];
    /* 2d60 */ Mover mMovers[2];
    /* 2d98 */ DragShot mShots[48];
    /* 3818 */ BurstEntry mBursts[30];
    /* 3a70 */ Flyer mFlyers[1];
    /* 3a8c */ Target mTargets[4];
    /* 3abc */ Scroll mScrolls[1];
    /* 3ad0 */ s32 mState;
    /* 3ad4 */ s32 mLineError;
    /* 3ad8 */ u16 mStateTimer;
    /* 3ada */ u8 pad_3ada[0x2];
    /* 3adc */ u16 mShotDelayTimer;
    /* 3ade */ u16 mUnk_3ade;
    /* 3ae0 */ u16 mHasAddedFirstShot;
    /* 3ae2 */ u16 mUnk_3ae2;
    /* 3ae4 */ u16 mFallerTimer;
    /* 3ae6 */ u16 mAddedFallerCount;
    /* 3ae8 */ u16 mLevel;
    /* 3aea */ u16 mFreezeTimer;
    /* 3aec */ u8 pad_3aec[0x3];
    /* 3aef */ u8 mLineShotNumber;
    /* 3af0 */ u8 mUnk_3af0;
    /* 3af1 */ u8 mUnk_3af1;
    /* 3af2 */ u8 mUnk_3af2;
    /* 3af3 */ u8 pad_3af3[0x1];
    /* 3af4 */ u8 mIsFlyerStarted;
    /* 3af5 */ u8 pad_3af5[0x3];
};

Process *CreateShotScene(void);
