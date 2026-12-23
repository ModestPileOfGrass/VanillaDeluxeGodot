#pragma once

#include "main/sub_oam_entries.h"
#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "ov129/live_pool.h"
#include "block_transfer_replies.h"
#include "card_removal_handling.h"

struct OamSourceEntry;
extern OamSourceEntry *gMultiParticleEntries[];

#define MULTI_GRID_STATE_SHOW_CELLS 1

#define MULTI_GRID_STATE_TOUCH 2

#define MULTI_GRID_STATE_MISMATCH 3

#define MULTI_GRID_STATE_UNDO 4

#define MULTI_GRID_STATE_ROUND_END 5

#define MULTI_GRID_STATE_HINT 6

#define MULTI_GRID_STATE_SOLVED_BLINK 7

#define MULTI_GRID_STATE_SYNC 8

#define MULTI_GRID_STATE_SCROLL 9

#define MULTI_GRID_CELL_STATE_FLIP 1

#define MULTI_GRID_CELL_STATE_BLINK 2

#define MULTI_GRID_CELL_STATE_SLIDE 3

#define MULTI_TOUCH_COUNTER_STEP_SLIDE_IN 1

#define MULTI_TOUCH_COUNTER_STEP_HOLD 2

#define MULTI_TOUCH_COUNTER_STEP_SLIDE_OUT 3

#define MULTI_GRID_OFFSET_STEP_LARGE 1

#define MULTI_GRID_OFFSET_STEP_SMALL 2

class RisingToken : public PosIndexLiveItem {
public:
    RisingToken();
    ~RisingToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

class SinkingToken : public PosIndexLiveItem {
public:
    SinkingToken();
    ~SinkingToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

extern OamSourceEntry *gMultiCellEntries[];

extern u8 gMultiCellFlipEntryIndices[];

extern u16 *gMultiCellPosXTables[];

extern u16 *gMultiCellPosYTables[];

extern u8 gMultiLevelNewPatternValues[];

extern u8 gMultiScrambleTouchCountByLevel[];

extern u8 gMultiGridSideByLevel[];

extern u8 *gMultiPatternCells[];

class Process;

Process *CreateMultiGridScene(void);

// MultiGridScene.mState: the index of the handler in gMultiGridStateAdvanceFuncs that runs each frame.
#define MULTI_GRID_STATE_ENTER_SHOW_CELLS 0

// MultiGridScene.mCellStates: the index of the handler in gMultiGridCellStateAdvanceFuncs that runs for a cell.
#define MULTI_GRID_CELL_STATE_NONE 0

// MultiGridScene.mTouchCounterStep: the index of the handler in gMultiTouchCounterStepAdvanceFuncs; step 4 is only a
// table slot and is never assigned.
#define MULTI_TOUCH_COUNTER_STEP_START 0

// MultiGridOffsetStep.mStep: the index of the handler in gMultiGridOffsetStepAdvanceFuncs.
#define MULTI_GRID_OFFSET_STEP_STOPPED 0

// The number of records in MultiGridScene.mParticles.
#define MULTI_GRID_PARTICLE_COUNT 64

// MultiGridParticle: one of the 64 mParticles; AddParticle fills the first inactive record and AdvanceParticles ages it
// until it is inactive.
struct MultiGridParticle {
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
    // MultiGridParticle.mRandomPick: 0 for a fixed particle, otherwise a random 0 or 1 set by AddParticle; never read.
    /* 16 */ u8 mRandomPick;
    /* 17 */ u8 pad_17[0x1];
};

// MultiGridOffsetStep: the record of mOffsetSteps; mStep indexes the handler table (step 0 does nothing) and the
// handlers of steps 1 and 2 pass mOffsetY to the sub screen scroll.
struct MultiGridOffsetStep {
    // MultiGridOffsetStep.mUnk_00: set to 0 by EnableOffsetSteps; never read.
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mOffsetY;
    /* 08 */ u16 mStepFrames;
    /* 0a */ u8 mIsActive;
    /* 0b */ u8 mStep;
};

// MultiGridScene: a grid of cells whose values a touch toggles together with the neighbouring cells until they equal
// the target values; the cells are scrambled from a pattern, a 60 second countdown runs and mState selects one of ten
// handlers.
class MultiGridScene;

typedef void (MultiGridScene::*MultiGridSceneVoidNoArgFn)();

typedef void (MultiGridScene::*MultiGridSceneIndexFn)(s32);

class MultiGridScene : public LiveScene {
public:
    MultiGridScene() {}
    virtual ~MultiGridScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void StartHintFlipThenSlideIfTimeUp();
    void AdvanceCellSlide(s32 cell);
    void AdvanceCellBlink(s32 cell);
    void AdvanceCellFlip(s32 cell);
    void AdvanceCellNoneState(s32 cell);
    void AdvanceScrollThenShowRank();
    void AdvanceSyncThenMessageOrScroll();
    void AdvanceSolvedBlinkState();
    void AdvanceHintState();
    void AdvanceRoundEndState();
    void AdvanceUndoState();
    void AdvanceMismatchThenEnterUndoState();
    void AdvanceTouchState();
    void AdvanceShowCellsState();
    void EnterShowCellsState();
    void StartSinkingTokensByPenaltyByte();
    void ClearCellOwnersByReleaseByte();
    void StopCountdownWhenAnySolved();
    BOOL TryEnterRoundEndAndStartToken();
    void DrawSecondsRemaining();
    void AdvanceSecondsRemaining();
    void StartCountdown();
    void StopCountdown();
    void ResetCountdown();
    void DrawParticles();
    void AdvanceParticles();
    void AddParticle(s32 startHorizontal, s32 startVertical, s32 isFixed);
    void ClearParticles();
    void StartBlinkingMismatchedCells();
    void AdvanceAlternatingOffsetThenScroll();
    void StartScroll();
    void ClearScrollState();
    void StartOffsetStepIfStopped();
    void AdvanceSmallOffsetStepThenFinish(s32 offsetIndex);
    void AdvanceLargeOffsetStep(s32 offsetIndex);
    void NopOffsetStepHandler(s32 offsetIndex);
    void AdvanceOffsetStep();
    void EnableOffsetSteps();
    void DisableOffsetSteps();
    void ResetTouchesRemaining();
    void DecrementTouchesRemaining();
    void SetTouchCounterShown();
    void NopTouchCounterStepHandler();
    void AdvanceTouchCounterSlideOut();
    void AdvanceTouchCounterHold();
    void AdvanceTouchCounterSlideIn();
    void StartTouchCounterSlideIn();
    void AdvanceTouchCounter();
    void StartMismatchWhenTouchesUsed();
    void UndoNextTouchOrEnterTouchState();
    void DrawCells();
    void FlagSolvedWhenBoardMatches();
    void AdvanceSolvedSoundTimer();
    void ClaimCellAtTouchAndToggleIfLocal();
    void SetAllCellsVisible();
    void ToggleCellAndNeighbourValues(s32 cell);
    void RefreshCellsAndScramble();
    void RefreshLevelAndPattern();
    BOOL TryAddScrambleToHistory();
    void ResetScrambleHistory();
    void ResetRoundState();
    static MultiGridSceneVoidNoArgFn HandlerFor(s32 use);

    /* c0 */ ReservedByte mSolvedByte;
    /* c8 */ ReservedByte mReleaseByte;
    /* d0 */ ReservedByte mPenaltyByte;
    /* d8 */ EntriesAndCounters mEntriesAndCounters;
    /* 1d4 */ PenMarkers mPenMarkers;
    /* 214 */ RisingToken mRisingTokens[4];
    /* 2d4 */ SinkingToken mSinkingTokens[4];
    /* 394 */ LivePool mRisingTokenPool;
    /* 4a0 */ LivePool mSinkingTokenPool;
    /* 5ac */ s32 mTouchCounterPosX;
    /* 5b0 */ s32 mTouchCounterPosY;
    /* 5b4 */ s32 mTouchCounterVelocityX;
    // MultiGridScene.mUnk_5b8: set to 0 by ResetRoundState; never read.
    /* 5b8 */ s32 mUnk_5b8;
    /* 5bc */ u16 mTouchCounterTimer;
    /* 5be */ u8 pad_5be[0x2];
    /* 5c0 */ u8 mIsTouchCounterActive;
    /* 5c1 */ u8 mTouchCounterStep;
    /* 5c2 */ u8 mIsTouchCounterShown;
    /* 5c3 */ u8 mTouchesRemaining;
    /* 5c4 */ MultiGridOffsetStep mOffsetSteps[1];
    /* 5d0 */ s32 mScrollX;
    /* 5d4 */ s32 mScrollY;
    // MultiGridScene.mUnk_5d8: set to 0 by StartScroll; never read.
    /* 5d8 */ s32 mUnk_5d8;
    /* 5dc */ s32 mScrollVelocityY;
    /* 5e0 */ u8 mIsScrollStarted;
    /* 5e1 */ u8 mScrollStep;
    /* 5e2 */ u8 mScrollFrames;
    /* 5e3 */ u8 mParticleTimer;
    /* 5e4 */ MultiGridParticle mParticles[MULTI_GRID_PARTICLE_COUNT];
    /* be4 */ s32 mState;
    /* be8 */ s32 mShowCellsStep;
    /* bec */ BOOL mHasPattern;
    /* bf0 */ s32 mPatternIndex;
    /* bf4 */ s32 mCellCount;
    /* bf8 */ s32 mGridSide;
    /* bfc */ s32 mScrambleTouchCount;
    /* c00 */ s32 mCellPosX[36];
    /* c90 */ s32 mCellPosY[36];
    /* d20 */ u8 pad_d20[0x4];
    /* d24 */ u16 mCellSequenceIndex[36];
    /* d6c */ u16 mCellFrames[36];
    /* db4 */ u16 mCellTimer[36];
    /* dfc */ u16 mStateCounter;
    // MultiGridScene.mUnk_dfe: set to 0 by ResetRoundState; never read.
    /* dfe */ u16 mUnk_dfe;
    /* e00 */ u16 mSequenceTimer;
    /* e02 */ u16 mBlinkFrames;
    /* e04 */ u16 mSecondsRemaining;
    /* e06 */ u16 mSecondFrames;
    /* e08 */ u8 mScrambleHistory[5][10];
    /* e3a */ u8 mCellStates[36];
    /* e5e */ u8 mCellValues[36];
    /* e82 */ u8 mTargetValues[36];
    /* ea6 */ u8 mIsCellVisible[36];
    /* eca */ union {
        u8 mIsFastFlip[36];
        u8 mIsBelowCellHandled[36];
    };
    /* eee */ u8 mCellOwnerNumbers[36];
    /* f12 */ u8 mScrambleCells[32];
    /* f32 */ u8 mTouchedCells[16];
    /* f42 */ u8 mScrambleCellCount;
    // MultiGridScene.mUnk_f43: set to 1 by AdvanceMismatchThenEnterUndoState; never read.
    /* f43 */ u8 mUnk_f43;
    // MultiGridScene.mUnk_f44: set to 0 by ResetRoundState; never read.
    /* f44 */ u8 mUnk_f44;
    /* f45 */ u8 mTouchesMade;
    /* f46 */ u8 pad_f46[0x1];
    /* f47 */ u8 mTouchedCellCount;
    /* f48 */ u8 pad_f48[0x1];
    /* f49 */ u8 mIsSolvedByLocalPlayer;
    /* f4a */ u8 mTargetImageShownFrames;
    /* f4b */ u8 mTargetImageIndex;
    /* f4c */ u8 mBusyCellCount;
    // MultiGridScene.mUnk_f4d: set to 0 by TryInitOnCreate; never read.
    /* f4d */ u8 mUnk_f4d;
    /* f4e */ u8 mSolvedSoundTimer;
    /* f4f */ u8 mIsCountdownStarted;
    /* f50 */ u8 mIsCountdownShown;
    /* f51 */ u8 mIsSolved;
};

extern MultiGridSceneIndexFn gMultiGridCellStateAdvanceFuncs[];

extern MultiGridSceneVoidNoArgFn gMultiGridStateAdvanceFuncs[];

extern MultiGridSceneIndexFn gMultiGridOffsetStepAdvanceFuncs[];

extern MultiGridSceneVoidNoArgFn gMultiTouchCounterStepAdvanceFuncs[];

extern const s32 gMultiLargeStepOffsets[];

extern const s32 gMultiSmallStepOffsets[];

struct KindTableRecord;
extern s32 gMultiGridSceneArchiveSlots[];
extern OamSourceEntry gMultiParticleEntry7[];
extern OamSourceEntry gMultiParticleEntry3[];
extern OamSourceEntry gMultiParticleEntry6[];
extern KindTableRecord gMultiGridSceneRecord;
extern OamSourceEntry gMultiParticleEntry5[];
extern OamSourceEntry gMultiParticleEntry1[];
extern OamSourceEntry gMultiParticleEntry2[];
extern OamSourceEntry gMultiParticleEntry4[];
extern OamSourceEntry gMultiParticleEntry0[];
extern u8 gMultiPatternCellsOfIndex2[];
extern u8 gMultiPatternCellsOfIndex3[];
extern u8 gMultiPatternCellsOfIndex4[];
extern u8 gMultiPatternCellsOfIndex5[];
extern u8 gMultiPatternCellsOfIndex6[];
extern u8 gMultiPatternCellsOfIndex7[];
extern u8 gMultiPatternCellsOfIndex0[];
extern u8 gMultiPatternCellsOfIndex8[];
extern u8 gMultiPatternCellsOfIndex9[];
extern u8 gMultiPatternCellsOfIndex11[];
extern u8 gMultiPatternCellsOfIndex12[];
extern u8 gMultiPatternCellsOfIndex13[];
extern u8 gMultiPatternCellsOfIndex14[];
extern u8 gMultiPatternCellsOfIndex15[];
extern u16 gMultiCellPosXGridFour[];
extern u16 gMultiCellPosYGridFour[];
extern u16 gMultiCellPosXGridFive[];
extern u16 gMultiCellPosYGridFive[];
extern u16 gMultiCellPosXGridSix[];
extern u16 gMultiCellPosYGridSix[];
