#pragma once

#include "types.h"
#include "ov127/scene.h"
#include "ov127/dealer.h"
#include "ov127/mic_sampling.h"
#include "main/emitter_managers.h"
#include "autoload_2/vector.h"

struct OamSourceEntry;
struct NNSG3dResFileHeader;

extern OamSourceEntry *gDigitGlyphEntryLists[];

class ValueTableScene;
extern ValueTableScene *gLiveObject;

extern s16 gNeverWrittenValue;

extern const s32 gMaxByDigitCount[];

extern const u8 gSoundSeqOffsetTable[];

class ValueTableSceneStateMachine;
typedef void (ValueTableSceneStateMachine::*ValueTableSceneStateMachineFn)();

// ValueTableSceneStateMachine: StartState picks an enter function by state; ending handlers call ResetWithStartCode.
class ValueTableSceneStateMachine {
public:
    ValueTableSceneStateMachine();
    void DrawByDrawFunc();
    void AdvanceTimerAndHandlerFunc();
    void StartState(s32 state);
    void DrawValueTableAndEntry();
    void DrawLatestValueDigitsAndEntries();
    void DrawLatestValueCentered();
    void AdvanceTouchThenValueTable();
    void EnterOverridableKindThenTouch();
    void AdvanceTouchThenValueTable2();
    void EnterKindThenTouch();
    void AdvanceValueTableShowKindThenTouch();
    void EnterValueTable();
    void AdvanceValueTableUntilTouch();
    void EnterValueTableByTopValueBeaten();
    void EnterKindOneSecondThenFadeOut();
    void AdvanceFadeOutThenResetIfAllowed();
    void EnterKindThenLatestValueDigits();
    void AdvanceShowButtonsThenChoice();
    void EnterButtons();
    void EnterButtonsWrapper();
    void AdvanceCenteredThenFinishIfAllowed();
    void EnterLatestValueCentered();
    void AdvanceButtonsFadeOutOrNextScene();
    void AdvanceShowButtonsKindZeroOne();
    void EnterKindThenShowButtons();
    void AdvanceFinishWithMusicAfterTimer();
    void EnterOverridableKindAtOffsetY();
    void AdvanceFinishAfterTimer();
    void EnterFinish();
    void EnterKindThenFinishAfterTimer();
    void AdvanceByTargetAmountWithoutTimer();
    void AdvanceStopAfterTimer();
    void EnterKindWithSoundThenStop();
    void AdvanceShowKindThenSwitchFade();
    void AdvanceByTargetAmount();
    void EnterKindWithSoundByAmount();
    void AdvanceFinishMusicAfterGuardedTimer();
    void EnterOverridableKindWithSound();
    void AdvanceFinishWhenFadedOut();
    void AdvanceShowButtons();
    void AdvanceButtonChoice();
    void EnterOverridableKindThenShowButtons();
    void AdvanceFadeOutThenFinishIfAllowed();
    void EnterKindThenFadeOut();
    void AdvanceFadeOutThenFinishNoMusic();
    void EnterTimerThenFadeOut();
    void AdvanceFadeOutThenFinish();
    void EnterOverridableKindThenFadeOut();

    /* 00 */ ValueTableSceneStateMachineFn mEnterFunc;
    /* 08 */ ValueTableSceneStateMachineFn mHandlerFunc;
    /* 10 */ ValueTableSceneStateMachineFn mDrawFunc;
    /* 18 */ s32 mState;
    /* 1c */ s32 mTimer;
    /* 20 */ s32 mUnk_20;
    /* 24 */ s32 mStopped;
};

class AmountSlot;
typedef void (AmountSlot::*AmountSlotFn)();

// AmountSlot: one of gSlots; it moves toward a target point and adds one to or removes one from the amount.
class AmountSlot {
public:
    AmountSlot();
    ~AmountSlot() {}
    void AdvanceAfterTimerToTargetAddAmount();
    void ResetSlot();
    void StartMoveToCorner(PlaneVector *startPos);
    void AdvanceToTargetAddAmountAndRemove();
    void StartAddToAmount();
    void AdvanceVerticalMoveThenRemove2();
    void AdvanceApproachTargetPos();
    void StartRemovalFromCorner();
    void AdvanceVerticalMoveThenRemove();
    void AdvanceToTargetThenVerticalMove();
    void StartRemoval();
    void StartMoveFromCornerRemoveAmount(PlaneVector *targetPos);
    void ClearPresent();
    void AdvanceToTargetAddAmount();
    void AdvancePositionToTarget();
    void DrawIfPresent();
    void AdvanceHandlerFunc();

    /* 00 */ AmountSlotFn mHandlerFunc;
    /* 08 */ PlaneVector mPos;
    /* 14 */ PlaneVector mTargetPos;
    /* 20 */ PlaneVector mSpeedPerCall;
    /* 2c */ s16 mTimer;
    /* 2e */ u8 mPresent;
};

void DrawTouchButtons(void);
void AdvanceTouchButtons(void);
void DrawParticlePool(void);
void AdvanceParticlePool(void);
void StopMusicIfKindZeroElseStart(void);
void RemoveButtonsOfKind(s32 kind);
void DisableAllVramBanks(void);
void ClearBgScrolls(void);
void ResetVramAllocators(void);
void EndJingleAndStartSceneMusic(void);
void StopMusicOrStartSceneMusic(void);
void StartJingle(s32 jingleId);
void OpenButton(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle);
void DrawMatrixEntryOnLowerAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);
s32 GetScreenGap(void);
BOOL TryActivateButtonOfKind(s32 kind);
void ResetButtonsParticlesAndTileSlots(void);
u16 CopyMicSamples(void);
u8 ComputeMicLevel(void);
void StopMicSampling(void);
BOOL IsMicSampleAnalysisActive(void);
void StopMicSampleAnalysis(void);
void SetButtonShownByKind(s32 kind, u8 shownValue);
void StartSoundAndSetupTracks(s32 soundId, s32 flags, s32 volume, s32 pitch, s32 pan);

typedef struct FigureShownFrameLimits {
    /* 00 */ s32 mShownFrameLimits[14];
} FigureShownFrameLimits;
extern const FigureShownFrameLimits gFigureShownFrameLimits;
extern OamSourceEntry *gParticleOamEntriesByAge[];
extern OamSourceEntry *gPieceZoneSceneOamEntryTable[];
extern OamSourceEntry *gPieceZoneSceneOamEntry;
extern const s32 gZoneActorX[];
extern const s32 gZoneActorY[];
extern const s32 gEntranceActorX[];
extern const s32 gEntranceActorY[];
extern const s32 gCycleActorY[];
extern OamSourceEntry *gWrongFigureOamEntriesByImage[];

typedef struct WrongFigureFrameOrder {
    /* 00 */ s32 mImageIndices[13];
} WrongFigureFrameOrder;
extern const WrongFigureFrameOrder gWrongFigureFrameOrder;

// Values of BridgeLayout.mSolvedSpeedUpKind: the speed goes up after no, every other or every solved layout.
#define BRIDGE_LAYOUT_SPEED_UP_NONE 0
#define BRIDGE_LAYOUT_SPEED_UP_EVERY_OTHER 1
#define BRIDGE_LAYOUT_SPEED_UP_EVERY 2

#define BRIDGE_LAYOUT_UPPER_NONE 0
#define BRIDGE_LAYOUT_UPPER_FIVE_RANDOM_SKIP 1
#define BRIDGE_LAYOUT_UPPER_ALL_RANDOM_SKIPS 2
#define BRIDGE_LAYOUT_UPPER_ALL 3

#define BRIDGE_LAYOUT_LOWER_NONE 0
#define BRIDGE_LAYOUT_LOWER_THREE 1

typedef struct BridgeLayout {
    /* 00 */ s32 mTokenCount;
    /* 04 */ s32 mCorrectLaneCount;
    /* 08 */ s32 mSpeedMultiplier;
    /* 0c */ s32 mUpperBridgeKind;
    /* 10 */ s32 mLowerBridgeKind;
    /* 14 */ s32 mTokenStartGapSeconds;
    /* 18 */ s32 mSolvedSpeedUpKind;
} BridgeLayout;
extern const BridgeLayout gLayouts[];
void SaveAndEqualizeVolumeTargets(void);
void StopMusic(s32 frameCount);
void StartSoundSeqArcAndSetupTracks(s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch, s32 pan);
s32 ComputeSoundPanFromFixedX(s32 positionX);
void StartSound2(s32 soundId);
s32 StartOrRenewEntryIdAndSetupTracks(s32 entryId, s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch,
                                      s32 pan, s16 frameCount);

extern OamSourceEntry *gValueTableSceneOamEntryTable[];

extern OamSourceEntry gValueTableSceneScaledOamEntries[];

extern s32 gScaleCycleRemaining;

extern u16 gSubObjPalette[];

extern u8 gValueTableCompressedObjHalfwords[];

void DrawEntryOnScreenWithNullMatrix(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority);
void DrawMatrixEntryOnScreen(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority, s32 *matrix);
void SetScreenGap(s32 gap);
void DrawMatrixEntryOnUpperAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);
void DrawEachEntryOnLowerWithMatrix(OamSourceEntry *entries, s32 column, s32 row, s32 *matrix);
void RequestNextScene(void);
struct OamRecord;
void StartSound(s32 soundId);
void StartSound2(s32 soundId);
s32 StartOrRenewEntryId(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount);
extern const s32 gCurtainStartXs[];
extern const s32 gReflectSpeeds[];
extern const u16 gCorrectSoundIdsByTier[];
extern const s32 gKindAngleSpeeds[];
extern const s32 gVerticalSpeeds[];
extern const s32 gHorizontalSpeeds[];
extern const s32 gRandomAngleSpeeds[];
extern const s32 gSideVelocityLimits[];
extern const s32 gFixedAngleSpeeds[];
extern const s32 gSideStartVelocitiesY[];
extern const s32 gSideVelocityChanges[];
extern u16 gTargetKindTileIndices[];
extern u8 gPatternPieceStates[];
extern u8 gTargetKindTable[];
void StopSeqsOfFivePlayers(s32 frameCount);
void RestoreSavedVolumeTargets(void);

#define VALUE_TABLE_SCENE_TALLY_COUNT_MAX 9999

class ValueTableScene : public Scene {
public:
    ValueTableScene();
    virtual ~ValueTableScene();
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 result);
    virtual void ProcessDeleteResult(s32 result);
    virtual s32 AdvanceOnExecute();
    virtual BOOL TryPassExecuteGate();
    virtual s32 DrawObject();
    virtual s32 TryPassDrawGate();
    virtual void NotifyEndRequested();
    virtual BOOL UpdateBeforeGeometryFlush();
    virtual BOOL TryContinueFrameStart();
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
    virtual void StartNextSceneRequest();
    virtual s32 GetScreenMode();
    virtual s32 GetOpenCount();
    virtual void NotifyKindButtonOpening();
    virtual void OpenButtonPanel();
    virtual void CloseButtonPanel();
    virtual void SaveDisplayAndUploadPanelGraphics();
    virtual void RestoreDisplayAndObjCopies();
    virtual void SetupAfterCreateGate();
    virtual void SetupTextAndLoadSubObjChars(s32 unusedArgument);
    virtual void SetupBanksAndLoadObjFiles();
    virtual BOOL func_v37();
    void DrawAlternatingEntry(s32 drawX, s32 drawY);
    s32 GetInsertIndex(s32 unused);
    s32 GetInsertIndexForValue(s32 value);
    void AddToTable();
    u32 GetTableSlot();
    void DrawButtonsAndScaledEntries();
    void AdvanceButtons();
    void DrawBlinkingEntries();
    void DrawTallyForCount(s32 count);
    void DrawValueTable();
    void DrawValueByKind(s32 drawX, s32 drawY, s32 value);
    void RemoveFromTargetAmount(s32 amount);
    void AddToTargetAmount(s32 amount);
    void DrawShownAmount(s32 drawX, s32 drawY, s32 drawMode);
    void DrawTally(s32 unusedA, s32 unusedB, s32 unusedC);

    /* 80 */ s32 mPrevTallyCount;
    /* 84 */ s32 mTallyRiseFrames;
    /* 88 */ s32 mTallyRiseFrameCount;
    /* 8c */ s32 mRevealFrames;
    /* 90 */ s32 mInsertIndex;
    /* 94 */ s32 mSavedSubBgBank;
    /* 98 */ s32 mSavedSubObjBank;
    /* 9c */ s32 mTargetAmount;
    /* a0 */ s32 mShownAmount;
    /* a4 */ s32 mUnk_a4;
    /* a8 */ s32 mTallyCount;
    /* ac */ s32 mHighestTallyCount;
    /* b0 */ u16 mEntryBlinkFrames;
    /* b2 */ u8 mIsEntryEnabled;
    /* b3 */ u8 mBlinkCycles;
    /* b4 */ ValueTableSceneStateMachine mStateMachine;
    /* dc */ s32 mSavedMainDispcntBits;
    /* e0 */ s32 mSavedSubDispcntBits;
    /* e4 */ s32 mSavedPowcntFlag;
    /* e8 */ u8 mObjVramCopy[0x2000];
    /* 20e8 */ u8 mObjPlttCopy[0x340];
    /* 2428 */ u8 pad_2428[0xc0];
    /* 24e8 */ s32 mOpenCount;
    /* 24ec */ s32 mPrevOpenCount;
    /* 24f0 */ s32 mUnk_24f0;
    /* 24f4 */ TouchPoint mFirstButtonPos;
    /* 24f8 */ TouchPoint mSecondButtonPos;
    /* 24fc */ TouchPoint mThirdButtonPos;
    /* 2500 */ s32 mButtonChoiceProgress;
    /* 2504 */ s16 mButtonChoiceRemaining;
    /* 2506 */ s16 mButtonChoice;
    /* 2508 */ s32 mSecondButtonLatch;
    /* 250c */ s32 mLatestValue;
    /* 2510 */ s32 mTopValue;
    /* 2514 */ s32 mBestValue;
    /* 2518 */ s32 mBestValueCopy;
    /* 251c */ u8 mTopValueBeaten;
    /* 251d */ u8 pad_251d[0x1];
    /* 251e */ s16 mUnk_251e;
};

class CameraScene : public ValueTableScene {
public:
    CameraScene() {}
    virtual ~CameraScene() {}
    virtual void ProcessCreateResult(s32 createResult);
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual BOOL TryPassExecuteGate();
    virtual s32 TryPassDrawGate();
    virtual s32 GetScreenMode();
    virtual void SetupBanksAndLoadObjFiles();
    void LoadSubBg3();

    /* 2520 */ Camera mCamera;
    /* 25e8 */ EmitterManagerHolder mEmitterManagers;
};

class TwoCameraScene : public ValueTableScene {
public:
    virtual ~TwoCameraScene() {}
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 result);
    virtual void ProcessDeleteResult(s32 result);
    virtual BOOL TryPassExecuteGate();
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 result);
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
    virtual s32 GetScreenMode();
    virtual void OpenButtonPanel();
    virtual void CloseButtonPanel();
    virtual void SaveDisplayAndUploadPanelGraphics();
    virtual void RestoreDisplayAndObjCopies();
    virtual void SetupAfterCreateGate();
    virtual void SetupBanksAndLoadObjFiles();
    void ClearMainOamOnly();

    /* 2520 */ u8 pad_2520[0x4];
    /* 2524 */ Camera mCameras[2];
    /* 26b4 */ EmitterManagerHolder mEmitterManagers;
    /* 2ea8 */ s32 mUnk_2ea8;
};

extern OamMatrixRecord gSceneSubOamCopy[128];

extern ModelFile gRibbonModelFile;
extern AnimationFile gRibbonJumpAnimationFile;
extern AnimationFile gRibbonAlternateJumpAnimationFile;
extern AnimationFile gRibbonWjmpAnimationFile;
extern AnimationFile gRibbonUnreadAnimationFile;
extern AnimationFile gRibbonStruggleAnimationFile;
extern AnimationFile gRibbonWalkAnimationFile;
extern AnimationFile gRibbonTurnAnimationFile;
extern AnimationFile gRibbonRollJumpAnimationFile;
extern AnimationFile gRibbonRollJumpEndAnimationFile;
extern AnimationFile gRibbonHangUpAnimationFile;
extern AnimationFile gRibbonTrnedAnimationFile;
extern AnimationFile gRibbonJmpedAnimationFile;
extern AnimationFile gRibbonSdownAnimationFile;

extern s32 gHeightByRow[];

extern s32 gStartPositionIndex;

class RibbonCharacter;
typedef void (RibbonCharacter::*RibbonCharacterFn)();

extern NNSG3dResFileHeader **gRibbonAnimationTable[];

extern const Vec3 gRibbonModelDrawScale;

typedef struct StartPosition {
    /* 00 */ s32 mX;
    /* 04 */ s32 mY;
    /* 08 */ s32 mZ;
} StartPosition;
extern const StartPosition gStartPositions[];

void StartSoundWithPanFromFixedX(s32 soundId, s32 positionX);

void AddFallMarker(s32 screenColumn, s32 screenRow);
NNSG3dResFileHeader *AcquireFileHeaderWithResSetup(ReferenceCountedFile *referenceCountedFile);
NNSG3dResFileHeader *AcquireFileHeader(ReferenceCountedFile *referenceCountedFile);
void *InitModelFileAndReturn(void *file, u32 fileId);
ReferenceCountedFile *SetModelFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile);

typedef struct RiseMarker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u8 mCounter;
    /* 0d */ u8 mIsActive;
    /* 0e */ u8 mStep;
    /* 0f */ u8 mBonusSecondsRemaining;
    /* 10 */ u8 mIsShown;
    /* 11 */ u8 pad_11[0x3];
} RiseMarker;
extern RiseMarker gRiseMarker[];

class Piece;
extern Piece *gFirstTouchedPiece;
extern Piece *gSecondTouchedPiece;
extern Piece *gFirstPiece;

// RibbonCharacter: an object the ribbon tests. mHandlerFunc is the state run every call; Right means x > 0, the side
// where AdvanceLandOnRow picks the row from mRow, Left means x <= 0, where it tests only the first row height.
class RibbonCharacter : public RibbonTarget {
public:
    RibbonCharacter();
    ~RibbonCharacter();
    virtual Vector *GetPosition();
    virtual Vector *GetPrevPosition();
    virtual Vector *GetVelocity();
    virtual BOOL IsCrossable();
    void DrawWithScaleWrapper();
    void RefreshModelMatrix();
    static RibbonCharacterFn AdvanceMoveToRightLimitAndTurnFunc();
    static RibbonCharacterFn AdvanceMoveRightThenRiseFunc();
    static RibbonCharacterFn ResetIfBelowBottomFunc();
    void AdvanceHandlerAndMove();
    void AdvanceVelocityAndPosition();
    void ResetIfBelowBottom();
    void StartLaunchUpThenReset();
    void AdvanceMoveOffscreenThenReset();
    void StartMoveOffscreen();
    void AdvanceApproachRowHeight();
    void StartApproachRowHeight();
    void AdvanceLandOnRow();
    void StartLandOnRow();
    void AdvanceRisingMoveWithFrameSounds();
    void StartImpulseMoveWithEmitters();
    void StartFallingMove();
    void StartMoveToRightLimit();
    void StartMoveToLeftLimit();
    void ResetToStart();
    void AdvanceRisingMove();
    void StartImpulseMove();
    void StartRisingMove();
    void AdvanceFallOut();
    void StartFallOut();
    void AdvanceFallingMove();
    void AdvanceMoveLeftThenRise();
    void StartMoveLeft();
    void AdvanceMoveToRightLimitAndTurn();
    void AdvanceMoveRightThenRise();
    void StartMoveRight();
    void AdvanceMoveToLeftLimitAndTurn();
    BOOL IsAtStart();
    void SetYToFirstRowHeight();
    BOOL TryInitModelAndAnimation();
    BOOL TryInitArray(s32 arrayCount);

    /* 20 */ Vector mPos;
    /* 30 */ Vector mPrevPos;
    /* 40 */ Vector mVelocity;
    /* 50 */ s32 mGravity;
    /* 54 */ s32 mLaunchVelocityY;
    /* 58 */ Rotation mRotation;
    /* 64 */ s16 mScreenPosX;
    /* 66 */ s16 mScreenPosY;
    /* 68 */ s16 mRow;
    /* 6a */ u8 pad_6a[0x2];
    /* 6c */ u32 mObjectId;
    /* 70 */ s32 mAnimationIndex;
    // written only with 0 (StartImpulseMoveWithEmitters), never read.
    /* 74 */ s32 mUnk_74;
    /* 78 */ s16 mTimer;
    /* 7a */ u8 pad_7a[0x2];
    /* 7c */ RibbonCharacterFn mHandlerFunc;
    /* 84 */ ModelRenderDefaultScaleAnimation mModelAndAnimation;
};

#define DIE_STATE_HIDDEN_UNTIL_STARTED 0
#define DIE_STATE_TIMER_THEN_APPROACH_HOME 1
#define DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED 2
#define DIE_STATE_RAISED_UNTIL_CONFIRMED 3
#define DIE_STATE_OFFSCREEN_AND_REPLACE 4
#define DIE_STATE_MOVE_TO_HOME 5
#define DIE_STATE_REPLACED_OFFSCREEN 6
#define DIE_STATE_MOVE_TO_TARGET_COLUMN 7
#define DIE_STATE_AT_TARGET_COLUMN 8
#define DIE_STATE_MOVE_TO_ROW_Y 9
#define DIE_STATE_TIMER_THEN_MOVE_TARGET_X 10

class Die {
public:
    Die() {}
    ~Die() {}
    virtual void DrawDieImage();
    virtual void AdvanceState();
    virtual s32 GetOffscreenPosY();
    void ResetKeepingHomePos();
    void InitWithHomePos(PlaneVector *homePos);
    void StartMoveAllToRowY();
    void StartMoveOffLeft();
    void StartMoveToColumn(s32 columnIndex);
    void StartRerollSingleValues();
    s32 ComputeRepeatKindAndTopValues(s16 *topValues);
    s32 CompareByRepeats(Die *otherDice);
    BOOL DoesEveryDieShowFinalImage();
    BOOL DoesEveryDieHaveState(s32 state);
    s32 CountWithState(s32 state);
    s32 GetFirstIndexByState(s32 state);

    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mHomePos;
    /* 1c */ PlaneVector mSpeedPerCall;
    /* 28 */ PlaneVector mTargetPos;
    /* 34 */ s32 mImageIndexFixed;
    /* 38 */ s16 mTimer;
    /* 3a */ u8 mValue;
    /* 3b */ u8 mState;
    /* 3c */ u8 mIsRevealed;
    /* 3d */ u8 mIsRepeated;
    /* 3e */ u8 pad_3e[0x2];
};

class NoTouchDie : public Die {
public:
    NoTouchDie() {}
    ~NoTouchDie() {}
    virtual void DrawDieImage();
    virtual void AdvanceState();
    virtual s32 GetOffscreenPosY();
};

// Values of DiceScene.mState named by what the state does. START_AMOUNT_CHANGE waits until the dealer is ready,
// MOVE_DICE_OFF_LEFT lets the scene finish while a target amount is left and starts the dice moving off left when none
// is left, REMOVE_BUTTON_ON_TIMER advances when the status is 1 and the touch dice compare as -1, and otherwise lets
// the scene finish.
#define DICE_SCENE_STATE_ENABLE_ENTRY 1
#define DICE_SCENE_STATE_DEAL_UNTIL_READY 2
#define DICE_SCENE_STATE_TIMER_THEN_WAIT_CONFIRM 3
#define DICE_SCENE_STATE_WAIT_FOR_CONFIRM 4
#define DICE_SCENE_STATE_REPLACE_UNTIL_READY 5
#define DICE_SCENE_STATE_START_REROLL_SINGLES 6
#define DICE_SCENE_STATE_REROLL_UNTIL_READY 7
#define DICE_SCENE_STATE_SETTLE_NO_TOUCH_DICE 8
#define DICE_SCENE_STATE_SORT_BY_REPEATS 9
#define DICE_SCENE_STATE_WAIT_FOR_TARGET_COLUMNS 10
#define DICE_SCENE_STATE_REVEAL_AND_MOVE_ROW_Y 11
#define DICE_SCENE_STATE_TIMER_THEN_COMPARE 12
#define DICE_SCENE_STATE_TIMER_THEN_START_RESULT 13
#define DICE_SCENE_STATE_REMOVE_COMPARE_BUTTONS 14
#define DICE_SCENE_STATE_START_AMOUNT_CHANGE 15
#define DICE_SCENE_STATE_REMOVE_BUTTON_ON_TIMER 16
#define DICE_SCENE_STATE_MOVE_DICE_OFF_LEFT 17
#define DICE_SCENE_STATE_TIMER_THEN_FINISH 18

class DiceScene : public CameraScene {
public:
    DiceScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual void NotifyDealCycleReached();
    void DrawValueColumnAndConfirmButton();
    void AdvanceStateAndDice();

    /* 2ddc */ Dealer mDealer;
    /* 314c */ Die mTouchDice[5];
    /* 328c */ NoTouchDie mNoTouchDice[5];
    /* 33cc */ s16 mState;
    /* 33ce */ s16 mTimer;
    /* 33d0 */ s16 mDiceStartCount;
    /* 33d2 */ s16 mTouchDiceTopValues[2];
    /* 33d6 */ s16 mNoTouchDiceTopValues[2];
    /* 33da */ s16 mAlternatingFrames;
    /* 33dc */ s16 mShownHighestTallyCount;
    /* 33de */ u8 mUnk_33de;
    /* 33df */ u8 pad_33df[0x1];
};

#define PIECE_SLOT_COUNT 20

// Values of PieceScene.mState named by what the state does.
// START_AMOUNT_CHANGE waits until the dealer is ready, HIDE_PIECES_ON_TIMER ends when the status is at most 1 and
// MOVE_PIECES_OFF_LEFT lets the scene finish while a target amount is left and starts the pieces moving off left when
// none is left.
#define PIECE_SCENE_STATE_ENABLE_ENTRY 1
#define PIECE_SCENE_STATE_UNTIL_DEAL_NOT_BUSY 2
#define PIECE_SCENE_STATE_MATCH_PAIRS 3
#define PIECE_SCENE_STATE_REMOVE_BUTTONS 4
#define PIECE_SCENE_STATE_START_AMOUNT_CHANGE 5
#define PIECE_SCENE_STATE_HIDE_PIECES_ON_TIMER 6
#define PIECE_SCENE_STATE_MOVE_PIECES_OFF_LEFT 7
#define PIECE_SCENE_STATE_TIMER_THEN_FINISH 8
#define PIECE_STATE_TIMER_THEN_MOVE 0
#define PIECE_STATE_MOVE_TO_SLOT_FROM_OUTSIDE 1
#define PIECE_STATE_IN_SLOT 2
#define PIECE_STATE_TOUCHED 3
#define PIECE_STATE_MOVE_TO_SLOT 4
#define PIECE_STATE_MOVE_OFF_LEFT 5

class Piece {
public:
    Piece();
    ~Piece();
    virtual void DrawIfShown();
    virtual void AdvanceStateAtSlot(s32 slotIndex);
    BOOL IsTouchedWhenReady();
    BOOL IsAdjacentWithSameKind(Piece *otherPiece);
    void StartMoveOffLeft(s32 slotIndex);
    void StartMoveToSlot(s32 slotIndex);
    void InitWithSlotIndex(s32 slotIndex);

    /* 04 */ Piece *mPrevPiece;
    /* 08 */ Piece *mNextPiece;
    /* 0c */ PlaneVector mPos;
    /* 18 */ PlaneVector mTargetPos;
    /* 24 */ PlaneVector mSpeedPerCall;
    /* 30 */ s32 mImageIndexFixed;
    /* 34 */ s16 mTimer;
    /* 36 */ s16 mSlotIndex;
    /* 38 */ u8 mKind;
    /* 39 */ u8 mState;
    /* 3a */ u8 mIsShown;
};

extern const s16 gScriptedSwipeY[2];

extern const s16 gScriptedSwipeEndX[2];

extern const s16 gScriptedSwipeStartX[2];

extern s32 gKind5ButtonColumn;

extern s32 gFinishKindY;

extern s32 gOverridableSoundKindY;

extern s32 gValueTableKindY;

extern s32 gFinishKindX;

extern s32 gSecondButtonX;

extern s32 gButtonsKindY;

extern s32 gSoundKindX;

extern s32 gKind5ButtonRow;

extern s32 gOverridableKindX;

extern s32 gOverridableKindY;

extern s32 gValueTableKindX;

extern s32 gOverridableSoundKindX;

extern s32 gSoundKindY;

extern s32 gButtonsKindX;

extern s32 gFirstButtonY;

extern s32 gOverrideKind;

extern s32 gSecondButtonY;

extern s32 gFirstButtonX;

extern s32 gOffsetKindY;

extern s32 gOffsetKindX;

extern s32 gButtonRow;

extern s32 gButtonColumn;

extern s32 gSlotCountLimit;

extern s32 gSignedNumberEnabled;

extern s32 gFallOutsRemaining;

extern s32 gActivePieceCountFixed;

extern s32 gSoundPending;

extern void (*gHandlerFunc)(void);

extern s32 gTimer;

extern s32 gAddInProgress;

extern s32 gAddDisabled;

extern s32 gPacedCount;

extern s32 gSignedNumberVisible;

extern s16 gOffscreenRow;

extern NNSG3dResFileHeader *gRibbonWalkAnimation;

extern NNSG3dResFileHeader *gRibbonStruggleAnimation;

extern NNSG3dResFileHeader *gRibbonJmpedAnimation;

extern NNSG3dResFileHeader *gRibbonWjmpAnimation;

extern NNSG3dResFileHeader *gRibbonRollJumpAnimation;

extern s32 gLaunchSpeedY;

extern s32 gMaxSpeedY;

extern NNSG3dResFileHeader *gRibbonTurnAnimation;

extern NNSG3dResFileHeader *gRibbonHangUpAnimation;

extern NNSG3dResFileHeader *gRibbonAlternateJumpAnimation;

extern NNSG3dResFileHeader *gRibbonUnreadAnimation;

extern NNSG3dResFileHeader *gRibbonTrnedAnimation;

extern s32 gArrayCount;

extern s32 gLaunchSpeedX;

extern RibbonCharacter *gArray;

extern NNSG3dResFileHeader *gRibbonJumpAnimation;

extern NNSG3dResFileHeader *gRibbonRollJumpEndAnimation;

extern s32 gConfirmEvent;

extern s32 gUnreadClearedWithConfirmLatch;

extern s32 gConfirmLatch;

#define MOVE_KIND_AT_ALTERNATING_SIDE 0
#define MOVE_KIND_ROW_RANDOM_TARGET_ANGLE 1
#define MOVE_KIND_RANDOM_POSITIONS 2
#define MOVE_KIND_THREE_COLUMN_GRID 3

extern s16 gMoveKind;

extern s16 gSharedAppearanceCount;

class NumberPopup;
class StackedNumberPopup;
extern NumberPopup *gNumberPopups;
extern NumberPopup *gActivePopupHead;

extern s32 gNumberPopupGlyphBase;

extern s16 gPairRemoveTimer;

extern Piece *gLastVisiblePiece;

extern StackedNumberPopup *gActiveStackedPopupHead;

extern StackedNumberPopup *gStackedPopups;

extern u32 gPixelRowScratch;

extern s32 gSideSwapBlocked;

extern const u16 gDrawingBgColors[];

extern OamSourceEntry *gRibbonSceneOamEntry;

extern OamSourceEntry *gRibbonSceneOamEntryTable[];

extern const s32 gRemovalTimerLength;

extern s32 gLatestValueCenteredX;

extern s32 gLatestDigitsX;

extern s32 gLatestDigitsY;

extern s32 gLatestValueCenteredY;

extern s32 gRerollsRemaining;

extern s32 gChainCount;

extern s32 gPairMatchFound;

extern s32 gWinAmount;

extern s32 gPiecesToStartRemaining;

extern u16 gPieceImageIndices[];
extern s32 gPiecesPerKind;
extern s32 gKindCount;
extern OamSourceEntry *gPieceImages[];
extern OamSourceEntry *gPieceSceneOamEntry;
extern OamSourceEntry *gRockerOamEntry;
extern const s32 gRockerX[];

extern s32 gPiecesRemaining;

extern void *gSceneObjPlttFile;

extern void *gSceneObjCharsFile;

extern s32 gAmountRemaining;

extern s32 gUsedSlotCount;

extern s32 gSlotsRemaining;

extern s32 gSignedNumber;

extern s32 gSlotIndex;

extern s32 gLastRemoveBackIndex;

extern s32 gLastAddAllIndex;

extern s32 gLastRemoveFrontIndex;

extern s32 gLastRemoveOneMoreIndex;

extern s16 gStatus;

extern AmountSlot gSlots[20];

extern s32 gGravity;

extern s32 gVelocityYLimit;

extern s32 gSideSwapBlockCount;

extern s32 gActiveCount;

extern s32 gOffscreenCount;

extern u32 gRibbonTextureOffset;

extern u32 gRibbonTexPlttOffset;

extern s32 gNumberPopupCount;

extern s32 gMovingPieceCount;

extern s32 gStackedPopupCount;

extern s32 gGainStartsAvailable;

extern s32 gPenaltyTouchCount;

#define BIN_DROP_COUNT_LIMIT 2

typedef struct Bin {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mHomeY;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u8 pad_12[0x2];
    /* 14 */ u8 mState;
    /* 15 */ u8 mIsActive;
    /* 16 */ u8 mIsShown;
    /* 17 */ u8 mDropCount;
    /* 18 */ u8 mIsBlocked;
    /* 19 */ u8 mIsTouched;
    /* 1a */ u8 mReleasedCount;
    /* 1b */ u8 mImageIndex;
    /* 1c */ u8 pad_1c[0x4];
} Bin;

typedef struct Drop {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mTimer;
    /* 12 */ u16 mImageShownFrames;
    /* 14 */ u8 mTargetRow;
    /* 15 */ u8 mState;
    /* 16 */ u8 mIsShown;
    /* 17 */ u8 mIsActive;
    /* 18 */ u8 mImageIndex;
    /* 19 */ u8 mLandingsRemaining;
    /* 1a */ u8 mCurrentRow;
    /* 1b */ u8 mBinIndex;
} Drop;

typedef struct Fragment {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mTimer;
    /* 12 */ u8 pad_12[0x2];
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mImageIndex;
    /* 17 */ u8 pad_17[0x1];
} Fragment;

typedef struct CountNumber {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mTimer;
    /* 0a */ u16 mNumber;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mIsShown;
    /* 0e */ u8 pad_0e[0x2];
} CountNumber;

typedef struct Actor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mTimer;
    /* 0a */ u16 mImageShownFrames;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mState;
    /* 0e */ u8 mIsShown;
    /* 0f */ u8 mImageIndex;
    /* 10 */ u8 mSequenceIndex;
    /* 11 */ u8 pad_11[0x3];
} Actor;

typedef struct Spinner {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mAngle;
    /* 12 */ u16 mTimer;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mImageIndex;
    /* 17 */ u8 mState;
    /* 18 */ u8 mLandingsRemaining;
    /* 19 */ u8 mCurrentRow;
    /* 1a */ u8 pad_1a[0x2];
} Spinner;

// Values of DropBinScene.mState; SET_LATEST_VALUE is entered when the last filled bin is touched or an empty bin is
// touched, waits until no bin is jumping and a timer ends, then sets the latest value; BLANK_BIN_TILES counts mTimer
// down and then blanks the bin tiles.
#define DROP_BIN_STATE_NOP 0
#define DROP_BIN_STATE_UNTIL_ALL_TOUCHED 2
#define DROP_BIN_STATE_SET_LATEST_VALUE 3
#define DROP_BIN_STATE_BLANK_BIN_TILES 4
#define DROP_BIN_STATE_TIMER_OR_TOUCH 5

#define DROP_STATE_TIMER_THEN_FALL 0
#define DROP_STATE_FALL_THROUGH_ROWS 1
#define DROP_STATE_SEEK_BIN 2
#define DROP_STATE_INTO_BIN 3
#define DROP_STATE_HIDDEN_NO_ADVANCE 4
#define DROP_STATE_RISE_THEN_ADD_TO_AMOUNT 5

#define BIN_STATE_IMAGE_AND_TOUCH 0
#define BIN_STATE_JUMP 1
#define BIN_STATE_CLEAR_ACTIVE 2
#define BIN_IMAGE_INDEX_BLANK 9

#define ACTOR_STATE_TIMER 0
#define ACTOR_STATE_SEQUENCE_THEN_CYCLE 1
#define ACTOR_STATE_CYCLE_THEN_TIMER 2
#define ACTOR_STATE_CLEAR_IMAGE_INDEX 3
#define ACTOR_STATE_SEQUENCE_AND_UNBLOCK 4

#define SPINNER_STATE_NOP 0
#define SPINNER_STATE_RISE 1
#define SPINNER_STATE_TIMER_THEN_FALL 2
#define SPINNER_STATE_FALL 3

class DropBinScene;
typedef void (DropBinScene::*DropBinSceneIndexFn)(s32);
typedef void (DropBinScene::*DropBinSceneVoidNoArgFn)();

class DropBinScene : public ValueTableScene {
public:
    DropBinScene() {}
    virtual ~DropBinScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void AdvanceDropsBinsUntilAllTouched();
    void AdvanceDropsAndBinsBeforeTouch();
    void NopHandler();
    void AdvanceTimerAndAlternatingOffset();
    void WriteBinMarkerTiles(s32 binIndex);
    void WriteBinTiles(s32 binIndex);
    void DrawSpinner();
    void AdvanceSpinnerFall(s32 spinnerIndex);
    void AdvanceSpinnerTimerThenFall(s32 spinnerIndex);
    void AdvanceSpinnerRise(s32 spinnerIndex);
    void StartSpinnerRise();
    void NopSpinnerStateHandler(s32 spinnerIndex);
    void AdvanceSpinner();
    void InitSpinner();
    void ClearSpinnerActiveAndShown();
    void StartActorSequenceAndBlock();
    void StartActorCycleUnlessBlocked();
    void DrawActor();
    void AdvanceActorSequenceAndUnblock(s32 actorIndex);
    void ClearActorImageIndex(s32 actorIndex);
    void AdvanceActorCycleThenTimer(s32 actorIndex);
    void AdvanceActorSequenceThenNextState(s32 actorIndex);
    void AdvanceActorTimer(s32 actorIndex);
    void AdvanceActor();
    void InitActor();
    void ResetActorFlags();
    void DrawAlternatingEntryNearEnd();
    void DrawCountNumbers();
    void AdvanceCountNumbers();
    void StartCountNumber(s32 binIndex);
    void DrawFragments();
    void AdvanceFragments();
    void AddFragmentsAtBin(s32 binIndex);
    void DrawTopValueRow();
    void DrawShownAmountRow();
    void AdvanceCatchUpCount();
    void DrawBinsAndCounts();
    void ClearBinActive(s32 binIndex);
    void AdvanceBinJump(s32 binIndex);
    void AdvanceBinImageAndHandleTouch(s32 binIndex);
    void AdvanceBins();
    void InitBins();
    void StartDropRiseFromBin(s32 binIndex);
    void DrawDrops();
    void AdvanceDropRiseThenAddToAmount(s32 dropIndex);
    void NopDropStateHandler(s32 dropIndex);
    void AdvanceDropIntoBin(s32 dropIndex);
    void AdvanceDropSeekBin(s32 dropIndex);
    void AdvanceDropFallThroughRows(s32 dropIndex);
    void AdvanceDropTimerThenFall(s32 dropIndex);
    void ReverseXVelocityAtSideLimits(s32 dropIndex);
    void AdvanceDropsThenAllowTouch();
    void AdvanceDropImageIndex(s32 dropIndex);
    void InitDrops();
    void ResetAllRecords();
    void AdvanceFinishAfterTimerOrTouch();
    void AdvanceTimerThenBlankBinTiles();
    void AdvanceDropsBinsThenSetLatestValue();
    static DropBinSceneVoidNoArgFn AdvanceFinishAfterTimerOrTouchFunc();
    static DropBinSceneIndexFn AdvanceDropTimerThenFallFunc();
    static DropBinSceneIndexFn ClearBinActiveFunc();

    /* 2520 */ Drop mDrops[40];
    /* 2980 */ Bin mBins[24];
    /* 2c80 */ s32 mUnk_2c80;
    /* 2c84 */ s32 mUnk_2c84;
    /* 2c88 */ u16 mReleasedDropCount;
    /* 2c8a */ u16 mCatchUpDropCount;
    /* 2c8c */ u16 mCatchUpFrames;
    /* 2c8e */ u8 pad_2c8e[0x5];
    /* 2c93 */ u8 mIsCatchUpEnabled;
    /* 2c94 */ Fragment mFragments[32];
    /* 2f94 */ CountNumber mCountNumbers[24];
    /* 3114 */ Actor mActors[1];
    /* 3128 */ Spinner mSpinners[1];
    /* 3144 */ s32 mState;
    /* 3148 */ s32 mTimer;
    /* 314c */ s32 mUnk_314c;
    /* 3150 */ s32 mTopValueAtStart;
    /* 3154 */ u8 pad_3154[0x2];
    /* 3156 */ u16 mAlternatingOffsetTimer;
    /* 3158 */ u16 mUnk_3158;
    /* 315a */ u8 mUnk_315a;
// Raised by each start-code reset that follows a round that beat the top value, else 0; never read.
    /* 315b */ u8 mUnk_315b;
    /* 315c */ u8 mDoesAmountBeatTopValue;
    /* 315d */ u8 mUnk_315d;
    /* 315e */ u8 mUnk_315e;
    /* 315f */ u8 mIsActorCycleBlocked;
    /* 3160 */ u8 mAreAllFilledBinsTouched;
};

class Chain;
typedef void (Chain::*ChainFn)();
extern s32 gInitialTargetAmount;
extern u16 gUnreadChainExecuteSum;
extern u16 gSharedAppearanceBits;
extern u16 gSharedAppearanceIndices[];
extern u16 gAppearanceByIndex[];
extern OamSourceEntry *gSegmentImages[];

class Chain {
public:
    Chain();
    ~Chain();
    void DrawSegmentsInRow();
    void DrawSegments();
    void AdvanceMoveThenShrink();
    void AdvanceReactionStartTimerThenShrink();
    s32 ComputeSegmentDrawArg(s32 segmentIndex);
    s32 GetSegmentImageIndex(s32 segmentIndex);
    BOOL IsTouchable();
    void RefreshSegmentsFromTail();
    void AdvanceHeadAngleAndBlink();
    void AdvanceReactionStartTimerThenReact();
    void AdvanceHeadAngleAndBlinkThenResume();
    void AdvanceWaveAngle();
    void UpdateSpeedAndHandlerFunc();
    BOOL IsAnySegmentNearPoint(PlaneVector *point);
    void StartShrinkOrHeadBlinkAfterMiss();
    void StartShrinkOrHeadBlink();
    void ResetAfterReaction();
    void StartReactionOrHeadBlink(s32 distance);
    u8 ClampAnchorPosAndGetEdges();
    void UpdateSegmentAngles();
    void RefreshSegmentsFromAnchor();
    void WrapRowAtEdges();
    void InitInThreeColumnGrid(s32 chainIndex);
    void AdvanceTargetAngleToRandomPoint();
    void InitRandomPositions(s32 chainIndex);
    void WrapRowAtEdges2();
    void InitRowWithRandomTargetAngle(s32 chainIndex);
    void AdvanceHeadAngleToTargetAngle();
    void InitAtAlternatingSide(s32 chainIndex);
    void InitForMoveKind(s32 chainIndex, s32 roundIndex);

    /* 00 */ ChainFn mHandlerFunc;
    /* 08 */ ChainFn mMoveHandlerFunc;
    /* 10 */ ChainFn mResumeHandlerFunc;
    /* 18 */ PlaneVector mSegmentPos[5];
    /* 54 */ s32 mSpeed;
    /* 58 */ s32 mTargetSpeed;
    /* 5c */ s32 mHeadExtraImageRemaining;
    /* 60 */ s32 mSegmentLength[5];
    /* 74 */ s32 mShrinkFrames;
    /* 78 */ s32 mIndex;
    /* 7c */ s32 mPlayingSoundId;
    /* 80 */ s32 mSoundId;
    /* 84 */ s32 mIsSilent;
    union {
        u16 mAppearance;
        struct {
            /* 88 */ u16 mSecondSegmentImageOffset : 2;
            /*    */ u16 mThirdSegmentImageOffset : 2;
            /*    */ u16 mFourthSegmentImageOffset : 2;
            /*    */ u16 mFifthSegmentImageOffset : 2;
            /*    */ u16 mUnk_88e : 8;
        };
    };
    /* 8a */ s16 mTargetAngle;
    /* 8c */ s16 mTimer;
    /* 8e */ s16 mSegmentAngle[5];
    /* 98 */ s16 mWaveAngle;
    /* 9a */ s16 mWaveAnglePerCall;
    /* 9c */ s32 mUnk_9c;
    /* a0 */ s16 mReactionCount;
    /* a2 */ s16 mReactionTimer;
    /* a4 */ s16 mReactionStartTimer;
    /* a6 */ u8 mEnabled;
    /* a7 */ u8 mIsReacting;
    /* a8 */ u8 mIsStiff;
    /* a9 */ u8 mHeadImageIndex;
    /* aa */ u8 pad_aa[0x2];
};

class ChainScene;
typedef void (ChainScene::*ChainSceneFn)();

class ChainScene : public ValueTableScene {
public:
    ChainScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void LoadMainAndSubBg3();
    void NopHandler();
    void AdvanceUntilTimerOrTouch();
    void EnterUntilTimerOrTouch();
    void NopHandlerFromRevealTouched();
    void EnterNopHandler();
    void AdvanceRevealThenEnterByTouch();
    void EnterReveal();
    void AdvanceTouchOrCountdown();
    void EnterTouch();
    void AdvanceStartTimerThenEnterTouch();
    void InitChainsAndTarget();

    /* 2520 */ ChainSceneFn mHandlerFunc;
    /* 2528 */ s32 mStartTimer;
    /* 252c */ s32 mTimer;
    /* 2530 */ s32 mSecondsRemaining;
    /* 2534 */ s32 mSecondTimer;
    /* 2538 */ Chain mChains[15];
    /* 2f4c */ Chain *mTargetChain;
    /* 2f50 */ u8 mIsTargetTouched;
};

typedef struct DropMarker {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u16 mTimer;
    /* 0e */ u8 mIsActive;
    /* 0f */ u8 mIsShown;
    /* 10 */ u8 mIsHolding;
    /* 11 */ u8 pad_11[0x3];
} DropMarker;
extern DropMarker gDropMarkers[];

void StartSoundSeqArcAndSetTrackPan(s32 archiveIndex, s32 index, s32 tracks, s32 pan);
void DrawMatrixEntryOnBothPaletteOnly(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 *matrix);

BOOL IsEveryCharacterHidden();
BOOL IsEveryFloaterParked();
void DrawCharactersAndFallMarkers();
void DrawFloaters();
void AdvanceFloatersAndPushApart();
void AdvanceCharactersAndFallMarkers();
void StartLowerCharactersOffscreen();
void StartAllFloatersFlyAway();
void StartParkedFloaterFromLateRecords();
void StartParkedFloaterFromEarlyRecords();
void RefreshCharacterSpeedsFromSquared(s32 squared);
void PlaceCharactersFromStartTable();
void ShowIndicator();
void HideIndicator();
void ResetCharactersAndSpeeds(s32 startCount, s32 startTableIndex);
void ClearScoreAndStartFloaters(void *unreadValue, s32 layoutIndex);
extern OamSourceEntry *gJumpSceneOamEntry;

extern DropBinSceneVoidNoArgFn gGameStateAdvanceFuncs[];
extern DropBinSceneIndexFn gBinStateAdvanceFuncs[];
extern DropBinSceneIndexFn gDropStateAdvanceFuncs[];
extern DropBinSceneIndexFn gSpinnerStateAdvanceFuncs[];
extern DropBinSceneIndexFn gActorStateAdvanceFuncs[];
