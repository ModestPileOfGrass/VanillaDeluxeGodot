#pragma once

#include "types.h"
#include "main/save_blocks.h"
#include "main/text_panel.h"
#include "ov009/common.h"

class SHana;
class WorldObject;
struct OamSourceEntry;

struct LogoPartDrawEntry {
    /* 00 */ s32 mEntryIndex;
    /* 04 */ OamSourceEntry *mOamEntries;
    /* 08 */ u8 mAddend;
    /* 09 */ s8 mOffsetX;
    /* 0a */ s8 mOffsetY;
};

extern const s32 gLogoPartResetTable[][2];

extern const LogoPartDrawEntry gLogoPartDrawEntries[][2];

extern TitleLogoPartFn gOffsetStateHandlers[];

extern TitleSequenceFn gStateHandlers[];

extern s32 gIsShortNoInputLimit;

extern void *gKindRecord4[2];

void ResetTitleFlasher(TitleFlasher *flasher);

void StartSHanaAnimationForObject(SHana *sHana, WorldObject *triggerObject, s32 animationIndex);

struct TouchRectTable {
    /* 00 */ TouchRect mRects[2];
};

struct TitleMenuOffsetEntry {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mOffsetSpeedPerCall;
};

class TitleMenu;

typedef void (TitleMenu::*TitleMenuFn)();

#define TITLE_MENU_STATE_SLOT_LIST 1

#define TITLE_MENU_STATE_SLOT_PAIR 2

#define TITLE_MENU_STATE_SINGLE_SLOT 3

#define TITLE_MENU_STATE_BUTTON_ROWS 4

#define TITLE_MENU_SLOT_LIST_FIRST_EXTRA_BUTTON 3

#define TITLE_MENU_SLOT_LIST_SECOND_EXTRA_BUTTON 4

#define TITLE_MENU_ENTRY_INDEX_BACK_BUTTON 6

#define TITLE_MENU_ENTRY_INDEX_FIRST_BUTTON 7

#define TITLE_MENU_ENTRY_INDEX_SECOND_BUTTON 8

// Values of TitleMenu::mSingleSlotEntryIndex.
#define TITLE_MENU_SINGLE_SLOT_BACK_BUTTON 3

#define TITLE_MENU_SINGLE_SLOT_FIRST_BUTTON 4

#define TITLE_MENU_SINGLE_SLOT_SECOND_BUTTON 5

class TitleMenu : public ScreenTransitionProcess {
public:
    TitleMenu();
    virtual ~TitleMenu();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void AdvanceSlotListSlideIn();
    void LoadMenuSelectSubScreenFiles();
    void AdvanceSlotList();
    void AdvanceMenuSlideOutAndOpenEntry();
    void AdvanceMenuHold();
    void AdvanceMenuEntryOffsetShrink();
    void AdvanceMenuEntryOffsetGrow();
    void AdvanceMenuSelectionInput();
    void AdvanceMenuSlideInAfterKeysUp();
    void ResetMenu();
    void AdvanceMenu();
    void LoadMenuTitleSubScreenFiles();
    void DrawButtonRows();
    void DrawSingleSlot();
    void DrawSlotPair();
    void DrawSlotList();
    void DrawMenu();
    void AdvanceButtonRowsSlideOutToMenu();
    void AdvanceButtonRowsHold();
    void AdvanceButtonRowsOffsetShrink();
    void AdvanceButtonRowsOffsetGrow();
    void AdvanceButtonRowsSelectionInput();
    void AdvanceButtonRowsSlideIn();
    void ResetButtonRows();
    void AdvanceButtonRows();
    void AdvanceSingleSlotInputSlideIn();
    void AdvanceSingleSlotSlideOutToInput();
    void AdvanceSingleSlotChoiceSlideIn();
    void AdvanceSingleSlotSlideOutToChoice();
    void AdvanceSingleSlotSlideOutToSlotList();
    void AdvanceSingleSlotBranchOnEntry();
    void AdvanceSingleSlotEntryOffsetShrink();
    void AdvanceSingleSlotEntryOffsetGrow();
    void AdvanceSingleSlotSlideThenSlotList();
    void AdvanceSingleSlotEraseAfterTimer();
    void AdvanceSingleSlotSlideAndSound();
    void SetSingleSlotEntryOffset(s32 entryOffset);
    void DeclineSingleSlotChoice();
    void AcceptSingleSlotChoice();
    void AdvanceSingleSlotChoiceInput();
    void CancelSingleSlot();
    void ConfirmSingleSlot();
    void AdvanceSingleSlotSelectionInput();
    void AdvanceSingleSlotSlideIn();
    void ResetSingleSlot();
    void AdvanceSingleSlot();
    void AdvanceSlotPairDeclineSlideOut();
    void AdvanceSlotPairAcceptSlideOut();
    void AdvanceSlotPairSecondSlideOut();
    void AdvanceSlotPairCancelSecondSlideOut();
    void AdvanceSlotPairCancelFirstSlideOut();
    void AdvanceSlotPairBranchOnEntry();
    void AdvanceSlotPairEntryOffsetShrink();
    void AdvanceSlotPairEntryOffsetGrow();
    void SetSlotPairEntryOffset(s32 entryOffset);
    void AdvanceSlotPairSlideOutToSlotList();
    void AdvanceSlotPairSlideThenSlotList();
    void AdvanceSlotPairCopyAfterTimer();
    void AdvanceSlotPairIndicatorSlideIn();
    void DeclineSlotPairChoice();
    void AcceptSlotPairChoice();
    void AdvanceSlotPairChoiceInput();
    void AdvanceSlotPairChoiceSlideIn();
    void CancelSlotPairSecond();
    void ConfirmSlotPairSecond();
    void AdvanceSlotPairDeclineSlideIn();
    void AdvanceSlotPairSecondSelectionInput();
    void AdvanceSlotPairSecondSlideIn();
    void AdvanceSlotPairFirstSlideOut();
    void CancelSlotPairFirst();
    void ConfirmSlotPairFirst();
    void AdvanceSlotPairFirstSelectionInput();
    void AdvanceSlotPairSlideIn();
    void ResetSlotPair();
    void AdvanceSlotPair();
    void AdvanceSlotListSlideOutToExtra();
    void AdvanceSlotListSlideOutToMenu();
    void AdvanceSlotListOpenSelected();
    void AdvanceSlotListEntryOffsetShrink();
    void AdvanceSlotListEntryOffsetGrow();
    void SetSlotListEntryOffset(s32 entryOffset);
    void AdvanceSlotListSelectionInput();
    void ResetSlotList();
    BOOL IsAnySlotInUse();
    BOOL IsTouchInRect();
    void ClearRecordArrays();
    void RefreshSlotInfos();
    void StartStepTimerAndInputSound(s32 stepBefore, s32 stepCompared, s32 selectedBefore, u8 selectedNow,
                                     s8 timerStart);
    u8 ComputeChoiceButtonImage(s32 choiceIndex);
    u8 ComputeSecondExtraButtonImage();
    u8 ComputeFirstExtraButtonImage();
    u8 ComputeSlotPanelImage(s32 panelIndex);
    void DrawHeader(u8 headerImage);
    void DrawBackButton();
    void DrawSlotPanel(s32 panelIndex, u8 panelImage);
    static TitleMenuFn HandlerForGroup1(s32 use);
    static TitleMenuFn HandlerForGroup2(s32 use);
    static TitleMenuFn AdvanceSlotPairChoiceSlideInFunc();
    static TitleMenuFn HandlerForGroup3(s32 use);
    static TitleMenuFn HandlerForGroup4(s32 use);
    static TitleMenuFn HandlerForGroup5(s32 use);
    static TitleMenuFn HandlerForGroup6(s32 use);
    static TitleMenuFn HandlerForGroup7(s32 use);
    static TitleMenuFn AdvanceSingleSlotBranchOnEntryFunc();
    static TitleMenuFn HandlerForGroup8(s32 use);
    static TitleMenuFn HandlerForGroup9(s32 use);
    static TitleMenuFn AdvanceSingleSlotSlideOutToSlotListFunc();

    /* 64 */ u8 mState;
    /* 65 */ u8 mStep;
    /* 66 */ u8 mNextStep;
    /* 67 */ s8 mStepTimer;
    /* 68 */ u8 mSlotListSelected;
    /* 69 */ u8 mSlotPairFirst;
    /* 6a */ u8 mSlotPairSecond;
    /* 6b */ u8 mSlotPairOther;
    /* 6c */ u8 mSingleSlotSelected;
    /* 6d */ u8 mSingleSlotEntryIndex;
    /* 6e */ u8 mButtonRowsSelected;
    /* 6f */ u8 mChoiceIndex;
    /* 70 */ u8 mIsBackEntry;
    /* 71 */ u8 mBackButtonImageIndex;
    /* 72 */ u8 mBackButtonHidden;
    /* 73 */ u8 mChoiceVisible;
    /* 74 */ u8 mIndicatorVisible;
    /* 75 */ u8 mIndicatorStopPending;
    /* 76 */ u8 mIndicatorImageIndex;
    /* 77 */ u8 mSlideCounter;
    /* 78 */ u8 mIsSlotListReentered;
    /* 79 */ u8 mIsSingleSlotConfirmed;
// counts down from 24: the sub canvas slides out for 12 calls, SetupSubCanvas runs at 12, then it slides in.
    /* 7a */ u8 mSubCanvasSlideTimer;
    /* 7b */ u8 mEntryIndex;
    /* 7c */ u8 mFirstConfirmed;
    /* 7d */ u8 mStateUpdateStopped;
    /* 7e */ u8 pad_7e[0x2];
    /* 80 */ s32 mMenuEntryOffset;
    /* 84 */ s32 mFirstButtonOffset;
    /* 88 */ s32 mSecondButtonOffset;
    /* 8c */ s32 mLastEntrySlideOffsetY;
    /* 90 */ s32 mButtonRowsOffset;
    /* 94 */ s32 mSlideOffset;
    /* 98 */ s32 mBackButtonSlideOffset;
    /* 9c */ s32 mBackButtonOffset;
    /* a0 */ s32 mFirstRowLevel;
    /* a4 */ s32 mSecondRowFlag;
    /* a8 */ s32 mSlotPanelTargetY[3];
    /* b4 */ TitleMenuOffsetEntry mMenuEntries[4];
    /* f4 */ TitleMenuOffsetEntry mSlotPanels[3];
    /* 124 */ TitleMenuOffsetEntry mUnk_124[2];
    /* 144 */ TitleMenuOffsetEntry mUnk_144[2];
    /* 164 */ SlotSummary mSlotInfos[3];
    /* 1ac */ TitleSequence mTitleSequence;
    /* ab4 */ TextPanel mTextPanel;
};

extern const TouchRectTable gTouchRects;

extern const s32 gTileImageByteOffsets[];

extern const s32 gBgIdentityMatrix[];

extern OamSourceEntry *gSlotPanelSourceEntries[];

extern OamSourceEntry *gSlotStatusSourceEntries[];

extern OamSourceEntry *gSlotWorldSourceEntries[];

extern OamSourceEntry gBackButtonSourceEntries[];

extern u16 gTitleMenuBgPaletteSource[];

void SetLightAndMaterialFromTable(u32 tableIndex);

extern s32 gFirstRowLevelEntryIndices[];

extern OamSourceEntry *gFirstRowLevelSourceEntries[];

extern s32 gFirstRowButtonEntryIndices[];

extern OamSourceEntry *gRowButtonSourceEntries[];

extern OamSourceEntry *gSecondRowFlagSourceEntries[];

extern s32 gSecondRowFlagEntryIndices[];

extern s32 gSecondRowFlagButtonEntryIndices[][2];

extern OamSourceEntry *gSecondRowFlagButtonSourceEntries[];

extern s32 gSecondRowButtonEntryIndices[];

extern s32 gMenuEntryOamEntryIndices[];

extern OamSourceEntry *gMenuEntryOamSourceEntries[];

extern const u8 gOtherSlotsByFirstSlot[][2];

struct MtxFx44;

class Process;

class Vector;

extern const u32 gTitleSceneGroupList[];

extern const u32 gTitleSceneSeqList[];


Process *CreateTitleMenu(void);

void NormalizeAndStoreLightVector(s32 index, Vector *vector);
