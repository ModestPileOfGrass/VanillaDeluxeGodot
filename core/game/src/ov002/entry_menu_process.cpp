#include "ov002/entry_menu_process.h"
#include "main/remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot.h"
#include "main/save_blocks.h"
#include "main/course_table.h"
#include "main/textured_strip.h"
#include "main/minigames_text_screen.h"
#include "main/file_slot_loading.h"
#include "vram_load_2d_graphics.h"
#include "autoload_2/process_create_delete.h"
#include "main/touch_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "types.h"
#include "main/screen_transition.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "main/input_repeat.h"
#include "timing.h"

char gEntryTableTextError[] = "ERROR";
char gEntryTableTextCrsin[] = "CRSIN";
char gEntryTableTextMgvs[] = "MGVS";
char gEntryTableTextEndin[] = "ENDIN";
char gEntryTableTextKinok[] = "KINOK";
char gEntryTableTextGover[] = "GOVER";
const EntryMenuRow gEntryTable[14] = {
    {gEntryTableTextKinok, 0x9, 0x9, 0xa000}, {gEntryTableTextKino2, 0x9, 0x9, 0xc000},
    {gEntryTableTextKino3, 0x9, 0x9, 0xa001}, {gEntryTableTextWorld, 0x8, 0x8, 0x0},
    {gEntryTableTextSave, 0x7, 0x7, 0x0},     {gEntryTableTextTitle, 0x4, 0x4, 0x0},
    {gEntryTableTextEndin, 0xc, 0xc, 0x0},    {gEntryTableTextCrsin, 0xd, 0xd, 0x0},
    {gEntryTableTextGover, 0xe, 0xe, 0x0},    {gEntryTableTextKey, 0x11, 0x11, 0x0},
    {gEntryTableTextSound, 0x10, 0x10, 0x0},  {gEntryTableTextEntry, 0x6, 0x6, 0x0},
    {gEntryTableTextError, 0xb, 0xb, 0x0},    {gEntryTableTextMgvs, 0x146, 0x146, 0x0},
};
char gEntryTableTextWorld[] = "WORLD";
char gEntryTableTextSound[] = "SOUND";
const u8 gChoiceBits[4] = {0, 1, 3, 0};
char gEntryTableTextKey[] = "KEY";
ProcessKind gEntryMenuProcessRecord = {CreateEntryMenuProcess, 2, 9};
s32 gSlotSetupIndex;
u8 gSlotCharacterPairs[3][2] = {{0, 0}, {1, 0}, {0, 1}};
void (EntryMenuProcess::*gEntryMenuAdvanceMethods[2])() = {&EntryMenuProcess::AdvanceRowMenu,
                                                           &EntryMenuProcess::AdvanceEntryGrid};
char gEntryTableTextSave[] = "SAVE";
u8 gEntryMenuProcessSlotMaskTable[3] = {1, 1, 3};
char gEntryTableTextTitle[] = "TITLE";
s32 gSlotPowerSetting;
char gEntryTableTextKino2[] = "KINO2";
char gEntryTableTextKino3[] = "KINO3";
char gEntryTableTextEntry[] = "ENTRY";

Process *CreateEntryMenuProcess(void) {
    return new EntryMenuProcess();
}

s32 EntryMenuProcess::TryInitOnCreate() {
    return 1;
}

BOOL EntryMenuProcess::TryCreateModelsOrLocateTexture() {
    return TRUE;
}

s32 EntryMenuProcess::Release() {
    ReleaseAllSlotFilesInBothSets();
    u16 paletteEntry = 0;
    GX_LoadBGPltt(&paletteEntry, 0, 2);
    return 1;
}

void EntryMenuProcess::NotifyEndRequested() {}

s32 EntryMenuProcess::DrawObject() {
    return 1;
}

s32 EntryMenuProcess::AdvanceOnExecute() {
    return 1;
}

void EntryMenuProcess::AdvanceRowMenu() {
    u32 inputIndex = gOwnParticipantInputIndex;
    if ((gParticipantInputBits[inputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_SELECT) != 0) {
        mUnk_1d8 = 1;
        return;
    }
    u32 repeatBits = gRepeatBits[0];
    if ((repeatBits & 0x80) != 0) {
        mSelectedRow++;
        if (mSelectedRow >= 16) {
            mSelectedRow = 0;
        }
    } else if ((repeatBits & 0x40) != 0) {
        mSelectedRow--;
        if (mSelectedRow < 0) {
            mSelectedRow = 15;
        }
    }
    s32 scroll = mScroll;
    s32 selectedRow = mSelectedRow;
    if (selectedRow >= scroll + 10) {
        mScroll = selectedRow - 9;
    } else if (selectedRow < scroll) {
        mScroll = selectedRow;
    }
    switch (mSelectedRow) {
        case ENTRY_MENU_PROCESS_ROW_GROUP: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mGroupIndex++;
                if (mGroupIndex >= 10) {
                    mGroupIndex = 0;
                }
                while (GetSubgroupCount(mGroupIndex) == 0) {
                    mGroupIndex++;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mGroupIndex--;
                if (mGroupIndex < 0) {
                    mGroupIndex = 9;
                }
                while (GetSubgroupCount(mGroupIndex) == 0) {
                    mGroupIndex--;
                    if (mGroupIndex < 0) {
                        mGroupIndex = 9;
                    }
                }
            }
            if (mSubgroupIndex >= GetSubgroupCount(mGroupIndex)) {
                mSubgroupIndex = 0;
            }
            if (mItemIndex >= GetItemCount(mGroupIndex, mSubgroupIndex)) {
                mItemIndex = 0;
            }
            if (mSubitemIndex >= mSubitemLimits[ComputeFlatItemIndex(mGroupIndex, mSubgroupIndex, mItemIndex)]) {
                mSubitemIndex = -1;
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_SUBGROUP: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mSubgroupIndex++;
                if (mSubgroupIndex >= GetSubgroupCount(mGroupIndex)) {
                    mSubgroupIndex = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mSubgroupIndex--;
                if (mSubgroupIndex < 0) {
                    mSubgroupIndex = GetSubgroupCount(mGroupIndex) - 1;
                }
            } else if ((rowRepeatBits & 0x100) != 0) {
                mSubgroupIndex += 10;
                if (mSubgroupIndex >= GetSubgroupCount(mGroupIndex)) {
                    mSubgroupIndex = 0;
                }
            } else if ((rowRepeatBits & 0x200) != 0) {
                mSubgroupIndex -= 10;
                if (mSubgroupIndex < 0) {
                    mSubgroupIndex = GetSubgroupCount(mGroupIndex) - 1;
                }
            }
            if (mItemIndex >= GetItemCount(mGroupIndex, mSubgroupIndex)) {
                mItemIndex = 0;
            }
            if (mSubitemIndex >= mSubitemLimits[ComputeFlatItemIndex(mGroupIndex, mSubgroupIndex, mItemIndex)]) {
                mSubitemIndex = -1;
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_ITEM: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                u32 downBits = gParticipantInputBits[inputIndex].mDownBits;
                if ((downBits & 0x200) != 0 || (downBits & 0x100) != 0) {
                    mItemIndex += 10;
                } else {
                    mItemIndex++;
                }
                if (mItemIndex >= GetItemCount(mGroupIndex, mSubgroupIndex)) {
                    mItemIndex = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                u32 downBits = gParticipantInputBits[inputIndex].mDownBits;
                if ((downBits & 0x200) != 0 || (downBits & 0x100) != 0) {
                    mItemIndex -= 10;
                } else {
                    mItemIndex--;
                }
                if (mItemIndex < 0) {
                    mItemIndex = GetItemCount(mGroupIndex, mSubgroupIndex) - 1;
                }
            }
            if (mSubitemIndex >= mSubitemLimits[ComputeFlatItemIndex(mGroupIndex, mSubgroupIndex, mItemIndex)]) {
                mSubitemIndex = -1;
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_SUBITEM: {
            u32 flatItemIndex = ComputeFlatItemIndex(mGroupIndex, mSubgroupIndex, mItemIndex);
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mSubitemIndex++;
                if (mSubitemIndex >= mSubitemLimits[flatItemIndex]) {
                    mSubitemIndex = -2;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mSubitemIndex--;
                if (mSubitemIndex < -2) {
                    mSubitemIndex = mSubitemLimits[flatItemIndex] - 1;
                }
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_CHOICE: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mChoiceIndex++;
                if (mChoiceIndex > 2) {
                    mChoiceIndex = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mChoiceIndex--;
                if (mChoiceIndex < 0) {
                    mChoiceIndex = 2;
                }
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_SLOT_SETUP: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                if (++gSlotSetupIndex > 3) {
                    gSlotSetupIndex = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                if (--gSlotSetupIndex < 0) {
                    gSlotSetupIndex = 3;
                }
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_SLOT_POWER: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                if (++gSlotPowerSetting > 5) {
                    gSlotPowerSetting = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                if (--gSlotPowerSetting < 0) {
                    gSlotPowerSetting = 5;
                }
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_KEY_SETTING: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mKeySetting++;
                if (mKeySetting >= 5) {
                    mKeySetting = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mKeySetting--;
                if (mKeySetting < 0) {
                    mKeySetting = 4;
                }
            }
            gKeySetting = mKeySetting;
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_CYCLE_VALUE: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mCycleValueSetting++;
                if (mCycleValueSetting >= 0x70) {
                    mCycleValueSetting = -2;
                }
                gEntryMenuCycleValue = mCycleValueSetting;
            } else if ((rowRepeatBits & 0x20) != 0) {
                mCycleValueSetting--;
                if (mCycleValueSetting < -2) {
                    mCycleValueSetting = 0x6f;
                }
                gEntryMenuCycleValue = mCycleValueSetting;
            }
            rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x100) != 0) {
                mCycleValueSetting += 0x80;
                gEntryMenuCycleValue = mCycleValueSetting;
            } else if ((rowRepeatBits & 0x200) != 0) {
                mCycleValueSetting -= 0x80;
                gEntryMenuCycleValue = mCycleValueSetting;
            }
            gEntryMenuCycleValue = mCycleValueSetting;
            break;
        }
        case 8: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0 || (rowRepeatBits & 0x20) != 0) {
                mUnk_210 ^= 1;
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_BUTTON_LAYOUT: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0 || (rowRepeatBits & 0x20) != 0) {
                mButtonLayout ^= 1;
            }
            gButtonLayouts[0] = mButtonLayout;
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_LIVES: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                u32 downBits = gParticipantInputBits[inputIndex].mDownBits;
                if ((downBits & 0x200) != 0 || (downBits & 0x100) != 0) {
                    mLives += 10;
                } else {
                    mLives++;
                }
                if (mLives > 999) {
                    mLives = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                u32 downBits = gParticipantInputBits[inputIndex].mDownBits;
                if ((downBits & 0x200) != 0 || (downBits & 0x100) != 0) {
                    mLives -= 10;
                } else {
                    mLives--;
                }
                if (mLives < 0) {
                    mLives = 999;
                }
            }
            if (mLives != 0) {
                SetLivesRemaining(0, mLives);
                SetLivesRemaining(1, mLives);
            } else {
                SetLivesRemaining(0, 3);
                SetLivesRemaining(1, 3);
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_STUCK_WATCH: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mStuckWatchSetting++;
                if (mStuckWatchSetting >= 3) {
                    mStuckWatchSetting = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mStuckWatchSetting--;
                if (mStuckWatchSetting < 0) {
                    mStuckWatchSetting = 2;
                }
            }
            break;
        }
        case 13: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0 || (rowRepeatBits & 0x20) != 0) {
                mUnk_224 ^= 1;
            }
            break;
        }
        case 14: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mUnk_228++;
                if (mUnk_228 >= 3) {
                    mUnk_228 = 0;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mUnk_228--;
                if (mUnk_228 < 0) {
                    mUnk_228 = 2;
                }
            }
            break;
        }
        case ENTRY_MENU_PROCESS_ROW_ROAMING_ENTRIES: {
            u32 rowRepeatBits = gRepeatBits[0];
            if ((rowRepeatBits & 0x10) != 0) {
                mRoamingEntriesSetting++;
                if (mRoamingEntriesSetting >= 3) {
                    mRoamingEntriesSetting = ENTRY_MENU_PROCESS_ROAMING_CLEARED;
                }
            } else if ((rowRepeatBits & 0x20) != 0) {
                mRoamingEntriesSetting--;
                if (mRoamingEntriesSetting < 0) {
                    mRoamingEntriesSetting = ENTRY_MENU_PROCESS_ROAMING_SECOND_SET;
                }
            }
            break;
        }
    }
    u32 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 1) == 0 && (pressedBits & 8) == 0) {
        if (mUnk_1f0 == 0) {
            return;
        }
        if (gTouchDown[0] == 0) {
            return;
        }
    }
    u8 slotMask;
    u8 firstSlotCharacter;
    u8 secondSlotCharacter;
    if (gSlotSetupIndex != 0) {
        slotMask = gEntryMenuProcessSlotMaskTable[gSlotSetupIndex - 1];
        firstSlotCharacter = gSlotCharacterPairs[gSlotSetupIndex - 1][0];
        secondSlotCharacter = gSlotCharacterPairs[gSlotSetupIndex - 1][1];
    } else {
        slotMask = 1;
        secondSlotCharacter = slotMask;
        firstSlotCharacter = 0;
    }
    if (mSubitemIndex == -2) {
        mSubitemIndex = -1;
        SetRememberedCourseAndLowBits();
        gIsRememberedGameStateSet = 1;
    } else {
        ResetRememberedGameState();
        gIsRememberedGameStateSet = 0;
    }
    gStuckWatchEnabled = mStuckWatchSetting;
    SetupCourseAndRequestObject(13, 0, mGroupIndex, mSubgroupIndex, mItemIndex, 0, slotMask, firstSlotCharacter,
                                secondSlotCharacter, gSlotPowerSetting, mSubitemIndex, gChoiceBits[mChoiceIndex],
                                (u8) mUnk_1f0, (u8) mButtonLayout, (u8) mUnk_210, (u8) mStuckWatchSetting, -1);
    switch (mRoamingEntriesSetting) {
        case ENTRY_MENU_PROCESS_ROAMING_CLEARED:
            gSaveCache.mRoamingEntries.mEntries[0][0][0] = 0xff;
            gSaveCache.mRoamingEntries.mEntries[0][1][0] = 0xff;
            break;
        case ENTRY_MENU_PROCESS_ROAMING_FIRST_SET:
            gSaveCache.mWorldIndex = 0;
            gSaveCache.mCourseIndex = 0;
            gSaveCache.mRoamingEntries.mEntries[0][0][0] = 0;
            gSaveCache.mRoamingEntries.mEntries[0][1][0] = 0xff;
            gSaveCache.mRoamingEntries.mEntries[0][0][1] = 0;
            break;
        case ENTRY_MENU_PROCESS_ROAMING_SECOND_SET:
            gSaveCache.mWorldIndex = 0;
            gSaveCache.mCourseIndex = 0;
            gSaveCache.mRoamingEntries.mEntries[0][0][0] = 0xff;
            gSaveCache.mRoamingEntries.mEntries[0][1][0] = 0;
            gSaveCache.mRoamingEntries.mEntries[0][1][1] = 1;
            break;
    }
    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
}

void EntryMenuProcess::AdvanceEntryGrid() {
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_SELECT) != 0) {
        mUnk_1d8 = 0;
        return;
    }
    s32 selectedIndex = mSelectedIndex;
    s32 column = selectedIndex % 5;
    s32 row = selectedIndex / 5;
    s32 columnCount = 5;
    u32 repeatBits = gRepeatBits[0];
    if (row == 2) {
        columnCount = 4;
    }
    s32 rowCount = 3;
    if (column >= 4) {
        rowCount--;
    }
    if ((repeatBits & 0x10) != 0) {
        column++;
        if (column >= columnCount) {
            column = 0;
        }
    } else if ((repeatBits & 0x20) != 0) {
        column--;
        if (column < 0) {
            column = columnCount - 1;
        }
    } else if ((repeatBits & 0x80) != 0) {
        row++;
        if (row >= rowCount) {
            row = 0;
            mGridScroll = 0;
        } else if (row >= mGridScroll + 10) {
            mGridScroll++;
        }
    } else if ((repeatBits & 0x40) != 0) {
        row--;
        if (row < 0) {
            mGridScroll = rowCount - 10;
            row = rowCount - 1;
            if (mGridScroll < 0) {
                mGridScroll = 0;
            }
        } else if (row < mGridScroll) {
            mGridScroll--;
        }
    }
    mSelectedIndex = row * 5 + column;
    u32 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 1) == 0 && (pressedBits & 8) == 0) {
        return;
    }
    gCurrentGroup = mGroupIndex;
    gCurrentSubgroup = mSubgroupIndex;
    gUnreadItemIndex = mItemIndex;
    u32 objectId;
    if ((pressedBits & 1) != 0) {
        objectId = gEntryTable[mSelectedIndex].mObjectIdOnLowBit;
    } else {
        objectId = gEntryTable[mSelectedIndex].mObjectIdOnOtherBit;
    }
    RequestObjectAndFadeOut(objectId, gEntryTable[mSelectedIndex].mObjectArgument);
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
}
