#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

struct EntryMenuRow {
    /* 00 */ char *mUnk_00;
    /* 04 */ u16 mObjectIdOnOtherBit;
    /* 06 */ u16 mObjectIdOnLowBit;
    /* 08 */ u32 mObjectArgument;
};

// Values of mRoamingEntriesSetting: the roaming entries are cleared, or the first or the second entry is set.
#define ENTRY_MENU_PROCESS_ROAMING_CLEARED 0
#define ENTRY_MENU_PROCESS_ROAMING_FIRST_SET 1
#define ENTRY_MENU_PROCESS_ROAMING_SECOND_SET 2
#define ENTRY_MENU_PROCESS_ROW_GROUP 0
#define ENTRY_MENU_PROCESS_ROW_SUBGROUP 1
#define ENTRY_MENU_PROCESS_ROW_ITEM 2
#define ENTRY_MENU_PROCESS_ROW_SUBITEM 3
#define ENTRY_MENU_PROCESS_ROW_CHOICE 4
#define ENTRY_MENU_PROCESS_ROW_SLOT_SETUP 5
#define ENTRY_MENU_PROCESS_ROW_SLOT_POWER 6
#define ENTRY_MENU_PROCESS_ROW_KEY_SETTING 7
#define ENTRY_MENU_PROCESS_ROW_CYCLE_VALUE 9
#define ENTRY_MENU_PROCESS_ROW_BUTTON_LAYOUT 10
#define ENTRY_MENU_PROCESS_ROW_LIVES 11
#define ENTRY_MENU_PROCESS_ROW_STUCK_WATCH 12
#define ENTRY_MENU_PROCESS_ROW_ROAMING_ENTRIES 15
class EntryMenuProcess : public ScreenTransitionProcess {
public:
    EntryMenuProcess() {}
    virtual ~EntryMenuProcess() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void AdvanceEntryGrid();
    void AdvanceRowMenu();

    /* 64 */ u8 mSubitemLimits[0x174];
    /* 1d8 */ s32 mUnk_1d8;
    /* 1dc */ s32 mGroupIndex;
    /* 1e0 */ s32 mSubgroupIndex;
    /* 1e4 */ s32 mItemIndex;
    /* 1e8 */ s32 mSubitemIndex;
    /* 1ec */ s32 mChoiceIndex;
    /* 1f0 */ s32 mUnk_1f0;
    /* 1f4 */ s32 mSelectedRow;
    /* 1f8 */ s32 mScroll;
    /* 1fc */ s32 mSelectedIndex;
    /* 200 */ u8 pad_200[4];
    /* 204 */ s32 mGridScroll;
    /* 208 */ u8 pad_208[4];
    /* 20c */ s32 mButtonLayout;
    /* 210 */ s32 mUnk_210;
    /* 214 */ s32 mCycleValueSetting;
    /* 218 */ s32 mLives;
    /* 21c */ s32 mKeySetting;
    /* 220 */ s32 mStuckWatchSetting;
    /* 224 */ s32 mUnk_224;
    /* 228 */ s32 mUnk_228;
    /* 22c */ s32 mRoamingEntriesSetting;
};

extern const EntryMenuRow gEntryTable[];
extern u8 gSlotCharacterPairs[][2];
extern s32 gSlotPowerSetting;
extern s32 gSlotSetupIndex;
extern const u8 gChoiceBits[];
extern u8 gEntryMenuProcessSlotMaskTable[];
extern void (EntryMenuProcess::*gEntryMenuAdvanceMethods[2])();
extern char gEntryTableTextKey[];
extern char gEntryTableTextSave[];
extern char gEntryTableTextMgvs[];
extern char gEntryTableTextKino3[];
extern char gEntryTableTextTitle[];
extern char gEntryTableTextCrsin[];
extern char gEntryTableTextKinok[];
extern char gEntryTableTextGover[];
extern char gEntryTableTextEntry[];
extern char gEntryTableTextSound[];
extern char gEntryTableTextError[];
extern char gEntryTableTextWorld[];
extern char gEntryTableTextKino2[];
extern char gEntryTableTextEndin[];
Process *CreateEntryMenuProcess(void);

extern ProcessKind gEntryMenuProcessRecord;
