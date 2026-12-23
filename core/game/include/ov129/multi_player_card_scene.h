#pragma once

#include "types.h"
#include "ov129/player_counter_tally.h"
#include "ov129/common.h"
#include "ov129/player_cycle.h"

struct OamSourceEntry;
struct KindTableRecord;

class Process;

typedef struct YByPlayerCountTable {
    /* 00 */ s32 mYByPlayerCount[3];
} YByPlayerCountTable;

extern OamSourceEntry **gCardImageEntryListsPointer;

u8 TakeDeckIndex(void);

class PlayerCard {
public:
    PlayerCard();
    ~PlayerCard();
    virtual void DrawAtOffset(PlaneVector *offsetPos);
    virtual void AdvanceByState();
    virtual s32 GetOffscreenTopPosY();
    void StartMoveOffLeft();
    void ResetWithNewDeckIndex();
    void InitWithHomePosAndPlayerIndex(PlaneVector *homePos, s32 playerIndex);

    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mTargetPos;
    /* 1c */ PlaneVector mSpeedPerCall;
    /* 28 */ PlaneVector mOffLeftPos;
    /* 34 */ PlaneVector mOffsetPos;
    /* 40 */ s32 mImageIndexFixed;
    /* 44 */ s32 mPlayerIndex;
    /* 48 */ s16 mTimer;
    /* 4a */ u8 mIsBlinking;
    /* 4b */ u8 mDeckIndex;
    /* 4c */ u8 mRankIndex;
    /* 4d */ u8 mSuitOrder;
    /* 4e */ u8 mState;
    /* 4f */ u8 mIsFaceUp;
    /* 50 */ u8 mIsRevealed;
    /* 51 */ u8 mUnk_51;
    /* 52 */ u8 pad_52[0x2];
};

// PlayerCard.mState: nothing is drawn or advanced
#define PLAYER_CARD_STATE_HIDDEN 0

// PlayerCard.mState: waits for mTimer, then moves to mTargetPos
#define PLAYER_CARD_STATE_MOVE_TO_TARGET 1

// PlayerCard.mState: y follows mTargetPos at a fixed step
#define PLAYER_CARD_STATE_HOLD_AT_TARGET 2

// PlayerCard.mState: y approaches mTargetPos.mY minus 65536 at 8192 per call; no writer
#define PLAYER_CARD_STATE_RAISED 3

// PlayerCard.mState: moves back to mTargetPos, then state 2; no writer
#define PLAYER_CARD_STATE_RETURN_TO_TARGET 4

// PlayerCard.mState: y moves to a fixed value
#define PLAYER_CARD_STATE_MOVE_TO_FIXED_Y 6

// PlayerCard.mState: set by StartMoveOffLeft, after mTimer runs out x moves toward mOffLeftPos
#define PLAYER_CARD_STATE_MOVE_OFF_LEFT 7

class TallyPayoutCounter : public PlayerCounter {
public:
    TallyPayoutCounter();
    ~TallyPayoutCounter();
    virtual void InitForPlayerWithAmount(s32 amount, s32 playerIndex);
    virtual void GiveUpWithTally(s32 targetTally);
    virtual PlaneVector GetAmountPos();
    virtual PlaneVector GetTouchPos();
    virtual PlaneVector GetTallyPos();
    virtual PlaneVector GetMarkerPos();
    void StartOffsetMoveToPos(PlaneVector *targetPos);

    /* 74 */ PlaneVector mOffsetPos;
    /* 80 */ PlaneVector mTargetOffsetPos;
    /* 8c */ s32 mSpeedPerCall;
};

class MultiPlayerCardScene;

typedef void (MultiPlayerCardScene::*MultiPlayerCardSceneFn)();

class MultiPlayerCardScene : public MultiSingleCameraScene {
public:
    MultiPlayerCardScene() {}
    virtual ~MultiPlayerCardScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 requestCode);
    virtual void NotifyDealCycleReached();
    BOOL DoesAnotherRoundRemain();
    void DrawOtherPlayerEntry();
    BOOL DoesAnyPlayerRemainToAct();
    void AdvanceTimerThenStartRankMessage();
    void FlagTopAmountAndStartRankTimer();
    void AdvanceCountersToFinalPositions();
    void StartCountersToFinalPositions();
    void NopHandler();
    void StartNopHandler();
    void AdvanceTimerAndTallyPayout();
    void StartPayoutTimers();
    void AdvanceTimerThenFlagWinners();
    void StartWinnerTimer();
    void AdvanceTimerThenStartWinnerTimer();
    void StartOwnReveal();
    void AdvanceStartOwnReveal();
    void CountRoundAndStartReveal();
    void AdvanceOwnOffsetMove();
    void StartOwnOffsetMove();
    void AdvanceConfirmByPlayerOrder();
    BOOL AdvancePlayerOrderAndIsDone();
    void AdvanceArrivalAndStartTokens();
    void StartArrival();
    void AdvanceFirstPlayerCycle();
    void StartFirstPlayerCycle();

    /* 97c */ MultiPlayerCardSceneFn mHandlerFunc;
    /* 984 */ u8 pad_984[0x8];
    /* 98c */ LiveToken mTokenSlots[32];
    /* 118c */ TimedLivePool mTokenPool;
    /* 129c */ PlayerCycle mPlayerCycle;
    /* 12b0 */ Dealer mDealer;
    /* 1620 */ PlayerCard mPlayerCards[5];
    /* 17c4 */ TallyPayoutCounter mPlayerCounters[4];
    /* 1a04 */ s32 mRoundCount;
    /* 1a08 */ PlaneVector mOwnOffsetPos;
    /* 1a14 */ s16 mRoundIndex;
    /* 1a16 */ s16 mShownRoundIndex;
    /* 1a18 */ s16 mIsRoundNumberShown;
    /* 1a1a */ s16 mTimer;
    /* 1a1c */ s16 mPayoutTimer;
    /* 1a1e */ s16 mUnk_1a1e;
    /* 1a20 */ u8 pad_1a20[0x2];
    /* 1a22 */ s16 mCardStartsRemaining;
    /* 1a24 */ u8 pad_1a24[0x8];
    /* 1a2c */ s16 mAdvanceFrames;
    /* 1a2e */ s16 mUnk_1a2e;
    /* 1a30 */ s16 mIsPayoutShown;
    /* 1a32 */ s16 mPayoutAmount;
};

BOOL AdvanceAllOffsetsToTargets(TallyPayoutCounter *counters);

BOOL AdvanceTallyPayoutAndIsDone(TallyPayoutCounter *counters, s16 *payoutTimer, s16 *unusedHalfPtr);

typedef struct IsTopByPlayerFlags {
    /* 00 */ s32 mIsTopByPlayer[4];
} IsTopByPlayerFlags;

extern const IsTopByPlayerFlags gWinnerFlagsInitial;
extern const IsTopByPlayerFlags gRankTimerTopFlagsInitial;
extern const IsTopByPlayerFlags gRankMessageTopFlagsInitial;
extern s32 gCounterPosXByPlayer[];

void ResetDeckMasks(s32 unusedValue);

class Process;

struct YByPlayerCountTable;

class MultiPlayerCardScene;

extern const YByPlayerCountTable gOtherStartPosYByPlayerCount;
extern const YByPlayerCountTable gOtherSpacingYByPlayerCount;

Process *CreateMultiPlayerCardScene(void);

extern s32 gMultiPlayerCardSceneArchiveSlots[];
extern KindTableRecord gMultiPlayerCardSceneRecord;
extern u64 gDeckRefillMask;
extern u64 gDeckAvailableMask;
extern s32 gCurrentBannerId;
extern s32 gPlayerOrderOffset;
