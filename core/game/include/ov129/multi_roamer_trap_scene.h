#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "main/common.h"

struct KindTableRecord;

class RankRows;

class Process;

class MultiDraggedActorScene;

#define ROAMER_TRAP_INTRO_ACTOR_STATE_START 0

#define ROAMER_TRAP_INTRO_ACTOR_STATE_MOVE_IN 1

#define ROAMER_TRAP_INTRO_ACTOR_STATE_STAND 2

#define ROAMER_TRAP_INTRO_ACTOR_STATE_LOWER_RISE 3

#define ROAMER_TRAP_INTRO_ACTOR_STATE_END_INTRO 4

#define ROAMER_TRAP_INTRO_ACTOR_STEP_LOWER 0

#define ROAMER_TRAP_INTRO_ACTOR_STEP_RISE 1

// FADE_THEN_MOVE_TRAP fades and then enters MOVE_STOP_AND_TRAP; FADE_THEN_REVERSE fades and then enters
// REVERSE_AND_FADE; ADD_BURST_AND_REMOVE and REVERSE_AND_FADE wait a timer.
#define MULTI_ROAMER_STATE_SETUP_THEN_MOVE 0

#define MULTI_ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS 1

#define MULTI_ROAMER_STATE_FADE_THEN_MOVE_TRAP 2

#define MULTI_ROAMER_STATE_MOVE_STOP_AND_TRAP 3

#define MULTI_ROAMER_STATE_MOVE_TRAP_UNTIL_TIMER 4

#define MULTI_ROAMER_STATE_ADD_BURST_AND_REMOVE 5

#define MULTI_ROAMER_STATE_FADE_THEN_REVERSE 6

#define MULTI_ROAMER_STATE_REVERSE_AND_FADE 7

#define MULTI_ROAMER_FADE_LEVEL_MAX 16

#define MULTI_ROAMER_FADE_STEP_FRAMES 4

#define MULTI_ROAMER_SPEED_KIND_SUBTRACT_SPEED 8

#define MULTI_ORDER_NUMBER_STEP_START_RISE 0

#define MULTI_ORDER_NUMBER_STEP_RISE 1

#define MULTI_ORDER_NUMBER_STEP_ADDED_TO_COUNTER 2

#define REFLECTING_IMAGE_STATE_START 0

#define REFLECTING_IMAGE_STATE_MOVE_AND_REFLECT 1

// Values of MultiRoamerTrapScene.mState: START enters INTRO, DRAWING also counts down, NUMBERING enters RESULT, RESULT
// waits a timer, then starts the next round or the ranking, and shows the message or the rank.
#define MULTI_ROAMER_TRAP_SCENE_STATE_START 0

#define MULTI_ROAMER_TRAP_SCENE_STATE_INTRO 1

#define MULTI_ROAMER_TRAP_SCENE_STATE_DRAWING 2

#define MULTI_ROAMER_TRAP_SCENE_STATE_NUMBERING 3

#define MULTI_ROAMER_TRAP_SCENE_STATE_RESULT 4

class MultiRoamerTrapScene;

typedef void (MultiRoamerTrapScene::*MultiRoamerTrapSceneIndexFn)(s32);

struct MultiIntroActor {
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

struct MultiRoamer {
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
    /* 22 */ u8 mTrapperIndex;
    /* 23 */ u8 pad_23[0x1];
};

struct MultiTrapMarker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 mTimer;
    /* 09 */ u8 mIsActive;
    /* 0a */ u8 mIsVisible;
    /* 0b */ u8 pad_0b[0x1];
};

struct MultiBurst {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mImageIndex;
    /* 0d */ u8 mIsActive;
    /* 0e */ u8 mIsVisible;
    /* 0f */ u8 pad_0f[0x1];
};

struct MultiOrderNumber {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ s32 mTimer;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsVisible;
    /* 12 */ u8 mOrder;
    /* 13 */ u8 mStep;
    /* 14 */ u8 mPlayerIndex;
    /* 15 */ u8 pad_15[0x3];
};

struct ReflectingImage {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mSpeed;
    /* 0c */ u16 mAngle;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mState;
    /* 12 */ u8 mIsVisible;
    /* 13 */ u8 mClearedOnStart;
};

typedef void (MultiRoamerTrapScene::*MultiRoamerTrapSceneVoidNoArgFn)();

// MultiRoamerTrapScene: up to 24 roamers; the own touch strokes are drawn into the sub-screen BG0 chars, and a roamer
// with two of five sample points on stroke pixels (centre included) or already in the trapped mask of a player is
// trapped.
class MultiRoamerTrapScene : public LiveScene {
public:
    MultiRoamerTrapScene();
    s32 func_vd0();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void StampLinePoint(s32 stampCenterColumn, s32 stampCenterRow, s32 colorIndex, s32 stampSize);
    virtual void ResetForStartCode(s32 startCode);
    virtual void func_v32();
    virtual ~MultiRoamerTrapScene() {}
    void AdvanceMoveUntilIntroEnds(s32 roamerIndex);
    void AdvanceSetupThenEnterMove(s32 roamerIndex);
    void AdvanceRoamerImage(s32 roamerIndex);
    void AdvanceRoamers();
    void SetupRoamersForRound();
    void AdvanceStrokeDrawing();
    void RefreshTouch();
    void ResetRoundState();
    void AdvanceResultThenMessageOrRank();
    void AdvanceNumberingThenEnterResult();
    void AdvanceDrawingAndCountdown();
    void AdvanceIntro();
    void AdvanceStartThenEnterIntro();
    void DrawExtra();
    void AdvanceExtra();
    void StartExtra();
    void ClearExtra();
    void StopReflectingImageAndExtra();
    void AdvanceStopReflectingImage(s32 reflectingImageIndex);
    void AdvanceMoveAndReflect(s32 reflectingImageIndex);
    void AdvanceStartThenEnterMove(s32 reflectingImageIndex);
    void DrawReflectingImage();
    void AdvanceReflectingImage();
    void StartReflectingImage();
    void ClearReflectingImage();
    void ClearCountdown();
    void StartCountdown();
    void DrawCountdown();
    void AdvanceCountdown();
    void ResetCountdown();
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
    void DrawMarkers();
    void AdvanceMarkers();
    void AddMarker(s32 roamerIndex);
    void EnableDrawingAfterFadeIn();
    void EnterNumberingIfTimeUpOrAllTrapped();
    void DrawRoamers();
    void StartFreeRoamersLeaving();
    void TrapIfSharedOrStrokeAtPoints(s32 roamerIndex);
    void ClearSpeedIfStrokeNear(s32 roamerIndex);
    void MoveAndReflectIfSpeedKindNonZero(s32 roamerIndex);
    void AdvanceTimerThenReverseAndFade(s32 roamerIndex);
    void AdvanceFadeThenEnterReverseTimer(s32 roamerIndex);
    void AdvanceTimerThenAddBurstAndRemove(s32 roamerIndex);
    void AdvanceMoveAndTrapUntilTimer(s32 roamerIndex);
    void AdvanceMoveStopAndTrap(s32 roamerIndex);
    void AdvanceFadeThenEnterMoveAndTrap(s32 roamerIndex);
    void ReflectAtWalls(s32 roamerIndex);
    void MoveAlongAngle(s32 roamerIndex);
    void EnterFadeForMovingRoamers();

    /* 0c0 */ EntriesAndCounters mEntriesAndCounters;
    /* 1bc */ PenMarkers mPenMarkers;
    /* 1fc */ RankRows mRankRows;
    /* 290 */ ReservedByte mUnk_290;
    /* 298 */ ReservedFourBytes mTrappedMasks;
    /* 2a0 */ MultiRoamer mRoamers[24];
    /* 600 */ MultiTrapMarker mMarkers[24];
    /* 720 */ MultiBurst mBursts[16];
    /* 820 */ MultiOrderNumber mOrderNumbers[24];
    /* a60 */ MultiIntroActor mIntroActors[1];
    /* a80 */ s32 mIntroImagePosX;
    /* a84 */ s32 mIntroImagePosY;
    /* a88 */ u8 mUnk_a88;
    /* a89 */ u8 mIsIntroImageVisible;
    /* a8a */ u8 pad_a8a[0x2];
    /* a8c */ ReflectingImage mReflectingImages[1];
    /* aa0 */ s32 mExtraPosX;
    /* aa4 */ s32 mExtraPosY;
    /* aa8 */ u8 mIsExtraActive;
    /* aa9 */ u8 mIsExtraVisible;
    /* aaa */ u8 mExtraImageIndex;
    /* aab */ u8 mExtraImageShownFrames;
    /* aac */ u8 mExtraSequenceIndex;
    /* aad */ u8 pad_aad[0x3];
    /* ab0 */ s32 mState;
    /* ab4 */ s32 mTouchPosX;
    /* ab8 */ s32 mTouchPosY;
    /* abc */ s32 mPrevTouchPosX;
    /* ac0 */ s32 mPrevTouchPosY;
    /* ac4 */ s32 mPlayingStrokeSoundId;
    /* ac8 */ u16 mTimer;
    /* aca */ u16 mStateCounter;
    /* acc */ u16 mBlinkFrames;
    /* ace */ u16 mSecondsRemaining;
    /* ad0 */ u16 mSecondFrames;
    /* ad2 */ u8 mIsTouching;
    /* ad3 */ u8 mIsSuccess;
    /* ad4 */ u8 mIsDrawingEnabled;
    /* ad5 */ u8 mTrappedCount;
    /* ad6 */ u8 mBlendRoamerIndex;
    /* ad7 */ u8 mPatternIndex;
    /* ad8 */ u8 mBlinkStep;
    /* ad9 */ u8 mRoamerCount;
    /* ada */ u8 mFirstTrappedIndex;
    /* adb */ u8 mIsDrawingStopped;
    /* adc */ u8 mIsCountdownShown;
    /* add */ u8 mIsCountdownStarted;
    /* ade */ u8 mIsRankMessageShown;
    /* adf */ u8 pad_adf[0x1];
};

extern const u8 gMultiIntroActorStandImages[];
extern const u16 gMultiBlinkStepFrameCounts[];
extern const s32 gExtraImageIndices[];
extern MultiRoamerTrapSceneIndexFn gReflectingImageStateAdvanceFuncs[];
extern MultiRoamerTrapSceneVoidNoArgFn gMultiRoundStateAdvanceFuncs[];
extern MultiRoamerTrapSceneIndexFn gMultiRoamerStateAdvanceFuncs[];
extern const s32 gMultiRoamerSpeedKindByPattern[];
extern const s32 gMultiRoamerStartKindByPattern[];
extern const s32 gMultiRoamerCountByPattern[];
extern const u8 gMultiIntroActorMoveImages[];
extern const s32 gMultiTrapPointOffsets[];
extern MultiRoamerTrapSceneIndexFn gMultiIntroActorStateAdvanceFuncs[];
extern s32 gMultiStampMask[];

Process *CreateMultiRoamerTrapScene();

extern s32 gMultiRoamerTrapSceneArchiveSlots[];
extern KindTableRecord gMultiRoamerTrapSceneRecord;
