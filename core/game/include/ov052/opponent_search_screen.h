#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/text_panel.h"

struct ParticipantInfo;

struct ProcessKind;

void InitMainScreenThreadEntry(u32 unusedZero);

extern ProcessKind gKindRecord6;

class ValueExchangeScreen;

class Process;

void ReceiveSlotValueCallback(s32 slotIndex, ValueExchangeScreen *screen);

Process *CreateOpponentSearchScreen(void);

void HideAllWinMarks(void);
void StartShowingAllWins(void);

class OpponentSearchScreen;

#define SLIDING_BUTTON_STATE_IDLE 0

#define SLIDING_BUTTON_STATE_SLIDE 1

#define SLIDING_BUTTON_STATE_NUDGE 2

class SlidingButton {
public:
    SlidingButton() : mState(0) {}
    ~SlidingButton() {}
    virtual void AdvancePosition();
    virtual void DrawAtPosition();

    void StartNudge();
    void StartSlideTo(s32 horizontal, s32 vertical);
    void SetPos(s32 horizontal, s32 vertical);
    void SetPositionAndImage(s32 anchorIndex, s32 horizontal, s32 vertical, s32 imageIndex);

    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mTargetPos;
    /* 1c */ s32 mAnchorIndex;
    /* 20 */ s32 mImageIndex;
    /* 24 */ s8 mNudgeFrames;
    /* 25 */ u8 mPaletteOffset;
    /* 26 */ u8 mState;
    /* 27 */ u8 pad_27[0x1];
};

// SlidingButton.mNudgeFrames value of the last nudge step: the button is moved back by one pixel step and mState
// returns to 0.
#define SLIDING_BUTTON_NUDGE_LAST_FRAME 7

class LabeledButton : public SlidingButton {
public:
    LabeledButton();
    ~LabeledButton();
    virtual void AdvancePosition();
    virtual void DrawAtPosition();

    void StartSlideAndSetScreen(s32 horizontal, s32 vertical, OpponentSearchScreen *screen);

    /* 28 */ OpponentSearchScreen *mScreen;
};

typedef void (OpponentSearchScreen::*OpponentSearchScreenFn)();

struct Page {
    Page() : mEnterFunc(0), mHandlerFunc(0), mDrawFunc(0), mUnk_18(0) {}
    Page(OpponentSearchScreenFn enterFunc, OpponentSearchScreenFn handlerFunc, OpponentSearchScreenFn drawFunc)
        : mEnterFunc(enterFunc), mHandlerFunc(handlerFunc), mDrawFunc(drawFunc), mUnk_18(0) {}

    /* 00 */ OpponentSearchScreenFn mEnterFunc;
    /* 08 */ OpponentSearchScreenFn mHandlerFunc;
    /* 10 */ OpponentSearchScreenFn mDrawFunc;
    /* 18 */ s32 mUnk_18;
};

// Values of mStep in AdvanceConnectPage. START_THREAD starts the main screen thread.
#define OPPONENT_SEARCH_CONNECT_WAIT_LINK_STATE 0

#define OPPONENT_SEARCH_CONNECT_WAIT_CONNECTED 1

#define OPPONENT_SEARCH_CONNECT_START_THREAD 2

#define OPPONENT_SEARCH_CONNECT_WAIT_THREAD_END 3

#define OPPONENT_SEARCH_CONNECT_SEND_VALUE 4

#define OPPONENT_SEARCH_CONNECT_WAIT_RECEIVED 5

#define OPPONENT_SEARCH_CONNECT_REQUEST_OBJECT 6

#define OPPONENT_SEARCH_CONNECT_DONE 7

// Steps of the fourth page (AdvanceFourthPage). TO_THIRD goes back to the third page, TO_LEFT_PAGE goes to the
// opponent left page.
#define OPPONENT_SEARCH_FOURTH_STEP_ARRIVE 0

#define OPPONENT_SEARCH_FOURTH_STEP_ANSWER_INPUT 1

#define OPPONENT_SEARCH_FOURTH_STEP_COUNT_DOWN 2

#define OPPONENT_SEARCH_FOURTH_STEP_TO_THIRD 3

#define OPPONENT_SEARCH_FOURTH_STEP_TO_LEFT_PAGE 4

#define OPPONENT_SEARCH_CHOICE_STEP_ARRIVE 0

#define OPPONENT_SEARCH_CHOICE_STEP_CHOOSE 1

// Steps of the third page (AdvanceThirdPage).
#define OPPONENT_SEARCH_THIRD_STEP_START_SEARCH 0

#define OPPONENT_SEARCH_THIRD_STEP_SEARCHING 1

#define OPPONENT_SEARCH_ENTRY_STEP_SEND_ENTRY 0

#define OPPONENT_SEARCH_ENTRY_STEP_WAIT_LINK 1

#define OPPONENT_SEARCH_FAILED_STEP_WAIT_CONFIRM 0

#define OPPONENT_SEARCH_FAILED_STEP_FADE_OUT 1

#define OPPONENT_SEARCH_KIND_PARENT_SESSION 0

#define OPPONENT_SEARCH_KIND_MESSAGE_THREAD 1

#define OPPONENT_SEARCH_KIND_FIND_ENTRY 2

#define OPPONENT_SEARCH_KIND_UNDECIDED 3

class OpponentSearchScreen : public ScreenTransitionProcess {
public:
    OpponentSearchScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();

    void EnterConnectPage();
    void DrawOpponentLeftPageCenterImage();
    void AdvanceOpponentLeftPage();
    void EnterOpponentLeftPage();
    void DrawEntryRequestPageCenterImage();
    void AdvanceEntryRequestPage();
    void EnterEntryRequestPage();
    void DrawFourthPageCenterImage();
    void AdvanceFourthPage();
    void EnterFourthPage();
    void DrawThirdPageCenterImage();
    void AdvanceThirdPage();
    void EnterThirdPage();
    void DrawCenterImage();
    void AdvanceSecondPage();
    void EnterSecondPage();
    void NopDrawInitialPage();
    void AdvanceInitialPage();
    void EnterInitialPage();
    void SetPage(Page *page);
    void RequestPageAndStartTimer(Page *page, s32 timerFrameCount, s32 withSound);

    void DrawStartFailedPageCenterImage();
    void ReceiveSlotValue(s32 slotIndex);
    ParticipantInfo *FindEntry();
    BOOL TryStartSearch();
    void UpdateLabelPositions();
    void RefreshLabels();
    void RefreshButtonPaletteOffsets(s32 buttonIndex);
    void AdvanceStartFailedPage();
    void EnterStartFailedPage();
    void DrawConnectPage();
    void AdvanceConnectPage();

    /* 64 */ SlidingButton mButtons[3];
    /* dc */ LabeledButton mLabeledButtons[2];
    /* 134 */ SlidingButton *mActiveButtons[3];
    /* 140 */ Page mPage;
    /* 15c */ Page *mNextPage;
    /* 160 */ s32 mNextPageTimer;
    /* 164 */ s32 mFoundIdTimer;
    /* 168 */ s32 mSearchKind;
    /* 16c */ s32 mStep;
    /* 170 */ s32 mCounter;
    /* 174 */ u8 mLastFoundId[6];
    /* 17a */ u8 mFoundIndex;
    /* 17b */ u8 mSelectedOpponentKind;
    /* 17c */ u8 mSelectedCharacter;
    /* 17d */ u8 mSelectedAnswer;
    /* 17e */ u8 mReceivedMask;
    /* 17f */ u8 mIsGoingBack;
    /* 180 */ u8 mHasLastFoundId;
    /* 181 */ u8 pad_181[0x3];
    /* 184 */ SubScreenAnimation mSubScreen;
    /* 204 */ ValueExchange mValueExchange;
    /* 21c */ u8 mSentValue;
    /* 21d */ u8 mUnk_21d;
    /* 21e */ u8 pad_21e[0x2];
    /* 220 */ TextPanel mTextPanel;
    /* 2d0 */ TextPanel mSecondTextPanel;
};

extern const s32 gSearchMessageByKind[3];
extern Page gSecondPage;
extern Page gOpponentLeftPage;
extern Page gThirdPage;
extern Page gFourthPage;
extern Page gStartFailedPage;
extern Page gConnectPage;
extern Page gEntryRequestPage;
extern Page gInitialPage;
