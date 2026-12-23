#pragma once

#include "types.h"
#include "ov128/common.h"
#include "card_removal_handling.h"

struct KindTableRecord;

extern KindTableRecord gRoamerTrapSceneRecord;

class Process;

class GridScene;

class RoamerTrapScene;

typedef void (RoamerTrapScene::*RoamerTrapSceneIndexFn)(s32);

extern s32 gRoamerTrapSceneArchiveSlots[2];

typedef void (RoamerTrapScene::*RoamerTrapSceneVoidNoArgFn)();

extern const u8 gDasherFirstRunStates[];

extern const u16 gDasherStandFrameCounts[];

extern const u8 gIntroActorStandImages[];

extern const u8 gIntroActorMoveImages[];

extern const u16 gBlinkStepFrameCounts[];

extern RoamerTrapSceneIndexFn gIntroActorStateAdvanceFuncs[];

extern RoamerTrapSceneIndexFn gDasherStateAdvanceFuncs[];

// Values of RoamerTrapScene.mState: START enters INTRO, DRAWING also counts down, NUMBERING enters RESULT, RESULT
// waits the timer and then changes the tally.
#define ROAMER_TRAP_SCENE_STATE_START 0

#define ROAMER_TRAP_SCENE_STATE_INTRO 1

#define ROAMER_TRAP_SCENE_STATE_DRAWING 2

#define ROAMER_TRAP_SCENE_STATE_NUMBERING 3

#define ROAMER_TRAP_SCENE_STATE_RESULT 4

// FADE_THEN_MOVE_TRAP fades and then enters MOVE_REVERSE_AND_TRAP; FADE_THEN_REVERSE fades and then enters
// REVERSE_AND_FADE; ADD_BURST_AND_REMOVE and REVERSE_AND_FADE wait a timer.
#define ROAMER_STATE_SETUP_THEN_MOVE 0

#define ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS 1

#define ROAMER_STATE_FADE_THEN_MOVE_TRAP 2

#define ROAMER_STATE_MOVE_REVERSE_AND_TRAP 3

#define ROAMER_STATE_ADD_BURST_AND_REMOVE 5

#define ROAMER_STATE_FADE_THEN_REVERSE 6

#define ROAMER_STATE_REVERSE_AND_FADE 7

#define INTRO_ACTOR_STATE_START 0

#define INTRO_ACTOR_STATE_MOVE_IN 1

#define INTRO_ACTOR_STATE_STAND 2

#define INTRO_ACTOR_STATE_LOWER_RISE 3

#define INTRO_ACTOR_STATE_END_INTRO 4

#define INTRO_ACTOR_STEP_LOWER 0

#define INTRO_ACTOR_STEP_RISE 1

#define DASHER_STATE_RISE_THEN_TIMER 0

#define DASHER_STATE_TIMER_THEN_RANDOM_RUN 1

#define DASHER_STATE_RUN_LEFT 2

#define DASHER_STATE_RUN_RIGHT 3

#define DASHER_STATE_TIMER_THEN_OPPOSITE_RUN 4

#define DASHER_STATE_RUN_OUT_THEN_STOP 5

#define DASHER_STATE_STOP_AND_LOAD_IMAGES 6

#define DASHER_STATE_NOP 7

#define DASHER_STATE_END_POSE_RISE_THEN_IMAGES 8

struct IntroActor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mAngle;
    /* 12 */ u16 mImageShownFrames;
    /* 14 */ u16 mCounter;
    /* 16 */ u8 pad_16[0x2];
    /* 18 */ u8 mImageIndex;
    /* 19 */ u8 mIsVisible;
    /* 1a */ u8 mState;
    /* 1b */ u8 mUnk_1b;
    /* 1c */ u8 mIsActive;
    /* 1d */ u8 mSequenceIndex;
    /* 1e */ u8 mStep;
    /* 1f */ u8 pad_1f[0x1];
};

struct Dasher {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u16 mTimer;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mState;
    /* 16 */ u8 mIsVisible;
    /* 17 */ u8 mImageIndex;
    /* 18 */ u8 mIsMovingRight;
    /* 19 */ u8 mIsStopRequested;
    /* 1a */ u8 pad_1a[0x2];
};

#define ROAMER_FADE_LEVEL_MAX 16

#define ROAMER_SPEED_KIND_SUBTRACT_SPEED 8

struct Roamer {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mSpeed;
    /* 0c */ u16 mAngle;
    /* 0e */ u16 mCounter;
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u16 mReverseTimer;
    /* 14 */ u16 mSoundTimer;
    /* 16 */ u8 mFadeLevel;
    /* 17 */ u8 mIsActive;
    /* 18 */ u8 mState;
    /* 19 */ u8 mIsLeaving;
    /* 1a */ u8 mIsVisible;
    /* 1b */ u8 mPriority;
    /* 1c */ u8 mIsTrapped;
    /* 1d */ u8 mImageIndex;
    /* 1e */ u8 mIsMovingRight;
    /* 1f */ u8 mSpeedKind;
    /* 20 */ u8 mTrapOrder;
    /* 21 */ u8 mIsSoundRoamer;
    /* 22 */ u8 pad_22[0x2];
};

struct Burst {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mImageIndex;
    /* 0d */ u8 mIsActive;
    /* 0e */ u8 mIsVisible;
    /* 0f */ u8 pad_0f[0x1];
};

struct Marker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 mTimer;
    /* 09 */ u8 mIsActive;
    /* 0a */ u8 mIsVisible;
    /* 0b */ u8 pad_0b[0x1];
};

#define ORDER_NUMBER_STEP_TIMER_THEN_START_RISE 0

#define ORDER_NUMBER_STEP_RISE_UNTIL_TIMER_ENDS 1

#define ORDER_NUMBER_STEP_RISE_TIMER_ENDED 2

struct OrderNumber {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ s32 mTimer;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsVisible;
    /* 12 */ u8 mOrder;
    /* 13 */ u8 mStep;
};

// RoamerTrapScene: a roamer is trapped when its centre and at least one of four other points are on stroke pixels.
class RoamerTrapScene : public ValueTableScene {
public:
    virtual ~RoamerTrapScene() {}
    virtual s32 TryInitOnCreate();
    void EnterDasherEndPose();
    void RequestDasherStop();
    void DrawDasher();
    void AdvanceEndPoseRiseThenImages(s32 dasherIndex);
    void NopDasherStateAdvance(s32 dasherIndex);
    void AdvanceStopAndLoadImages(s32 dasherIndex);
    void AdvanceRunOutThenEnterStop(s32 dasherIndex);
    void AdvanceTimerThenEnterOppositeRun(s32 dasherIndex);
    void AdvanceRunRight(s32 dasherIndex);
    void AdvanceRunLeft(s32 dasherIndex);
    void AdvanceTimerThenEnterRandomRun(s32 dasherIndex);
    void AdvanceRiseThenEnterTimer(s32 dasherIndex);
    void AdvanceDasher();
    void StartDasher();
    void ClearDasher();
    void AdvanceBlink();
    void DrawIntroImage();
    void NopIntro();
    void ShowIntroImage();
    void HideIntroImage();
    void DrawIntroActor();
    void AdvanceTimerThenEndIntro(s32 actorIndex);
    void AdvanceLowerThenRise(s32 actorIndex);
    void AdvanceStandThenEnterLower(s32 actorIndex);
    void AdvanceMoveInThenEnterPose(s32 actorIndex);
    void AdvanceStartThenEnterMoveIn(s32 actorIndex);
    void AdvanceIntroActor();
    void StartIntroActor();
    void ClearIntroActor();
    void DrawOrderNumbers();
    void ClearOrderNumbers();
    BOOL IsAnyOrderNumberBusy();
    void AdvanceOrderNumbers();
    void AddOrderNumber(s32 roamerIndex);
    void AddOrderNumbersForTrapped();
    void DrawBursts();
    void AdvanceBursts();
    void AddBurst(s32 roamerIndex);
    void DrawCountdown();
    void AdvanceCountdown();
    void StartCountdownIfDrawingEnabled();
    void DrawMarkers();
    void AdvanceMarkers();
    void AddMarker(s32 roamerIndex);
    void EnableDrawingAfterFadeIn();
    void EnterNumberingIfTimeUpOrAllTrapped();
    void DrawRoamers();
    void StartFreeRoamersLeaving();
    void TrapIfStrokeAtPoints(s32 roamerIndex);
    void ReverseAngleIfStrokeNear(s32 roamerIndex);
    void MoveAndReflectIfSpeedKindNonZero(s32 roamerIndex);
    void AdvanceTimerThenReverseAndFade(s32 roamerIndex);
    void AdvanceFadeThenEnterReverseTimer(s32 roamerIndex);
    void AdvanceTimerThenAddBurstAndRemove(s32 roamerIndex);
    void AdvanceMoveAndTrapUntilTimer(s32 roamerIndex);
    void AdvanceMoveReverseAndTrap(s32 roamerIndex);
    void AdvanceFadeThenEnterMoveAndTrap(s32 roamerIndex);
    void ReflectAtWalls(s32 roamerIndex);
    void MoveAlongAngle(s32 roamerIndex);
    void EnterFadeForMovingRoamers();
    void AdvanceMoveUntilIntroEnds(s32 roamerIndex);
    void AdvanceSetupThenEnterMove(s32 roamerIndex);
    void AdvanceRoamerImage(s32 roamerIndex);
    void AdvanceRoamers();
    void SetupRoamersForRound();
    void AdvanceStrokeDrawing();
    void RefreshTouch();
    void ResetRoundState();
    void AdvanceResultTimerThenChangeTally();
    void AdvanceNumberingThenEnterResult();
    void AdvanceDrawingAndCountdown();
    void AdvanceIntro();
    void AdvanceStartThenEnterIntro();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void StampLinePoint(s32 stampCenterColumn, s32 stampCenterRow, s32 colorIndex, s32 stampSize);
    virtual void ResetForStartCode(s32 isReset);
    virtual void NotifyKindButtonOpening();

    /* 2520 */ Roamer mRoamers[16];
    /* 2760 */ Marker mMarkers[16];
    /* 2820 */ Burst mBursts[16];
    /* 2920 */ OrderNumber mOrderNumbers[16];
    /* 2a60 */ IntroActor mIntroActors[1];
    /* 2a80 */ s32 mIntroImagePosX;
    /* 2a84 */ s32 mIntroImagePosY;
    /* 2a88 */ u8 mUnk_2a88;
    /* 2a89 */ u8 mIsIntroImageVisible;
    /* 2a8a */ u8 pad_2a8a[0x2];
    /* 2a8c */ Dasher mDashers[1];
    /* 2aa8 */ s32 mState;
    /* 2aac */ s32 mTouchPosX;
    /* 2ab0 */ s32 mTouchPosY;
    /* 2ab4 */ s32 mPrevTouchPosX;
    /* 2ab8 */ s32 mPrevTouchPosY;
    /* 2abc */ s32 mUnk_2abc;
    /* 2ac0 */ s32 mUnk_2ac0;
    /* 2ac4 */ u8 pad_2ac4[0x4];
    /* 2ac8 */ s32 mPlayingStrokeSoundId;
    /* 2acc */ u16 mTimer;
    /* 2ace */ u16 mBlinkTimer;
    /* 2ad0 */ u16 mUnk_2ad0;
    /* 2ad2 */ u8 pad_2ad2[0x2];
    /* 2ad4 */ u16 mSecondsRemaining;
    /* 2ad6 */ u16 mEntryTimer;
    /* 2ad8 */ u16 mBlinkFrames;
    /* 2ada */ u8 mSecondFrames;
    /* 2adb */ u8 mIsCountdownShown;
    /* 2adc */ u8 mIsCountdownStarted;
    /* 2add */ u8 mIsTouching;
    /* 2ade */ u8 pad_2ade[0x1];
    /* 2adf */ u8 mIsSuccess;
    /* 2ae0 */ u8 mIsDrawingEnabled;
    /* 2ae1 */ u8 mTrappedCount;
    /* 2ae2 */ u8 mBlendRoamerIndex;
    /* 2ae3 */ u8 mPatternIndex;
    /* 2ae4 */ u8 mBlinkStep;
    /* 2ae5 */ u8 mRoamerCount;
    /* 2ae6 */ u8 mFirstTrappedIndex;
    /* 2ae7 */ u8 mIsTimeUp;
};

extern const s32 gTrapPointOffsets[];

extern RoamerTrapSceneVoidNoArgFn gRoundStateAdvanceFuncs[];

extern RoamerTrapSceneIndexFn gRoamerStateAdvanceFuncs[];

extern const s32 gRoamerCountByPattern[];

extern const s32 gRoamerSpeedKindByPattern[];

extern u32 gStampMask[];

class RibbonScene;

typedef void (RibbonScene::*RibbonSceneFn)();

Process *CreateRoamerTrapScene(void);
