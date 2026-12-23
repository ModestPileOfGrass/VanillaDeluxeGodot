#include "ov130/window_fade.h"
#include "ov130/entry_code_menu.h"
#include "types.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/display_and_geometry_init.h"
#include "main/file_loading.h"
#include "main/second_startup_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "interrupt_control.h"
#include "dma_copy_fill_wait_5.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "ov130/quaternion.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "main/minigames_text_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/save_blocks.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/screen_transition_process.h"
#include "main/text_reader_and_canvas.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_4.h"
#include "fixed_vector_math_2.h"
#include "power_management_commands.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/connection_callback_queue.h"
#include "ov130/common.h"
#include "ov130/popup_menu.h"
#include "main/oam_source_entry_tables.h"
#include "ov130/entry_cell_tables.h"

u8 gPopupMenuButtonCenterRows[2] = {0x78, 0xa4};
u16 gConfirmButtonOwnImageIndexTable[2] = {0xcb, 0xcd};
u8 gLevelButtonInitPosY[4] = {0x60, 0x60, 0x60, 0xac};
u16 gConfirmButtonOtherImageIndexTable[2] = {0xcf, 0xd1};
u8 gLevelButtonInitPosX[4] = {0x80, 0x20, 0xe0, 0x80};
u16 gMenuButtonOwnImageIndexTable[4] = {0x6c, 0x6e, 0x70, 0xd7};
u16 gMenuButtonOtherImageIndexTable[4] = {0xb9, 0xbb, 0xbd, 0xd7};
u8 gLevelButtonHalfSizes[6][2] = {{0x50, 0x10}, {0x50, 0x10}, {0x50, 0x10}, {0x08, 0x0c}, {0x08, 0x0c}, {0x20, 0x10}};
u16 gLevelButtonImageIndexTable[6] = {0x76, 0x72, 0x74, 0x48, 0x4a, 0x78};

PopupMenu::PopupMenu() {
    mState = 0;
    mTransitionState = 0;
    mSlotIndex = gOwnParticipantIndex;
    mActiveCount = 0;
    for (s32 i = 0; i < 4; i++) {
        mActiveWidgets[i] = NULL;
    }
    mLevelButtons[0].InitLevelButton(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel & 0xff, gLevelButtonInitPosX[0],
                                     gLevelButtonInitPosY[0]);
    mLevelButtons[1].InitLevelButton(3, gLevelButtonInitPosX[1], gLevelButtonInitPosY[1]);
    mLevelButtons[2].InitLevelButton(4, gLevelButtonInitPosX[2], gLevelButtonInitPosY[2]);
    mLevelButtons[3].InitLevelButton(5, gLevelButtonInitPosX[3], gLevelButtonInitPosY[3]);
}

PopupMenu::~PopupMenu() {}

void PopupMenu::InitButtonsForSlot(s32 slotIndex) {
    mSlotIndex = slotIndex;
    if (GetMenuLevel() == 2) {
        mMenuButtons[0].InitMenuButton(0, 0, 0, slotIndex);
        mMenuButtons[1].InitMenuButton(1, 1, 3, slotIndex);
        mMenuButtons[2].InitMenuButton(2, 2, 2, slotIndex);
    } else {
        mMenuButtons[0].InitMenuButton(0, 0, 0, slotIndex);
        mMenuButtons[1].InitMenuButton(1, 2, 2, slotIndex);
        mMenuButtons[2].InitMenuButton(2, 3, 7, slotIndex);
    }
    mConfirmButtons[0].InitConfirmButton(0, slotIndex);
    mConfirmButtons[1].InitConfirmButton(1, slotIndex);
}

u8 PopupMenu::UpdateMenu() {
    s32 i;
    for (i = 0; i < mActiveCount; i++) {
        mActiveWidgets[i]->UpdateItem();
    }

    if (mState != 0) {
        if (mTransitionState == 0) {
            switch (mState) {
                case POPUP_MENU_STATE_MENU_BUTTONS:
                    AdvanceMenuButtons();
                    break;

                case POPUP_MENU_STATE_OUTPUT_LEVEL_BUTTONS:
                    AdvanceOutputLevelButtons();
                    if (mLevelButtons[3].TryTakeLevelPress() != 0) {
                        if (ConnectionMB_IsMultiBootChild() == 0 &&
                            TryWriteMarkedSlotIndexBlock(&gSaveCache.mSlotIndexBlock) == 0) {
                            ShowTextScreenAndRestoreLcd(164, 4, 1);
                        }
                        StartStateTimer(0, 20);
                        StartSound(NCS_SE_SYS_OPTION_DECIDE);
                    }
                    break;

                case POPUP_MENU_STATE_CONFIRM_END_WIRELESS:
                    AdvanceConfirmEndWirelessOrMenu();
                    break;

                case POPUP_MENU_STATE_OK_THEN_POWER_OFF:
                    AdvanceOkButtonThenPowerOff();
                    break;

                case POPUP_MENU_STATE_CONFIRM_RESET_TABLE:
                    AdvanceConfirmPrintMessageOrMenu();
                    break;

                case POPUP_MENU_STATE_CONFIRM_POWER_OFF:
                    AdvanceConfirmPowerOff();
                    break;

                case POPUP_MENU_STATE_CHOICE_BUTTONS:
                    AdvanceChoiceButtons();
                    break;
            }

        } else if (mTransitionState == 1) {
            if (DecrementHalfwordUnlessZero(&mTimer) == 0) {
                u8 connectionState = gConnectionState;
                BOOL needsSyncWait = FALSE;
                BOOL isConnectionActive = FALSE;
                if (connectionState != 0) {
                    if (connectionState != CONNECTION_STATE_SHUT_DOWN) {
                        isConnectionActive = TRUE;
                    } else {
                        isConnectionActive = FALSE;
                    }
                }
                if (isConnectionActive != 0) {
                    if (connectionState != 8) {
                        needsSyncWait = TRUE;
                    }
                }
                if (needsSyncWait != 0) {
                    SetOwnSyncBitWrapper(0);
                    mTransitionState = 2;
                    if (mState == POPUP_MENU_STATE_OUTPUT_LEVEL_BUTTONS) {
                        PrintMainScreenMessage(155);
                    }
                } else {
                    EnterMenuState(mNextState);
                }
            }
        } else {
            if (DoesAllHaveSyncBitWrapper(0) != 0) {
                ClearOwnSyncBitWrapper(0);
                EnterMenuState(mNextState);
            }
        }
    }
    return mState;
}

void PopupMenu::AdvanceMenuButtons() {
    s32 buttonIndex;
    MenuButton *buttonPtr = &mMenuButtons[0];
    for (buttonIndex = 0; buttonIndex < 3; buttonIndex++, buttonPtr++) {
        if (buttonPtr->TryTakeMenuPress(mSlotIndex) != 0) {
            break;
        }
    }
    if (buttonIndex < 3) {
        StartStateTimer(mMenuButtons[buttonIndex].mNextState, 20);
    } else if (GetStartPressedBit(mSlotIndex) != 0) {
        StartStateTimer(0, 20);
        StartSound(NCS_SE_SYS_PAUSE_OPTION);
    }
}

void PopupMenu::AdvanceOutputLevelButtons() {
    if (mLevelButtons[0].mFlipTimer != 0) {
        return;
    }
    if (mLevelButtons[1].mFlipTimer != 0) {
        return;
    }
    if (mLevelButtons[2].mFlipTimer != 0) {
        return;
    }
    u8 outputLevel = gSaveCache.mSlotIndexBlock.mCaptureOutputLevel;
    if (mLevelButtons[0].TryTakeLevelPress() != 0 || mLevelButtons[2].TryTakeLevelPress() != 0) {
        if (outputLevel == 2) {
            outputLevel = 0;
        } else {
            outputLevel = outputLevel + 1;
        }
    } else if (mLevelButtons[1].TryTakeLevelPress() != 0) {
        if (outputLevel == 0) {
            outputLevel = 2;
        } else {
            outputLevel = outputLevel - 1;
        }
    }
    if (outputLevel == gSaveCache.mSlotIndexBlock.mCaptureOutputLevel) {
        return;
    }
    SetCaptureOutputFromLevel(outputLevel);
    mLevelButtons[0].SetImageFromTable(outputLevel);
    StartSound(NCS_SE_SYS_OPTION_SOUNDMODE);
}

void PopupMenu::AdvanceConfirmEndWirelessOrMenu() {
    if (mConfirmButtons[0].TryTakeConfirmPress(mSlotIndex) != 0) {
        StartStateTimer(POPUP_MENU_STATE_RESET_AND_REQUEST_TITLE, 20);
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
        StopMusic(16);
    } else if (mConfirmButtons[1].TryTakeConfirmPress(mSlotIndex) != 0) {
        StartStateTimer(POPUP_MENU_STATE_MENU_BUTTONS, 20);
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
}

void PopupMenu::AdvanceOkButtonThenPowerOff() {
    if (mConfirmButtons[0].TryTakeConfirmPress(-1) != 0) {
        StartStateTimer(POPUP_MENU_STATE_FORCE_POWER_OFF, 120);
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
        StopMusic(30);
    }
}

void PopupMenu::AdvanceConfirmPrintMessageOrMenu() {
    if (mConfirmButtons[0].TryTakeConfirmPress(-1) != 0) {
        PrintSubScreenMessage(160);
        StartStateTimer(POPUP_MENU_STATE_AFTER_CONFIRM, 120);
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
        gSleepFlags |= 16;
        gEndFadeRequestBlocked = 1;
    } else if (mConfirmButtons[1].TryTakeConfirmPress(-1) != 0) {
        StartStateTimer(POPUP_MENU_STATE_MENU_BUTTONS, 20);
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
}

void PopupMenu::AdvanceConfirmPowerOff() {
    if (mConfirmButtons[0].TryTakeConfirmPress(-1) != 0) {
        StartStateTimer(POPUP_MENU_STATE_AFTER_CONFIRM, 20);
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
    } else if (mConfirmButtons[1].TryTakeConfirmPress(-1) != 0) {
        StartStateTimer(0, 20);
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
}

void PopupMenu::AdvanceChoiceButtons() {
    s32 buttonIndex;
    for (buttonIndex = 0; buttonIndex < mActiveCount; buttonIndex++) {
        if (mConfirmButtons[buttonIndex].TryTakeConfirmPress(mSlotIndex) != 0) {
            mPressedButtonIndex = buttonIndex;
            StartSoundForPressedButton(buttonIndex);
            StartStateTimer(0, 20);
            return;
        }
    }
}

u8 PopupMenu::DrawMenu() {
    s32 i;
    for (i = 0; i < mActiveCount; i++) {
        mActiveWidgets[i]->DrawItem();
    }
    if (mState == POPUP_MENU_STATE_OUTPUT_LEVEL_BUTTONS) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[61], 128, 28);
        AddOamEntriesToSecondList(gOamSourceEntryTable[62], 40, 56);
    }
    return mState;
}

void PopupMenu::Open(s32 menuState) {
    SaveScreenState();
    EnterMenuState(menuState);
    if (menuState == 1) {
        StartSound(NCS_SE_SYS_PAUSE_OPTION);
    } else if (menuState == 8) {
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
}

void PopupMenu::SaveScreenState() {}

void PopupMenu::CloseWhenRestored() {
    if (mState != 0) {
        if (TryRestoreScreenState(mState) != 0) {
            mActiveCount = 0;
            mTransitionState = 0;
            mState = 0;
        }
    }
}

BOOL PopupMenu::TryRestoreScreenState(s32 menuState) {
    return TRUE;
}

void PopupMenu::StartStateTimer(s32 nextState, s32 timerFrames) {
    mNextState = nextState;
    mTransitionState = 1;
    mTimer = timerFrames;
}

void PopupMenu::EnterMenuState(s32 menuState) {
    switch (menuState) {
        case 0:
            CloseWhenRestored();
            break;
        case POPUP_MENU_STATE_FORCE_POWER_OFF:
            PM_ForceToPowerOff();
            break;
        case POPUP_MENU_STATE_AFTER_CONFIRM: {
            u8 previousState = mState;
            if (previousState == POPUP_MENU_STATE_CONFIRM_RESET_TABLE) {
                PrintSubScreenMessage(159);
                if (TryResetAndWriteMarkedValueTable() == 0) {
                    ShowTextScreenAndRestoreLcd(167, 0, 1);
                }
                PackRecordDefaultValues();
                StartStateTimer(0, 60);
                gSleepFlags &= ~16;
                gEndFadeRequestBlocked = 0;
            } else if (previousState == POPUP_MENU_STATE_CONFIRM_POWER_OFF) {
                PrintSubScreenMessage(157);
                StartStateTimer(POPUP_MENU_STATE_FORCE_POWER_OFF, 120);
                StopMusic(30);
            }
            mState = POPUP_MENU_STATE_AFTER_CONFIRM;
            return;
        }
        case POPUP_MENU_STATE_RESET_AND_REQUEST_TITLE:
            if (TryEndWirelessResetAndRequestTitle() != 0) {
                break;
            }
            menuState = POPUP_MENU_STATE_OK_THEN_POWER_OFF;
        default:
            HideMainScreenMessage();
            HideSubScreenMessage();
            SetupStateWidgets(menuState);
            break;
    }
    mTransitionState = 0;
    mState = menuState;
}

void PopupMenu::SetupStateWidgets(s32 menuState) {
    s32 i;
    s32 j;
    s32 k;
    switch (menuState) {
        case POPUP_MENU_STATE_MENU_BUTTONS:
            for (i = 0; i < 3; i++) {
                mMenuButtons[i].mIsAlternateImage = 0;
                mMenuButtons[i].StartSlideIn(i);
                mActiveWidgets[i] = &mMenuButtons[i];
            }
            mActiveCount = 3;
            return;
        case POPUP_MENU_STATE_OUTPUT_LEVEL_BUTTONS:
            mLevelButtons[3].mIsAlternateImage = 0;
            GetMenuLevel();
            for (j = 0; j < 4; j++) {
                mActiveWidgets[j] = &mLevelButtons[j];
            }
            mActiveCount = 4;
            PrintMainScreenMessage(154);
            return;
        case POPUP_MENU_STATE_CONFIRM_END_WIRELESS:
            PrintSubScreenMessage(156);
            goto widgetsDone;
        case POPUP_MENU_STATE_OK_THEN_POWER_OFF:
            mConfirmButtons[0].ResetToOkButton();
            mActiveCount = 1;
            PrintSubScreenMessage(157);
            return;
        case POPUP_MENU_STATE_CONFIRM_RESET_TABLE:
            PrintSubScreenMessage(158);
            goto widgetsDone;
        case POPUP_MENU_STATE_CONFIRM_POWER_OFF:
            PrintSubScreenMessage(161);
        case POPUP_MENU_STATE_CHOICE_BUTTONS:
        widgetsDone:
            for (k = 0; k < 2; k++) {
                mConfirmButtons[k].mIsAlternateImage = 0;
                mConfirmButtons[k].StartSlideIn(k);
                mActiveWidgets[k] = &mConfirmButtons[k];
            }
            mActiveCount = 2;
            return;
    }
}

void PopupMenu::PrintMainScreenMessage(s32 messageIndex) {}

void PopupMenu::PrintSubScreenMessage(s32 messageIndex) {}

void PopupMenu::HideMainScreenMessage() {}

void PopupMenu::HideSubScreenMessage() {}

void PopupMenu::StartSoundForPressedButton(s32 buttonIndex) {}

MenuButton::MenuButton() {}

MenuButton::~MenuButton() {}

void MenuButton::InitMenuButton(s32 buttonIndex, s32 imageKind, s32 nextState, s32 slotIndex) {
    if (slotIndex == gOwnParticipantIndex) {
        mImageIndex = gMenuButtonOwnImageIndexTable[imageKind];
    } else {
        mImageIndex = gMenuButtonOtherImageIndexTable[imageKind];
    }
    mNextState = nextState;
    InitMovingWidget(1, 384, (s16) (48 * (buttonIndex + 1)), 72, 16);
}

void MenuButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL MenuButton::TryTakeMenuPress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
    return isTaken;
}

void MenuButton::StartSlideIn(s32 buttonIndex) {
    if (buttonIndex & 1) {
        mPosX = 336;
    } else {
        mPosX = -80;
    }
    s32 fixedRow = mPosY << 12;
    PlaneVector targetPos(0x80000, fixedRow);
    {
        PlaneVector movePos(0x80000, fixedRow);
        StartEasedMove(&movePos, 0x20000);
    }
}

LevelButton::LevelButton() {}

LevelButton::~LevelButton() {}

void LevelButton::InitLevelButton(s32 buttonKind, s32 column, s32 row) {
    SetImageFromTable(buttonKind);
    InitWidget(1, column, row, gLevelButtonHalfSizes[buttonKind][0], gLevelButtonHalfSizes[buttonKind][1]);
}

void LevelButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL LevelButton::TryTakeLevelPress() {
    BOOL isTaken = TryTakePress(-1);
    if (isTaken != 0) {
        if (mImageIndex == 120) {
            ShowAlternateImageOrFlip();
        } else {
            FlipImageAndStartTimer();
        }
    }
    return isTaken;
}

void LevelButton::SetImageFromTable(s32 buttonKind) {
    mImageIndex = gLevelButtonImageIndexTable[buttonKind];
}

ConfirmButton::ConfirmButton() {}

ConfirmButton::~ConfirmButton() {}

void ConfirmButton::InitConfirmButton(s32 buttonIndex, s32 slotIndex) {
    if (slotIndex == gOwnParticipantIndex) {
        mImageIndex = gConfirmButtonOwnImageIndexTable[buttonIndex];
    } else {
        mImageIndex = gConfirmButtonOtherImageIndexTable[buttonIndex];
    }
    InitMovingWidget(1, 384, gPopupMenuButtonCenterRows[buttonIndex], 40, 16);
}

void ConfirmButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL ConfirmButton::TryTakeConfirmPress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
    }
    return isTaken;
}

void ConfirmButton::StartSlideIn(s32 buttonIndex) {
    if (buttonIndex & 1) {
        mPosX = 336;
    } else {
        mPosX = -80;
    }
    s32 fixedRow = mPosY << 12;
    PlaneVector targetPos(0x80000, fixedRow);
    {
        PlaneVector movePos(0x80000, fixedRow);
        StartEasedMove(&movePos, 0x10000);
    }
}

void ConfirmButton::ResetToOkButton() {
    mImageIndex = 203;
    InitMovingWidget(1, 128, 136, 40, 16);
}
