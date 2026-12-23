#include "ov052/settings_screen.h"
#include "ov052/common.h"
#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/touch_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "ov000/course_scene.h"
#include "main/smoothed_value.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/byte_exchange.h"
#include "main/sound_requests.h"
#include "main/screen_transition_process.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "main/slot_players.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/common.h"
#include "main/main_oam_entries.h"
#include "ov000/sub_screen.h"
#include "ov052/settings_screen_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "overlay_ids.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/input_repeat.h"
#include "main/sound_ids.h"

enum {
    HANDLER_DRAW_ENTRIES_FOR_ENTER_ENTRY_INPUT_STATE,
    HANDLER_DRAW_ROWS_AND_BUTTONS,
    HANDLER_DRAW_ROWS_AND_BUTTONS_WRAPPER,
};

inline SettingsScreenFn SettingsScreen::HandlerForGroup1(s32 use) {
    return use == HANDLER_DRAW_ROWS_AND_BUTTONS_WRAPPER ? &SettingsScreen::DrawRowsAndButtonsWrapper
           : use == HANDLER_DRAW_ENTRIES_FOR_ENTER_ENTRY_INPUT_STATE
               ? &SettingsScreen::DrawEntriesForEnterEntryInputState
               : &SettingsScreen::DrawRowsAndButtons;
}
const u32 gLivesByLevel[3] = {0x3, 0x5, 0x63};
const u8 gEntryArchiveIndexByEntry[8] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x0, 0x0, 0x0};
ProcessKind gKindRecord5 = {CreateSettingsScreen, 5, 0xd};
s32 gSecondRowLevelOamIndex[3] = {0x7, 0x8, 0x9};
u8 gDecidedRoundCount;
OamSourceEntry *gManualSelectionOamEntries[2] = {gManualSelectionOamEntry0, gManualSelectionOamEntry1};
s32 gManualSelectionOamIndex[2] = {0x10, 0x11};
OamSourceEntry *gSecondRowLevelOamEntries[3] = {gSecondRowLevelOamEntry0, gSecondRowLevelOamEntry1,
                                                gSecondRowLevelOamEntry2};
OamSourceEntry *gButtonOamEntries[2] = {gButtonOamEntry0, gButtonOamEntry1};
Process *CreateSettingsScreen(void) {
    return new SettingsScreen();
}

void SettingsScreen::LoadBgAndObjCharFiles() {
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_B_UD_NCG_BIN, G2_GetBG2CharPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_B_UD_NCG_BIN, G2S_GetBG1CharPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_USA_UI_O_2P_GAME_SETTING_O_D_NCG_BIN, SUB_OBJ_VRAM_PTR);
}

void SettingsScreen::LoadPalettes() {
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_B_UD_NCL_BIN, BG_PLTT_PTR);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_O_D_NCL_BIN, OBJ_PLTT_PTR);
    MIi_CpuCopyFast(BG_PLTT_PTR, SUB_BG_PLTT_PTR, 0xe0);
    MIi_CpuCopyFast(OBJ_PLTT_PTR, SUB_OBJ_PLTT_PTR, 0x1a0);
}

void SettingsScreen::LoadBgScreenFiles() {
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_WINDOW_B_U_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_B_U_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT01_BAR_B_D_NSC_BIN, G2S_GetBG0ScrPtr());
    mSubBg1ScreenData = AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT01_B_D_NSC_BIN, 1);
    mSubBg1ScreenSize = GetFileUncompressedSize(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT01_B_D_NSC_BIN);
    MI_CpuCopy8(mSubBg1ScreenData, G2S_GetBG1ScrPtr(), mSubBg1ScreenSize);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT02_BOX_B_D_NSC_BIN,
                           SUB_BG1_SCR_U8() + 0x800);
    MI_CpuFill8(SUB_BG1_SCR_U8() + 0x1000, 0, 0x1000);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT01_DL_B_D_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_SELECT02_B_D_NSC_BIN, SUB_BG2_SCR_U8() + 0x800);
    MI_CpuFill8(SUB_BG2_SCR_U8() + 0x1000, 0, 0x1000);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_SETTING_KABE_B_D_NSC_BIN, G2S_GetBG3ScrPtr());
}

void SettingsScreen::LoadSettingFilesByState() {
    if (mState == SETTINGS_SCREEN_STATE_SLIDE_UNTIL_READY ||
        mState == SETTINGS_SCREEN_STATE_RESTORE_SUB_BG1) {
        void *firstFileData = AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_SETTING01_D_BNBL, 0);
        SetSecondLayoutSet(
            NULL, (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_SETTING01_D_BNCL, 0),
            firstFileData);
    } else {
        void *secondFileData = AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_SETTING02_D_BNBL, 0);
        SetSecondLayoutSet(
            NULL, (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_SETTING02_D_BNCL, 0),
            secondFileData);
    }
    mUnk_70 = gLayoutFiles[1]->mEntries;
}

SettingsScreen::SettingsScreen() : mUnk_6c(0) {}

SettingsScreen::~SettingsScreen() {}

s32 SettingsScreen::TryInitOnCreate() {
    ResetSlotsAndRememberedState();
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(6);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    gDispcntLayerBits = 0x1c;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1c00;
    if (IsMultiBootParentActive() != 0) {
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1e00;
    } else {
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1c00;
    }
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x300010) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x300010) | 0x10;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 4;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x104;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x600;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0xc700;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0xcb00;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0xf00;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    LoadBgAndObjCharFiles();
    LoadBgScreenFiles();
    LoadSettingFilesByState();
    mTimer = 30;
    mSlideOffset.mX = 0;
    mSlideOffset.mY = 0x100000;
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
    s32 x = mSlideOffset.mX >> 12;
    s32 y = mSlideOffset.mY >> 12;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG1OFS = (x & 0x1ff) | (y << 16 & 0x1ff0000);
    reg_G2S_DB_BG2OFS = (x & 0x1ff) | (y << 16 & 0x1ff0000);
    reg_G2S_DB_BG3OFS = 0;
    ResetAllSlots();
    ClearFlagsAndTimers();
    LoadPalettes();
    mTextPanel.LoadMessages(4);
    s32 messageEntryIndex = IsMultiBootParentActive() != 0 ? 10 : 11;
    mTextPanel.SetupMainCanvasWrapper(&messageEntryIndex);
    if (gPreviousKind == 6 || gPreviousKind == 1 || gPreviousKind == 10) {
        mSelectedRow = 0;
        gSelectedEntry = 0;
        if (gPreviousKind != 10) {
            gFirstRowLevel = 1;
            gSecondRowLevel = 1;
            gLivesLevel = 2;
            gManualSelection = 1;
        }
        gDecidedRoundCount = 0;
        gWinsBySlot[0] = 0;
        gWinsBySlot[1] = 0;
        gUsedEntryMask = 0;
        mState = 0;
    } else if (gPreviousKind == 3) {
        if (gManualSelection == 0) {
            u8 randomRange = (gGoalWinCountByLevel[gFirstRowLevel] << 1) - 1 - gDecidedRoundCount;
            u32 randomPick = (AdvanceRandomAndSetCaller() & 0x7fff) * randomRange >> 15;
            s32 entryIndex;
            s32 unusedCount = 0;
            u8 usedEntryMask = gUsedEntryMask;
            for (entryIndex = 0; entryIndex < 5; entryIndex++) {
                if ((usedEntryMask & (1 << entryIndex)) == 0) {
                    if (unusedCount == (u8) randomPick) {
                        break;
                    }
                    unusedCount++;
                }
            }
            gSelectedEntry = entryIndex;
            ConfirmSelectedEntry();
            return TRUE;
        }
        mState = SETTINGS_SCREEN_STATE_RESET_BG_SCREENS;
        LoadSettingFilesByState();
    }
    StartSubBgScrollWrites();
    StartSeqUnlessCurrent(BGM_VS_SELECT, 0);
    mLinkLevelTileIndex = 0x20;
    return TRUE;
}

s32 SettingsScreen::Release() {
    mTextPanel.ReleaseMessages();
    StopSubBgScrollWrites();
    return TRUE;
}

void SettingsScreen::NotifyEndRequested() {}

void SettingsScreen::AdvanceSlideTowardZero() {
    if (mTimer != 0) {
        return;
    }
    ApproachTargetValueByFraction(&mSlideOffset.mY, 0, 0x400, 0x28000, 0x5000);
}

s32 SettingsScreen::AdvanceOnExecute() {
    static SettingsScreenFn advanceHandlersByState[20] = {
        &SettingsScreen::AdvanceSlideInUntilReady,
        &SettingsScreen::AdvanceUntilParticipantsReady,
        &SettingsScreen::EnterRowsState,
        &SettingsScreen::AdvanceRowLevelsAndSelectedRow,
        &SettingsScreen::AdvanceHoldThenManualOrRandomEntry,
        &SettingsScreen::ResetBgScreensAndState,
        &SettingsScreen::AdvanceSelectedEntryByInput,
        &SettingsScreen::AdvanceHoldThenConfirmOrBack,
        &SettingsScreen::AdvanceUntilTransitionDone,
        &SettingsScreen::StartGameWithLives,
        &SettingsScreen::AdvanceUntilTransitionDone,
        &SettingsScreen::AdvanceSlideInToRows,
        &SettingsScreen::AdvanceSlideOutToEntries,
        &SettingsScreen::AdvanceEaseOffsetThenReset,
        &SettingsScreen::AdvanceSlideInToEntries,
        &SettingsScreen::AdvanceSlideOutToRows,
        &SettingsScreen::AdvanceEaseOffsetAndRestoreSubBg1,
        &SettingsScreen::AdvanceConfirmShiftAway,
        &SettingsScreen::AdvanceConfirmShiftBack,
        &SettingsScreen::EnterEntryInputState,
    };
    RefreshTouchState();
    if (mTimer > 0) {
        mTimer--;
    }
    (this->*advanceHandlersByState[mState])();
    return TRUE;
}

const u16 gEntryOffsetX[6] = {0x14, 0x60, 0xac, 0x38, 0x88, 0x0};
const u16 gEntryOffsetY[6] = {0x28, 0x28, 0x28, 0x70, 0x70, 0x0};
OamSourceEntry *gFirstRowLevelOamEntries[3] = {gFirstRowLevelOamEntry0, gFirstRowLevelOamEntry1,
                                               gFirstRowLevelOamEntry2};
void SettingsScreen::AdvanceSlideInUntilReady() {
    AdvanceSlideTowardZero();
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return;
    }
    if (gLinkSessionKind == 0) {
        mState = SETTINGS_SCREEN_STATE_SLIDE_IN_ROWS;
        return;
    }
    SetOwnSyncBitWrapper(1);
    mState = SETTINGS_SCREEN_STATE_WAIT_PARTICIPANTS;
}

void SettingsScreen::AdvanceUntilParticipantsReady() {
    if (DoesAllHaveSyncBitWrapper(1) != 0) {
        ClearOwnSyncBitWrapper(1);
        mState = SETTINGS_SCREEN_STATE_SLIDE_IN_ROWS;
    }
}

void SettingsScreen::AdvanceSlideInToRows() {
    AdvanceSlideTowardZero();
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
    if (mSlideOffset.mY != 0) {
        return;
    }
    mState = SETTINGS_SCREEN_STATE_ENTER_ROWS;
    if (IsMultiBootParentActive() != 0) {
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1f00;
    } else {
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1d00;
    }
}

void SettingsScreen::EnterRowsState() {
    mState = SETTINGS_SCREEN_STATE_ROW_LEVELS_SELECT;
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceRowLevelsAndSelectedRow() {
    u8 startManualSelection;
    u8 startSelectedRow;
    u8 startState;
    u8 startFirstRowLevel = gFirstRowLevel;
    DownAndPressedBits *inputRecord;
    u8 startSecondRowLevel = gSecondRowLevel;
    u8 startLivesLevel = gLivesLevel;
    u8 touchDown;
    u16 pressedBits;
    startManualSelection = gManualSelection;
    touchDown = gTouchDown[0];
    startState = mState;
    startSelectedRow = mSelectedRow;
    if ((touchDown != 0 && gTouchChanged[0] != 0) ? (1) : (0)) {
        switch (RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0])) {
            case 2:
                mSelectedRow = 0;
                if (gFirstRowLevel == 0) {
                    gFirstRowLevel = 2;
                } else {
                    gFirstRowLevel--;
                }
                break;

            case 3:
                mSelectedRow = 0;
                if (gFirstRowLevel == 2) {
                    gFirstRowLevel = 0;
                } else {
                    gFirstRowLevel++;
                }
                break;

            case 4:
                mSelectedRow = 1;
                if (gSecondRowLevel == 0) {
                    gSecondRowLevel = 2;
                } else {
                    gSecondRowLevel--;
                }
                break;

            case 5:
                mSelectedRow = 1;
                if (gSecondRowLevel == 2) {
                    gSecondRowLevel = 0;
                } else {
                    gSecondRowLevel++;
                }
                break;

            case 6:
                mSelectedRow = 2;
                if (gLivesLevel == 0) {
                    gLivesLevel = 2;
                } else {
                    gLivesLevel--;
                }
                break;

            case 7:
                mSelectedRow = 2;
                if (gLivesLevel == 2) {
                    gLivesLevel = 0;
                } else {
                    gLivesLevel++;
                }
                break;

            case 8:

            case 9:
                mSelectedRow = 3;
                gManualSelection ^= 1;
                break;

            case 1:
                mState = SETTINGS_SCREEN_STATE_CONFIRM_SHIFT_AWAY;
                mSelectedRow = 4;
                break;
        }

    } else {
        inputRecord = (&gParticipantInputBits[0]);
        pressedBits = inputRecord->mPressedBits;
        if ((pressedBits & 1) != 0) {
            if (startSelectedRow == 4) {
                mState = SETTINGS_SCREEN_STATE_CONFIRM_SHIFT_AWAY;
            } else {
                mSelectedRow++;
            }
        } else if ((pressedBits & 0x80) != 0) {
            if (startSelectedRow != 4) {
                mSelectedRow++;
            }
        } else if ((pressedBits & 0x40) != 0) {
            if (startSelectedRow != 0) {
                mSelectedRow--;
            }
        } else if ((pressedBits & 0x20) != 0) {
            switch (startSelectedRow) {
                case 0:
                    if (startFirstRowLevel == 0) {
                        gFirstRowLevel = 2;
                    } else {
                        gFirstRowLevel--;
                    }
                    break;

                case 1:
                    if (startSecondRowLevel == 0) {
                        gSecondRowLevel = 2;
                    } else {
                        gSecondRowLevel--;
                    }
                    break;

                case 2:
                    if (startLivesLevel == 0) {
                        gLivesLevel = 2;
                    } else {
                        gLivesLevel--;
                    }
                    break;

                case 3:
                    gManualSelection ^= 1;
                    break;
            }

        } else if ((pressedBits & 0x10) != 0) {
            switch (startSelectedRow) {
                case 0:
                    if (startFirstRowLevel == 2) {
                        gFirstRowLevel = 0;
                    } else {
                        gFirstRowLevel++;
                    }
                    break;

                case 1:
                    if (startSecondRowLevel == 2) {
                        gSecondRowLevel = 0;
                    } else {
                        gSecondRowLevel++;
                    }
                    break;

                case 2:
                    if (startLivesLevel == 2) {
                        gLivesLevel = 0;
                    } else {
                        gLivesLevel++;
                    }
                    break;

                case 3:
                    gManualSelection ^= 1;
                    break;
            }
        }
    }
    if (startState != mState) {
        mTimer = 3;
        MI_CpuCopy8(SUB_BG_PLTT_U8 + 0x74, SUB_BG_PLTT_U8 + 0xb4, 6);
        StartSoundId(SE_SYS_DECIDE, NULL);
    } else if (startFirstRowLevel != gFirstRowLevel || startSecondRowLevel != gSecondRowLevel ||
               startLivesLevel != gLivesLevel || startManualSelection != gManualSelection ||
               startSelectedRow != mSelectedRow) {
        StartSoundId(SE_SYS_CURSOR, NULL);
    }
    if (mSelectedRow >= 4) {
        RequestSubBgScroll(0, 0, 0x40);
    } else {
        RequestSubBgScroll(0, 0, mSelectedRow * -36);
    }
    if (startSelectedRow != mSelectedRow) {
        if (mSelectedRow == 4) {
            MI_CpuCopy8(SUB_BG_PLTT_U8 + 0x54, SUB_BG_PLTT_U8 + 0xb4, 6);
        } else if (startSelectedRow == 4) {
            MI_CpuCopy8(SUB_BG_PLTT_U8 + 0xba, SUB_BG_PLTT_U8 + 0xb4, 6);
        }
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceConfirmShiftAway() {
    s32 shiftOffset = (mTimer - 3) << 12;
    mDrawOffset.mX = shiftOffset;
    mDrawOffset.mY = shiftOffset;
    if (mTimer == 0) {
        mState = SETTINGS_SCREEN_STATE_CONFIRM_SHIFT_BACK;
        mTimer = 3;
    }
}

void SettingsScreen::AdvanceConfirmShiftBack() {
    s32 shiftOffset = -mTimer << 12;
    mDrawOffset.mX = shiftOffset;
    mDrawOffset.mY = shiftOffset;
    if (mTimer == 0) {
        mState = SETTINGS_SCREEN_STATE_MANUAL_OR_RANDOM;
        mHoldTimer = 30;
    }
}

void SettingsScreen::AdvanceHoldThenManualOrRandomEntry() {
    if (mHoldTimer == 0) {
        if (gManualSelection != 0) {
            mState = SETTINGS_SCREEN_STATE_SLIDE_OUT_ENTRIES;
        } else {
            gSelectedEntry = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            ConfirmSelectedEntry();
        }
    } else {
        mHoldTimer--;
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceSlideOutToEntries() {
    if (ApproachTargetValueByFraction(&mSlideOffset.mY, -0xa000, 0x300, 0x28000, 0x3000) == 0) {
        mState = SETTINGS_SCREEN_STATE_EASE_THEN_RESET;
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceEaseOffsetThenReset() {
    if (ApproachTargetValueByFraction(&mSlideOffset.mY, 0x100000, 0x300, 0x28000, 0x3000) == 0) {
        MI_CpuCopy8(SUB_BG_PLTT_U8 + 0xba, SUB_BG_PLTT_U8 + 0xb4, 6);
        mState = SETTINGS_SCREEN_STATE_RESET_BG_SCREENS;
        LoadSettingFilesByState();
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::ResetBgScreensAndState() {
    LoadBgScreenFiles();
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1c00;
    s32 subBg1ScreenSize = mSubBg1ScreenSize;
    void *subBg1ScreenPtr = G2S_GetBG1ScrPtr();
    MI_CpuFill8(subBg1ScreenPtr, 0, subBg1ScreenSize);
    mSlideOffset.mX = 0x100000;
    WriteSubBg2Tiles();
    mState = SETTINGS_SCREEN_STATE_SLIDE_IN_ENTRIES;
    mBackSelected = 0;
    s32 messageEntryIndex = IsMultiBootParentActive() != 0 ? 12 : 13;
    mTextPanel.SetupMainCanvasWrapper(&messageEntryIndex);
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceSlideInToEntries() {
    AdvanceSlideTowardZero();
    if (mSlideOffset.mY != 0) {
        mDrawOffset.mX = mSlideOffset.mX;
        mDrawOffset.mY = mSlideOffset.mY;
    } else {
        RefreshDrawOffsetFromEntry();
        mState = SETTINGS_SCREEN_STATE_ENTER_ENTRY_INPUT;
    }
}

void SettingsScreen::EnterEntryInputState() {
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1e00;
    mState = SETTINGS_SCREEN_STATE_ENTRY_BY_INPUT;
    RefreshDrawOffsetFromEntry();
}

void SettingsScreen::AdvanceSelectedEntryByInput() {
    u8 startState;
    u8 startSelectedEntry = gSelectedEntry;
    u16 pressedBits;
    startState = mState;
    s32 touchedRectIndex;
    if (gTouchDown[0] != 0 && gTouchChanged[0] != 0 ? 1 : 0) {
        touchedRectIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
        switch (touchedRectIndex) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
                gSelectedEntry = touchedRectIndex;
                mState = SETTINGS_SCREEN_STATE_CONFIRM_OR_BACK;
                CopySubBgPaletteColors();
                break;
            case 5:
                if (gDecidedRoundCount == 0) {
                    mBackSelected = 1;
                    mState = SETTINGS_SCREEN_STATE_CONFIRM_OR_BACK;
                }
                break;
        }
    } else {
        pressedBits = gParticipantInputBits[0].mPressedBits;
        if ((pressedBits & 2) != 0) {
            if (gDecidedRoundCount == 0) {
                mBackSelected = 1;
                mState = SETTINGS_SCREEN_STATE_CONFIRM_OR_BACK;
            }
        } else if ((pressedBits & 1) != 0) {
            mState = SETTINGS_SCREEN_STATE_CONFIRM_OR_BACK;
            CopySubBgPaletteColors();
        } else {
            switch (startSelectedEntry) {
                case 0:
                    if ((pressedBits & 0x10) != 0) {
                        gSelectedEntry = 1;
                    } else if ((pressedBits & 0x80) != 0) {
                        gSelectedEntry = 3;
                    }
                    break;
                case 1:
                    if ((pressedBits & 0x20) != 0) {
                        gSelectedEntry = 0;
                    } else if ((pressedBits & 0x10) != 0) {
                        gSelectedEntry = 2;
                    } else if ((pressedBits & 0x80) != 0) {
                        gSelectedEntry = 4;
                    }
                    break;
                case 2:
                    if ((pressedBits & 0x20) != 0) {
                        gSelectedEntry = 1;
                    } else if ((pressedBits & 0x80) != 0) {
                        gSelectedEntry = 4;
                    }
                    break;
                case 3:
                    if ((pressedBits & 0x10) != 0) {
                        gSelectedEntry = 4;
                    } else if ((pressedBits & 0x40) != 0) {
                        gSelectedEntry = 0;
                    }
                    break;
                case 4:
                    if ((pressedBits & 0x20) != 0) {
                        gSelectedEntry = 3;
                    } else if ((pressedBits & 0x40) != 0) {
                        gSelectedEntry = 1;
                    }
                    break;
            }
        }
    }
    RefreshDrawOffsetFromEntry();
    if (startState != mState) {
        mHoldTimer = 30;
        if (mBackSelected != 0) {
            StartSoundId(SE_SYS_BACK, NULL);
        } else {
            StartSoundId(SE_SYS_DECIDE, NULL);
        }
    } else if (startSelectedEntry != gSelectedEntry) {
        StartSoundId(SE_SYS_CURSOR, NULL);
    }
}

void SettingsScreen::AdvanceHoldThenConfirmOrBack() {
    if (mHoldTimer == 0) {
        if (mBackSelected != 0) {
            reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1c00;
            mSelectedRow = 0;
            gSelectedEntry = 0;
            mState = SETTINGS_SCREEN_STATE_SLIDE_OUT_ROWS;
            s32 messageEntryIndex = IsMultiBootParentActive() != 0 ? 10 : 11;
            mTextPanel.SetupMainCanvasWrapper(&messageEntryIndex);
        } else {
            ConfirmSelectedEntry();
        }
    } else {
        mHoldTimer--;
    }
}

void SettingsScreen::AdvanceUntilTransitionDone() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingOut() == 0) {
        return;
    }
    if (mState == SETTINGS_SCREEN_STATE_WAIT_TRANSITION) {
        mState = SETTINGS_SCREEN_STATE_START_GAME;
    } else {
        mState = SETTINGS_SCREEN_STATE_SLIDE_UNTIL_READY;
    }
}

void SettingsScreen::StartGameWithLives() {
    SetLivesRemaining(0, gLivesByLevel[gLivesLevel]);
    SetLivesRemaining(1, gLivesByLevel[gLivesLevel]);
    s32 linkSessionKind = gLinkSessionKind;
    u8 selectedEntryValue = GetEntryArchiveIndex();
    SetupCourseAndRequestObject(0xf, (u8) linkSessionKind, 9, selectedEntryValue, 0, gOwnParticipantIndex, 3,
                                gParticipantCharacterIndices[0], gParticipantCharacterIndices[1], 0, 0xff, 1, 1, 0xff,
                                0, 0, -1);
    gScreenTransitionHolder.mScreenTransition.EnableMainScreenBothSlots();
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    gUnreadClearedBySlotReset = 0;
    StopSeqAndClearRequest(0x1e);
}

void SettingsScreen::AdvanceSlideOutToRows() {
    if (ApproachTargetValueByFraction(&mSlideOffset.mY, -0xa000, 0x400, 0x28000, 0x1000) == 0) {
        mState = SETTINGS_SCREEN_STATE_RESTORE_SUB_BG1;
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

void SettingsScreen::AdvanceEaseOffsetAndRestoreSubBg1() {
    if (ApproachTargetValueByFraction(&mSlideOffset.mY, 0x100000, 0x300, 0x28000, 0x3000) == 0) {
        LoadSettingFilesByState();
        mSlideOffset.mX = 0;
        MI_CpuCopy8(mSubBg1ScreenData, G2S_GetBG1ScrPtr(), mSubBg1ScreenSize);
        if (IsMultiBootParentActive() != 0) {
            reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1e00;
        } else {
            reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1c00;
        }
        mState = SETTINGS_SCREEN_STATE_SLIDE_IN_ROWS;
    }
    mDrawOffset.mX = mSlideOffset.mX;
    mDrawOffset.mY = mSlideOffset.mY;
}

s32 SettingsScreen::DrawObject() {
    static SettingsScreenFn drawHandlersByState[20] = {
        &SettingsScreen::DrawRowsForSlideInUntilReady,
        &SettingsScreen::DrawRowsForUntilParticipantsReady,
        &SettingsScreen::DrawRowsForEnterRowsState,
        HandlerForGroup1(HANDLER_DRAW_ROWS_AND_BUTTONS),
        HandlerForGroup1(HANDLER_DRAW_ROWS_AND_BUTTONS_WRAPPER),
        &SettingsScreen::DrawEntriesForResetBgScreens,
        &SettingsScreen::DrawEntriesAndBackButton,
        &SettingsScreen::DrawEntriesForHoldThenConfirmOrBack,
        &SettingsScreen::DrawByManualForUntilTransitionDone,
        &SettingsScreen::DrawByManualSelection,
        &SettingsScreen::DrawByManualForUntilTransitionDone,
        &SettingsScreen::DrawRowsForSlideInToRows,
        &SettingsScreen::DrawRowsForSlideOutToEntries,
        &SettingsScreen::DrawRowsForEaseOffsetThenReset,
        &SettingsScreen::DrawEntriesForSlideInToEntries,
        &SettingsScreen::DrawEntriesForSlideOutToRows,
        &SettingsScreen::DrawEntriesAndBackButtonWrapper,
        &SettingsScreen::DrawRowsForConfirmShiftAway,
        &SettingsScreen::DrawRowsForConfirmShiftBack,
        HandlerForGroup1(HANDLER_DRAW_ENTRIES_FOR_ENTER_ENTRY_INPUT_STATE),
    };
    (this->*drawHandlersByState[mState])();
    return TRUE;
}

OamSourceEntry *gDecidedRoundCountOamEntries[5] = {gDecidedRoundCountOamEntry0, gDecidedRoundCountOamEntry1,
                                                   gDecidedRoundCountOamEntry2, gDecidedRoundCountOamEntry3,
                                                   gDecidedRoundCountOamEntry4};
const u8 gGoalWinCountByLevel[4] = {0x1, 0x2, 0x3, 0x0};
u8 gManualSelection;
s32 gButtonAnchorIndices[8] = {0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19};
s32 gOwnTableAnchorIndices[2] = {10, 11};
OamSourceEntry *gOwnTableOamEntries[2] = {gOwnTableOamEntry0, gOwnTableOamEntry1};
u8 gSelectedEntry;
ReservedByte gSettingsReservedByte;
s32 gLivesLevelOamIndex[3] = {0xc, 0xd, 0xe};
OamSourceEntry *gEntryOamEntries[5] = {gEntryOamEntry0, gEntryOamEntry1, gEntryOamEntry2, gEntryOamEntry3,
                                       gEntryOamEntry4};
u8 gWinsBySlot[2];
u8 gSecondRowLevel;
u8 gLivesLevel;
u8 gUsedEntryMask;
u8 gFirstRowLevel;
const u8 gGoalCountByLevel[4] = {0x3, 0x5, 0xa, 0x0};
OamSourceEntry *gLivesLevelOamEntries[3] = {gLivesLevelOamEntry0, gLivesLevelOamEntry1, gLivesLevelOamEntry2};
void SettingsScreen::DrawRowsForSlideInUntilReady() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsForUntilParticipantsReady() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsForSlideInToRows() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsForEnterRowsState() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsAndButtons() {
    s32 z = -(mSlideOffset.mY >> 12);
    s32 x = -(mDrawOffset.mX >> 12);
    s32 y = -(mDrawOffset.mY >> 12);
    mTextPanel.Draw();
    u8 selectionValue;
    if (mSelectedRow == 0) {
        selectionValue = 0;
    } else {
        selectionValue = 2;
    }
    AddSubOamEntriesAtEntryPos(2, gFirstRowOamEntries, 0, selectionValue, 0, 0, 0, NULL, 0, 0, z);
    AddSubOamEntriesAtEntryPos(3, gFirstRowLevelOamEntries[gFirstRowLevel], 0, selectionValue, 0, 0, 0, NULL, 0, 0, z);
    if (mSelectedRow == 1) {
        selectionValue = 0;
    } else {
        selectionValue = 2;
    }
    AddSubOamEntriesAtEntryPos(6, gSecondRowOamEntries, 0, selectionValue, 0, 0, 0, NULL, 0, 0, z);
    AddSubOamEntriesAtEntryPos(gSecondRowLevelOamIndex[gSecondRowLevel], gSecondRowLevelOamEntries[gSecondRowLevel], 0,
                               selectionValue, 0, 0, 0, NULL, 0, 0, z);
    if (mSelectedRow == 2) {
        selectionValue = 0;
    } else {
        selectionValue = 2;
    }
    s32 tableIndex = gParticipantCharacterIndices[gOwnParticipantIndex];
    AddSubOamEntriesAtEntryPos(gOwnTableAnchorIndices[tableIndex], gOwnTableOamEntries[tableIndex], 0, selectionValue,
                               0, 0, 0, NULL, 0, 0, z);
    AddSubOamEntriesAtEntryPos(gLivesLevelOamIndex[gLivesLevel], gLivesLevelOamEntries[gLivesLevel], 0, selectionValue,
                               0, 0, 0, NULL, 0, 0, z);
    if (mSelectedRow == 3) {
        selectionValue = 0;
    } else {
        selectionValue = 2;
    }
    AddSubOamEntriesAtEntryPos(0xf, gManualSelectionRowOamEntries, 0, selectionValue, 0, 0, 0, NULL, 0, 0, z);
    AddSubOamEntriesAtEntryPos(gManualSelectionOamIndex[gManualSelection], gManualSelectionOamEntries[gManualSelection],
                               0, selectionValue, 0, 0, 0, NULL, 0, 0, z);
    if (IsMultiBootParentActive() == 1) {
        s32 touchedRectIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
        u8 firstZeroValue = 0;
        u8 secondZeroValue = 0;
        u8 thirdZeroValue = 0;
        u8 fourthZeroValue = 0;
        s32 i;
        for (i = 0; i < 8; i++) {
            u8 buttonValue;
            if (i == touchedRectIndex - 2 ||
                ((i >> 1) == mSelectedRow &&
                 (((i & 1) == 0 &&
                   (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_LEFT) != 0) ||
                  ((i & 1) == 1 &&
                   (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_RIGHT) != 0)))) {
                buttonValue = 1;
            } else {
                buttonValue = 2;
                switch (i) {
                    case 0:
                    case 1:
                        if (mSelectedRow == 0) {
                            buttonValue = firstZeroValue;
                        }
                        break;
                    case 2:
                    case 3:
                        if (mSelectedRow == 1) {
                            buttonValue = secondZeroValue;
                        }
                        break;
                    case 4:
                    case 5:
                        if (mSelectedRow == 2) {
                            buttonValue = thirdZeroValue;
                        }
                        break;
                    case 6:
                    case 7:
                        if (mSelectedRow == 3) {
                            buttonValue = fourthZeroValue;
                        }
                        break;
                }
            }
            AddSubOamEntriesAtEntryPos(gButtonAnchorIndices[i], gButtonOamEntries[i & 1], 0, buttonValue, 0, 0, 0, NULL,
                                       0, 0, z);
        }
        u8 lastRowValue;
        if (mSelectedRow == 4) {
            if (mState == SETTINGS_SCREEN_STATE_MANUAL_OR_RANDOM ||
                mState == SETTINGS_SCREEN_STATE_CONFIRM_SHIFT_BACK ||
                mState == SETTINGS_SCREEN_STATE_CONFIRM_SHIFT_AWAY || (u8) (mState + 0xf4) <= 1) {
                lastRowValue = 1;
            } else {
                lastRowValue = 0;
            }
        } else {
            lastRowValue = 2;
        }
        AddSubOamEntriesAtEntryPos(1, gLastRowOamEntries, 0, lastRowValue, 0, 0, 0, NULL, 0, x, y);
    }
    RequestSubBgScroll(1, -x, -y);
    RequestSubBgScroll(2, mSlideOffset.mX >> 12, -z);
}

void SettingsScreen::DrawRowsForConfirmShiftAway() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsForConfirmShiftBack() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawEntriesForEnterEntryInputState() {
    DrawEntriesAndBackButton();
}

void SettingsScreen::DrawRowsForSlideOutToEntries() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsForEaseOffsetThenReset() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawRowsAndButtonsWrapper() {
    DrawRowsAndButtons();
}

void SettingsScreen::DrawEntriesForResetBgScreens() {
    DrawEntriesAndBackButton();
}

void SettingsScreen::DrawEntriesForSlideInToEntries() {
    DrawEntriesAndBackButton();
}

void SettingsScreen::DrawEntriesAndBackButton() {
    s32 verticalOffset = -(mSlideOffset.mY >> 12);
    mTextPanel.Draw();
    AddSubOamEntriesAtEntryPos(1, gDecidedRoundCountOamEntries[gDecidedRoundCount], 0, 0, 0, 0, 0, NULL, 0, 0,
                               verticalOffset);
    AddSubOamEntriesAtEntryPos(0, gEntriesFixedOamEntries, 0, 0, 0, 0, 0, NULL, 0, 0, verticalOffset);
    s32 i;
    for (i = 0; i < 5; i++) {
        u8 isHighlighted;
        if (i == gSelectedEntry && mState >= 7 && mState <= 10 && mBackSelected == 0) {
            isHighlighted = 1;
        } else {
            isHighlighted = 0;
        }
        AddSubOamEntriesAtEntryPos(i + 6, gEntryOamEntries[i], 0, isHighlighted, 0, 0, 0, NULL, 0, 0, verticalOffset);
    }
    if (IsMultiBootParentActive() == 1 && gDecidedRoundCount == 0) {
        u8 isBackHighlighted;
        if (mBackSelected == 1) {
            isBackHighlighted = 1;
        } else {
            isBackHighlighted = 0;
        }
        AddSubOamEntriesAtEntryPos(0xb, gBackButtonOamEntries, 0, isBackHighlighted, 0, 0, 0, NULL, 0, 0,
                                   -verticalOffset);
    }
    RequestSubBgScroll(1, mDrawOffset.mX >> 12, mDrawOffset.mY >> 12);
    RequestSubBgScroll(2, mSlideOffset.mX >> 12, -verticalOffset);
}

void SettingsScreen::DrawEntriesForHoldThenConfirmOrBack() {
    DrawEntriesAndBackButton();
}

void SettingsScreen::DrawByManualForUntilTransitionDone() {
    if (gManualSelection == 0) {
        DrawRowsAndButtons();
    } else {
        DrawEntriesAndBackButton();
    }
}

void SettingsScreen::DrawByManualSelection() {
    if (gManualSelection == 0) {
        DrawRowsAndButtons();
    } else {
        DrawEntriesAndBackButton();
    }
}

void SettingsScreen::DrawEntriesForSlideOutToRows() {
    DrawEntriesAndBackButton();
}

void SettingsScreen::DrawEntriesAndBackButtonWrapper() {
    DrawEntriesAndBackButton();
}

u8 GetGoalCount(void) {
    return gGoalCountByLevel[gSecondRowLevel];
}

u8 GetEntryArchiveIndex(void) {
    return gEntryArchiveIndexByEntry[gSelectedEntry];
}

u8 GetGoalWinCount(void) {
    return gGoalWinCountByLevel[gFirstRowLevel];
}

void SettingsScreen::ConfirmSelectedEntry() {
    gUsedEntryMask = gUsedEntryMask | (1 << gSelectedEntry);
    mState = SETTINGS_SCREEN_STATE_WAIT_TRANSITION;
    gScreenTransitionHolder.mScreenTransition.RequestFadeInBothSlots();
}

void SettingsScreen::RefreshDrawOffsetFromEntry() {
    mDrawOffset.mX = mSlideOffset.mX + ((u32) - (gEntryOffsetX[gSelectedEntry] << 12));
    mDrawOffset.mY = mSlideOffset.mY + (s32) - (gEntryOffsetY[gSelectedEntry] << 12);
}

void SettingsScreen::WriteSubBg2Tiles() {
    s32 leftWinCount;
    s32 rightWinCount;
    if (gParticipantCharacterIndices[0] == 0) {
        leftWinCount = gWinsBySlot[0];
        rightWinCount = gWinsBySlot[1];
    } else {
        leftWinCount = gWinsBySlot[1];
        rightWinCount = gWinsBySlot[0];
    }
    u16 *tileCursor = SUB_BG2_SCR_U16() + 0x420;
    s32 i;
    s32 j;
    s32 k;
    for (i = 0; i < leftWinCount; i++) {
        for (j = 0; j < 3; j++) {
            s32 rowTileBase = 0x60a6 + j * 32;
            for (k = 0; k < 3; k++) {
                (&tileCursor[j * 32])[k] = k + rowTileBase;
            }
        }
        tileCursor += 3;
    }
    s32 blockIndex = gGoalWinCountByLevel[gFirstRowLevel];
    tileCursor = SUB_BG2_SCR_U16() + 0x420 + blockIndex * 3;
    for (; blockIndex < 3; blockIndex++) {
        for (j = 0; j < 3; j++) {
            u16 *tileRow = tileCursor + j * 32;
            s32 rowTileBase = 0x60a0 + j * 32;
            for (k = 0; k < 3; k++) {
                (&tileCursor[j * 32])[k] = k + rowTileBase;
            }
        }
        tileCursor += 3;
    }
    tileCursor = SUB_BG2_SCR_U16() + 0x43d;
    for (i = 0; i < rightWinCount; i++) {
        for (j = 0; j < 3; j++) {
            u16 *tileRow = tileCursor + j * 32;
            s32 rowTileBase = 0x60a9 + j * 32;
            for (k = 0; k < 3; k++) {
                (&tileCursor[j * 32])[k] = k + rowTileBase;
            }
        }
        tileCursor -= 3;
    }
    blockIndex = gGoalWinCountByLevel[gFirstRowLevel];
    tileCursor = SUB_BG2_SCR_U16() + 0x43d - blockIndex * 3;
    for (; blockIndex < 3; blockIndex++) {
        for (j = 0; j < 3; j++) {
            u16 *tileRow = tileCursor + j * 32;
            s32 rowTileBase = 0x60a0 + j * 32;
            for (k = 0; k < 3; k++) {
                (&tileCursor[j * 32])[k] = k + rowTileBase;
            }
        }
        tileCursor -= 3;
    }
}

void SettingsScreen::CopySubBgPaletteColors() {
    MIi_CpuCopyFast(SUB_BG_PLTT_U8 + 0x60, SUB_BG_PLTT_U8 + 0x40, 0x20);
}

void InitMainScreenLoadOverlaysAndFiles(void) {
    gSceneStateFlags = 0;
    InitMainScreenVram();
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV022_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV032_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV042_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV020_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV053_ID);
    TryLoadArchiveSlotNegativeAlignment(9, NULL);
    CreateArchiveHeap();
    TryLoadArchiveSlotNegativeAlignment(0, GetArchiveHeap());
    TryLoadArchiveSlotNegativeAlignment(7, GetArchiveHeap());
    s32 i;
    s32 j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            AcquireHeapFileInActiveSlots(gExtendedPaletteFileIds[i][j], 1);
        }
    }
    if (gParticipantCharacterIndices[gOwnParticipantIndex] == 0) {
        LoadFileTableByIndex(0xe);
    } else {
        LoadFileTableByIndex(0xf);
    }
    SetSlotCount(2);
    SetSlotMask(3);
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0xe00;
    LoadFileTableToObjVramOnce(0);
    LoadFileTableToObjVramOnce(8);
    LoadFileTableToObjVramOnce(9);
    LoadFileTableToObjVramOnce(0x10);
    LoadFileTableToObjVramOnce(0xb);
    RunCallbacksAndSavePaletteState();
    gSavedObjVramLoadOffset = gObjVramLoadOffset;
    gTileMapView->LoadFilesAndUploadBgPalettes();
    SetEmitterResourceFile((LoadedFile *) LoadFileToHeapAndStoreCache(FILE_PARTICLE_SPL_MAIN_VS_SPA));
    gAcquiredLayoutFile = (LayoutFile *) AcquireHeapFileInActiveSlots(0xc00e0797, 0);
    gMessageFile = AcquireHeapFileInActiveSlots(GetMessageFileId(4), 0);
}
