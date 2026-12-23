#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

extern ProcessKind gPickedEntryScreenRecord;

class Process;

u8 LookupRemainingCountForRank(s32 rank);

Process *CreatePickedEntryScreen(void);

class TensNumber : public MovingWidget {
public:
    TensNumber();
    virtual ~TensNumber();
    virtual void DrawItem();
    void ResetForNumber(s32 numberIndex);

    /* 40 */ s32 mNumberIndex;
};

class CountColumn : public MovingWidget {
public:
    CountColumn();
    virtual ~CountColumn();
    virtual void DrawItem();
    void InitCountColumn(s32 playerIndex, s32 orderIndex, s32 count);

    /* 40 */ s32 mIndex;
    /* 44 */ s32 mOrderIndex;
    /* 48 */ s32 mCount;
    /* 4c */ s32 mIsOwnPlayer;
    /* 50 */ s32 mCycle;
};

class NumberCaption : public MovingWidget {
public:
    NumberCaption();
    virtual ~NumberCaption();
    virtual void DrawItem();
    void ResetForNumber(s32 numberIndex);
};

class NumberAdjustButton : public MovingWidget {
public:
    NumberAdjustButton();
    virtual ~NumberAdjustButton();
    virtual void DrawItem();
    void InitNumberAdjustButton(s32 buttonIndex);

    /* 40 */ s32 mButtonIndex;
    /* 44 */ u8 mImageIndex;
    /* 45 */ u8 pad_45[0x3];
};

class LevelAdjustButton : public MovingWidget {
public:
    LevelAdjustButton();
    virtual ~LevelAdjustButton();
    virtual void DrawItem();
    void StartSlideIn();
    void InitLevelAdjustButton(s32 buttonIndex);

    /* 40 */ PlaneVector mSlideTargetFixedPos;
    /* 4c */ s32 mButtonIndex;
};

class LevelCycleButton : public MovingWidget {
public:
    LevelCycleButton();
    virtual ~LevelCycleButton();
    void DrawLevelImage(s32 level);
    void StartSlideIn();
    void InitLevelCycleButton(s32 imageGroup);

    /* 40 */ PlaneVector mSlideTargetFixedPos;
    /* 4c */ s32 mImageGroup;
};

class ProceedButton : public MovingWidget {
public:
    ProceedButton();
    virtual ~ProceedButton();
    virtual void DrawItem();
    BOOL TryTakeProceedPress(s32 slotIndex);
    void StartSlideIn();
    void InitProceedButton();

    /* 40 */ PlaneVector mSlideTargetFixedPos;
    /* 4c */ u8 pad_4c[0x4];
};

class RankBanner : public MovingWidget {
public:
    RankBanner();
    virtual ~RankBanner();
    virtual void DrawItem();
    void InitRankBanner(s32 nameImageIndex, s32 rank);

    /* 40 */ s32 mNameImageIndex;
    /* 44 */ s32 mRank;
};

class PickedEntryScreen : public EndFadeProcess {
public:
    PickedEntryScreen();
    virtual ~PickedEntryScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void DrawValueDigitsAndImages();
    void RefreshValueDigits();
    void DrawCornerIcon();

    /* 64 */ BackButton mBackButton;
    /* c4 */ CountColumn mCountColumns[4];
    /* 214 */ RankBanner mRankBanner;
    /* 25c */ NumberCaption mNumberCaption;
    /* 29c */ TensNumber mTensNumber;
    /* 2e0 */ LevelAdjustButton mIncreaseLevelButton;
    /* 330 */ LevelAdjustButton mDecreaseLevelButton;
    /* 380 */ LevelCycleButton mCycleLevelButton;
    /* 3d0 */ ProceedButton mProceedButton;
    /* 420 */ NumberAdjustButton mIncreaseNumberButton;
    /* 468 */ NumberAdjustButton mDecreaseNumberButton;
    /* 4b0 */ s32 mCycle;
    /* 4b4 */ BOOL mIsQueuedCallbackDone;
    /* 4b8 */ BOOL mIsStartReady;
    /* 4bc */ s32 mIsControlsShown;
    /* 4c0 */ u8 pad_4c0[0x4];
    /* 4c4 */ u16 mTimer;
    /* 4c6 */ s16 mTimeoutTimer;
    /* 4c8 */ u8 mSelectedIndex;
    // Set to 8 by each of the three level button takes; never read.
    /* 4c9 */ u8 mUnk_4c9;
    // Set to 1 by the increase and cycle level takes and to 2 by the decrease take; never read.
    /* 4ca */ u8 mUnk_4ca;
    /* 4cb */ u8 mInitLatch;
    /* 4cc */ s8 mStartDelayTimer;
    /* 4cd */ u8 mNumber;
    /* 4ce */ u8 mBackButtonLatch;
    /* 4cf */ u8 mValues[5][6];
    /* 4ed */ u8 pad_4ed[0x3];
};

extern u8 gLevelAdjustButtonImageIndices[];
extern u8 gNumberAdjustButtonColumns[];
extern u8 gNumberAdjustButtonImageIndices[];
extern u8 gProceedButtonImageIndices[];
extern s16 gLevelAdjustButtonColumns[];
extern u8 gCountColumnPosXByOrderIndex[];
extern u8 gRemainingCountTable[];
