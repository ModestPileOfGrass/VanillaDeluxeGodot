#include "ov126/plain_entry_pick_screen.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/archive_slots.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/common.h"
#include "main/text_rendering.h"
#include "main/end_fade_process.h"
#include "ov126/common.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "main/save_blocks.h"
#include "main/second_startup_screen.h"
#include "vram_load_2d_graphics.h"
#include "fixed_point_graphics_setup.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "registers.h"
#include "main/connection_callback_queue.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "autoload_2/process_create_delete.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/random_init_from_ticks.h"
#include "main/model_render.h"
#include "autoload_2/approach_target_values.h"
#include "parent_start_and_heap_forwarding.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/brightness_fade.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector.h"
#include "main/oam_source_entry_tables.h"
#include "main/input_repeat.h"
#include "timing.h"
#include "ov130/entry_cell_tables.h"
#include "ov130/window_fade.h"

Process *CreatePlainEntryPickScreen(void) {
    return new PlainEntryPickScreen();
}

s32 PlainEntryPickScreen::Release() {
    gBgVBlankWriter.FreeSubBgPaletteAndClearPointer();
    gSceneHooks = NULL;
    if (gPickedPlainRecordIndex >= 0) {
        NopPickedPlainRecord(gPickedPlainRecordIndex);
    }
    ClearUnreadSoundEngineByte();
    if (IsKindNumberInOv128Range(gRequestedObjectId) == 0) {
        UnloadArchiveSlot(20);
        UnloadUnloadableArchiveSlotList();
    }
    gUnreadIsPopupScreenSaved = 0;
    return 1;
}

PlainEntryTab::PlainEntryTab() {}

PlainEntryPickScreen::PlainEntryPickScreen() {}

s32 PlainEntryPickScreen::TryInitOnCreate() {
    void *paletteData;
    u8 *targetBuffer;
    u8 *subBg2Screen;
    u8 *copyDestination;
    s32 i;
    TryLoadUnloadableArchiveSlotList();
    TryLoadArchiveSlotNegativeAlignment(20, NULL);
    gIsSubBgCaptureSetUp = 0;
    SetupSoundGroup(2, 0);
    FlushAndDisableG3x();
    if ((gSaveCache.mValueTableBlock.mDefaultsPackedFlags & VALUE_TABLE_BLOCK_FLAG_DEFAULTS_PACKED) == 0) {
        PackRecordDefaultValues();
        gIsValueTableWriteRequested = 1;
        gSaveCache.mValueTableBlock.mDefaultsPackedFlags |= VALUE_TABLE_BLOCK_FLAG_DEFAULTS_PACKED;
    }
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
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x108;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    SetMainBg1Scroll(0, 0);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x4208;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    SetMainBg2Scroll(0, 0);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x4408;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    SetMainBg3Scroll(0, 0);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 0x200);
    GX_LoadBGPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE01_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER01_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER02_NSC_BIN, BG2_SCR_U8() + 0x800);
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
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON03_NSC_BIN, G2S_GetBG0ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON_FRAME03_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, SUB_BG3_SCR_U8() + 0x800);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER12_NSC_BIN, SUB_BG2_SCR_U8() + 0x1000);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 0x200);
    GXS_LoadOBJPltt(paletteData, 0, 0x200);
    FreeBlockIfNotNull(paletteData);
    targetBuffer = SUB_BG1_CHAR_U8();
    SetupTextTargetsAndClearMap(targetBuffer, 0, 0, SUB_BG1_SCR_U16(), 0, 0x20, 0x20);
    targetBuffer = BG0_CHAR_U8();
    SetupTextTargetsAndClearMap(targetBuffer, 0, 0, BG0_SCR_U16(), 0x264, 0x18, 4);
    RenderTextToScreenMap(0x88, 0, 0, 1, 0);
    mTimer = 0x1e0;
    for (i = 0; i < 4; i++) {
        mEntryTabs[i].InitEntryTab(i, 1);
    }
    targetBuffer = SUB_BG0_SCR_U8();
    subBg2Screen = SUB_BG2_SCR_U8();
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x4018;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4c08;
    copyDestination = SUB_BG0_SCR_U8() + 0x800;
    MIi_CpuCopy16(targetBuffer + gCurrentEntryIndex * 0x800, copyDestination, 0x800);
    if (gPlainEntryCounts[gCurrentEntryIndex] == 5) {
        copyDestination = SUB_BG2_SCR_U8() + 0x800;
        MIi_CpuCopy16(subBg2Screen, copyDestination, 0x800);
    } else {
        copyDestination = SUB_BG2_SCR_U8() + 0x800;
        MIi_CpuCopy16(subBg2Screen + 0x800, copyDestination, 0x800);
    }
    MIi_CpuClear16(0x3ff, G2S_GetBG0ScrPtr(), 0x800);
    MIi_CpuClear16(0x3ff, G2S_GetBG2ScrPtr(), 0x800);
    RefreshEntryScrollAndPalettes();
    mPopupMenu.InitButtonsForSlot(gOwnParticipantIndex);
    mState = PLAIN_ENTRY_PICK_STATE_SLIDE_IN_TABS;
    mScrollFixedPos.mX = 0;
    mScrollFixedPos.mY = 0;
    mScrollTargetFixedPos.mX = 0x100000;
    mScrollTargetFixedPos.mY = 0;
    SetSubBg0Scroll(mScrollFixedPos.mX / 0x1000, 0);
    SetSubBg2Scroll(mScrollFixedPos.mX / 0x1000, 0);
    mSelectedTimer = 0;
    mSelectedIndex = gCurrentEntryIndex;
    mChoiceLatch = FALSE;
    gMainDispcntFlags = 15;
    gSubDispcntFlags = 29;
    SetIrqsPerFrame(1);
    if (gIsWindowFadePending != 0) {
        SetActiveObjectFade(&gWindowFade);
    }
    gIsWindowFadePending = 0;
    StopAndStartOutputEffect();
    StartMusicOrStopIfNegative(18);
    mBackButton.InitBackButton(0xe8, 0xaa, 1, 0);
    mCornerBadge.InitCornerBadge(0xc8, 8, 1, 0);
    mIsMenuOpen = FALSE;
    mWriteMessageTimer = 0;
    gSceneHooks = &gBgVBlankWriter;
    return 1;
}

void PlainEntryPickScreen::RefreshScroll() {
    switch (gCurrentEntryIndex) {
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

void PlainEntryPickScreen::RefreshEntryScrollAndPalettes() {
    RefreshScroll();
    SetSubBg0Scroll(mScrollX, mScrollY);
    if (gPlainEntryCounts[gCurrentEntryIndex] == 5) {
        SetSubBg2Scroll(0, 0);
    } else {
        SetSubBg2Scroll(0x100, 0);
    }
    LoadSubBgPalettes();
}

void PlainEntryPickScreen::LoadPickedCellPalette(s32 recordIndex) {
    void *paletteData;
    switch (recordIndex / 9) {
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
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MG_BG_MGICONS_VARIETY_NCL_BIN);
            break;
    }
    FlushCacheRangeOrAll(paletteData, 0x200);
    s32 paletteRow = gPlainCellPaletteRows[recordIndex / 9][recordIndex % 9];
    GXS_LoadBGPltt((u8 *) paletteData + paletteRow * 64 + 32, paletteRow * 32 + 224, 32);
    FreeBlockIfNotNull(paletteData);
}

const s32 gPlainCellPaletteRows[4][9] = {
    {0, 1, 2, 3, 4, -1, -2, -1, 0},
    {0, 1, 2, 3, 5, -1, -2, -1, 0},
    {1, 2, 6, -1, -1, -1, -2, -1, 0},
    {0, 1, 2, 3, 5, -1, -2, -1, 0},
};

BgVBlankWriter gBgVBlankWriter;

static inline BOOL IsMoveStateSet(s32 value) {
    return value != 0;
}

s32 PlainEntryPickScreen::AdvanceOnExecute() {
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return 1;
    }
    if (gIsValueTableWriteRequested == 1) {
        TryWriteRequestedValueTable();
        return 1;
    }
    if (mWriteMessageTimer > 0) {
        mWriteMessageTimer--;
        if (mWriteMessageTimer == 0) {
            RenderTextToScreenMap(136, 0, 0, 1, 0);
            gEndFadeRequestBlocked = 0;
            gSleepFlags &= ~0x10;
        }
    }
    if (mIsMenuOpen == 1) {
        AdvancePopupMenu();
    } else {
        switch (mState) {
            case PLAIN_ENTRY_PICK_STATE_SLIDE_IN_TABS: {
                for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
                    mEntryTabs[entryIndex].AdvanceSlideIn();
                }
                s32 isLastTabAtTarget =
                    (ComputePairDifference(&mEntryTabs[3].mPos, &mEntryTabs[3].mTargetPos.mX)).ComputeLengthSquared() ==
                    0;
                if (isLastTabAtTarget != 0) {
                    mState = PLAIN_ENTRY_PICK_STATE_SCROLL_SUB;
                    mBackButton.mIsShown = TRUE;
                    mCornerBadge.mIsShown = TRUE;
                }
                return 1;
            }
            case PLAIN_ENTRY_PICK_STATE_SCROLL_SUB:
                mBackButton.UpdateItem();
                mCornerBadge.UpdateItem();
                mScrollFixedPos.ApproachTarget(&mScrollTargetFixedPos, 0x400, 0x20000, 0x800);
                if ((!IsMoveStateSet(mBackButton.mMoveState)) == 1 && (!IsMoveStateSet(mCornerBadge.mMoveState)) == 1 &&
                    mScrollFixedPos.mX == mScrollTargetFixedPos.mX) {
                    mState = PLAIN_ENTRY_PICK_STATE_TO_INPUT;
                    SetSubBg0Scroll(mScrollX, mScrollY);
                    if (gPlainEntryCounts[gCurrentEntryIndex] == 5) {
                        SetSubBg2Scroll(0, 0);
                    } else {
                        SetSubBg2Scroll(0x100, 0);
                    }
                    gBgVBlankWriter.mSubBgControlRequested = 1;
                } else {
                    SetSubBg0Scroll(mScrollFixedPos.mX / 0x1000, 0);
                    SetSubBg2Scroll(mScrollFixedPos.mX / 0x1000, 0);
                }
                return 1;
            case PLAIN_ENTRY_PICK_STATE_TO_INPUT:
                mState = PLAIN_ENTRY_PICK_STATE_INPUT;
                return 1;
            case PLAIN_ENTRY_PICK_STATE_INPUT:
            default:
                break;
        }
        mBackButton.UpdateItem();
        mCornerBadge.UpdateItem();
        if (mChoiceLatch == 0 && GetStartPressedBit(0) != 0) {
            mIsMenuOpen = TRUE;
            mPopupMenu.Open(1);
        } else {
            if (mTimer > 0) {
                mTimer--;
                if (mTimer == 0) {
                    ClearTimerAndPrintEntryMessage(gCurrentEntryIndex);
                }
            }
            if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits != 0) {
                StartSound(NCS_SE_SYS_BUZZER);
            }
            AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            AdvanceRandomAndSetCaller();
            NopBeforeEntrySelection();
            UpdateEntrySelection();
            UpdateCellPick();
            RequestObjectIfBackPressed();
        }
    }
    return 1;
}

s32 PlainEntryPickScreen::DrawObject() {
    if (mIsMenuOpen == 1) {
        DrawMenuWrapper();
    } else {
        DrawTabsAndWidgets();
    }
    return 1;
}

BgVBlankWriter::BgVBlankWriter() {
    mSubBgPalette = NULL;
    mNextWrite = VBLANK_WRITE_NONE;
    mSubBgControlRequested = 0;
}

BgVBlankWriter::~BgVBlankWriter() {
    FreeSubBgPaletteAndClearPointer();
}

void BgVBlankWriter::UploadSubBgPalette() {
    if (mSubBgPalette == NULL) {
        return;
    }
    GXS_LoadBGPltt(mSubBgPalette, 0, 0x200);
}

void BgVBlankWriter::FreeSubBgPaletteAndClearPointer() {
    if (mSubBgPalette == NULL) {
        return;
    }
    FreeBlockIfNotNull(mSubBgPalette);
    mSubBgPalette = NULL;
}

void BgVBlankWriter::CopyBgPalettesAndFlush() {
    MIi_CpuCopy32(BG_PLTT_PTR, mSavedBgPalettes, 0x200);
    MIi_CpuCopy32(SUB_BG_PLTT_PTR, (u8 *) mSavedBgPalettes + 0x200, 0x200);
    FlushCacheRangeOrAll(mSavedBgPalettes, 0x400);
}

void BgVBlankWriter::UploadMainAndSubBgPalettes() {
    GX_LoadBGPltt(mSavedBgPalettes, 0, 0x200);
    GXS_LoadBGPltt((u8 *) mSavedBgPalettes + 0x200, 0, 0x200);
}

void BgVBlankWriter::RequestVBlankWrite(s32 nextWrite) {
    mNextWrite = nextWrite;
    if (nextWrite != VBLANK_WRITE_SAVE_PALETTES_AND_CONTROL) {
        return;
    }
    if (mSubBgPalette != NULL) {
        FreeBlockIfNotNull(mSubBgPalette);
    }
    mSubBgPalette = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
}

static inline SubBg2Control ReadSubBg2Control() {
    SubBg2Control subBg2Control;  // PORT: no copy constructor from volatile
    subBg2Control.mRaw = reg_G2S_DB_BG2CNT;
    return subBg2Control;
}

BOOL BgVBlankWriter::TryContinueVBlankWrite() {
    switch (mNextWrite) {
        case VBLANK_WRITE_SAVE_PALETTES_AND_CONTROL:
            CopyBgPalettesAndFlush();
            UploadSubBgPalette();
        case VBLANK_WRITE_SAVE_CONTROL: {  // PORT: braces, a jump may not skip an initializer
            SubBg2Control subBg2Control = ReadSubBg2Control();
            mSavedSubBg2Control = subBg2Control;
            reg_G2S_DB_BG2CNT =
                mSavedSubBg2Control.mUnk_07 << 7 | reg_G2S_DB_BG2CNT & 0x43 | 0x600 | mSavedSubBg2Control.mUnk_02 << 2;
            break;
        }
        case VBLANK_WRITE_RESTORE_PALETTES_CONTROL:
            UploadMainAndSubBgPalettes();
        case VBLANK_WRITE_RESTORE_CONTROL:
            reg_G2S_DB_BG2CNT = mSavedSubBg2Control.mUnk_0e << 14 | reg_G2S_DB_BG2CNT & 0x43 |
                                mSavedSubBg2Control.mUnk_07 << 7 | mSavedSubBg2Control.mUnk_08 << 8 |
                                mSavedSubBg2Control.mUnk_02 << 2;
            break;
    }
    mNextWrite = VBLANK_WRITE_NONE;
    return TRUE;
}

s32 BgVBlankWriter::UpdateOnVBlank() {
    if (mSubBgControlRequested != 0) {
        reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0xc818;
        reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4408;
        mSubBgControlRequested = 0;
    }
    return 1;
}

void PlainEntryPickScreen::DrawTabsAndWidgets() {
    for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
        mEntryTabs[entryIndex].DrawTab(entryIndex == mSelectedIndex);
    }
    mBackButton.DrawItem();
    mCornerBadge.DrawItem();
}

u8 PlainEntryPickScreen::DrawMenuWrapper() {
    return mPopupMenu.DrawMenu();
}

void PlainEntryPickScreen::NotifyEndRequested() {}

void PlainEntryPickScreen::ClearTimerAndPrintEntryMessage(s32 entryIndex) {
    mTimer = 0;
    s32 messageIndex = -1;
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
            messageIndex = 124;
            break;
    }
    if (messageIndex < 0) {
        return;
    }
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
}

void PlainEntryPickScreen::NopBeforeEntrySelection() {}

void PlainEntryPickScreen::LoadSubBgPalettes() {
    s32 rowIndex;
    void *firstPalette;
    void *paletteData;
    paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    firstPalette = paletteData;
    FlushCacheRangeOrAll(firstPalette, 0x200);
    GXS_LoadBGPltt(firstPalette, 0, 224);
    FreeBlockIfNotNull(firstPalette);
    switch (gCurrentEntryIndex) {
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
            paletteData = LoadFileToHeapAndStoreCache(FILE_MG_MENU_COMMON_D_2D_MG_BG_MGICONS_VARIETY_NCL_BIN);
            break;
    }

    FlushCacheRangeOrAll(paletteData, 0x200);
    for (rowIndex = 0; rowIndex < 8; rowIndex++) {
        GXS_LoadBGPltt((u8 *) paletteData + rowIndex * 64, 224 + rowIndex * 32, 32);
    }

    FreeBlockIfNotNull(paletteData);
}

void PlainEntryPickScreen::AdvancePopupMenu() {
    if (mPopupMenu.UpdateMenu() == 0) {
        mIsMenuOpen = FALSE;
    }
}

static inline BOOL IsTouchRecordDownChangedForSelection(s32 touchIndex) {
    BOOL isDownAndChanged = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            isDownAndChanged = TRUE;
        }
    }
    return isDownAndChanged;
}

void PlainEntryPickScreen::UpdateEntrySelection() {
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return;
    }
    if (mChoiceLatch != 0) {
        return;
    }
    if (mSelectedTimer > 0) {
        mSelectedTimer--;
        if (mSelectedTimer == 0 && mSelectedIndex != gCurrentEntryIndex) {
            gCurrentEntryIndex = mSelectedIndex;
            RefreshEntryScrollAndPalettes();
            ClearTimerAndPrintEntryMessage(gCurrentEntryIndex);
            mSelectedTimer = FRAMES_PER_SECOND / 2;
        }
    }
    if (IsTouchRecordDownChangedForSelection(0) || (mSelectedTimer <= 0 && gTouchRecords[0].mDown != 0)) {
        for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
            if (gCurrentEntryIndex != entryIndex && gTouchRecords[0].mX <= 80 &&
                gTouchRecords[0].mY >= 2 + entryIndex * 48 && gTouchRecords[0].mY <= 46 + entryIndex * 48) {
                gCurrentEntryIndex = entryIndex;
                mSelectedIndex = entryIndex;
                StartSound(NCS_SE_SYS_CURSOR);
                RefreshEntryScrollAndPalettes();
                ClearTimerAndPrintEntryMessage(gCurrentEntryIndex);
                mSelectedTimer = FRAMES_PER_SECOND / 2;
            }
        }
    } else if (mSelectedTimer > 0 && gTouchRecords[0].mDown != 0) {
        for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
            if (mSelectedIndex != entryIndex && gTouchRecords[0].mX <= 80 &&
                gTouchRecords[0].mY >= 2 + entryIndex * 48 && gTouchRecords[0].mY <= 46 + entryIndex * 48) {
                mSelectedIndex = entryIndex;
                StartSound(NCS_SE_SYS_CURSOR);
                mSelectedTimer = FRAMES_PER_SECOND / 2;
            }
        }
    }
}

static inline BOOL IsTouchRecordDownChangedForCell(s32 touchIndex) {
    BOOL isDownAndChanged;
    if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
        isDownAndChanged = TRUE;
    } else {
        isDownAndChanged = FALSE;
    }
    return isDownAndChanged;
}

void PlainEntryPickScreen::UpdateCellPick() {
    s32 recordIndex;
    s32 rowIndex;
    s32 columnIndex;

    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return;
    }
    if (mChoiceLatch != 0) {
        return;
    }
    recordIndex = -1;
    if (IsTouchRecordDownChangedForCell(0)) {
        for (rowIndex = 0; rowIndex < 3; rowIndex++) {
            for (columnIndex = 0; columnIndex < 3; columnIndex++) {
                if (gPlainEntryCounts[gCurrentEntryIndex] == 5) {
                    if (gTouchRecords[0].mX >= 88 + columnIndex * 56 && gTouchRecords[0].mX < 136 + columnIndex * 56 &&
                        gTouchRecords[0].mY >= 48 + rowIndex * 56 && gTouchRecords[0].mY < 96 + rowIndex * 56) {
                        if (columnIndex + rowIndex * 3 >= gPlainEntryCounts[gCurrentEntryIndex]) {
                            return;
                        }
                        recordIndex = columnIndex + (gCurrentEntryIndex * 9 + rowIndex * 3);
                    }
                } else {
                    if (gTouchRecords[0].mX >= 88 + columnIndex * 56 && gTouchRecords[0].mX < 136 + columnIndex * 56 &&
                        gTouchRecords[0].mY >= 72 + rowIndex * 56 && gTouchRecords[0].mY < 120 + rowIndex * 56) {
                        if (columnIndex + rowIndex * 3 >= gPlainEntryCounts[gCurrentEntryIndex]) {
                            return;
                        }
                        recordIndex = columnIndex + (gCurrentEntryIndex * 9 + rowIndex * 3);
                    }
                }
            }
        }
    }
    if (recordIndex < 0) {
        return;
    }
    gPickedPlainRecordIndex = recordIndex;
    PlainEntryCell *record = &gPlainEntryCells[recordIndex];
    gPickedPlainEntryCell = *record;
    gFirstTextIndex = gPickedPlainEntryCell.mFirstTextIndex;
    gSecondTextIndex = gPickedPlainEntryCell.mSecondTextIndex;
    gPickedPlainEntryKind = (*&gPickedPlainEntryCell).mKind;
    gPickedTableIndex = (*&gPickedPlainEntryCell).mTableIndex;
    RequestObjectIfChangedWithValue(337, 0, 0);
    LoadPickedCellPalette(recordIndex);
    StartSound(NCS_SE_SYS_DECIDE);
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    StopMusic(30);
    mChoiceLatch = TRUE;
    gIsWindowFadePending = 1;
}

void PlainEntryPickScreen::RequestObjectIfBackPressed() {
    if (mBackButton.TryTakeBackPress(-1) == 0) {
        return;
    }
    SetObjectFadeActiveAndStopped();
    RequestObjectIfChangedWithValue(328, 0, 0);
    StopMusic(30);
    mChoiceLatch = TRUE;
}

void NopPickedPlainRecord(s32 recordIndex) {}

BOOL PlainEntryPickScreen::TryWriteRequestedValueTable() {
    if (gIsValueTableWriteRequested == 1 && gLastSetObjectFade->IsFadeClear() != 0) {
        gSleepFlags |= 0x10;
        RenderTextToScreenMap(137, 0, 0, 1, 0);
        BOOL isWritten = TryWriteValueTableBlock(&gSaveCache.mValueTableBlock);
        gIsValueTableWriteRequested = 0;
        if (isWritten != 0) {
            mWriteMessageTimer = FRAMES_PER_SECOND;
        } else {
            ShowTextScreenAndRestoreLcd(164, 4, 0);
        }
        return isWritten;
    }
    return TRUE;
}

BgScrollPopupMenu::BgScrollPopupMenu() {}

BgScrollPopupMenu::~BgScrollPopupMenu() {}

void BgScrollPopupMenu::SaveScreenState() {
    mSavedMainDispcntFlags = gMainDispcntFlags;
    mSavedSubDispcntFlags = gSubDispcntFlags;
    gMainDispcntFlags = 24;
    gSubDispcntFlags = 24;
    gBgVBlankWriter.RequestVBlankWrite(VBLANK_WRITE_SAVE_CONTROL);
    mSavedMainBg2ScrollX = gMainBg2ScrollX;
    mSavedMainBg2ScrollY = gMainBg2ScrollY;
    mSavedMainBg3ScrollX = gMainBg3ScrollX;
    mSavedMainBg3ScrollY = gMainBg3ScrollY;
    mSavedSubBg2ScrollX = gSubBg2ScrollX;
    mSavedSubBg2ScrollY = gSubBg2ScrollY;
    mSavedSubBg3ScrollX = gSubBg3ScrollX;
    mSavedSubBg3ScrollY = gSubBg3ScrollY;
    SetMainBg2Scroll(256, 0);
    SetMainBg3Scroll(256, 0);
    SetSubBg2Scroll(0, 0);
    SetSubBg3Scroll(256, 0);
    mSavedMessageIndex = gRenderedTextIndex;
}

BOOL BgScrollPopupMenu::TryRestoreScreenState(s32 menuState) {
    gBgVBlankWriter.RequestVBlankWrite(VBLANK_WRITE_RESTORE_CONTROL);
    SetMainBg2Scroll(mSavedMainBg2ScrollX, mSavedMainBg2ScrollY);
    SetMainBg3Scroll(mSavedMainBg3ScrollX, mSavedMainBg3ScrollY);
    SetSubBg2Scroll(mSavedSubBg2ScrollX, mSavedSubBg2ScrollY);
    SetSubBg3Scroll(mSavedSubBg3ScrollX, mSavedSubBg3ScrollY);
    PrintSubScreenMessage(mSavedMessageIndex);
    PrintMainScreenMessage(mSavedMessageIndex);
    gMainDispcntFlags = mSavedMainDispcntFlags;
    gSubDispcntFlags = mSavedSubDispcntFlags;
    return TRUE;
}

void BgScrollPopupMenu::PrintMainScreenMessage(s32 messageIndex) {
    SetTextTargets(BG0_CHAR_U8(), 0, 0, BG0_SCR_U16(), 612, 24, 4);
    RenderTextToScreenMap(messageIndex, 0, 0, 1, 0);
    gMainDispcntFlags |= 5;
}

void BgScrollPopupMenu::PrintSubScreenMessage(s32 messageIndex) {
    u16 mapOffset;
    if (messageIndex == 161) {
        mapOffset = 96;
    } else {
        mapOffset = 128;
    }
    SetTextTargets(SUB_BG1_CHAR_U8(), 0, 0, SUB_BG1_SCR_U16(), 0, 32, 32);
    RenderTextToScreenMap(messageIndex, 0, mapOffset, 1, 0);
    gSubDispcntFlags |= 6;
}

void BgScrollPopupMenu::HideMainScreenMessage() {
    gMainDispcntFlags &= ~5;
}

void BgScrollPopupMenu::HideSubScreenMessage() {
    gSubDispcntFlags &= ~6;
}

void PlainEntryPickPopupMenu::SaveScreenState() {
    BgScrollPopupMenu::SaveScreenState();
    gBgVBlankWriter.RequestVBlankWrite(VBLANK_WRITE_SAVE_PALETTES_AND_CONTROL);
    gUnreadIsPopupScreenSaved = 1;
}

BOOL PlainEntryPickPopupMenu::TryRestoreScreenState(s32 menuState) {
    BgScrollPopupMenu::TryRestoreScreenState(menuState);
    gBgVBlankWriter.RequestVBlankWrite(VBLANK_WRITE_RESTORE_PALETTES_CONTROL);
    gUnreadIsPopupScreenSaved = 0;
    return TRUE;
}

void PlainEntryTab::InitEntryTab(s32 index, s32 isSlidingIn) {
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

void PlainEntryTab::AdvanceSlideIn() {
    if (mTimer > 0) {
        mTimer--;
        return;
    }
    mPos.ApproachTarget(&mTargetPos, 0x400, mSpeedPerCall, 0x800);
}

void PlainEntryTab::DrawTab(BOOL isSelected) {
    s32 imagePairIndex = mIndex;
    if (imagePairIndex == 3) {
        imagePairIndex = 4;
    }
    if (isSelected != 0) {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[imagePairIndex * 2 + 87], mPos.mX / 0x1000, mPos.mY / 0x1000,
                                    -1, 0);
        return;
    }
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[imagePairIndex * 2 + 86], mPos.mX / 0x1000, mPos.mY / 0x1000, -1,
                                0);
}

ProcessKind gPlainEntryPickScreenRecord = {CreatePlainEntryPickScreen, 0x153, 0x153};
const s32 gPlainEntryCounts[4] = {5, 5, 3, 5};
