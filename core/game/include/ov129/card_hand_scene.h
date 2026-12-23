#pragma once

#include "types.h"
#include "ov129/card.h"
#include "ov129/common.h"
#include "ov129/player_cycle.h"

struct KindTableRecord;

class DrawPosCard : public Card {
public:
    DrawPosCard();
    ~DrawPosCard();
    virtual PlaneVector GetDrawPos();
    virtual void AdvanceAfterMove();
    virtual void ResetAfterSetup();
    void StartDrawMoveToPosInFrames(PlaneVector *targetPos, s32 callCount);

    /* 54 */ PlaneVector mDrawPos;
    /* 60 */ s32 mDrawFramesRemaining;
    /* 64 */ PlaneVector mDrawSpeedPerCall;
    /* 70 */ PlaneVector mDrawTargetPos;
};

class MovingImage {
public:
    MovingImage() {}
    void StartMoveBetween(PlaneVector *startPos, PlaneVector *targetPos, s32 callCount);
    void DrawIfActive();
    void AdvanceMove();
    void StopMove();

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mSpeedPerCall;
    /* 18 */ s32 mCallsRemaining;
    /* 1c */ u8 mIsActive;
    /* 1d */ u8 pad_1d[0x3];
};

class CardHandScene;

typedef void (CardHandScene::*CardHandSceneFn)();

class CardHandScene : public MultiSingleCameraScene {
public:
    CardHandScene() {}
    virtual ~CardHandScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual void NotifyDealCycleReached();
    void ShowPlayerBanner(s32 playerIndex);
    void AddDeckCardToHand(s32 playerIndex);
    BOOL IsPressedOnDoneButton(s32 playerIndex);
    BOOL IsPressedOnCardButton(s32 playerIndex);
    BOOL IsInputOpenForPlayer(s32 playerIndex);
    s32 ComputePlayerEntryPosY(s32 playerIndex);
    void NopHandler();
    void StartFinalRankMessage();
    void AdvanceFinalTimer();
    void StartFinalTimer();
    void AdvanceFinalEntryMove();
    void StartFinalEntryMove();
    void AdvanceTimersThenNextRoundOrEnd();
    void StartNextRoundTimers();
    void AdvanceTimerThenWinnerEntriesLeft();
    void StartEntriesBackTimer();
    void AdvanceAmountTransfers();
    void StartAmountTransfers();
    void AdvanceWinnerEntriesRight();
    void StartMoveWinnerEntries();
    void AdvanceResultFramesThenStartPayout();
    void StartResultFrames();
    void AdvanceWinnerHandBlink();
    void StartWinnerHandBlink();
    void StartLocalResultSound();
    void RefreshWinnersAndAmounts();
    void AdvanceTimerThenShowTotals();
    void StartRevealHands();
    void AdvanceCardRequestOrDone();
    void StartCardRequests();
    void AdvanceInitialHandOut();
    void StartInitialHandOut();
    void AdvanceUntilPlayerCycleEnds();
    void StartAdvanceUntilPlayerCycleEnds();
    void DrawNetAmountsByPlayer();
    void DrawTieResult();
    void DrawResultLinesAndNet();
    void DrawResult();
    void DrawTransferImage();
    void DrawCardAndDoneButtons();
    void DrawPlayerEntriesAndScores();
    void DrawHandsAndTotals();
    void AdvanceTransferImage();
    void AdvanceCardsAndTotalPosX();
    DrawPosCard *PopDeckCard();
    s32 ComputeHandTotal(s32 playerIndex);
    BOOL IsTwoCardHandAtLimit(s32 playerIndex);
    void ShuffleCards(DrawPosCard **cards, s32 count);
    void StopTransferImage();
    void SetupShuffledDeck();
    BOOL IsAnotherRoundAllowed();

    /* 97c */ Dealer mDealer;
    /* cec */ DrawPosCard mCards[208];
    /* 71ac */ DrawPosCard *mDeck[208];
    /* 74ec */ DrawPosCard *mHandCards[208][4];
    /* 81ec */ MovingImage mTransferImage;
    /* 820c */ PlayerCycle mPlayerCycle;
    /* 8220 */ s32 mRoundIndex;
    /* 8224 */ s32 mHandCounts[4];
    /* 8234 */ s32 mPlacedCardCount;
    /* 8238 */ s16 mHandedOutCardCount;
    /* 823a */ s16 mDeckCount;
    /* 823c */ s32 mExcludedPlayer;
    /* 8240 */ s32 mRevealTimer;
    /* 8244 */ s32 mCurrentPlayer;
    /* 8248 */ s32 mBannerPlayer;
    /* 824c */ s32 mAfterActionTimer;
    /* 8250 */ s32 mScores[4];
    /* 8260 */ s32 mAmountByWinnerAndLoser[4][4];
    /* 82a0 */ s32 mPendingLoser;
    /* 82a4 */ s32 mPendingWinner;
    /* 82a8 */ s32 mTimer;
    /* 82ac */ s32 mIsWinnerByPlayer[4];
    /* 82bc */ s32 mHandOutIntroTimer;
    /* 82c0 */ s32 mNextRoundTimer;
    /* 82c4 */ s32 mBlinkTimer;
    /* 82c8 */ s32 mResultFrames;
    /* 82cc */ PlaneVector mPlayerEntryPositions[4];
    /* 82fc */ s32 mFinalTimer;
    /* 8300 */ s16 mScoredRoundCount;
    /* 8302 */ u8 pad_8302[0x2];
    /* 8304 */ s32 mTotalPosX[4];
    /* 8314 */ s32 mTotalTargetPosX[4];
    /* 8324 */ s32 mAutoDoneTimers[4];
    /* 8334 */ u8 mIsDoneByPlayer[4];
    /* 8338 */ u8 mIsTotalVisibleByPlayer[4];
    /* 833c */ u8 mIsHandVisibleByPlayer[4];
    /* 8340 */ u8 mIsOtherPlayersShown;
    /* 8341 */ u8 mIsTie;
    /* 8342 */ u8 mIsRoundNumberVisible;
    /* 8343 */ u8 pad_8343[0x1];
    /* 8344 */ s16 mHasLocalNetAmount;
    /* 8346 */ s16 mLocalNetAmount;
    /* 8348 */ CardHandSceneFn mHandlerFunc;
};

BOOL SetLowMusicTargetBigStepFlagOn();

class Process;

class CardHandScene;

Process *CreateCardHandScene(void);

extern s32 gCardHandSceneArchiveSlots[];
extern KindTableRecord gCardHandSceneRecord;
