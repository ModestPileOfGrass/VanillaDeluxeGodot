#pragma once

#include "types.h"
#include "ov127/dealer.h"
#include "ov129/player_counter_tally.h"
#include "ov129/common.h"
#include "ov129/player_cycle.h"

struct OamSourceEntry;
typedef struct DieOrder {
    /* 00 */ s32 mIndices[5];
} DieOrder;

typedef struct YByPlayerCount {
    /* 00 */ s32 mYByPlayerCount[3];
} YByPlayerCount;

extern const YByPlayerCount gPayoutStartPosYByPlayerCount;

extern const YByPlayerCount gPayoutSpacingYByPlayerCount;

extern const DieOrder gInitialDieOrder;

extern s32 gMultiValueWeights[];

extern OamSourceEntry **gMultiValueImageLists[];

extern u16 gMultiDieImageIndices[];

extern s32 gMultiReplacedValueCounts[];

extern OamSourceEntry *gMultiDieImages[];

u8 ComputeMultiValueAndLowerWeight(void);

void ResetMultiValueWeights(s32 weight);

struct YByPlayerCountTable;

class Process;

class TokenPayoutCounter : public PlayerCounter {
public:
    TokenPayoutCounter();
    ~TokenPayoutCounter();
    virtual void InitForPlayerWithAmount(s32 amount, s32 playerIndex);
    virtual PlaneVector GetAmountPos();
    virtual PlaneVector GetTouchPos();
    virtual PlaneVector GetTallyPos();
    virtual PlaneVector GetMarkerPos();
    void StartOffsetMoveToPos(PlaneVector *point);
    BOOL AdvanceTokenPayoutAndIsDone(s16 *payoutStartTimer, s16 *payoutTimer);

    /* 74 */ PlaneVector *mAnchorPos;
    /* 78 */ PlaneVector mOffsetPos;
    /* 84 */ PlaneVector mTargetOffsetPos;
    /* 90 */ s32 mSpeedPerCall;
};

class PlayerDice {
public:
    PlayerDice();
    ~PlayerDice();
    s32 ComputeBlinkingValueMask();
    s32 CompareByRepeats(PlayerDice *otherDice);
    u8 RefreshRepeatKindAndTopValues();
    void StartRevealAndMoveAllToRowY();
    s32 SortDiceByRepeatsAndSetTargets();
    BOOL AdvanceDiceRerollsAndIsDone(Dealer *rerollSource);
    BOOL TryConfirmByTouch();
    void StartDieByCount(s32 count);
    BOOL DoesEveryDieShowFinalImageAtZeroX();
    s32 DoesEveryDieHaveState(s32 state);
    void StartDiceMoveOffLeft();
    void DrawDice();
    BOOL AdvanceDiceAndPos();
    void ResetFlagsAndDice();
    void InitDiceAtColumns(MultiDie *dice, u8 playerIndex);

    /* 00 */ MultiDie *mDice;
    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mTargetPos;
    /* 1c */ s32 mIsConfirmed;
    /* 20 */ s32 mIsConfirmedByTouch;
    /* 24 */ s32 mUnk_24;
    /* 28 */ s32 mIsTouchEnabled;
    /* 2c */ s32 mIsImageProgressShown;
    /* 30 */ s32 mIsBeaten;
    /* 34 */ s32 mLayer;
    /* 38 */ s16 mDiceRerollsRemaining;
    /* 3a */ u8 mPlayerIndex;
    /* 3b */ u8 mRepeatKind;
    /* 3c */ s16 mTopValue;
    /* 3e */ s16 mSecondValue;
};

class MultiDiceScene;

typedef void (MultiDiceScene::*MultiDiceSceneFn)();

class MultiDiceScene : public MultiSingleCameraScene {
public:
    MultiDiceScene() {}
    virtual ~MultiDiceScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 requestCode);
    virtual void NotifyDealCycleReached();
    BOOL DoesAnotherRoundRemain();
    void DrawValueColumnAndConfirmButton();
    void DrawValueColumn();
    void AdvanceTimerThenStartRankMessage();
    void FlagTopAmountAndStartRankTimer();
    void AdvanceCountersToFinalPositions();
    void StartCountersToFinalPositions();
    void NopHandler();
    void StartNopHandler();
    void AdvancePayoutAndSendDiceOffLeft();
    void StartPayoutTimers();
    void AdvanceTimerThenStartPayout();
    void StartRepeatKindEntries();
    void AdvanceRevealTimer();
    void StartRevealOtherPlayersDice();
    void AdvanceUntilDiceAtColumns();
    void StartSortDiceByRepeats();
    void AdvanceGroupsAtTargetsBeforeSort();
    void CountRoundAndStartGroupsAtTargets();
    void AdvanceGroupsAtTargetsAfterConfirms();
    void StartGroupsAtTargetsAfterConfirms();
    void AdvanceDiceRerolls();
    void StartDiceRerolls();
    void AdvanceConfirmTouchByPlayerOrder();
    void StartPlayerBanner();
    void AdvanceDiceArrival();
    void StartDiceArrival();
    void AdvanceFirstPlayerCycle();
    void StartFirstPlayerCycle();
    BOOL IsConfirmHandlerAndGroupsAtTargets();

    /* 97c */ MultiDiceSceneFn mHandlerFunc;
    /* 984 */ u8 pad_984[0x8];
    /* 98c */ LiveToken mTokenSlots[32];
    /* 118c */ TimedLivePool mTokenPool;
    /* 129c */ Dealer mDealer;
    /* 160c */ PlayerCycle mPlayerCycle;
    /* 1620 */ MultiDie mDice[20];
    /* 1bc0 */ PlayerDice mPlayerDice[4];
    /* 1cc0 */ TokenPayoutCounter mPlayerCounters[4];
    /* 1f10 */ s32 mUnk_1f10;
    /* 1f14 */ s32 mBlinkingValueMask;
    /* 1f18 */ s32 mRoundCount;
    /* 1f1c */ s16 mRoundIndex;
    /* 1f1e */ s16 mShownRoundIndex;
    /* 1f20 */ s16 mIsRoundNumberShown;
    /* 1f22 */ s16 mPayoutStartTimer;
    /* 1f24 */ s16 mPayoutTimer;
    /* 1f26 */ s16 mTimer;
    /* 1f28 */ u8 pad_1f28[0x2];
    /* 1f2a */ s16 mDiceStartCount;
    /* 1f2c */ u8 pad_1f2c[0x8];
    /* 1f34 */ s16 mAdvanceFrames;
    /* 1f36 */ s16 mUnk_1f36;
    /* 1f38 */ s16 mIsPayoutShownByPlayer[4];
    /* 1f40 */ s16 mPayoutAmountByPlayer[4];
};

BOOL AdvanceAllCounterOffsets(TokenPayoutCounter *counters);

typedef struct IsTopByPlayer {
    /* 00 */ s32 mIsTopByPlayer[4];
} IsTopByPlayer;

extern const IsTopByPlayer gInitialRankMessageFlags;

extern const IsTopByPlayer gInitialTopAmountFlags;

extern const IsTopByPlayer gInitialWinnerFlags;

extern const s16 gMultiAmountByRepeatKind[];

extern const u32 gChangeIconFileIds[];

extern const u32 gKonomamaIconFileIds[];

extern s32 gFinalCounterPosXByPlayer[];

void LoadKonomamaIconsToSubObjVram(void);

void LoadChangeIconsToSubObjVram(void);

extern const YByPlayerCountTable gGroupStartPosYByPlayerCount;

extern const YByPlayerCountTable gGroupSpacingYByPlayerCount;

extern s32 gUnreadClearedAtStartCodeReset;

Process *CreateMultiDiceScene(void);

struct KindTableRecord;
extern s32 gMultiDiceSceneArchiveSlots[];
extern KindTableRecord gMultiDiceSceneRecord;
