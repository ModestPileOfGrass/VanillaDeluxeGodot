#include "ov130/tally_screen.h"
#include "types.h"
#include "ov130/common.h"
#include "ov130/sound_engine.h"
#include "ov130/window_fade.h"
#include "ov130/menu_widgets.h"
#include "ov130/entry_screen.h"
#include "ov130/hub_screen.h"
#include "ov130/quaternion.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/minigames_text_screen.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/nameplate_screen.h"
#include "main/second_startup_screen.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/common.h"
#include "main/text_rendering.h"
#include "background_pointer_getters.h"
#include "file_archive_access.h"
#include "ov130/roulette_screen.h"
#include "ov130/picked_entry_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/file_slot_loading.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/file_loading.h"
#include "registers.h"
#include "vram_bank_display_setup_4.h"
#include "vram_load_2d_graphics.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/remembered_game_state.h"
#include "vram_bank_display_setup.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"
#include "ov130/entry_cell_tables.h"

static inline BOOL IsWidgetMoveStateNonzero(MovingWidget *movingWidget) {
    return movingWidget->mMoveState != 0;
}

static inline BOOL IsWidgetMoveStateZero(MovingWidget *movingWidget) {
    return !IsWidgetMoveStateNonzero(movingWidget);
}

Process *CreateEntryScreen(void) {
    return new EntryScreen();
}

s32 EntryScreen::TryInitOnCreate() {
    s32 loopIndex;
    void *fileData;
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x18;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x110;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x4210;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER02_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, BG3_SCR_U8() + 0x800);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GX_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x818;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x910;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4010;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x4210;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG2CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER11_NSC_BIN, G2S_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER06_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, SUB_BG3_SCR_U8() + 0x800);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    SetupTextTargetsAndClearMap(SUB_BG0_CHAR_U8(), 0, 15, SUB_BG0_SCR_U16(), 0, 32, 32);
    SetupTextTargetsAndClearMap(BG1_CHAR_U8(), 0, 15, BG1_SCR_U16(), 612, 24, 4);
    if (IsMultiBootParentActive() != 0) {
        RenderTextToScreenMap(118, 0, 0, 1, 0);
        StartMessageCycle(118, 6);
    } else {
        gCommandRecordIndex = GetChoiceIndex();
        RenderTextToScreenMap(125, 0, 0, 1, 0);
    }
    mState = ENTRY_SCREEN_STATE_WAIT_FADE_CLEAR;
    mNextEntryButtonIndex = 0;
    mRoundCount = 4;
    ResetPlayerTables();
    SetRoundIndex(0);
    mMessageTimer = 0;
    for (loopIndex = 0; loopIndex < 8; loopIndex++) {
        gCellUsedFlags[loopIndex] = 0;
    }
    for (loopIndex = 0; loopIndex < 5; loopIndex++) {
        mEntryButtons[loopIndex].InitEntryButton(loopIndex);
    }
    for (loopIndex = 0; loopIndex < gPresentParticipantCount; loopIndex++) {
        mPlayerRows[loopIndex].InitPlayerRow(loopIndex, 0, 0);
    }
    mIncreaseButton.InitRoundCountButton(1);
    mDecreaseButton.InitRoundCountButton(0);
    mBackButton.InitBackButton(229, 167, (u8) IsMultiBootParentActive(), 0);
    mCornerBadge.InitCornerBadge(200, 8, IsMultiBootParentActive(), 0);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    SetSubBg0Scroll(0, 0);
    SetSubBg1Scroll(0, 0);
    SetSubBg2Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    gMainDispcntFlags = 0x1e;
    gSubDispcntFlags = 0x1c;
    SetIrqsPerFrame(1);
    mPopupMenu.InitButtonsForSlot(0);
    if (gMusicId != 0x11) {
        StartMusicOrStopIfNegative(0x11);
    }
    return 1;
}

s32 EntryScreen::AdvanceOnExecute() {
    AdvanceRandomAndSetCaller();
    if (mPopupMenu.UpdateMenu() != 0) {
        return 1;
    }
    for (s32 buttonIndex = 0; buttonIndex < 5; buttonIndex++) {
        mEntryButtons[buttonIndex].UpdateItem();
    }
    mIncreaseButton.UpdateItem();
    mDecreaseButton.UpdateItem();
    mBackButton.UpdateItem();
    mCornerBadge.UpdateItem();
    switch (mState) {
        case ENTRY_SCREEN_STATE_WAIT_FADE_CLEAR:
            if (gLastSetObjectFade->IsFadeClear() != 0) {
                mTimer = FRAMES_PER_SECOND / 2;
                mState = ENTRY_SCREEN_STATE_SLIDE_IN_BUTTONS;
            }
            break;
        case ENTRY_SCREEN_STATE_SLIDE_IN_BUTTONS:
            if (mTimer == 0) {
                if (mNextEntryButtonIndex == 5) {
                    if (mEntryButtons[mNextEntryButtonIndex - 1].IsAtSlideTarget() == 0) {
                        break;
                    }
                    mIncreaseButton.StartSlideIn();
                    mDecreaseButton.StartSlideIn();
                    mState = ENTRY_SCREEN_STATE_SCROLL_SUB_BG2;
                    mTimer = 10;
                } else {
                    mEntryButtons[mNextEntryButtonIndex].StartSlideIn();
                    mNextEntryButtonIndex = mNextEntryButtonIndex + 1;
                    mTimer = 4;
                }
            } else {
                mTimer = mTimer - 1;
            }
            break;
        case ENTRY_SCREEN_STATE_SCROLL_SUB_BG2:
            if (mTimer != 0) {
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    mBackButton.mIsShown = 1;
                    mCornerBadge.mIsShown = 1;
                }
            }
            SetSubBg2Scroll(gSubBg2ScrollX + 16, 0);
            if (gSubBg2ScrollX >= 256) {
                SetSubBg2Scroll(256, 0);
                mTimer = FRAMES_PER_SECOND / 2;
                mState = ENTRY_SCREEN_STATE_WAIT_BACK_BUTTON_MOVE;
            }
            break;
        case ENTRY_SCREEN_STATE_WAIT_BACK_BUTTON_MOVE:
            if (IsWidgetMoveStateZero(&mBackButton)) {
                mState = ENTRY_SCREEN_STATE_TAKE_ENTRY_PRESS;
            }
            break;
        case ENTRY_SCREEN_STATE_TAKE_ENTRY_PRESS: {
            s32 takenEntryIndex;
            if (IsMultiBootParentActive() != 0) {
                if (mMessageTimer != 0) {
                    mMessageTimer = mMessageTimer - gIrqsPerFrame;
                    if (mMessageTimer == 0) {
                        RenderTextToScreenMap(118, 0, 0, 1, 0);
                    }
                } else {
                    AdvanceMessageCycle();
                }
            }
            for (takenEntryIndex = 0; takenEntryIndex < 5; takenEntryIndex++) {
                if (mEntryButtons[takenEntryIndex].TryTakeEntryPress() != 0) {
                    break;
                }
            }
            if (takenEntryIndex < 5) {
                if (gPresentParticipantCount != 2 && takenEntryIndex == 3) {
                    StartMessageCycle(118, 5);
                    if (IsMultiBootParentActive() != 0) {
                        RenderTextToScreenMap(123, 0, 0, 1, 0);
                        mMessageTimer = 4 * FRAMES_PER_SECOND;
                        StartSound(NCS_SE_SYS_BUZZER);
                    }
                } else {
                    if (takenEntryIndex == 3) {
                        SetCursorIndex(7);
                    } else {
                        SetCursorIndex(5);
                    }
                    SetStoredEntryIndex(takenEntryIndex);
                    SetRoundCount(mRoundCount);
                    SetActiveObjectFade(&gWindowFade);
                    gWindowFade.RequestFadeKind(0);
                    gObjectIdToRequest = 332;
                    RequestObjectIfChangedWithValue(332, 0, 0x7fff);
                    StartSound(NCS_SE_SYS_TITLE_BUTTON);
                    mState = ENTRY_SCREEN_STATE_ENTRY_TAKEN;
                }
            } else if (mBackButton.TryTakeBackPress(0) != 0) {
                RequestObjectIfChangedWithValue(0x14a, 0, 0);
                StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
            } else {
                if (mRoundCount < 6 && mIncreaseButton.TryTakePressUnlessMoving(0) != 0) {
                    mRoundCount = mRoundCount + 1;
                    mIncreaseButton.FlipImageAndStartTimer();
                    StartSound(NCS_SE_SYS_CURSOR);
                } else if (mRoundCount > 1 && mDecreaseButton.TryTakePressUnlessMoving(0) != 0) {
                    mDecreaseButton.FlipImageAndStartTimer();
                    mRoundCount = mRoundCount - 1;
                    StartSound(NCS_SE_SYS_CURSOR);
                }
                if (GetStartPressedBit(0) != 0) {
                    mPopupMenu.Open(1);
                }
            }
            break;
        }
        case ENTRY_SCREEN_STATE_ENTRY_TAKEN:
            break;
    }
    return 1;
}

s32 EntryScreen::DrawObject() {
    if (mPopupMenu.DrawMenu() != 0) {
        return 1;
    }
    s32 loopIndex;
    for (loopIndex = gPresentParticipantCount - 1; loopIndex >= 0; loopIndex--) {
        mPlayerRows[loopIndex].DrawItem();
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[mRoundCount + 34], 448 - gSubBg2ScrollX, 100);
    if (IsMultiBootParentActive() != 0) {
        if (mRoundCount < 6) {
            mIncreaseButton.DrawItem();
        }
        if (mRoundCount > 1) {
            mDecreaseButton.DrawItem();
        }
    }
    for (loopIndex = 0; loopIndex < 5; loopIndex++) {
        mEntryButtons[loopIndex].DrawItem();
    }
    if (IsMultiBootParentActive() != 0) {
        mCornerBadge.DrawItem();
    }
    mBackButton.DrawItem();
    return 1;
}

s32 EntryScreen::Release() {
    return 1;
}

EntryButton::EntryButton() {}

EntryButton::~EntryButton() {}

void EntryButton::InitEntryButton(s32 entryIndex) {
    InitMovingWidget(1, -72, gEntryButtonRows[entryIndex], 56, 16);
    mEntryIndex = entryIndex;
    if (entryIndex == 3 && gPresentParticipantCount != 2) {
        mFlipTimerMax = 2;
    }
}

void EntryButton::StartSlideIn() {
    s32 rowValue = gEntryButtonRows[mEntryIndex];
    mSlideTarget.mX = 0x48000;
    mSlideTarget.mY = rowValue << 12;
    PlaneVector slideTarget;
    slideTarget.mX = mSlideTarget.mX;
    slideTarget.mY = mSlideTarget.mY;
    StartLinearMove(&slideTarget, 0x10000);
}

BOOL EntryButton::IsAtSlideTarget() {
    if (mSlideTarget.mX == (mPosX << 12) && mSlideTarget.mY == (mPosY << 12)) {
        return TRUE;
    }
    return FALSE;
}

void EntryButton::DrawItem() {
    if (gPresentParticipantCount != 2 && mEntryIndex == 3) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[156], mPosX, mPosY);
        return;
    }
    s32 tableOffset;
    if (IsMultiBootParentActive() != 0) {
        tableOffset = 0;
    } else {
        tableOffset = 5;
    }
    s32 altImage = mIsAlternateImage;
    s32 imageIndex = gEntryButtonImageIndices[mEntryIndex + tableOffset];
    AddOamEntriesToSecondList(gOamSourceEntryTable[imageIndex + altImage], mPosX, mPosY);
}

BOOL EntryButton::TryTakeEntryPress() {
    BOOL isTaken = TryTakePressUnlessMoving(0);
    if (isTaken != 0) {
        if (gPresentParticipantCount != 2 && mEntryIndex == 3) {
            FlipImageAndStartTimer();
        } else {
            ShowAlternateImageOrFlip();
            mIsEnabled = 0;
        }
    }
    return isTaken;
}

RoundCountButton::RoundCountButton() {}

RoundCountButton::~RoundCountButton() {}

void RoundCountButton::InitRoundCountButton(s32 buttonIndex) {
    InitMovingWidget(1, (s16) (gRoundCountButtonColumns[buttonIndex] + 256), 98, 12, 16);
    mButtonIndex = buttonIndex;
    mFlipTimerMax = 2;
}

void RoundCountButton::StartSlideIn() {
    mSlideTarget.mX = gRoundCountButtonColumns[mButtonIndex] << 12;
    mSlideTarget.mY = 0x62000;
    PlaneVector slideTarget;
    slideTarget.mX = mSlideTarget.mX;
    slideTarget.mY = mSlideTarget.mY;
    StartLinearMove(&slideTarget, 0x10000);
}

void RoundCountButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[gRoundCountButtonImageIndices[mButtonIndex] + mIsAlternateImage],
                              mPosX, mPosY);
}

EntryScreenPopupMenu::EntryScreenPopupMenu() {}

EntryScreenPopupMenu::~EntryScreenPopupMenu() {}

void EntryScreenPopupMenu::SaveScreenState() {
    gMainDispcntFlags = 24;
    gSubDispcntFlags = 24;
    SetMainBg3Scroll(256, 0);
    SetSubBg3Scroll(256, 0);
    mSavedMessageIndex = gRenderedTextIndex;
}

BOOL EntryScreenPopupMenu::TryRestoreScreenState(s32 menuState) {
    SetMainBg3Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    PrintMainScreenMessage(mSavedMessageIndex);
    gMainDispcntFlags = 30;
    gSubDispcntFlags = 28;
    return TRUE;
}

void EntryScreenPopupMenu::PrintMainScreenMessage(s32 messageIndex) {
    SetTextTargets(BG1_CHAR_U8(), 0, 15, BG1_SCR_U16(), 612, 24, 4);
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
    gMainDispcntFlags |= 6;
}

void EntryScreenPopupMenu::PrintSubScreenMessage(s32 messageIndex) {
    SetTextTargets(SUB_BG0_CHAR_U8(), 0, 15, SUB_BG0_SCR_U16(), 132, 24, 6);
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
    gSubDispcntFlags |= 3;
}

void EntryScreenPopupMenu::HideMainScreenMessage() {
    gMainDispcntFlags &= ~6;
}

void EntryScreenPopupMenu::HideSubScreenMessage() {
    gSubDispcntFlags &= ~3;
}

u8 gRoundCountButtonImageIndices[2] = {0x48, 0x4a};

u8 gRoundCountButtonColumns[2] = {0xa2, 0xdc};

u8 gEntryButtonRows[5] = {0x12, 0x38, 0x5e, 0x84, 0xaa};

ProcessKind gEntryScreenRecord = {CreateEntryScreen, 0x14b, 0x14b};

u8 gEntryButtonImageIndices[10] = {0x4c, 0x4e, 0x50, 0x52, 0x54, 0x9f, 0xa1, 0xa3, 0xa5, 0xa7};

u8 gCellUsedFlags[8];
