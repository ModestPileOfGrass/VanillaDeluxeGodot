#include "ov130/sound_engine.h"
#include "main/scene_hooks.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "ov130/common.h"
#include "ov130/lobby_kind_screen.h"
#include "main/minigames_text_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/common.h"
#include "main/end_fade_process.h"
#include "main/file_slot_loading.h"
#include "main/save_blocks.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/remembered_game_state.h"
#include "main/second_startup_screen.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/textured_strip.h"
#include "registers.h"
#include "heap_block_free_and_resize.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_loading.h"
#include "main/text_rendering.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/oam_source_entry_tables.h"

static inline BOOL IsConnectionStateNonzeroNotShutDown(void) {
    BOOL result = FALSE;
    if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
        result = TRUE;
    }
    return result;
}

Process *CreateLobbyKindScreen(void) {
    return new LobbyKindScreen();
}

s32 LobbyKindScreen::TryInitOnCreate() {
    DisableEachVramBankWrapper();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x318;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x208;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x108;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 8;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG3CharPtr());
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(paletteData, 0, 0x200);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE01_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER01_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    SetMainBg0Scroll(0, 0);
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    gMainDispcntFlags = 0x1f;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 8;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    GXS_LoadBGPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    SetSubBg3Scroll(0, 0);
    gSubDispcntFlags = 0x18;
    SetupTextTargetsAndClearMap(BG0_CHAR_U8(), 0, 15, BG0_SCR_U16(), 612, 24, 4);
    RenderTextToScreenMap(146, 0, 0, 1, 0);
    mFirstLobbyKindButton.InitLobbyKindButton(0);
    mSecondLobbyKindButton.InitLobbyKindButton(1);
    mHasStartedButtonMoves = 0;
    mBackButton.InitBackButton(232, 170, 1, 0);
    SetIrqsPerFrame(1);
    SetMusicVolumeTargetAndIsReached(70, -233472);
    return 1;
}

s32 LobbyKindScreen::AdvanceOnExecute() {
    mFirstLobbyKindButton.UpdateItem();
    mSecondLobbyKindButton.UpdateItem();
    mBackButton.UpdateItem();
    if (gLastSetObjectFade->IsFadeClear() == 0 || IsConnectionStateNonzeroNotShutDown() != 0) {
        return 1;
    }
    if (mHasStartedButtonMoves == 0) {
        PlaneVector targetPos(0x80000, 0x2c000);
        {
            PlaneVector firstButtonTarget(targetPos);
            mFirstLobbyKindButton.StartEasedMove(&firstButtonTarget, 0x20000);
        }
        targetPos.mX = 0x80000;
        targetPos.mY = 0x74000;
        {
            PlaneVector secondButtonTarget(targetPos);
            mSecondLobbyKindButton.StartEasedMove(&secondButtonTarget, 0x20000);
        }
        mHasStartedButtonMoves = 1;
        mBackButton.mIsShown = 1;
    }
    if (mFirstLobbyKindButton.TryTakeLobbyKindPress() != 0) {
        gObjectIdToRequest = 0x14a;
        RequestObjectIfChangedWithValue(0x14e, 0, 0x7fff);
    } else if (mSecondLobbyKindButton.TryTakeLobbyKindPress() != 0) {
        gObjectIdToRequest = 0x14a;
        RequestObjectIfChangedWithValue(0x14e, 3, 0x7fff);
    } else if (mBackButton.TryTakeBackPress(-1) != 0) {
        RequestObjectIfChangedWithValue(0x148, 0, 0);
    }
    return 1;
}

s32 LobbyKindScreen::DrawObject() {
    mFirstLobbyKindButton.DrawItem();
    mSecondLobbyKindButton.DrawItem();
    mBackButton.DrawItem();
    return 1;
}

s32 LobbyKindScreen::Release() {
    if (gRequestedObjectId == 0x148) {
        ClearUnreadSoundEngineByte();
    }
    return 1;
}

LobbyKindButton::LobbyKindButton() {}

LobbyKindButton::~LobbyKindButton() {}

void LobbyKindButton::InitLobbyKindButton(s32 buttonIndex) {
    InitMovingWidget(1, gLobbyKindButtonStartPositions[buttonIndex][0], gLobbyKindButtonStartPositions[buttonIndex][1],
                     gLobbyKindButtonHalfSizes[buttonIndex][0], gLobbyKindButtonHalfSizes[buttonIndex][1]);
    mImageIndex = gLobbyKindButtonImageIndices[buttonIndex];
}

void LobbyKindButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL LobbyKindButton::TryTakeLobbyKindPress() {
    BOOL isTaken = TryTakePressUnlessMoving(-1);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
    return isTaken;
}

u8 gLobbyKindButtonHalfSizes[2][2] = {{0x78, 0x1c}, {0x78, 0x1c}};

s16 gLobbyKindButtonStartPositions[2][2] = {
    {-128, 44},
    {384, 116},
};

ProcessKind gLobbyKindScreenRecord = {CreateLobbyKindScreen, 0x14d, 0x14d};

const u16 gLobbyKindButtonImageIndices[2] = {0x7e, 0x80};
