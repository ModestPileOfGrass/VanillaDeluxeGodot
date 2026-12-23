#pragma once
#include "types.h"
#include "main/emitter_managers.h"
#include "main/slot_players.h"
#include "ov009/kinoji_entry.h"
#include "ov009/title_bird.h"
#include "ov009/title_character_model.h"

class TitleLogoPart;

typedef void (TitleLogoPart::*TitleLogoPartFn)(s32);

struct TitleSequence;

typedef void (TitleSequence::*TitleSequenceFn)();

#define VIEW_OSCILLATION_REQUESTED_KIND_LARGEST 1

#define VIEW_OSCILLATION_REQUESTED_KIND_LARGE 2

#define VIEW_OSCILLATION_REQUESTED_KIND_SMALL 3

#define VIEW_OSCILLATION_REQUESTED_KIND_SMALLEST 4

class ViewOscillation {
public:
    void RequestSmallest();
    void RequestSmall();
    void RequestLarge();
    void RequestLargest();
    void Advance();
    void Reset();

    /* 00 */ s32 mRequestedKind;
    /* 04 */ s32 mHeightOffset;
    /* 08 */ s32 mAmplitude;
    /* 0c */ s32 mAmplitudePerFrame;
    // not wrapped: only the low 16 bits index the table
    /* 10 */ s32 mAngle;
    /* 14 */ s32 mAnglePerFrame;
};

class BackgroundPriority {
public:
    void PutBackgroundTwoInFront();
    void ResetPriorities();

    /* 00 */ s32 mBackgroundTwoInFront;
};

class WindowSwitch {
public:
    void Release();
    void Request(u8 requestedOn);
    void WriteWindowRegisters();
    void Init();

    /* 00 */ u8 mRequestPending;
    /* 01 */ u8 mRequestedOn;
    /* 02 */ u8 mCurrentOn;
};

#define TRANSITION_REQUEST_KIND_FADE_IN 1

#define TRANSITION_REQUEST_KIND_FADE_OUT 2

#define TRANSITION_REQUEST_KIND_SECOND_FADE_IN 3

#define TRANSITION_REQUEST_KIND_SECOND_FADE_OUT 4

class TransitionRequest {
public:
    TransitionRequest();
    ~TransitionRequest();
    void Request(s32 kind, s32 flag);
    void EnableMainAndSubScreens();
    void ApplyRequest();
    void Init();

    /* 00 */ s32 mRequestedKind;
    /* 04 */ s32 mRequestedFlag;
    /* 08 */ s32 mAppliedKind;
};

// Values of TitleLogoPart::mStateNumber.
#define LOGO_PART_FIRST_FINISH_SLIDE 1

#define LOGO_PART_SECOND_REVERSE_AT_LIMIT 4

#define LOGO_PART_SECOND_SWITCH_TABLE_AT_ZERO 5

#define LOGO_PART_SECOND_START_RISE 6

#define LOGO_PART_SECOND_STOP_AT_ZERO 7

#define LOGO_PART_THIRD_REVERSE_AT_LIMIT 9

#define LOGO_PART_THIRD_STOP_AT_LIMIT 10

#define LOGO_PART_THIRD_REQUEST_VIEW_OSCILLATION 11

#define LOGO_PART_THIRD_SWITCH_TABLE_AT_ZERO 12

#define LOGO_PART_THIRD_START_RISE 13

#define LOGO_PART_THIRD_STOP_AT_ZERO 14

class TitleLogoPart {
public:
    void ShowFinalState(s32 partIndex);
    void SetState(s32 newState);
    void NopStateHandler(s32 partIndex);
    void ThirdStopAtZero(s32 partIndex);
    void ThirdStartRise(s32 partIndex);
    void ThirdStopAtZeroAndSwitchTable(s32 partIndex);
    void ThirdRequestViewOscillation(s32 partIndex);
    void ThirdStopAtLimit(s32 partIndex);
    void ThirdReverseAtLimit(s32 partIndex);
    void ThirdStartSlide(s32 partIndex);
    void SecondStopAtZero(s32 partIndex);
    void SecondStartRise(s32 partIndex);
    void SecondStopAtZeroAndSwitchTable(s32 partIndex);
    void SecondReverseAtLimit(s32 partIndex);
    void SecondStartSlide(s32 partIndex);
    void FirstNotifyAfterFrames(s32 partIndex);
    void FirstFinishSlide(s32 partIndex);
    void FirstStartSlide(s32 partIndex);
    void UpdateMotionAndState(s32 partIndex);
    void Draw(s32 partIndex);
    void ResetFromTable(s32 partIndex);
    static TitleLogoPartFn NopStateHandler14Func();
    static TitleLogoPartFn HandlerForGroup3(s32 use);
    static TitleLogoPartFn ThirdRequestViewOscillationFunc();
    static TitleLogoPartFn HandlerForGroup1(s32 use);
    static TitleLogoPartFn SecondStartRiseFunc();
    static TitleLogoPartFn HandlerForGroup2(s32 use);

    /* 00 */ s32 mStateNumber;
    /* 04 */ TitleLogoPartFn mStateHandler;
    /* 0c */ s32 mStateFrames;
    /* 10 */ s32 mOffset;
    /* 14 */ s32 mOffsetPerFrame;
    /* 18 */ s32 mOffsetAcceleration;
    /* 1c */ u16 mAngle;
    /* 1e */ s16 mAnglePerFrame;
    /* 20 */ s16 mAngleAcceleration;
    /* 22 */ s16 mUnk_22;
    /* 24 */ s32 mAlternateTable;
};

class TitleLogo {
public:
    void Draw();
    void ShowFinalState();
    void AdvanceParts();
    void ResetParts();
    void LoadMenuTitleLogoUBncl();

    /* 00 */ TitleLogoPart mParts[3];
    /* 78 */ s32 mExtraLayersShown;
};

class ScrollingBackground {
public:
    void WriteScrollAndTileData();
    void UpdateScrollLines();
    void StopDmaAndFreeBuffers();
    void Reset();
    void Advance();
    void InitBuffersAndLoadCastleNcg();

    /* 00 */ s32 mBufferIndex;
    /* 04 */ u16 *mFirstLineBuffer;
    /* 08 */ u16 *mSecondLineBuffer;
    /* 0c */ u8 *mTileData;
    /* 10 */ s32 mFirstScrollPosition;
    /* 14 */ s32 mSecondScrollPosition;
    /* 18 */ s32 mImageShownFrames;
    /* 1c */ s32 mImageIndex;
};

class TitleMenu;

class TitleCharacter;

class TitleKoopajr;

class Peach;

class ShellGreenB;

class TitleFlasher;

class Kinoji;

class SLogo;

class SHana;

class TtlBird;

extern TitleMenu *gTitleMenu;

// Values of TitleSequence::mState.
#define TITLE_SEQUENCE_AFTER_LOGO_FIRST_SLIDE 19

#define TITLE_SEQUENCE_SHOW_CHILDREN_WHEN_READY 0

#define TITLE_SEQUENCE_START_SOUND_AFTER_FRAMES 1

#define TITLE_SEQUENCE_ENTER_HALT_AFTER_FRAMES 2

#define TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES 3

#define TITLE_SEQUENCE_ENABLE_WINDOW 4

#define TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES 5

#define TITLE_SEQUENCE_KOOPAJR_FIRST_ANIMATION 6

#define TITLE_SEQUENCE_KOOPAJR_CATCH 7

#define TITLE_SEQUENCE_WINDOW_DISABLED 9

#define TITLE_SEQUENCE_LUIGI_MOVING 12

#define TITLE_SEQUENCE_MOVE_FIRST_CHARACTER_LEFT 13

#define TITLE_SEQUENCE_MOVE_LEFT_RUN 14

#define TITLE_SEQUENCE_FIRST_CHARACTER_RIGHT 15

#define TITLE_SEQUENCE_FIRST_CHARACTER_RUN_RIGHT 16

#define TITLE_SEQUENCE_JUMP_HIT 17

#define TITLE_SEQUENCE_LUIGI_MOVING_RIGHT 21

#define TITLE_SEQUENCE_PUT_BACKGROUND_TWO 22

#define TITLE_SEQUENCE_BACKGROUND_TWO_IN_FRONT 23

#define TITLE_SEQUENCE_RESET_TO_LOGO_SCREEN 26

#define TITLE_SEQUENCE_ADVANCE_NO_INPUT_FRAMES 27

typedef struct TitleSequence {
    TitleSequence();
    virtual ~TitleSequence();
    void StartHanaAnimationOnPass(WorldObject *passingObject);
    void ShowChildrenWhenReady();
    void Update();
    void DrawEmitterManagersAndLogo();
    void EnableMainAndSubScreensWrapper();
    void Release();
    void CreateChildren();
    void LoadFilesAndInitEmitterManagers();
    void LoadObjFileTablesAndPalette();
    void LoadBgGraphics();
    void InitVramLoadFilesAndEnterState(TitleMenu *titleMenu);
    void SkipToLogoScreen();
    void AdvanceScroll();
    void UpdateState();
    void SetState(s32 newState);
    void NopStateHandler();
    void AdvanceNoInputFrames();
    void ResetToLogoScreenAfterTransition();
    void ResetSceneAfterTransition();
    void RequestTransitionAfterFrames();
    void PutBackgroundTwoInFrontAfterFrames();
    void MoveLuigiRightAfterFrames();
    void MoveFirstCharacterRightAfterFrames();
    void StartLuigiMovingAfterFrames();
    void FinishDemoOrContinueAfterFrames();
    void DisableWindowAfterFrames();
    void EnterKoopajrStateAfterFrames();
    void EnableWindowAfterFrames();
    void LeaveHaltStateAfterFrames();
    void EnterHaltStateAfterFrames();
    void StartSoundAfterFrames();
    void ResetAndEnterHiddenState();
    void ResetToLogoScreen();
    static TitleSequenceFn ResetSceneAfterTransitionFunc();
    static TitleSequenceFn ResetSceneAfterTransition2Func();
    static TitleSequenceFn HandlerForGroup5(s32 use);
    static TitleSequenceFn MoveLuigiRightAfterFramesFunc();
    static TitleSequenceFn NopStateHandler4Func();
    static TitleSequenceFn NopStateHandler6Func();
    static TitleSequenceFn HandlerForGroup1(s32 use);
    static TitleSequenceFn StartLuigiMovingAfterFramesFunc();
    static TitleSequenceFn HandlerForGroup3(s32 use);
    static TitleSequenceFn HandlerForGroup4(s32 use);
    static TitleSequenceFn HandlerForGroup2(s32 use);

    /* 004 */ s32 mState;
    /* 008 */ TitleSequenceFn mStateHandler;
    /* 010 */ TitleCharacter *mFirstCharacter;
    /* 014 */ TitleCharacter *mSecondLuigiCharacter;
    /* 018 */ TitleKoopajr *mKoopajr;
    /* 01c */ Peach *mPeach;
    /* 020 */ ShellGreenB *mShellGreenB;
    /* 024 */ TitleFlasher *mFlasher;
    /* 028 */ Kinoji *mKinoji;
    /* 02c */ SLogo *mSLogo;
    /* 030 */ SHana *mFirstHana;
    /* 034 */ SHana *mSecondHana;
    /* 038 */ TtlBird *mTtlBird;
    // the handler that waits for input also zeroes it on a key press or touch
    /* 03c */ s32 mStateFrames;
    /* 040 */ s32 mScrollSpeed;
    /* 044 */ s32 mScrollOffset;
    /* 048 */ TitleLogo mLogo;
    /* 0c4 */ ViewOscillation mViewOscillation;
    /* 0dc */ TransitionRequest mTransitionRequest;
    /* 0e8 */ WindowSwitch mWindowSwitch;
    /* 0eb */ u8 pad_0eb[0x1];
    /* 0ec */ BackgroundPriority mBackgroundPriority;
    /* 0f0 */ ScrollingBackground mScrollingBackground;
    /* 110 */ EmitterManagerHolder mEmitterManagers;
    /* 904 */ u8 mFirstCharacterIndex;
    /* 905 */ u8 mAlternateSequence;
    /* 906 */ u8 mSkipUpdate;
    /* 907 */ u8 mChildrenHidden;
} TitleSequence;

extern TitleSequence *gTitleSequence;

class Kinoji;

class TtlBird;

class TitleFlasher;

typedef void (TitleFlasher::*TitleFlasherFn)();

class TitleFlasher : public WorldObject {
public:
    TitleFlasher();
    virtual ~TitleFlasher();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void KeepFirstFlashPositionEmitter();
    void KeepFlashEmitters(s32 flashIndex);
    void KeepFollowingEmitters();
    void SetLightLevel(s32 lightLevel);
    void AdvanceSway(s32 angleStep, s32 amplitudeShift);
    void AdvanceDeparture();
    void AdvanceFlashes();
    void AdvanceApproach();
    void AdvanceUntilApproach();

    /* 120 */ u8 mFlashStep;
    /* 121 */ u8 mState;
    /* 122 */ s16 mSwayAngle;
    /* 124 */ s16 mEmitterParameter;
    /* 126 */ u8 pad_126[2];
    // restarts inside state 2 for its sub-steps and is multiplied into the x step in state 3
    /* 128 */ s32 mStateFrames;
    /* 12c */ s32 mSwayAmplitude;
    /* 130 */ TitleSequence *mCreator;
    /* 134 */ u32 mFirstFollowingEmitterHandle;
    /* 138 */ u32 mSecondFollowingEmitterHandle;
    /* 13c */ u32 mFirstFlashEmitterHandle;
    /* 140 */ u32 mSecondFlashEmitterHandle;
    /* 144 */ u32 mThirdFlashEmitterHandle;
    /* 148 */ u32 mFourthFlashEmitterHandle;
    /* 14c */ u32 mFifthFlashEmitterHandle;
    /* 150 */ u32 mFirstFlashPositionEmitterHandle;
    /* 154 */ u32 mUnk_154;
    /* 158 */ u32 mUnk_158;
};

class TitleKoopajr;

typedef void (TitleKoopajr::*TitleKoopajrFn)();

#define TITLE_KOOPAJR_STATE_HOLD_FIRST_ANIMATION 0

#define TITLE_KOOPAJR_STATE_FIRST_ANIMATION 1

#define TITLE_KOOPAJR_STATE_SECOND_ANIMATION 2

#define TITLE_KOOPAJR_STATE_STOP_AT_LEFT_LIMIT 3

#define TITLE_KOOPAJR_STATE_HOLD_MOVE_RIGHT 4

#define TITLE_KOOPAJR_STATE_UNTIL_RIGHT_LIMIT 5

#define TITLE_KOOPAJR_STATE_HOLD_ORBIT 6

#define TITLE_KOOPAJR_STATE_ORBIT 7

// TitleKoopajr: the object of kind 0x132 that TitleSequence creates and keeps in mKoopajr.
class TitleKoopajr : public WorldObject {
public:
    TitleKoopajr() {}
    virtual ~TitleKoopajr() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void SetState(s32 state);
    void AdvanceOrbit();
    void AdvanceHoldThenStartOrbit();
    void AdvanceUntilRightLimit();
    void AdvanceHoldThenMoveRight();
    void StopAtLeftLimit();
    void AdvanceSecondAnimation();
    void AdvanceFirstAnimation();
    void AdvanceHoldThenStartFirstAnimation();

    /* 120 */ ModelRenderAnimation mKoopajrDemoNsbmdAndKoopajrTtlNsbca;
    /* 1c8 */ TitleKoopajrFn mStateHandler;
    /* 1d0 */ s32 mStateNumber;
    /* 1d4 */ TitleSequence *mCreator;
    /* 1d8 */ s32 mAngle;
    /* 1dc */ u32 mObjectId;
// TitleKoopajr: index into the sound frame list of the current animation state.
    /* 1e0 */ s32 mFrameTableIndex;
};

class ShellGreenB;

typedef void (ShellGreenB::*ShellGreenBFn)();

class ShellGreenB : public WorldObject {
public:
    ShellGreenB() {}
    virtual ~ShellGreenB() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void SetState(s32 stateNumber);
    void StartHanaAnimationsAtFrames();
    void RequestViewOscillationAfterFrames();
    void StopAtLeftLimit();
    void MoveLeftOnCreatorState();

    /* 120 */ ModelRender mShellGreenBNsbmd;
    /* 1b0 */ ShellGreenBFn mStateHandler;
    /* 1b8 */ s32 mStateNumber;
    /* 1bc */ TitleSequence *mCreator;
    /* 1c0 */ s32 mStateFrames;
    /* 1c4 */ u32 mObjectId;
};

class TitleCharacter;

typedef void (TitleCharacter::*TitleCharacterFn)();

#define TITLE_CHARACTER_PARAM_MOVE_ON_CREATOR 2

#define TITLE_CHARACTER_PARAM_REQUEST_LARGEST 4

#define TITLE_FLASHER_FLASH_STEP_NO_FLASH 0xf0

#define TITLE_FLASHER_EMITTER_PARAMETER_START 0x99a

class TitleCharacter : public WorldObject {
public:
    TitleCharacter() {}
    virtual ~TitleCharacter() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void StartSoundOnAnimationFrames(u32 frameBefore);
    void SetState(s32 stateNumber);
    void AdvanceAroundCircle();
    void StartCircleLuigiRunOnCreatorState();
    void StopAtRightLimitAndNotifyCreator();
    void MoveRightLuigiRunOnCreatorState();
    void StopAtLeftLimitAndResetScale();
    void StartMovingLeftLuigiRun();
    void StartSoundAndAnimationAfterStop();
    void StopAtPositionAndStartSound();
    void NotifyCreatorAtPosition();
    void StartMovingOnCreatorState();
    void AdvanceAroundCircleAndNotifyCreator();
    void StartCircleOnCreatorState();
    void EmitUntilRightLimit();
    void StartMovingAfterFrames();
    void FaceRightWhenStopped();
    void StartAnimationWhenSlow();
    void AdvanceJumpUntilLanding();
    void StartJumpAfterFrames();
    void FaceLeftAfterAnimationEnd();
    void EmitAndStartAnimationWhenSlowRight();
    void StartBrakingAtRightPosition();
    void MoveRightOnCreatorState();
    void ResetScaleAtLeftLimit();
    void StartMovingLeftWithRunAnimation();
    void FaceRightAfterAnimationEnd();
    void EmitAndStartAnimationWhenSlowLeft();
    void StartBrakingAtLeftPosition();
    void MoveLeftOnCreatorState();
    void NotifyCreatorAtRightLimit();
    void MoveRightFromEdgeOnCreator();
    void StopAtLeftLimitAndNotifyCreator();
    void StartMovingLeftAfterAnimationFrame();
    void GrowAndStopAfterFrames();
    void AdvanceGrowAndDecreaseAngle();
    void AdvanceGrowAndIncreaseAngle();
    void StartMovingAfterAnimationFrame();
    void StartSoundOnCreatorCatch();
    void StartSoundAndAnimationAfterFrames();
    void AdvanceShrinkAndDecreaseAngle();
    void AdvanceShrinkAndIncreaseAngle();
    void StartMovingAfterAnimationEnd();
    void StartSoundOnCreatorSurprise();
    void StartSoundAfterAnimationEnd();
    void StopOnCreatorHalt();

    /* 120 */ TitleCharacterModel mModel;
    /* 4f8 */ TitleCharacterFn mStateHandler;
    /* 500 */ s32 mStateNumber;
    /* 504 */ TitleSequence *mCreator;
    /* 508 */ s32 mStateFrames;
    /* 50c */ s32 mAngle;
    /* 510 */ s32 mUnk_510;
    /* 514 */ s32 mObjectId;
};

class Peach;

typedef void (Peach::*PeachFn)();

class Peach : public WorldObject {
public:
    Peach() {}
    virtual ~Peach() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void SetState(s32 stateNumber);
    void FollowKoopajr();
    void FollowKoopajrAndStartSound();
    void MoveAfterAnimationEnd();
    void StartAnimationOnCreatorCatch();
    void StartPersonAfterSurpriseEnd();
    void StartAnimationOnCreatorSurprise();
    void StartNoticeWaitAfterNoticeEnd();
    void StopAndStartNoticeAfterFrames();
    void StartOnCreatorHalt();

    /* 120 */ ModelRenderAnimation mPeachNsbmdAndPeachTtlNsbca;
    /* 1c8 */ PeachFn mStateHandler;
    /* 1d0 */ s32 mStateNumber;
    /* 1d4 */ TitleSequence *mCreator;
    /* 1d8 */ s32 mStateFrames;
};

class KinojiEntry;

class Kinoji : public WorldObject {
public:
    Kinoji();
    virtual ~Kinoji();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 120 */ ModelRenderAnimation mKinojiNsbmdAndNsbca;
    /* 1c8 */ TitleSequence *mCreator;
    /* 1cc */ KinojiEntry mEntries[5];
};

class SLogo;

typedef void (SLogo::*SLogoFn)();

class SLogo : public WorldObject {
public:
    SLogo() {}
    virtual ~SLogo() {}
    virtual s32 TryInitOnCreate();
    void SetState(s32 stateNumber);
    void NopStateHandler();
    void AdvanceFadeInThenSetCreatorState();
    void StartBlendAlphaOnCreatorState();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 120 */ ModelRender mSLogoNsbmd;
    /* 1b0 */ SLogoFn mStateHandler;
    /* 1b8 */ s32 mStateNumber;
    /* 1bc */ TitleSequence *mCreator;
    /* 1c0 */ s32 mFadeAlpha;
};

extern SLogoFn gSLogoStateHandlerTable[];

// SHana: hana is Japanese for flower; the stems s_hana1, s_hana2 and s_hana are the two flower models and their
// animation file.
class SHana : public WorldObject {
public:
    SHana() {}
    virtual ~SHana() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 120 */ ModelRenderAnimation mSHanaNsbmdAndNsbca;
    /* 1c8 */ TitleSequence *mCreator;
    /* 1cc */ WorldObject *mTriggerObject;
};

class TtlBirdEntry;

class TtlBird : public WorldObject {
public:
    TtlBird();
    virtual ~TtlBird();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 120 */ ModelRenderAnimation mTtlBirdNsbmdAndNsbca;
    /* 1c8 */ TitleSequence *mCreator;
    /* 1cc */ TtlBirdEntry mEntries[2];
};

extern u8 gIsMenuSelectionConfirmed;
extern u8 gMenuSelected;
