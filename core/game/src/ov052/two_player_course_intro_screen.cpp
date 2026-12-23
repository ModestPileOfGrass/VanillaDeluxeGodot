#include "ov052/two_player_course_intro_screen.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/sound_requests.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "main/smoothed_value.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "overlay_ids.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "ov052/file_table_slot3_oam_entries.h"

ProcessKind gTwoPlayerCourseIntroScreenKind = {CreateTwoPlayerCourseIntroScreen, 0xf, 0x16};
u16 gBackgroundPalette[2];

void ReleaseAlternateFilesAndResetTempo(void) {
    NopCourseScene();
    LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 0);
    ReleaseAllSlotFiles(gAlternateFileSlots, 0x80);
    TrySetTempoRatio(0x100);
}

void ReleaseMainScreenOverlaysAndFiles(void) {
    ReleaseAllSlotFiles(gFileSlots, 0x80);
    UnloadArchiveSlot(0);
    UnloadArchiveSlot(7);
    LoadedFile *block = GetEmitterResourceFile();
    if (block != NULL) {
        FreeBlockIfNotNull(block);
    }
    UnloadArchiveSlot(9);
    DeleteArchiveHeap();
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV022_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV032_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV042_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV020_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV053_ID);
    SetFileLoadLevelToStreamed();
}

Process *CreateTwoPlayerCourseIntroScreen(void) {
    return new TwoPlayerCourseIntroScreen();
}

TwoPlayerCourseIntroScreen::TwoPlayerCourseIntroScreen() {}

TwoPlayerCourseIntroScreen::~TwoPlayerCourseIntroScreen() {}

s32 TwoPlayerCourseIntroScreen::TryInitOnCreate() {
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1000;
    gDispcntLayerBits = 0x10;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 3;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    GX_LoadBGPltt(gBackgroundPalette, 0, 2);
    GXS_LoadBGPltt(gBackgroundPalette, 0, 2);
    gIsAlternateFileSlotsActive = 1;
    gLayoutFiles[0] = (LayoutFile *) AcquireHeapFileInActiveSlots(0xc00a078e, 0);
    LoadCompressedFileInto(0xc009078d, OBJ_VRAM_PTR);
    LoadMainObjPalette(0xc015075e, 0, 1);
    GX_SetBankForSubOBJ(0x100);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1000;
    gUnreadSetByTwoPlayerIntro = 0x10;
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    mShownFrames = 0;
    gTransitionFrameCountOverride = 0x10;
    RunOrQueueCallbackWithStage((void (*)(s32)) LoadEntryArchiveSlot, 0, 10, 2);
    return TRUE;
}

s32 TwoPlayerCourseIntroScreen::Release() {
    ReleaseAllSlotFiles(gAlternateFileSlots, 0x80);
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    ClearOwnSyncBitWrapper(0);
    ToggleSeqIdOverride();
    return TRUE;
}

void TwoPlayerCourseIntroScreen::NotifyEndRequested() {}

s32 TwoPlayerCourseIntroScreen::DrawObject() {
    if (gParticipantCharacterIndices[gOwnParticipantIndex] == 0) {
        AddMainOamEntriesAtEntryPos(0, gFileTableSlot3Tables0Entry0, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    } else {
        AddMainOamEntriesAtEntryPos(1, gFileTableSlot3Tables0Entry1, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    }
    AddMainOamEntriesAtEntryPos(2, gFileTableSlot3Tables0Entry2, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    return TRUE;
}

s32 TwoPlayerCourseIntroScreen::AdvanceOnExecute() {
    if (mShownFrames < 0x70) {
        mShownFrames++;
    }
    if (IsQueuedCallbackDone(-1) != 0 && mShownFrames >= 0x70) {
        SetOwnSyncBitWrapper(0);
    }
    if (DoesAllHaveSyncBitWrapper(0) != 0) {
        RequestObjectAndFadeOut(3, mCreationParam);
    }
    return TRUE;
}
