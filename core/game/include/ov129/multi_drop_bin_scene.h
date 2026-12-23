#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"
#include "ov129/player_cycle.h"
#include "card_removal_handling.h"
#include "block_request_and_port_messages.h"

// Values of MultiDropBinScene.mState; END_MESSAGE is entered once no filled bin remains; BLANK_BIN_TILES counts a timer
// down and then blanks the bin tiles.
#define MULTI_DROP_BIN_STATE_NOP 0

#define MULTI_DROP_BIN_STATE_UNTIL_ALL_TOUCHED 2

#define MULTI_DROP_BIN_STATE_END_MESSAGE 3

#define MULTI_DROP_BIN_STATE_BLANK_BIN_TILES 4

#define MULTI_DROP_BIN_STATE_RANK_MESSAGE 5

#define MULTI_DROP_STATE_TIMER_THEN_FALL 0

#define MULTI_DROP_STATE_FALL_THROUGH_ROWS 1

#define MULTI_DROP_STATE_SEEK_BIN 2

#define MULTI_DROP_STATE_INTO_BIN 3

#define MULTI_DROP_STATE_HIDDEN_NO_ADVANCE 4

#define MULTI_DROP_STATE_RISE_THEN_START_MOVE 5

#define MULTI_BIN_STATE_IMAGE_AND_TOUCH 0

#define MULTI_BIN_STATE_JUMP 1

#define MULTI_BIN_STATE_TIMER_THEN_COUNT_NUMBER 2

#define MULTI_BIN_STATE_TIMER_THEN_FINISH_STEP 3

#define MULTI_BIN_STATE_CLEAR_ACTIVE 4

#define MULTI_ACTOR_STATE_TIMER 0

#define MULTI_ACTOR_STATE_SEQUENCE_THEN_CYCLE 1

#define MULTI_ACTOR_STATE_CYCLE_THEN_TIMER 2

#define MULTI_ACTOR_STATE_CLEAR_IMAGE_INDEX 3

#define MULTI_ACTOR_STATE_SEQUENCE_AND_UNBLOCK 4

#define MULTI_ACTOR_SEQUENCE_INDEX_OFFSET_TIMER 4

#define MULTI_ACTOR_SEQUENCE_INDEX_SPINNER_RISE 5

#define MULTI_ACTOR_SEQUENCE_LENGTH 14

#define MULTI_ACTOR_CYCLE_SEQUENCE_MASK 3

#define MULTI_ACTOR_UNBLOCK_SEQUENCE_LENGTH 12

#define MULTI_ACTOR_UNBLOCK_SEQUENCE_LOOP_START 7

#define MULTI_SPINNER_STATE_NOP 0

#define MULTI_SPINNER_STATE_RISE 1

#define MULTI_SPINNER_STATE_TIMER_THEN_FALL 2

#define MULTI_SPINNER_STATE_FALL 3

struct MultiActor {
    /* 00 */ u16 mTimer;
    /* 02 */ u16 mImageShownFrames;
    /* 04 */ u8 mIsActive;
    /* 05 */ u8 mState;
    /* 06 */ u8 mIsShown;
    /* 07 */ u8 mImageIndex;
    /* 08 */ u8 mSequenceIndex;
    /* 09 */ u8 pad_09[0xb];
};

class MultiDropBinScene;

typedef void (MultiDropBinScene::*MultiDropBinSceneIndexFn)(s32);

struct MultiBin {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mHomeY;
    /* 0c */ s32 mVelocityY;
    /* 10 */ u16 mTimer;
    /* 12 */ u16 mImageShownFrames;
    /* 14 */ u8 mState;
    /* 15 */ u8 mIsActive;
    /* 16 */ u8 mIsShown;
    /* 17 */ u8 mDropCount;
    /* 18 */ u8 mIsBlocked;
    /* 19 */ u8 mIsTouched;
    /* 1a */ u8 mReleasedCount;
    /* 1b */ u8 mPlayerIndex;
    /* 1c */ u8 mImageIndex;
    /* 1d */ u8 mUnk_1d;
    /* 1e */ u8 pad_1e[0x2];
};

struct MultiSpinner {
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
};

struct SpinnerBlock {
    /* 00 */ u8 pad_00[0xc];
    /* 0c */ MultiSpinner mSpinners[1];
};

struct BinPuff {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 pad_08[0x8];
    /* 10 */ u16 mImageShownFrames;
    /* 12 */ u16 mImageIndex;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 pad_16[0x2];
};

struct MultiCountNumber {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mTimer;
    /* 0a */ u16 mNumber;
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mIsShown;
    /* 0e */ u8 mPlayerIndex;
    /* 0f */ u8 pad_0f;
};

struct MultiDrop {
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
    /* 1c */ u8 mPlayerIndex;
    /* 1d */ u8 pad_1d[0x3];
};

typedef void (MultiDropBinScene::*MultiDropBinSceneVoidNoArgFn)();

#define PENALTY_STATE_FIRST_TIMER 0

#define PENALTY_STATE_SECOND_TIMER 1

#define PENALTY_REMOVAL_COUNT 2

struct Penalty {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mUnk_08;
    /* 0c */ u16 mTimer;
    /* 0e */ u8 pad_0e[0x2];
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsShown;
    /* 12 */ u8 mState;
    /* 13 */ u8 mPlayerIndex;
    /* 14 */ u8 mRemovalsRemaining;
    /* 15 */ u8 mRemoveFrames;
    /* 16 */ u8 pad_16[0x2];
};

struct Button {
    /* 00 */ u16 mPosX;
    /* 02 */ u16 mPosY;
    /* 04 */ u8 mIsEnabled;
    /* 05 */ u8 mIsShown;
    /* 06 */ u8 mIsTouched;
    /* 07 */ u8 mTouchedFrames;
};

struct TouchMarker {
    /* 00 */ u16 mPosX;
    /* 02 */ u16 mPosY;
    /* 04 */ u8 mIsEnabled;
    /* 05 */ u8 mIsShown;
    /* 06 */ u8 pad_06[0x2];
};

class MultiDropBinScene : public LiveScene {
public:
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual ~MultiDropBinScene() {}
    void AdvanceTimerAndAlternatingOffset();
    void WriteBinMarkerTiles(s32 binIndex);
    void WriteBinTiles(s32 binIndex);
    void HideTouchMarker(s32 markerIndex);
    void ShowTouchMarkerAtTouch(s32 markerIndex);
    void DrawTouchMarkers();
    void EnableTouchMarkers();
    void ClearTouchMarkers();
    void AdvanceNextPlayerAfterStepFrames();
    void ResetCurrentPlayer();
    static MultiDropBinSceneVoidNoArgFn AdvanceTimerThenBlankBinTilesFunc();  // PORT: by value, was a reference to a temporary
    static MultiDropBinSceneIndexFn AdvanceActorSequenceAndUnblockFunc();  // PORT: by value, was a reference to a temporary
    s32 NopAlwaysZero();
    void RefreshLocalButtonFlag();
    void AdvanceButtons();
    void ShowButtons();
    void ClearButtons();
    void DrawPenalties();
    void AdvancePenalties();
    void AddPenalty(s32 leftPos, s32 topPos, s32 playerIndex);
    void ClearPenalties();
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
    void DrawRemainingCountAndActor();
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
    void DrawBinPuffs();
    void AdvanceBinPuffs();
    void AddBinPuff(s32 binIndex);
    void DrawBinsAndCounts();
    void ClearBinActive(s32 binIndex);
    void AdvanceBinTimerThenFinishStep(s32 binIndex);
    void AdvanceBinTimerThenStartCountNumber(s32 binIndex);
    void AdvanceBinJump(s32 binIndex);
    void AdvanceBinImageAndHandleTouch(s32 binIndex);
    void AdvanceBins();
    void InitBins();
    void StartDropRiseFromBin(s32 binIndex);
    void DrawDrops();
    void AdvanceDropRiseThenStartMove(s32 dropIndex);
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
    void AdvanceTimerShowingRankMessage();
    void AdvanceTimerThenBlankBinTiles();
    void AdvanceDropsBinsThenEndMessage();
    void AdvanceDropsBinsUntilAllTouched();
    void AdvanceDropsAndBinsBeforeTouch();
    void NopHandler();

    /* 00c0 */ u8 pad_00c0[0x40];
    /* 0100 */ EntriesAndCounters mCounterGroup;
    /* 01fc */ PlayerCycle mPlayerCycle;
    /* 0210 */ MultiDrop mDrops[40];
    /* 0710 */ MultiBin mBins[24];
    /* 0a10 */ BinPuff mBinPuffs[32];
    /* 0d10 */ MultiCountNumber mCountNumbers[24];
    /* 0e90 */ s32 mActorPosX;
    /* 0e94 */ s32 mActorPosY;
    union {
        /* 0e98 */ MultiActor mActors[2];
        /* 0e98 */ SpinnerBlock mSpinnerBlock;
    };
    /* 0ec0 */ Penalty mPenalties[16];
    /* 1040 */ Button mButtons[4];
    /* 1060 */ TouchMarker mTouchMarkers[4];
    /* 1080 */ s32 mState;
    /* 1084 */ s32 mTimer;
    /* 1088 */ s32 mFilledBinsRemaining;
    /* 108c */ s32 mEndTimer;
    /* 1090 */ u16 mAlternatingOffsetTimer;
    /* 1092 */ u16 mUnk_1092;
    /* 1094 */ u8 mIsRemainingCountShown;
    /* 1095 */ u8 mUnk_1095;
    /* 1096 */ u8 mIsActorCycleBlocked;
    /* 1097 */ u8 mCurrentPlayer;
    /* 1098 */ u8 mStep;
    /* 1099 */ u8 mStepFrames;
    /* 109a */ u8 mButtonTouchCount;
    /* 109b */ u8 mDropKind;
    /* 109c */ u8 mAreDropsInitialized;
};

extern const u16 gBinMarkerTileByPlayer[];

extern const u8 gMultiActorCycleImages[];

extern const u8 gMultiActorCycleFrameCounts[];

extern const s32 gMultiSpinnerVelocityChoicesX[];

extern const s32 gMultiBinRowY[];

extern const u8 gMultiActorUnblockFrameCounts[];

extern const u8 gMultiActorUnblockImages[];

extern const u8 gMultiActorSequenceImages[];

extern const s32 gMultiSpinnerRowExtent[];

extern const s32 gMultiSpinnerRowY[];

extern const u16 gMultiActorSequenceFrameCounts[];

extern MultiDropBinSceneIndexFn gMultiSpinnerStateAdvanceFuncs[];

extern MultiDropBinSceneIndexFn gMultiBinStateAdvanceFuncs[];

extern MultiDropBinSceneIndexFn gMultiActorStateAdvanceFuncs[];

extern MultiDropBinSceneVoidNoArgFn gMultiGameStateAdvanceFuncs[];

extern MultiDropBinSceneIndexFn gMultiDropStateAdvanceFuncs[];

void StartSoundSeqArcAndSetTrackPan(s32 archiveIndex, s32 index, s32 tracks, s32 pan);

class Process;

struct RingPiece {
    RingPiece();
    ~RingPiece();

    /* 00 */ u8 mIsActive;
    /* 01 */ u8 mIsReleased;
    /* 02 */ u8 mIsDragged;
    /* 03 */ u8 mIsTaken;
    /* 04 */ s32 mPlayerIndex;
    /* 08 */ PlaneVector mPos;
    /* 14 */ PlaneVector mVelocity;
    /* 20 */ PlaneVector mDragTouchPos;
    /* 2c */ u16 mAngle;
    /* 2e */ u8 pad_2e[0x2];
};

class MultiRingPieceScene;

typedef void (MultiRingPieceScene::*MultiRingPieceSceneFn)();

extern const s32 gMultiFallVelocityChoicesX[];

extern const u16 gMultiDropImageFrameCounts[];

extern const s32 gMultiFallRowY[];

extern const s32 gMultiFallRowExtent[];

extern const s32 gMultiSeekRowY[];

extern const s32 gMultiSeekRowExtent[];

extern const s32 gMultiIntoBinRowY[];

extern const s32 gMultiRiseExitRowY[];

extern const s32 gPlayerColumnStartSpacingXByCount[];

Process *CreateMultiDropBinScene(void);

struct KindTableRecord;
extern s32 gMultiDropBinSceneArchiveSlots[];
extern KindTableRecord gMultiDropBinSceneRecord;
