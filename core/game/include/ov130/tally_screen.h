#pragma once

#include "types.h"
#include "ov127/dealer.h"
#include "main/end_fade_process.h"
#include "main/emitter_managers.h"
#include "main/scene_hooks.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

extern ProcessKind gTallyScreenKind;

class Process;

class TallyScreen;

Process *CreateTallyScreen(void);

class BackgroundAffineWriter : public SceneHooks {
public:
    virtual BOOL TryContinueVBlankWrite();
    void UpdateScalePulse();
    void ResetBackgroundAffine(MtxFx22 *matrix, s32 centerX, s32 centerY, s32 scrollX, s32 scrollY, s32 isSubScreen);

    /* 04 */ MtxFx22 mMatrix;
    /* 14 */ s32 mCenterX;
    /* 18 */ s32 mCenterY;
    /* 1c */ s32 mScrollX;
    /* 20 */ s32 mScrollY;
    /* 24 */ s32 mIsSubScreen;
    /* 28 */ s32 mAmplitude;
    /* 2c */ s32 mAmplitudePerCall;
    /* 30 */ u8 mDirection;
    /* 31 */ u8 pad_31[0x3];
};

extern BackgroundAffineWriter gBackgroundAffineWriter;

class TallyRow : public MovingWidget {
public:
    TallyRow();
    virtual ~TallyRow();
    virtual void DrawItem();
    void ResetForRankDisplay(s32 row, s32 oamListKind, s32 isRankAbove);
    void RefreshRank(u8 *orderTable);
    BOOL IsAtSlideTarget();
    void StartSlideInFromRight(u8 *orderTable);
    void StartSlideToOrderColumn();
    void StartSlideOutLeft();
    void StartSlideToCenter();
    void AddOneRemainingToCount();
    void InitTallyRow(s32 playerIndex, s32 rank, s32 count, s32 remaining, u8 *orderTable, u8 isAllTied);

    /* 40 */ PlaneVector mSlideTarget;
    /* 4c */ s32 mIndex;
    /* 50 */ s32 mOamListKind;
    /* 54 */ s32 mIsRankShown;
    /* 58 */ s32 mIsRemainingShown;
    /* 5c */ s32 mCount;
    /* 60 */ s32 mCountRemaining;
    /* 64 */ s32 mRank;
    /* 68 */ s32 mIsRankAbove;
    /* 6c */ s32 mIsOwnPlayer;
    /* 70 */ s32 mCycle;
    /* 74 */ s32 mSoundHandle;
    /* 78 */ u8 mIsAllTied;
    /* 79 */ u8 pad_79[0x3];
};

class ContinueButton : public MovingWidget {
public:
    ContinueButton();
    virtual ~ContinueButton();
    virtual void DrawItem();
    BOOL TryTakeContinuePress(s32 slotIndex);
    void ResetContinueButton();

    /* 40 */ u8 pad_40[0x4];
    /* 44 */ s32 mIsChoiceOwnIndex;
};

class ExitButton : public MovingWidget {
public:
    ExitButton();
    virtual ~ExitButton();
    virtual void DrawItem();
    BOOL TryTakeExitPress(s32 slotIndex);
    void ResetExitButton();

    /* 40 */ u8 pad_40[0x4];
    /* 44 */ s32 mIsChoiceOwnIndex;
};

#define TALLY_SCREEN_STATE_WAIT_FADE_CLEAR 0

#define TALLY_SCREEN_STATE_SLIDE_TO_CENTER 1

#define TALLY_SCREEN_STATE_SHOW_REMAINING 2

#define TALLY_SCREEN_STATE_HOLD_REMAINING_SHOWN 3

#define TALLY_SCREEN_STATE_ADD_TO_COUNT 4

#define TALLY_SCREEN_STATE_SLIDE_OUT_LEFT 5

#define TALLY_SCREEN_STATE_RANK_BY_SCORE 6

#define TALLY_SCREEN_STATE_ADVANCE_REORDER 7

#define TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN 8

#define TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS 9

#define TALLY_SCREEN_STATE_FADE_OUT 10

#define TALLY_SCREEN_STATE_FADE_IN 11

#define TALLY_SCREEN_STATE_UNTIL_FADE_CLEAR 12

#define TALLY_SCREEN_STATE_RESET_RANK_DISPLAY 13

#define TALLY_SCREEN_STATE_START_JINGLE 14

#define TALLY_SCREEN_STATE_TAKE_PRESS 15

#define TALLY_SCREEN_STEP_SLIDE_OUT_LEFT 0

#define TALLY_SCREEN_STEP_COUNT_DOWN_MOVE_BANNER 1

#define TALLY_SCREEN_STEP_MOVE_BANNER 2

#define TALLY_SCREEN_STEP_COUNT_DOWN_SLIDE_IN 3

#define TALLY_SCREEN_STEP_SLIDE_IN_FROM_RIGHT 4

#define TALLY_SCREEN_STEP_DONE 5

#define TALLY_SCREEN_BANNER_KIND_MOVE_UP 0

#define TALLY_SCREEN_BANNER_KIND_MOVE_DOWN 1

#define TALLY_SCREEN_BANNER_KIND_RESTING 2

#define TALLY_SCREEN_SOUND_STAGE_NONE -1

#define TALLY_SCREEN_SOUND_STAGE_JINGLE_PLAYING 0

#define TALLY_SCREEN_SOUND_STAGE_VOLUME_RESTORE 1

#define TALLY_ROW_OAM_LIST_KIND_HIDDEN 0

class TallyScreen : public EndFadeProcess {
public:
    TallyScreen() {}
    virtual ~TallyScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void UpdateBackground();
    void LoadBackground();
    void RefreshChoiceIndex();
    BOOL AdvanceReorder();
    void RankByScore();
    void SortIndices();
    void DrawChoiceNotice();
    void DrawOwnRank();
    void DrawBanner();
    void DrawCornerIcon();
    void DrawPrompt();
    void DrawRemainingToGoal();

    /* 64 */ u8 pad_64[0x78];
    /* dc */ Camera mCamera;
    /* 1a4 */ TallyRow mTallyRows[4];
    /* 394 */ ContinueButton mContinueButton;
    /* 3dc */ ExitButton mExitButton;
    /* 424 */ EmitterManagerHolder mEmitterManagers;
    /* c18 */ MtxFx22 mBackgroundMatrix;
// Set to 0 for each player index in TryInitOnCreate; never read.
    /* c28 */ u8 mUnk_c28[4];
    /* c2c */ u8 pad_c2c[0x8];
// Set from mUnk_c3c in LoadBackground; never read.
    /* c34 */ s32 mUnk_c34;
    /* c38 */ s32 mFixedY;
// Set to 0 in LoadBackground and copied to mUnk_c34; no other read.
    /* c3c */ s32 mUnk_c3c;
    /* c40 */ s32 mTargetFixedY;
    /* c44 */ s32 mFixedYPerCall;
    /* c48 */ s32 mMaxSpeed;
    /* c4c */ s32 mIsSubScreen;
    /* c50 */ s32 mCycle;
    /* c54 */ s32 mBackgroundPosY;
    /* c58 */ s32 mPromptCycle;
    /* c5c */ s32 mPromptPosY;
    /* c60 */ u32 mFirstEmitterHandle;
    /* c64 */ u32 mSecondEmitterHandle;
    /* c68 */ u16 mTimer;
    /* c6a */ s16 mBannerPosY;
    /* c6c */ u16 mStepTimer;
    /* c6e */ u8 mCount;
    /* c6f */ u8 mState;
    /* c70 */ u8 mIsLeaveStarted;
    /* c71 */ u8 mIsNextRequested;
    /* c72 */ u8 mCornerIconCycle;
    /* c73 */ u8 mIndex;
    /* c74 */ u8 mTopTieCount;
    /* c75 */ u8 mLowerTableRow;
// Set in TryInitOnCreate to the highest group code when it is 1 or 2, otherwise to 3; never read.
    /* c76 */ u8 mUnk_c76;
    /* c77 */ u8 mStep;
    /* c78 */ u8 mBannerKind;
    /* c79 */ u8 pad_c79[0x1];
    /* c7a */ u8 mIsGoalReached;
    /* c7b */ s8 mSoundStage;
    /* c7c */ u8 mChoiceIndex;
    /* c7d */ u8 pad_c7d[0xc];
    /* c89 */ u8 mIndices[4];
// Set to 0 for each player index in TryInitOnCreate; never read.
    /* c8d */ u8 mUnk_c8d[4];
// Set to 0x80 at the player of each mIndices entry in TryInitOnCreate; never read.
    /* c91 */ u8 mUnk_c91[4];
    // Set at the player of each mIndices entry in TryInitOnCreate from the player count and the loop index; never read.
    /* c95 */ u8 mUnk_c95[4];
    /* c99 */ u8 pad_c99[0xb];
};

extern const s32 gRankSoundIds[4];
extern const s16 gTiedRowPositions[16];
extern const s16 gLowerRowPositions[16];
extern u8 gContinueButtonImageIndices[];
extern u8 gExitButtonImageIndices[];
extern u8 gOffsetY[];
extern u8 gSpacingY[];
extern s32 gAmplitudeByDirection[];
extern s32 gUnreadFourWordTable[4];
