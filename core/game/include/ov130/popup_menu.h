#pragma once

#include "types.h"
#include "ov130/menu_widgets.h"

class MenuButton : public MovingWidget {
public:
    MenuButton();
    virtual ~MenuButton();
    virtual void DrawItem();
    void StartSlideIn(s32 buttonIndex);
    BOOL TryTakeMenuPress(s32 slotIndex);
    void InitMenuButton(s32 buttonIndex, s32 imageKind, s32 nextState, s32 slotIndex);

    /* 40 */ s32 mImageIndex;
    /* 44 */ s32 mNextState;
};

class LevelButton : public Widget {
public:
    LevelButton();
    virtual ~LevelButton();
    virtual void DrawItem();
    void SetImageFromTable(s32 buttonKind);
    BOOL TryTakeLevelPress();
    void InitLevelButton(s32 buttonKind, s32 column, s32 row);

    /* 20 */ s32 mImageIndex;
};

class ConfirmButton : public MovingWidget {
public:
    ConfirmButton();
    virtual ~ConfirmButton();
    virtual void DrawItem();
    void ResetToOkButton();
    void StartSlideIn(s32 buttonIndex);
    BOOL TryTakeConfirmPress(s32 slotIndex);
    void InitConfirmButton(s32 buttonIndex, s32 slotIndex);

    /* 40 */ s32 mImageIndex;
};

#define POPUP_MENU_STATE_MENU_BUTTONS 1

#define POPUP_MENU_STATE_OUTPUT_LEVEL_BUTTONS 2

#define POPUP_MENU_STATE_CONFIRM_END_WIRELESS 3

#define POPUP_MENU_STATE_RESET_AND_REQUEST_TITLE 4

#define POPUP_MENU_STATE_OK_THEN_POWER_OFF 5

#define POPUP_MENU_STATE_FORCE_POWER_OFF 6

#define POPUP_MENU_STATE_CONFIRM_RESET_TABLE 7

#define POPUP_MENU_STATE_CONFIRM_POWER_OFF 8

#define POPUP_MENU_STATE_CHOICE_BUTTONS 9

#define POPUP_MENU_STATE_AFTER_CONFIRM 10

class PopupMenu {
public:
    PopupMenu();
    virtual ~PopupMenu();
    virtual void SaveScreenState();
    virtual BOOL TryRestoreScreenState(s32 menuState);
    virtual void PrintMainScreenMessage(s32 messageIndex);
    virtual void PrintSubScreenMessage(s32 messageIndex);
    virtual void HideMainScreenMessage();
    virtual void HideSubScreenMessage();
    virtual void StartSoundForPressedButton(s32 buttonIndex);
    u8 DrawMenu();
    u8 UpdateMenu();
    void Open(s32 menuState);
    void SetupStateWidgets(s32 menuState);
    void EnterMenuState(s32 menuState);
    void StartStateTimer(s32 nextState, s32 timerFrames);
    void CloseWhenRestored();
    void AdvanceChoiceButtons();
    void AdvanceConfirmPowerOff();
    void AdvanceConfirmPrintMessageOrMenu();
    void AdvanceOkButtonThenPowerOff();
    void AdvanceConfirmEndWirelessOrMenu();
    void AdvanceOutputLevelButtons();
    void AdvanceMenuButtons();
    void InitButtonsForSlot(s32 slotIndex);

    /* 004 */ s32 mPressedButtonIndex;
    /* 008 */ MenuButton mMenuButtons[3];
    /* 0e0 */ LevelButton mLevelButtons[4];
    /* 170 */ ConfirmButton mConfirmButtons[2];
    /* 1f8 */ Widget *mActiveWidgets[4];
    /* 208 */ u16 mTimer;
    /* 20a */ u8 mState;
    /* 20b */ u8 mNextState;
    /* 20c */ u8 mTransitionState;
    /* 20d */ u8 mActiveCount;
    /* 20e */ u8 mSlotIndex;
};

extern u8 gPopupMenuButtonCenterRows[];
extern u16 gConfirmButtonOtherImageIndexTable[];
extern u16 gConfirmButtonOwnImageIndexTable[];
extern u16 gLevelButtonImageIndexTable[];
extern u8 gLevelButtonHalfSizes[][2];
extern u8 gLevelButtonInitPosX[];
extern u8 gLevelButtonInitPosY[];
extern u16 gMenuButtonOtherImageIndexTable[];
extern u16 gMenuButtonOwnImageIndexTable[];
