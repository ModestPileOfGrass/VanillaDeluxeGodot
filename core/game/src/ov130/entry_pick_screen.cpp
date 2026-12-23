#include "ov130/roulette_screen.h"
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
#include "main/textured_strip.h"
#include "main/common.h"
#include "main/text_rendering.h"
#include "main/set_next_and_loaded_object_id.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "autoload_2/vector.h"
#include "main/random_init_from_ticks.h"
#include "main/connection_callback_queue.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "vram_bank_display_setup.h"
#include "cpu_copy_clear_16.h"
#include "ov130/entry_pick_screen.h"
#include "file_archive_access.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "ov130/common.h"
#include "ov130/entry_cell_tables.h"
#include "ov130/window_fade.h"
#include "ov130/hub_screen.h"
#include "ov130/quaternion.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"

static inline BOOL func_ov130_02131120_inline(s32 touchIndex) {
    BOOL isDownChanged;
    if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
        isDownChanged = TRUE;
    } else {
        isDownChanged = FALSE;
    }
    return isDownChanged;
}

static inline BOOL IsMoveStateNonzero(s32 moveState) {
    return moveState != 0;
}

static inline SubBg2Control ReadSubBg2Control() {
    SubBg2Control subBg2Control;  // PORT: no copy constructor from volatile
    subBg2Control.mRaw = reg_G2S_DB_BG2CNT;
    return subBg2Control;
}

static inline BOOL IsTouchDownAndChanged(s32 touchIndex) {
    BOOL isDownChanged = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            isDownChanged = TRUE;
        }
    }
    return isDownChanged;
}

EntryTab::EntryTab() {}

Process *CreateEntryPickScreen(void) {
    return new EntryPickScreen();
}

s32 EntryPickScreen::TryInitOnCreate() {
    gIsSubBgCaptureSetUp = 0;
    FlushAndDisableG3x();
    gMainDispcntFlags = 0;
    gSubDispcntFlags = 0;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x1f00;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x1f00;
    DisableEachVramBankWrapper();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    GX_DispOn();
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT | 0x10000;
    RefreshScroll();
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x10;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG0OFS = 0;
    SetMainBg0Scroll(0, 0);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x208;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    SetMainBg2Scroll(0, 0);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x4408;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    SetMainBg3Scroll(0, 0);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 0x200);
    GX_LoadBGPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER02_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, BG3_SCR_U8() + 0x800);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 0x200);
    GX_LoadOBJPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0xc818;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = mScrollX & 0x1ff;
    SetSubBg0Scroll(mScrollX, 0);
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x210;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
    SetSubBg1Scroll(0, 0);
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4408;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = (mScrollX & 0x1ff) | ((mScrollY << 16) & 0x1ff0000);
    SetSubBg2Scroll(mScrollX, mScrollY);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x4e08;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    SetSubBg3Scroll(0, 0);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_NCG_BIN, G2S_GetBG0CharPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON02_NSC_BIN, G2S_GetBG0ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON_FRAME02_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, SUB_BG3_SCR_U8() + 0x800);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER11_NSC_BIN, SUB_BG2_SCR_U8() + 0x1000);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 0x200);
    GXS_LoadOBJPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    u8 *subBg1Char = SUB_BG1_CHAR_U8();
    SetupTextTargetsAndClearMap(subBg1Char, 0, 0, SUB_BG1_SCR_U16(), 0, 32, 32);
    u8 *bg0Char = BG0_CHAR_U8();
    SetupTextTargetsAndClearMap(bg0Char, 0, 0, BG0_SCR_U16(), 612, 24, 4);
    if (IsChoiceOwnIndex() != 0) {
        RenderTextToScreenMap(133, 0, 0, 1, 0);
    } else {
        gCommandRecordIndex = GetChoiceIndex();
        RenderTextToScreenMap(134, 0, 0, 1, 0);
    }
    mTimer = 8 * FRAMES_PER_SECOND;
    RefreshEntryScrollAndPalettes();
    for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
        mEntryTabs[entryIndex].InitEntryTab(entryIndex, 1);
    }
    u8 *subBg0Screen = SUB_BG0_SCR_U8();
    u8 *subBg2Screen = SUB_BG2_SCR_U8();
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x4018;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4c08;
    u8 *subBg0CopyTarget = SUB_BG0_SCR_U8() + 0x800;
    MIi_CpuCopy16(subBg0Screen + (gSelectedEntryGroup << 11), subBg0CopyTarget, 0x800);
    if (gEntryCounts[gSelectedEntryGroup] == 6) {
        u8 *subBg2CopyTarget = SUB_BG2_SCR_U8() + 0x800;
        MIi_CpuCopy16(subBg2Screen, subBg2CopyTarget, 0x800);
    } else {
        u8 *subBg2CopyTarget = SUB_BG2_SCR_U8() + 0x800;
        MIi_CpuCopy16(subBg2Screen + 0x800, subBg2CopyTarget, 0x800);
    }
    MIi_CpuClear16(0x3ff, G2S_GetBG0ScrPtr(), 0x800);
    MIi_CpuClear16(0x3ff, G2S_GetBG2ScrPtr(), 0x800);
    mPopupMenu.InitButtonsForSlot(GetChoiceIndex());
    u8 roundIndex = GetRoundIndex();
    for (s32 playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
        mPlayerRows[playerIndex].InitPlayerRow(playerIndex, 0, roundIndex);
    }
    SetRoundIndex((u8) (roundIndex + 1));
    mState = ENTRY_PICK_STATE_SLIDE_IN_TABS;
    mScrollFixedPos.mX = 0;
    mScrollFixedPos.mY = 0;
    mScrollTargetFixedPos.mX = 0x100000;
    mScrollTargetFixedPos.mY = 0;
    SetSubBg0Scroll(mScrollFixedPos.mX / 0x1000, 0);
    SetSubBg2Scroll(mScrollFixedPos.mX / 0x1000, 0);
    mSelectedTimer = 0;
    mSelectedIndex = gSelectedEntryGroup;
    mChoiceLatch = FALSE;
    SetIrqsPerFrame(1);
    gIsWindowFadePending = 0;
    gMainDispcntFlags = 29;
    gSubDispcntFlags = 29;
    if (gMusicId != 17) {
        StartMusicOrStopIfNegative(17);
    }
    mIsMenuOpenWithSavedPalettes = FALSE;
    mIsSelectionHandled = 0;
    mIsPressedWhileCellPickBlocked = 0;
    mIsBackMenuOpen = FALSE;
    mBackButton.InitBackButton(0xe8, 0xaa, IsChoiceOwnIndex(), 0);
    mCornerBadge.InitCornerBadge(200, 8, IsChoiceOwnIndex(), 0);
    return 1;
}

SubBgControlWriter gSubBgControlWriter;

void EntryPickScreen::RefreshScroll() {
    switch (gSelectedEntryGroup) {
        case 0:
            mScrollX = 0;
            mScrollY = 0;
            break;
        case 1:
            mScrollX = 0x100;
            mScrollY = 0;
            break;
        case 2:
            mScrollX = 0;
            mScrollY = 0x100;
            break;
        case 3:
            mScrollX = 0x100;
            mScrollY = 0x100;
            break;
    }
}

void EntryPickScreen::RefreshEntryScrollAndPalettes() {
    RefreshScroll();
    SetSubBg0Scroll(mScrollX, mScrollY);
    if (gEntryCounts[gSelectedEntryGroup] == 6) {
        SetSubBg2Scroll(0, 0);
    } else {
        SetSubBg2Scroll(0x100, 0);
    }
    LoadSubBgPalettes();
}

void EntryPickScreen::LoadPickedCellPalette(s32 recordIndex) {
    void *paletteData;
    switch (gSelectedEntryGroup) {
        case 0:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_ACTN_NCL_BIN);
            break;
        case 1:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_PZL_NCL_BIN);
            break;
        case 2:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_TBL_NCL_BIN);
            break;
        case 3:
        default:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_1VS1_NCL_BIN);
            break;
    }
    FlushCacheRangeOrAll(paletteData, 0x200);
    s32 cellIndex = recordIndex % 9;
    GXS_LoadBGPltt((u8 *) paletteData + cellIndex * 0x40 + 0x20, cellIndex * 0x20 + 0xe0, 0x20);
    FreeBlockIfNotNull(paletteData);
}

s32 EntryPickScreen::Release() {
    return 1;
}

s32 EntryPickScreen::AdvanceOnExecute() {
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return 1;
    }
    switch (mState) {
        case ENTRY_PICK_STATE_SLIDE_IN_TABS: {
            for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
                mEntryTabs[entryIndex].AdvanceSlideIn();
            }
            s32 isLastTabAtTarget =
                (ComputePairDifference(&mEntryTabs[3].mPos, &mEntryTabs[3].mTargetPos.mX)).ComputeLengthSquared() == 0;
            if (isLastTabAtTarget != 0) {
                mBackButton.mIsShown = TRUE;
                mCornerBadge.mIsShown = TRUE;
                mState = ENTRY_PICK_STATE_SCROLL_SUB;
            }
            return 1;
        }
        case ENTRY_PICK_STATE_SCROLL_SUB:
            mBackButton.UpdateItem();
            mCornerBadge.UpdateItem();
            mScrollFixedPos.ApproachTarget(&mScrollTargetFixedPos, 0x400, 0x20000, 0x800);
            if ((!IsMoveStateNonzero(mBackButton.mMoveState)) == 1 &&
                (!IsMoveStateNonzero(mCornerBadge.mMoveState)) == 1 &&
                mScrollFixedPos.mX == mScrollTargetFixedPos.mX) {
                mState = ENTRY_PICK_STATE_REMOVE_HOOK;
                SetSubBg0Scroll(mScrollX, mScrollY);
                if (gEntryCounts[gSelectedEntryGroup] == 6) {
                    SetSubBg2Scroll(0, 0);
                } else {
                    SetSubBg2Scroll(0x100, 0);
                }
                gSceneHooks = &gSubBgControlWriter;
            } else {
                SetSubBg0Scroll(mScrollFixedPos.mX / 0x1000, 0);
                SetSubBg2Scroll(mScrollFixedPos.mX / 0x1000, 0);
            }
            return 1;
        case ENTRY_PICK_STATE_REMOVE_HOOK:
            gSceneHooks = NULL;
            mState = ENTRY_PICK_STATE_INPUT;
            return 1;
        case ENTRY_PICK_STATE_INPUT:
        default:
            break;
    }
    mBackButton.UpdateItem();
    mCornerBadge.UpdateItem();
    if (mIsBackMenuOpen == 1) {
        AdvanceBackMenu();
    } else if (mIsMenuOpenWithSavedPalettes == 1) {
        AdvanceMenuWithSavedPalettes();
    } else if (mChoiceLatch == 0 && GetStartPressedBit(GetChoiceIndex()) != 0) {
        mIsMenuOpenWithSavedPalettes = TRUE;
        CopyBgPalettesAndFlush();
        LoadWholeSubBgPalette();
        mPopupMenu.Open(1);
    } else {
        mIsSelectionHandled = 0;
        mIsPressedWhileCellPickBlocked = 0;
        if (mTimer > 0) {
            mTimer--;
            if (mTimer == 0) {
                ClearTimerAndPrintEntryMessage(gSelectedEntryGroup);
            }
        }
        if (TryFindPressedParticipant(NULL, 0xffff) != 0) {
            StartSound(NCS_SE_SYS_BUZZER);
        } else {
            for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
                if ((gParticipantFlags[playerIndex] & 2) != 0 && playerIndex != GetChoiceIndex()) {
                    BOOL isNewTouch = func_ov130_02131120_inline(playerIndex);
                    if (isNewTouch != 0) {
                        StartSound(NCS_SE_SYS_BUZZER);
                        break;
                    }
                }
            }
        }
        AdvanceRandomState(&gTickSeededRandomState.mStateWord);
        AdvanceRandomAndSetCaller();
        NopAfterRandomAdvance();
        UpdateEntrySelection();
        UpdateCellPick();
        OpenBackMenuIfBackPressed();
        if (mIsSelectionHandled == 0 && mIsPressedWhileCellPickBlocked == 1) {
            StartSound(NCS_SE_SYS_BUZZER);
        }
    }
    return 1;
}

s32 EntryPickScreen::DrawObject() {
    if (mIsBackMenuOpen == 1) {
        DrawMenuWrapper2();
    } else if (mIsMenuOpenWithSavedPalettes == 1) {
        DrawMenuWrapper();
    } else {
        DrawTabsAndWidgets();
    }
    return 1;
}

s32 SubBgControlWriter::UpdateOnVBlank() {
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0xc818;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4408;
    return 1;
}

u8 EntryPickScreen::DrawMenuWrapper2() {
    return mPopupMenu.DrawMenu();
}

void EntryPickScreen::DrawTabsAndWidgets() {
    for (s32 orderIndex = gPresentParticipantCount - 1; orderIndex >= 0; orderIndex--) {
        mPlayerRows[gPlayerByOrder[(u8) orderIndex]].DrawItem();
    }
    for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
        mEntryTabs[entryIndex].DrawTab(entryIndex == mSelectedIndex);
    }
    mBackButton.DrawItem();
    mCornerBadge.DrawItem();
}

u8 EntryPickScreen::DrawMenuWrapper() {
    return mPopupMenu.DrawMenu();
}

void EntryPickScreen::NotifyEndRequested() {}

void EntryPickScreen::ClearTimerAndPrintEntryMessage(s32 entryIndex) {
    mTimer = 0;
    s32 messageIndex = -1;
    if (IsChoiceOwnIndex() == 0) {
        return;
    }
    if (entryIndex == 3 && gPresentParticipantCount >= 3) {
        messageIndex = 123;
    } else {
        switch (entryIndex) {
            case 0:
                messageIndex = 119;
                break;
            case 1:
                messageIndex = 120;
                break;
            case 2:
                messageIndex = 121;
                break;
            case 3:
                messageIndex = 122;
                break;
        }
    }
    if (messageIndex < 0) {
        return;
    }
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
}

void EntryPickScreen::NopAfterRandomAdvance() {}

void EntryPickScreen::LoadSubBgPalettes() {
    s32 rowIndex;
    void *firstPalette;
    void *paletteData;
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    firstPalette = paletteData;
    FlushCacheRangeOrAll(firstPalette, 0x200);
    GXS_LoadBGPltt(firstPalette, 0, 224);
    FreeBlockIfNotNull(firstPalette);
    switch (gSelectedEntryGroup) {
        case 0:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_ACTN_NCL_BIN);
            break;

        case 1:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_PZL_NCL_BIN);
            break;

        case 2:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_TBL_NCL_BIN);
            break;

        case 3:

        default:
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_1VS1_NCL_BIN);
            break;
    }

    FlushCacheRangeOrAll(paletteData, 0x200);
    for (rowIndex = 0; rowIndex < 8; rowIndex++) {
        GXS_LoadBGPltt((u8 *) paletteData + rowIndex * 64, 224 + rowIndex * 32, 32);
    }

    FreeBlockIfNotNull(paletteData);
}

void EntryPickScreen::LoadWholeSubBgPalette() {
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
}

void EntryPickScreen::CopyBgPalettesAndFlush() {
    MIi_CpuCopy32(BG_PLTT_PTR, mSavedPltt, 0x200);
    MIi_CpuCopy32(SUB_BG_PLTT_PTR, (u8 *) mSavedPltt + 0x200, 0x200);
    FlushCacheRangeOrAll(mSavedPltt, 0x400);
}

void EntryPickScreen::UploadMainAndSubBgPalettes() {
    GX_LoadBGPltt(mSavedPltt, 0, 0x200);
    GXS_LoadBGPltt((u8 *) mSavedPltt + 0x200, 0, 0x200);
}

void EntryPickScreen::AdvanceMenuWithSavedPalettes() {
    if (mPopupMenu.UpdateMenu() != 0) {
        return;
    }
    mIsMenuOpenWithSavedPalettes = FALSE;
    UploadMainAndSubBgPalettes();
}

void EntryPickScreen::AdvanceBackMenu() {
    if (mChoiceLatch == 1) {
        return;
    }
    if (mPopupMenu.UpdateMenu() != 0) {
        return;
    }
    if (mPopupMenu.mPressedButtonIndex == 0) {
        SetObjectFadeActiveAndStopped();
        RequestObjectIfChangedWithValue(0x14a, 0, 0);
        StopMusic(30);
        mChoiceLatch = TRUE;
        return;
    }
    mBackButton.mIsAlternateImage = FALSE;
    if (mBackButton.mTouchKind >= 1) {
        mBackButton.mIsEnabled = TRUE;
    }
    mIsBackMenuOpen = FALSE;
}

void EntryPickScreen::UpdateEntrySelection() {
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return;
    }
    if (mChoiceLatch != 0) {
        return;
    }
    if (mSelectedTimer > 0) {
        mSelectedTimer--;
        if (mSelectedTimer == 0 && mSelectedIndex != gSelectedEntryGroup) {
            gSelectedEntryGroup = mSelectedIndex;
            RefreshEntryScrollAndPalettes();
            ClearTimerAndPrintEntryMessage(gSelectedEntryGroup);
            mIsSelectionHandled = 1;
            mSelectedTimer = FRAMES_PER_SECOND / 2;
        }
    }
    if (IsTouchDownAndChanged(GetChoiceIndex()) ||
        (mSelectedTimer <= 0 && gTouchRecords[GetChoiceIndex()].mDown != 0)) {
        for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
            GetChoiceIndex();
            if (gTouchRecords[GetChoiceIndex()].mX <= 80 && gTouchRecords[GetChoiceIndex()].mY >= 2 + entryIndex * 48 &&
                gTouchRecords[GetChoiceIndex()].mY <= 46 + entryIndex * 48) {
                if (entryIndex == 3 && gPresentParticipantCount >= 3) {
                    if (IsTouchDownAndChanged(GetChoiceIndex())) {
                        ClearTimerAndPrintEntryMessage(entryIndex);
                        mTimer = 4 * FRAMES_PER_SECOND;
                        StartSound(NCS_SE_SYS_BUZZER);
                    }
                } else if (gSelectedEntryGroup == entryIndex) {
                    mIsSelectionHandled = 1;
                    ClearTimerAndPrintEntryMessage(gSelectedEntryGroup);
                } else {
                    gSelectedEntryGroup = entryIndex;
                    mSelectedIndex = entryIndex;
                    StartSound(NCS_SE_SYS_CURSOR);
                    RefreshEntryScrollAndPalettes();
                    ClearTimerAndPrintEntryMessage(gSelectedEntryGroup);
                    mIsSelectionHandled = 1;
                    mSelectedTimer = FRAMES_PER_SECOND / 2;
                }
            }
        }
    } else if (mSelectedTimer > 0 && gTouchRecords[GetChoiceIndex()].mDown != 0) {
        for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
            if (entryIndex == 3 && gPresentParticipantCount >= 3) {
                continue;
            }
            GetChoiceIndex();
            if (gTouchRecords[GetChoiceIndex()].mX <= 80 && gTouchRecords[GetChoiceIndex()].mY >= 2 + entryIndex * 48 &&
                gTouchRecords[GetChoiceIndex()].mY <= 46 + entryIndex * 48) {
                if (mSelectedIndex != entryIndex) {
                    mSelectedIndex = entryIndex;
                    StartSound(NCS_SE_SYS_CURSOR);
                    mSelectedTimer = FRAMES_PER_SECOND / 2;
                }
            }
        }
    }
}

void EntryPickScreen::UpdateCellPick() {
    s32 recordIndex;
    s32 rowIndex;
    s32 columnIndex;

    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return;
    }
    if (mChoiceLatch != 0) {
        return;
    }
    if (gSelectedEntryGroup == 3 && gPresentParticipantCount >= 3) {
        if (IsTouchDownAndChanged(GetChoiceIndex())) {
            mIsPressedWhileCellPickBlocked = 1;
        }
        return;
    }
    recordIndex = -1;
    if (IsTouchDownAndChanged(GetChoiceIndex())) {
        for (rowIndex = 0; rowIndex < 3; rowIndex++) {
            for (columnIndex = 0; columnIndex < 3; columnIndex++) {
                if (gTouchRecords[GetChoiceIndex()].mX >= 88 + columnIndex * 56 &&
                    gTouchRecords[GetChoiceIndex()].mX < 136 + columnIndex * 56 &&
                    gTouchRecords[GetChoiceIndex()].mY >= 24 + rowIndex * 56 &&
                    gTouchRecords[GetChoiceIndex()].mY < 72 + rowIndex * 56) {
                    if (columnIndex + rowIndex * 3 >= gEntryCounts[gSelectedEntryGroup]) {
                        return;
                    }
                    recordIndex = columnIndex + (gSelectedEntryGroup * 9 + rowIndex * 3);
                    break;
                }
            }
            if (recordIndex >= 0) {
                break;
            }
        }
    }
    if (recordIndex < 0) {
        return;
    }
    gPickedRecordIndex = recordIndex;
    gNextObjectId = gEntryCellRecords[recordIndex].mObjectId;
    QueueNextObjectArchiveLoad();
    gPickedObjectId = gEntryCellRecords[gPickedRecordIndex].mObjectId;
    gFirstTextIndex = gEntryCellRecords[gPickedRecordIndex].mFirstTextIndex;
    gSecondTextIndex = gEntryCellRecords[gPickedRecordIndex].mSecondTextIndex;
    gPickedTableIndex = gEntryCellRecords[gPickedRecordIndex].mTableIndex;
    gPickedLevelImageGroupPlusOne = gEntryCellRecords[gPickedRecordIndex].mLevelImageGroupPlusOne;
    LoadPickedCellPalette(recordIndex);
    StartSound(NCS_SE_SYS_DECIDE);
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    RequestObjectIfChangedWithValue(0x151, 0, 0);
    StopMusic(30);
    mChoiceLatch = TRUE;
    gIsWindowFadePending = 1;
}

void EntryPickScreen::OpenBackMenuIfBackPressed() {
    if (mBackButton.TryTakeBackPress(GetChoiceIndex()) == 0) {
        return;
    }
    mPopupMenu.Open(9);
    mPopupMenu.PrintBackMenuSubScreenMessage();
    mIsBackMenuOpen = TRUE;
}

EntryPickPopupMenu::EntryPickPopupMenu() {}

EntryPickPopupMenu::~EntryPickPopupMenu() {}

void EntryPickPopupMenu::SaveScreenState() {
    gMainDispcntFlags = 24;
    gSubDispcntFlags = 24;
    mSavedSubBg2Control = ReadSubBg2Control();
    reg_G2S_DB_BG2CNT = (mSavedSubBg2Control.mUnk_07 << 7) | (reg_G2S_DB_BG2CNT & 0x43) |
                        ((mSavedSubBg2Control.mUnk_08 + 2) << 8) | (mSavedSubBg2Control.mUnk_02 << 2);
    SetMainBg3Scroll(256, 0);
    SetSubBg3Scroll(256, 0);
    mSavedScrollX = gSubBg2ScrollX;
    mSavedScrollY = gSubBg2ScrollY;
    SetSubBg2Scroll(0, 0);
    mSavedMessageIndex = gRenderedTextIndex;
}

BOOL EntryPickPopupMenu::TryRestoreScreenState(s32 menuState) {
    if (menuState == 9) {
        if (mPressedButtonIndex == 0) {
            return FALSE;
        }
    }
    reg_G2S_DB_BG2CNT = mSavedSubBg2Control.mUnk_0e << 14 | reg_G2S_DB_BG2CNT & 0x43 |
                        mSavedSubBg2Control.mUnk_07 << 7 | mSavedSubBg2Control.mUnk_08 << 8 |
                        mSavedSubBg2Control.mUnk_02 << 2;
    SetMainBg3Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    SetSubBg2Scroll(mSavedScrollX, mSavedScrollY);
    PrintMainScreenMessage(mSavedMessageIndex);
    gMainDispcntFlags = 29;
    gSubDispcntFlags = 29;
    return TRUE;
}

void EntryPickPopupMenu::PrintMainScreenMessage(s32 messageIndex) {
    SetTextTargets(BG0_CHAR_U8(), 0, 0, BG0_SCR_U16(), 612, 24, 4);
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
    gMainDispcntFlags |= 5;
}

void EntryPickPopupMenu::PrintSubScreenMessage(s32 messageIndex) {
    SetTextTargets(SUB_BG1_CHAR_U8(), 0, 0, SUB_BG1_SCR_U16(), 132, 24, 4);
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
    gSubDispcntFlags |= 6;
}

void EntryPickPopupMenu::PrintBackMenuSubScreenMessage() {
    PrintSubScreenMessage(135);
}

void EntryPickPopupMenu::HideMainScreenMessage() {
    gMainDispcntFlags &= ~5;
}

void EntryPickPopupMenu::HideSubScreenMessage() {
    gSubDispcntFlags &= ~6;
}

void EntryPickPopupMenu::StartSoundForPressedButton(s32 buttonIndex) {
    if (buttonIndex == 0) {
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
    } else {
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
}

void EntryTab::InitEntryTab(s32 index, s32 isSlidingIn) {
    mIndex = index;
    mSpeedPerCall = 0x20000;
    if (isSlidingIn != 0) {
        mTargetPos.mX = 0x28000;
        mTargetPos.mY = (index * 48 + 24) << 12;
        mPos.mX = -0x50000;
        mPos.mY = (index * 48 + 24) << 12;
        mTimer = index * 3;
    } else {
        mTargetPos.mX = 0x28000;
        mTargetPos.mY = (index * 48 + 24) << 12;
        mPos.mX = mTargetPos.mX;
        mPos.mY = mTargetPos.mY;
        mTimer = 0;
    }
}

void EntryTab::AdvanceSlideIn() {
    if (mTimer > 0) {
        mTimer--;
        return;
    }
    mPos.ApproachTarget(&mTargetPos, 0x400, mSpeedPerCall, 0x800);
}

void EntryTab::DrawTab(s32 isSelected) {
    if (isSelected != 0) {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[mIndex * 2 + 87], mPos.mX / 0x1000, mPos.mY / 0x1000, -1, 0);
        return;
    }
    if (IsChoiceOwnIndex() == 0 || (mIndex == 3 && gPresentParticipantCount >= 3)) {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[mIndex + 169], mPos.mX / 0x1000, mPos.mY / 0x1000, -1, 0);
        return;
    }
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[mIndex * 2 + 86], mPos.mX / 0x1000, mPos.mY / 0x1000, -1, 0);
}

EntryTab::~EntryTab() {}

ProcessKind gEntryPickScreenRecord = {CreateEntryPickScreen, 0x150, 0x150};

const s32 gEntryCounts[4] = {6, 6, 6, 8};
