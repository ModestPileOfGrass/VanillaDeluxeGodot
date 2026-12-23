#pragma once

#include "types.h"
#include "ov129/card.h"
#include "ov129/common.h"

struct KindTableRecord;

class RankRows;

PlaneVector ComputeDeckPos(s32 playerIndex);

class Process;

#define DRAGGABLE_CARD_STATE_IN_DECK 2

#define DRAGGABLE_CARD_STATE_MOVE_TO_HAND_SLOT 3

#define DRAGGABLE_CARD_STATE_IN_HAND_SLOT 4

#define DRAGGABLE_CARD_STATE_DRAGGED 5

#define DRAGGABLE_CARD_STATE_MOVE_TO_CENTER_PILE 6

#define DRAGGABLE_CARD_STATE_ON_CENTER_PILE 7

class DraggableCard : public Card {
public:
    DraggableCard();
    ~DraggableCard();
    virtual PlaneVector GetDrawPos();
    virtual void ResetAfterSetup();
    virtual void AdvanceAfterMove();
    void StartDrawMoveToPosInFrames(PlaneVector *targetPosPtr, s32 frameCount);
    void StartMoveToHome();
    void AdvanceDrag();
    void StartDrag();

    /* 54 */ s32 mState;
    /* 58 */ DraggableCard *mCardBelow;
    /* 5c */ PlaneVector mPrevPenPos;
    /* 68 */ PlaneVector mHomePos;
    /* 74 */ PlaneVector mHomeDrawPos;
    /* 80 */ PlaneVector mDrawPos;
    /* 8c */ s32 mDrawFramesRemaining;
    /* 90 */ PlaneVector mDrawSpeedPerCall;
    /* 9c */ PlaneVector mDrawTargetPos;
};

class MultiDraggableCardScene;

typedef void (MultiDraggableCardScene::*MultiDraggableCardSceneFn)();

class MultiDraggableCardScene : public MultiSingleCameraScene {
public:
    MultiDraggableCardScene() {}
    virtual ~MultiDraggableCardScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual void NotifyDealCycleReached();
    BOOL IsOutOfCards(s32 playerIndex);
    BOOL IsRankAdjacent(DraggableCard *card, DraggableCard *centerCard);
    BOOL IsAnyHandCardPlayable();
    BOOL IsPlayerHandCardPlayable(s32 playerIndex);
    s32 CountHandCards(s32 playerIndex);
    s32 CountDeckCards(s32 playerIndex);
    void ShuffleCards(DraggableCard **cardList, s32 cardCount);
    DraggableCard *PopDeckCard(s32 playerIndex);
    void NopHandler();
    void StartFinalRankMessage();
    void AdvanceUntilRankingDone();
    void StartRankingAndClearEntries();
    void AdvanceEndTimerThenStartRanking();
    void StartEndTimer();
    void AdvanceCardDragsAndFinishes();
    void StartCardDrags();
    void AdvanceRevealCountdownThenReveal();
    void StartRevealCountdown();
    void AdvanceUntilRevealCardsReady();
    void SetupRevealCards();
    void AdvanceIntroDecksThenDealHands();
    void StartIntroDecks();
    void DrawPlayableCardHints();
    void DrawEntriesCardsAndDeckCounts();
    void DrawRevealCountdown();
    void AdvanceCards();
    void SetupShuffledDecks();

    /* 97c */ Dealer mDealer;
    /* cec */ DraggableCard mCards[104];
    /* 512c */ DraggableCard *mDecks[4][104];
    /* 57ac */ DraggableCard *mHandCards[4][4];
    /* 57ec */ DraggableCard *mCenterPiles[4];
    /* 57fc */ DraggableCard *mDraggedCards[4];
    /* 580c */ s32 mRevealSlotByPlayer[4];
    /* 581c */ u8 mIsRevealReadyByPlayer[4];
    /* 5820 */ u8 mIsFinishedByPlayer[4];
    /* 5824 */ s32 mDragSlotByPlayer[4];
    /* 5834 */ s32 mFramesToFinishByPlayer[4];
    /* 5844 */ s32 mRankByPlayer[4];
    /* 5854 */ s32 mFinishedCount;
    /* 5858 */ s16 mDealSequenceCount;
    /* 585a */ s16 mCardCount;
    /* 585c */ u8 pad_585c[0x4];
    /* 5860 */ s32 mRevealTimer;
    /* 5864 */ s32 mIntroDeckIndex;
    /* 5868 */ s32 mNoTouchFramesByPlayer[4];
    /* 5878 */ s32 mEndTimer;
    /* 587c */ s32 mLocalUnplayableFrames;
    /* 5880 */ s32 mUnplayableFrames;
    /* 5884 */ u8 mIsDisplayMaskSet;
    /* 5885 */ u8 mIsEntryShownByPlayer[4];
    /* 5889 */ u8 pad_5889[0x3];
    /* 588c */ RankRows mRankRows;
    /* 5920 */ MultiDraggableCardSceneFn mHandlerFunc;
};

PlaneVector ComputeCenterPilePos(s32 pileIndex);

PlaneVector ComputeHandSlotPos(s32 playerIndex, s32 slot);

PlaneVector ComputeHandSlotDrawPos(s32 playerIndex, s32 slot);

void StartSound(s32 soundId);

Process *CreateMultiDraggableCardScene();

extern s32 gMultiDraggableCardSceneArchiveSlots[];
extern KindTableRecord gMultiDraggableCardSceneRecord;
