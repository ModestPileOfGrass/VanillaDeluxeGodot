#pragma once

#include "types.h"
#include "ov128/common.h"
#include "card_removal_handling.h"
#include "block_request_and_port_messages.h"
#include "game_info_block_types.h"
#include "block_session_buffer_and_receive.h"

struct KindTableRecord;

extern KindTableRecord gCatcherSceneRecord;

extern const u16 gRunnerStandImages0[8];

extern const u16 gRunnerStandImages1[8];

extern const u8 gRunnerReverseImagesFromRight[];

extern const u8 gRunnerRunRightImages[];

extern const u8 gRunnerReverseImagesFromLeft[];

extern const u8 gRunnerRunLeftImages[];

extern const u8 gRunnerEndPoseImageShownFrames[];

extern const u8 gRunnerEndPoseImages[];

extern const u16 gRunnerStandImageShownFrames[];

extern const u16 *gRunnerStandImages[];

class Process;

class CatcherScene;

typedef void (CatcherScene::*CatcherSceneFn)(s32);

extern const s32 gCatcherEndRowsY4[2];

extern const s32 gCatcherEndRowsY0[2];

extern const s32 gCatcherSpeedLimitsX1[2];

extern const s32 gCatcherSpeedLimitsX0[2];

extern const s32 gCatcherDescentRowsY3[2];

extern const s32 gCatcherEndRowsY5[2];

extern const s32 gCatcherEndRowsY3[2];

extern const s32 gCatcherEndRowsY2[2];

extern const s32 gCatcherEndRowsY1[2];

extern const s32 gCatcherSpeedLimitsX5[2];

extern const s32 gCatcherSpeedLimitsX2[2];

extern const s32 gCatcherDescentRowsY5[2];

extern const s32 gCatcherDescentRowsY4[2];

extern const s32 gCatcherSpeedLimitsX3[2];

extern const s32 gCatcherDescentRowsY2[2];

extern const s32 gCatcherDescentRowsY1[2];

extern const s32 gCatcherDescentRowsY0[2];

extern const s32 gCatcherSpeedLimitsX4[2];

extern const s32 gRunnerRightLimitsX[];

extern const s32 gRunnerLeftLimitsX[];

extern const s32 gRunnerStartX[];

struct Shot {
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
    /* 32 */ u16 mAngleStep;
    /* 34 */ u16 mAimAngle;
    /* 36 */ u16 mCounter;
    /* 38 */ u8 mIsActive;
    /* 39 */ u8 mState;
    /* 3a */ u8 mIsShown;
    /* 3b */ u8 mUnk_3b;
    /* 3c */ u8 mImageIndex;
    /* 3d */ u8 mSequenceIndex;
    /* 3e */ u8 mIsMovingRight;
    /* 3f */ u8 pad_3f[0x1];
};

#define CATCHER_CATCHES_SINCE_REACTION_LIMIT 4

struct Catcher {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ s32 mApproachSpeed;
    /* 14 */ s32 mUnk_14;
    /* 18 */ s32 mUnk_18;
    /* 1c */ s32 mSavedPosX;
    /* 20 */ s32 mSavedPosY;
    /* 24 */ s32 mSavedVelocityX;
    /* 28 */ s32 mSavedVelocityY;
    /* 2c */ s32 mPlayingSoundId;
    /* 30 */ u16 mAngle;
    /* 32 */ u16 mTimer;
    /* 34 */ u8 mIsActive;
    /* 35 */ u8 mIsShown;
    /* 36 */ u8 mState;
    /* 37 */ u8 mSavedState;
    /* 38 */ u8 mIsMovingRightOrExitSlot;
    /* 39 */ u8 mCaughtCount;
    /* 3a */ u8 mIsAcceleratingLeft;
    /* 3b */ u8 mStepOrDirection;
    /* 3c */ u8 mCatchesSinceReaction;
    /* 3d */ u8 mIsFallNext;
    /* 3e */ u8 pad_3e[0x2];
};

struct CatchBurst {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ u16 mAgeFrames;
    /* 12 */ u8 pad_12[0x2];
    /* 14 */ u8 mIsShown;
    /* 15 */ u8 mImageIndex;
    /* 16 */ u8 mIsActive;
    /* 17 */ u8 mUnk_17;
};

struct ValuePopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ u16 mTimer;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mValue;
    /* 17 */ u8 mIsRiseDone;
};

#define RUNNER_LAST_MOVE_KIND_NONE 255

#define RUNNER_SAME_KIND_COUNT_LIMIT 2

#define RUNNER_STEP_RUN 0

#define RUNNER_STEP_TURN_AROUND 1

#define RUNNER_STEP_RUN_TO_FINAL_LIMIT 2

struct Runner {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ u8 pad_0c[0x4];
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u8 pad_12[0x2];
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mState;
    /* 16 */ u8 mStep;
    /* 17 */ u8 mImageIndex;
    /* 18 */ u8 mSequenceIndex;
    /* 19 */ u8 mIsShown;
    /* 1a */ u8 mUnk_1a;
    /* 1b */ u8 mIsEndPose;
    /* 1c */ u8 mCyclesRemaining;
    /* 1d */ u8 mLastMoveKind;
    /* 1e */ u8 mSameKindCount;
    /* 1f */ u8 pad_1f[0x1];
};

#define THROWN_SHOT_STATE_UNTIL_GRABBED 0

#define THROWN_SHOT_STATE_DRAG_TO_LAUNCH 1

#define THROWN_SHOT_STATE_FLIGHT 2

#define THROWN_SHOT_STATE_FALL_TO_GROUND 3

#define THROWN_SHOT_STATE_LANDED 4

#define THROWN_SHOT_STATE_GROUND_MOVE 5

#define THROWN_SHOT_STATE_REMOVE_SHOT 6

#define THROWN_SHOT_STATE_FALL_ADD_VALUE 7

#define CATCHER_STATE_TIMER_ENTER_FROM_SIDE 0

#define CATCHER_STATE_DESCENT_THEN_LAYOUT_MOVE 1

#define CATCHER_STATE_SWEEP_BETWEEN_LIMITS 2

#define CATCHER_STATE_RECTANGLE_CYCLE 3

#define CATCHER_STATE_ORBIT 4

#define CATCHER_STATE_ZIGZAG_SWEEP 5

#define CATCHER_STATE_SWEEP_AND_MOVE_TO_ROW 6

#define CATCHER_STATE_TIMER_RESUME_MOVE 7

#define CATCHER_STATE_LOWER_THEN_RISE 8

#define CATCHER_STATE_FALL_THEN_SIDE_TO_SIDE 9

#define CATCHER_STATE_SIDE_TO_SIDE_UNTIL_SAVED_X 10

#define CATCHER_STATE_TIMER_RISE_TO_SAVED_Y 11

#define CATCHER_STATE_TIMER_FLY_TO_CENTER 12

#define CATCHER_STATE_DROP_CAUGHT_SHOTS 13

#define CATCHER_STATE_TIMER_FLY_UP_AND_OUT 14

#define RUNNER_STATE_SHOW_AND_ENTER_STAND 0

#define RUNNER_STATE_STAND_OR_END_POSE 1

#define RUNNER_STATE_RUN_LEFT 2

#define RUNNER_STATE_RUN_RIGHT 3

#define RUNNER_STATE_ENTER_RANDOM_END_MOVE 4

#define SHOT_STEP_SETUP_THEN_PLAY 0

#define SHOT_STEP_PLAY 1

#define SHOT_STEP_DROP 2

#define SHOT_STEP_RESULT 3

class CatcherScene : public ValueTableScene {
public:
    virtual ~CatcherScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void DrawRunners();
    void SetRunnersEndPose();
    void StartRunIfShotBelow(s32 runnerIndex);
    void EnterRandomEndMove(s32 runnerIndex);
    void AdvanceRunRight(s32 runnerIndex);
    void AdvanceRunLeft(s32 runnerIndex);
    void AdvanceStandOrEndPoseImages(s32 runnerIndex);
    void ShowAndEnterStand(s32 runnerIndex);
    void AdvanceRunners();
    void ResetRunners();
    void ClearRunners();
    void RefreshLayoutIndex();
    void DrawValuePopups();
    void AdvanceValuePopups();
    void AddValuePopup(s32 fixedColumn, s32 fixedRow, s32 shownValue);
    void DrawCatchBursts();
    void AdvanceCatchBursts();
    void AddCatchBurst(s32 fixedColumn, s32 fixedRow);
    void DrawLatestValueAtEnd();
    void DrawTopValueAtEnd();
    void EnterResultStep(s32 isTopValueBeaten);
    void FinishWhenAllCaughtShotsDropped();
    void DrawCatchers();
    void EnterFlyUpAndOutAll();
    void EnterFlyToCenter(s32 catcherIndex);
    void CatchOrDeflectShots(s32 catcherIndex);
    void AdvanceTimerThenFlyUpAndOut(s32 catcherIndex);
    void AdvanceDropCaughtShots(s32 catcherIndex);
    void AdvanceTimerThenFlyToCenter(s32 catcherIndex);
    void AdvanceTimerThenRiseToSavedY(s32 catcherIndex);
    void AdvanceSideToSideUntilAtSavedX(s32 catcherIndex);
    void AdvanceFallThenEnterSideToSide(s32 catcherIndex);
    void AdvanceLowerThenEnterRise(s32 catcherIndex);
    void CountCatchAndStartReaction(s32 catcherIndex);
    void AdvanceTimerThenResumeMove(s32 catcherIndex);
    void AdvanceSweepAndMoveToRow(s32 catcherIndex);
    void AdvanceZigzagSweep(s32 catcherIndex);
    void AdvanceOrbit(s32 catcherIndex);
    void AdvanceRectangleCycle(s32 catcherIndex);
    void AdvanceSweepBetweenLimits(s32 catcherIndex);
    void AdvanceDescentThenEnterLayoutMove(s32 catcherIndex);
    void AdvanceTimerThenEnterFromSide(s32 catcherIndex);
    void AdvanceCatchers();
    void ResetCatchersByLayout();
    void ClearCatchers();
    void EnterDropStepWhenSecondsRunOut();
    void DrawSecondsRemaining();
    void AdvanceSecondsRemaining();
    void ClearBandWhenShotNearFixedPoint();
    void PlotBg2Block2(s32 column, s32 centerRow, s32 color);
    void RefreshBandLines();
    void AddDroppedShot(s32 startColumn, s32 startRow, s32 isOddCount);
    void StartLanding(s32 shotIndex);
    void ClearShotFlags();
    void DrawThrownShots();
    void AdvanceThrownShots();
    void StartCountdownOnce();
    void AdvanceUntilGrabbedThenEnterDrag(s32 shotIndex);
    void AdvanceDragThenLaunchOnRelease(s32 shotIndex);
    void AdvanceFlightThenEnterFall(s32 shotIndex);
    void AdvanceFallUntilGround(s32 shotIndex);
    void AdvanceLandedThenEnterGroundMove(s32 shotIndex);
    void AdvanceGroundMoveThenEnterRemove(s32 shotIndex);
    void RemoveShot(s32 shotIndex);
    void AdvanceFallAndAddValue(s32 shotIndex);
    void AddShotWhenTimerEnds();
    void ClearShotsBurstsAndLatestValue();
    static CatcherSceneFn HandlerFor(s32 use);

    /* 2520 */ Shot mThrownShots[48];
    /* 3120 */ Catcher mCatchers[3];
    /* 31e0 */ CatchBurst mCatchBursts[16];
    /* 3360 */ ValuePopup mValuePopups[16];
    /* 34e0 */ Runner mRunners[2];
    /* 3520 */ s32 mStep;
    /* 3524 */ s32 mBandLineError;
    /* 3528 */ s32 mLayoutIndex;
    /* 352c */ u16 mNextShotTimer;
    /* 352e */ u16 mEndTimer;
    /* 3530 */ u16 mHasAddedShot;
    /* 3532 */ u16 mUnk_3532;
    /* 3534 */ u16 mSecondsRemaining;
    /* 3536 */ u8 mBandShotNumber;
    /* 3537 */ u8 mIsTopValueBeaten;
    /* 3538 */ u8 mIsCountdownStarted;
    /* 3539 */ u8 mSecondFrames;
    /* 353a */ u8 mIsCountdownShown;
    /* 353b */ u8 pad_353b[0x1];
};

struct OamSourceEntry;

extern const s32 gCatcherExitVelocityX[];

extern const s32 *gCatcherEndRowsY[];

extern const s32 gCatcherSweepRowsY[];

extern const s32 *gCatcherSpeedLimitsX[];

extern const s32 *gCatcherDescentRowsY[];

extern const u8 gCatcherCountByLayout[];

extern CatcherSceneFn gCatcherStateAdvanceFuncs[];

extern CatcherSceneFn gThrownShotStateAdvanceFuncs[];

extern CatcherSceneFn gRunnerStateAdvanceFuncs[];

class Process;

class CatcherScene;

#define GRID_OFFSET_STEP_NOP 0

#define GRID_OFFSET_STEP_LARGE 1

#define GRID_OFFSET_STEP_SMALL_THEN_FINISH 2

class GridScene;

typedef void (GridScene::*GridSceneIndexFn)(s32);

typedef void (GridScene::*GridSceneVoidNoArgFn)();

extern const u8 gShotGroundImages[];

#define GRID_STATE_START_TOUCH_COUNTER 0

#define GRID_STATE_TOUCH_COUNTER 1

#define GRID_STATE_TOUCH 2

#define GRID_STATE_MISMATCH_THEN_UNDO 3

#define GRID_STATE_UNDO 4

#define GRID_STATE_SOLUTION 5

#define GRID_STATE_RESULT 6

#define GRID_STATE_SLIDE_OUT 7

#define GRID_CELL_STATE_NONE 0

#define GRID_CELL_STATE_FLIP 1

#define GRID_CELL_STATE_BLINK 2

#define GRID_CELL_STATE_SLIDE 3

#define GRID_SOLUTION_STEP_TOGGLE_ALL_CELLS 1

#define GRID_SOLUTION_STEP_REBUILD_SCRAMBLED 2

#define GRID_SOLUTION_STEP_NEXT_SCRAMBLE_TOUCH 3

#define GRID_TOUCH_COUNTER_STEP_START_SLIDE_IN 0

#define GRID_TOUCH_COUNTER_STEP_SLIDE_IN 1

#define GRID_TOUCH_COUNTER_STEP_HOLD 2

#define GRID_TOUCH_COUNTER_STEP_SLIDE_OUT 3

#define GRID_MARKER_STEP_RISE 0

#define GRID_MARKER_STEP_LOWER 1

#define GRID_MARKER_STEP_NOP 2

struct GridParticle {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsFixed;
    /* 12 */ u8 mEntryIndex;
    /* 13 */ u8 mEndFrames;
    /* 14 */ u8 mAgeFrames;
    /* 15 */ u8 mIsVisible;
    /* 16 */ u8 mRandomPick;
    /* 17 */ u8 pad_17[0x1];
};

struct GridOffsetStep {
    /* 00 */ s32 mOffsetY;
    /* 04 */ u16 mStepFrames;
    /* 06 */ u8 mIsActive;
    /* 07 */ u8 mStep;
    /* 08 */ s32 mOffsetX;
};

Process *CreateCatcherScene(void);
