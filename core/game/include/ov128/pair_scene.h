#pragma once

#include "types.h"
#include "ov128/common.h"
#include "card_removal_handling.h"

#define PAIR_STATE_SETUP_CARDS_AND_ENTER_DEAL 0

#define PAIR_STATE_DEAL_STEP_AND_CARDS 1

#define PAIR_STATE_CARDS_AND_RESOLVE_PAIR 2

#define PAIR_STATE_RESULT_STEP 3

#define PAIR_STATE_CARDS_AND_TIMER 4

#define PAIR_DEAL_STEP_FIRST_ROW 1

#define PAIR_DEAL_STEP_SECOND_ROW 2

#define PAIR_DEAL_STEP_THIRD_ROW 3

#define PAIR_DEAL_STEP_FOURTH_ROW 4

#define PAIR_DEAL_STEP_OPEN_REVEAL_CARDS 5

#define PAIR_DEAL_STEP_CLOSE_REVEAL_CARDS 6

#define PAIR_DEAL_STEP_CARDS_BACK_TO_SLOT 7

#define PAIR_DEAL_STEP_ENTER_MATCH_STATE 8

#define PAIR_RESULT_STEP_TIMER_THEN_CHANGE_TALLY 0

#define PAIR_RESULT_STEP_START_ADD_AMOUNT 1

#define PAIR_RESULT_STEP_OPEN_CARDS_SHOW_PROMPT 2

#define PAIR_RESULT_STEP_UNTIL_TOUCH_THEN_END 3

#define PAIR_CARD_IMAGE_FULLY_OPEN 4

#define PAIR_CARD_STATE_TO_SLOT 0

#define PAIR_CARD_STATE_IDLE 1

#define PAIR_CARD_STATE_UNTIL_PRESSED 2

#define PAIR_CARD_STATE_OPEN 3

#define PAIR_CARD_STATE_OPENED_IDLE 4

#define PAIR_CARD_STATE_CLOSE 5

#define PAIR_CARD_STATE_SLIDE_OFF 6

#define PAIR_MISTAKE_ICON_STATE_WAIT 0

#define PAIR_MISTAKE_ICON_STATE_FLY 1

#define PAIR_MISTAKE_ICON_STATE_IDLE 2

class PairScene;

struct KindTableRecord;

typedef void (PairScene::*PairSceneIndexFn)(s32);

struct PairCard {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mSpeedPerCall;
    /* 0c */ u16 mAngle;
    /* 0e */ u16 mImageShownFrames;
    /* 10 */ u8 mKind;
    /* 11 */ u8 mUnk_11;
    /* 12 */ u8 mIsVisible;
    /* 13 */ u8 mIsPresent;
    /* 14 */ u8 mState;
    /* 15 */ u8 mImageIndex;
    /* 16 */ u8 mIsPushed;
    /* 17 */ u8 pad_17[0x1];
};

struct MistakeIcon {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mSpeedPerCall;
    /* 0c */ u16 mAngle;
    /* 0e */ s16 mTimer;
    /* 10 */ u8 mIsWithinMistakeLimit;
    /* 11 */ u8 mHasStartedFlying;
    /* 12 */ u8 mState;
    /* 13 */ u8 pad_13[0x1];
};

extern PairSceneIndexFn gPairCardStateAdvanceFuncs[];

extern PairSceneIndexFn gPairIconStateAdvanceFuncs[];

extern u16 gCardImageIndices[];

extern OamSourceEntry *gPairCardImageEntryLists[];

extern u16 gCardImageShownFrames[];

extern u16 *gCardSlotTables[];

extern u16 gCardSlotsEight[];

extern u16 gCardSlotsTwelve[];

extern u16 gCardSlotsSixteen[];

extern u16 gCardSlotsTwenty[];

extern s32 gPairSceneArchiveSlots[];

typedef void (PairScene::*PairSceneVoidNoArgFn)();

extern PairSceneVoidNoArgFn gPairResultStepAdvanceFuncs[];

extern PairSceneVoidNoArgFn gPairStateAdvanceFuncs[];

extern PairSceneVoidNoArgFn gPairDealStepAdvanceFuncs[];

extern KindTableRecord gPairSceneRecord;

class PairScene : public CameraScene {
public:
    PairScene() {}
    virtual ~PairScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual void NotifyDealCycleReached();
    void AdvanceCloseRevealCards();
    void AdvanceOpenRevealCards();
    void AdvanceDealFourthRow();
    void AdvanceDealThirdRow();
    void AdvanceDealSecondRow();
    void AdvanceDealFirstRow();
    void StartDealSequence();
    void AssignCardKinds();
    void RefreshRevealCards();
    void ResetCardsAndCounters();
    void AdvanceCardsAndTimer();
    void AdvanceResultStep();
    void AdvanceCardsAndResolvePair();
    void AdvanceDealStepAndCards();
    void SetupCardsAndEnterDealState();
    void RefreshTierAndPairCount();
    void DrawTallyIfShown();
    void DrawTouchPrompt();
    void AdvanceTouchPromptBlink();
    void ShowTouchPrompt();
    void HideTouchPrompt();
    void NopIconStateHandler(s32 iconIndex);
    void AdvanceMistakeIconFly(s32 iconIndex);
    void AdvanceMistakeIconWait(s32 iconIndex);
    void StartMistakeIcons();
    void EnterResultIfDone();
    void ResolveOpenedPair();
    void DrawCards();
    void AdvanceCards();
    void AdvanceCardSlideOff(s32 cardIndex);
    void AdvanceCardClose(s32 cardIndex);
    void NopOpenedIdleCardStateHandler(s32 cardIndex);
    void AdvanceCardOpen(s32 cardIndex);
    void AdvanceCardUntilPressed(s32 cardIndex);
    void NopCardStateHandler(s32 cardIndex);
    void AdvanceCardToSlot(s32 cardIndex);
    void AdvanceUntilTouchThenEnd();
    void OpenRemainingCardsAndShowPrompt();
    void AdvanceTimerThenStartAddAmount();
    void AdvanceResultTimerThenChangeTally();
    void AdvanceTimerThenEnterMatchState();
    void EnterMatchStateWhenCardsAtSlot();
    void AdvanceCardsBackToSlot();
    static PairSceneVoidNoArgFn AdvanceTimerThenEnterMatchStateFunc();
    static PairSceneVoidNoArgFn EnterMatchStateWhenCardsAtSlotFunc();
    static PairSceneIndexFn AdvanceCardUntilPressedFunc();

    /* 2ddc */ Dealer mDealer;
    /* 314c */ PairCard mCards[20];
    /* 332c */ MistakeIcon mMistakeIcons[3];
    /* 3368 */ s32 mUnk_3368;
    /* 336c */ s32 mUnk_336c;
    /* 3370 */ u16 mPromptBlinkFrames;
    /* 3372 */ u8 pad_3372[0x2];
    /* 3374 */ u8 mIsPromptBlinking;
    /* 3375 */ u8 mPromptBlinkPhase;
    /* 3376 */ u8 mIsPromptShown;
    /* 3377 */ u8 pad_3377[0x1];
    /* 3378 */ s32 mState;
    /* 337c */ s32 mStep;
    /* 3380 */ u8 pad_3380[0x4];
    /* 3384 */ u16 mUnk_3384;
    /* 3386 */ u16 mTimer;
    /* 3388 */ u16 mResultTimer;
    /* 338a */ s16 mDealSequenceCount;
    /* 338c */ s16 mDealtCount;
    /* 338e */ u16 mPairCount;
    /* 3390 */ u16 mRevealTimer;
    /* 3392 */ u8 mOpenedKinds[2];
    /* 3394 */ u8 mOpenedIndices[2];
    /* 3396 */ u8 mKindUseCounts[11];
    /* 33a1 */ u8 mRevealCards[12];
    /* 33ad */ u8 mMatchedPairCount;
    /* 33ae */ u8 mOpenedCount;
    /* 33af */ u8 mUnk_33af;
    /* 33b0 */ u8 mMistakeCount;
    /* 33b1 */ u8 mMistakeLimit;
    /* 33b2 */ u8 mTier;
    /* 33b3 */ u8 mIsTallyShown;
    /* 33b4 */ u8 mHasOpened;
    /* 33b5 */ u8 pad_33b5[0x3];
};

class Process;

class PairScene;

Process *CreatePairScene(void);
