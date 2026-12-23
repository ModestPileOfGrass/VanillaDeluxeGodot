#include "ov130/hub_screen.h"
#include "main/scene_hooks.h"
#include "ov130/picked_entry_screen.h"
#include "types.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/display_and_geometry_init.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/nameplate_screen.h"
#include "main/minigames_text_screen.h"
#include "main/second_startup_screen.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "file_archive_access.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/text_rendering.h"
#include "ov130/common.h"
#include "ov130/entry_menu_screen.h"
#include "ov130/quaternion.h"
#include "registers.h"
#include "vram_bank_display_setup.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"

inline EntryMenuScreen::~EntryMenuScreen() {}

Process *CreateHubScreen(void) {
    return new HubScreen();
}

s32 HubScreen::TryInitOnCreate() {
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x218;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x110;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x10;
    SetupTextTargetsAndClearMap(BG1_CHAR_U8(), 0, 15, BG1_SCR_U16(), 612, 24, 4);
    if (IsMultiBootParentActive() != 0) {
        RenderTextToScreenMap(112, 0, 0, 1, 0);
        StartMessageCycle(112, 5);
    } else {
        gCommandRecordIndex = 0;
        RenderTextToScreenMap(117, 0, 0, 1, 0);
    }
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER02_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GX_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x10;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    SetPressedEntry(0);
    mUnk_228 = 0;
    mUnk_224 = mUnk_228;
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    gMainDispcntFlags = 30;
    gSubDispcntFlags = 24;
    ResetPlayerTables();
    SetChoiceIndex(0);
    mState = HUB_SCREEN_STATE_UNTIL_FADE_CLEAR;
    for (s32 playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
        mPlayerRows[playerIndex].InitPlayerRow(playerIndex, 0, 0);
    }
    HubButton *button = mHubButtons;
    for (s32 buttonIndex = 0; buttonIndex < 2; buttonIndex++, button++) {
        button->InitHubButton(buttonIndex);
    }
    SetIrqsPerFrame(1);
    if (gMusicId != 17) {
        StartMusicOrStopIfNegative(17);
    }
    return 1;
}

s32 HubScreen::AdvanceOnExecute() {
    AdvanceRandomAndSetCaller();
    for (s32 hubButtonIndex = 0; hubButtonIndex < 2; hubButtonIndex++) {
        mHubButtons[hubButtonIndex].UpdateItem();
    }
    switch (mState) {
        case HUB_SCREEN_STATE_UNTIL_FADE_CLEAR:
            if (gLastSetObjectFade->IsFadeClear() != 0) {
                mButtonDelayTimer = 18;
                mState = HUB_SCREEN_STATE_BUTTON_DELAY_TIMER;
            }
            break;
        case HUB_SCREEN_STATE_BUTTON_DELAY_TIMER:
            mButtonDelayTimer--;
            if (mButtonDelayTimer == 0) {
                PlaneVector buttonPos(0x7e000, 0x36000);
                {
                    PlaneVector firstButtonTarget(buttonPos);
                    mHubButtons[0].StartEasedMove(&firstButtonTarget, 0x18000);
                }
                buttonPos.mX = 0x7e000;
                buttonPos.mY = 0x8e000;
                {
                    PlaneVector secondButtonTarget(buttonPos);
                    mHubButtons[1].StartEasedMove(&secondButtonTarget, 0x18000);
                }
                mState = HUB_SCREEN_STATE_TAKE_HUB_PRESS;
            }
            break;
        case HUB_SCREEN_STATE_TAKE_HUB_PRESS: {  // PORT: braces, a jump may not skip an initializer
            if (IsMultiBootParentActive() != 0) {
                AdvanceMessageCycle();
            }
            HubButton *button = mHubButtons;
            for (s32 buttonIndex = 0; buttonIndex < 2; buttonIndex++, button++) {
                if (button->TryTakeHubPress() != 0) {
                    SetPressedEntry(buttonIndex + 1);
                    StartSound(NCS_SE_SYS_VSMODE_SELECT);
                }
            }
            if (GetPressedEntry() != 0) {
                if (GetPressedEntry() == 2) {
                    SetRoundIndex(0);
                    gObjectIdToRequest = 336;
                    RequestObjectIfChangedWithValue(336, 0, 0x7fff);
                } else {
                    RequestObjectIfChangedWithValue(331, 0, 0x7fff);
                }
                mState = HUB_SCREEN_STATE_OBJECT_REQUESTED;
            }
            break;
        }
        case HUB_SCREEN_STATE_OBJECT_REQUESTED:
            break;
    }
    return 1;
}

s32 HubScreen::DrawObject() {
    for (s32 playerIndex = gPresentParticipantCount - 1; playerIndex >= 0; playerIndex--) {
        mPlayerRows[playerIndex].DrawItem();
    }
    HubButton *button = mHubButtons;
    for (s32 buttonIndex = 0; buttonIndex < 2; buttonIndex++, button++) {
        button->DrawParentOrChildImage(buttonIndex);
    }
    return 1;
}

s32 HubScreen::Release() {
    return 1;
}

void StartMessageCycle(s32 textIndex, s32 count) {
    gMessageFirstTextIndex = textIndex;
    gMessageCycleCount = count;
    gMessageCycleTimer = 480;
    gMessageCycleIndex = 0;
}

void AdvanceMessageCycle(void) {
    gMessageCycleTimer -= gIrqsPerFrame;
    if (gMessageCycleTimer != 0) {
        return;
    }
    gMessageCycleTimer = 480;
    gMessageCycleIndex = gMessageCycleIndex + 1;
    if (gMessageCycleIndex >= gMessageCycleCount) {
        gMessageCycleIndex = 0;
    }
    if (gMessageFirstTextIndex == 118 && gMessageCycleIndex + 1 == gMessageCycleCount) {
        RenderTextToScreenMap(126, 0, 0, 1, 0);
        return;
    }
    RenderTextToScreenMap((s16) (gMessageFirstTextIndex + gMessageCycleIndex), 0, 0, 1, 0);
}

void StorePlayerRankOrLast(u8 playerIndex, u8 rank) {
    if (rank >= gPresentParticipantCount - 1) {
        gPlayerRanks[playerIndex] = 3;
    } else {
        gPlayerRanks[playerIndex] = rank;
    }
}

void ResetPlayerTables(void) {
    for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
        gPlayerCounts[playerIndex] = 0;
        gPlayerRemainingCounts[playerIndex] = 0;
        gPlayerRanks[playerIndex] = 0;
        gPlayerByOrder[playerIndex] = playerIndex;
    }
}

HubButton::HubButton() {}

HubButton::~HubButton() {}

void HubButton::InitHubButton(s32 buttonIndex) {
    InitMovingWidget(1, gHubButtonStartColumns[buttonIndex], gHubButtonRows[buttonIndex], 80, 30);
    mFlipTimerMax = 2;
}

void HubButton::DrawParentOrChildImage(s32 buttonIndex) {
    s32 entryOffset;
    if (IsMultiBootParentActive() != 0) {
        entryOffset = 0;
    } else {
        entryOffset = 2;
    }
    u8 imageIndex = gHubButtonImageIndices[buttonIndex + entryOffset];
    AddOamEntriesToSecondList(gOamSourceEntryTable[imageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL HubButton::TryTakeHubPress() {
    BOOL isTaken = TryTakePressUnlessMoving(0);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
    }
    return isTaken;
}

ProcessKind gHubScreenRecord = {CreateHubScreen, 0x14a, 0x14a};

u8 gHubButtonRows[2] = {0x36, 0x8e};

u8 gHubButtonImageIndices[4] = {0x82, 0x84, 0xbf, 0xc1};

s16 gHubButtonStartColumns[2] = {-126, 382};

u8 gMessageCycleCount;

u8 gMessageCycleIndex;

u16 gMessageFirstTextIndex;

u16 gMessageCycleTimer;

u8 gPlayerByOrder[4];

u8 gPlayerRanks[4];

u8 gPlayerRemainingCounts[4];

u16 gPlayerCounts[4];
