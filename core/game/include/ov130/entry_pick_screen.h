#pragma once

#include "types.h"
#include "sub_bg2_control.h"
#include "main/end_fade_process.h"
#include "main/scene_hooks.h"
#include "ov130/popup_menu.h"

struct ProcessKind;

extern ProcessKind gEntryPickScreenRecord;

class Process;

class EntryPickScreen;

Process *CreateEntryPickScreen(void);

// SubBgControlWriter: scene hook whose UpdateOnVBlank writes the sub BG0 and BG2 control registers.
class SubBgControlWriter : public SceneHooks {
public:
    virtual s32 UpdateOnVBlank();
};

extern SubBgControlWriter gSubBgControlWriter;

// EntryPickPopupMenu: the popup menu of EntryPickScreen; it saves and restores the sub BG2 control, the scroll and the
// shown message.
class EntryPickPopupMenu : public PopupMenu {
public:
    EntryPickPopupMenu();
    virtual ~EntryPickPopupMenu();
    virtual void SaveScreenState();
    virtual BOOL TryRestoreScreenState(s32 menuState);
    virtual void PrintMainScreenMessage(s32 messageIndex);
    virtual void PrintSubScreenMessage(s32 messageIndex);
    virtual void HideMainScreenMessage();
    virtual void HideSubScreenMessage();
    virtual void StartSoundForPressedButton(s32 buttonIndex);
    void PrintBackMenuSubScreenMessage();

    /* 20f */ u8 pad_20f[0x1];
    /* 210 */ SubBg2Control mSavedSubBg2Control;
    /* 212 */ u8 pad_212[0x2];
    /* 214 */ s32 mSavedScrollX;
    /* 218 */ s32 mSavedScrollY;
    /* 21c */ s16 mSavedMessageIndex;
};

// ENTRY_PICK_STATE_*: SLIDE_IN_TABS: the four tabs slide in; SCROLL_SUB: the sub screen scrolls; REMOVE_HOOK: one call
// that sets gSceneHooks to NULL; INPUT: the screen takes input.
#define ENTRY_PICK_STATE_SLIDE_IN_TABS 0

#define ENTRY_PICK_STATE_SCROLL_SUB 1

#define ENTRY_PICK_STATE_REMOVE_HOOK 2

#define ENTRY_PICK_STATE_INPUT 3

// Number of grid cells of each entry, indexed by the entry index.
extern const s32 gEntryCounts[4];

// EntryTab: one of the four strips of EntryPickScreen that slide in from the left; a touched strip becomes the
// selected entry group, except the fourth strip when three or more players are present.
class EntryTab {
public:
    EntryTab();
    ~EntryTab();
    void DrawTab(s32 isSelected);
    void AdvanceSlideIn();
    void InitEntryTab(s32 index, s32 isSlidingIn);

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mTargetPos;
    /* 18 */ s32 mSpeedPerCall;
    /* 1c */ s32 mIndex;
    /* 20 */ s32 mTimer;
};

// EntryPickScreen: a pen touch picks an entry tab (not the fourth with three or more players), then a cell of its 3 x 3
// grid; the fields of the picked table record are copied into gNextObjectId and the globals beside it.
class EntryPickScreen : public EndFadeProcess {
public:
    EntryPickScreen() {}
    virtual ~EntryPickScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void AdvanceBackMenu();
    void OpenBackMenuIfBackPressed();
    void UpdateCellPick();
    void UpdateEntrySelection();
    void AdvanceMenuWithSavedPalettes();
    void UploadMainAndSubBgPalettes();
    void CopyBgPalettesAndFlush();
    void LoadWholeSubBgPalette();
    void LoadSubBgPalettes();
    void NopAfterRandomAdvance();
    void ClearTimerAndPrintEntryMessage(s32 entryIndex);
    u8 DrawMenuWrapper();
    void DrawTabsAndWidgets();
    u8 DrawMenuWrapper2();
    void LoadPickedCellPalette(s32 recordIndex);
    void RefreshEntryScrollAndPalettes();
    void RefreshScroll();

    /* 64 */ s32 mState;
    /* 68 */ EntryTab mEntryTabs[4];
    /* f8 */ PlaneVector mScrollFixedPos;
    /* 104 */ PlaneVector mScrollTargetFixedPos;
    /* 110 */ s32 mScrollX;
    /* 114 */ s32 mScrollY;
    /* 118 */ u16 mSavedPltt[0x200];
    /* 518 */ s32 mSelectedIndex;
    /* 51c */ s32 mSelectedTimer;
    /* 520 */ u8 mChoiceLatch;
    /* 521 */ u8 pad_521[0x3];
    /* 524 */ EntryPickPopupMenu mPopupMenu;
    /* 744 */ u8 mIsMenuOpenWithSavedPalettes;
    /* 745 */ u8 mIsSelectionHandled;
    /* 746 */ u8 mIsPressedWhileCellPickBlocked;
    /* 747 */ u8 pad_747[0x1];
    /* 748 */ s32 mTimer;
    /* 74c */ PlayerRow mPlayerRows[4];
    /* 88c */ BackButton mBackButton;
    /* 8ec */ CornerBadge mCornerBadge;
    /* 940 */ u8 mIsBackMenuOpen;
    /* 941 */ u8 pad_941[0x3];
};
