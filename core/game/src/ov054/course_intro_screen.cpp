#include "ov054/course_intro_screen.h"
#include "main/save_blocks.h"
#include "parent_start_and_heap_forwarding.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov054/course_intro_digit_oam_entries.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "main/sub_screen_animation.h"
#include "main/system_init_and_sleep.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/view_bounds_checks.h"
#include "registers.h"
#include "vram_load_2d_graphics.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "texture_vram_key_and_range_save.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "tick_counter.h"

ProcessKind gCourseIntroScreenKind = {CreateCourseIntroScreen, 0xd, 0x14};
OamSourceEntry *gDigitEntries[10] = {&gDigit0Entry, &gDigit1Entry, &gDigit2Entry, &gDigit3Entry, &gDigit4Entry,
                                     &gDigit5Entry, &gDigit6Entry, &gDigit7Entry, &gDigit8Entry, &gDigit9Entry};

OamSourceEntry *gCourseIntroEntriesByNodeKind[24] = {
    gCourseIntroEntriesByNodeKind0,  gCourseIntroEntriesByNodeKind1,  gCourseIntroEntriesByNodeKind2,
    gCourseIntroEntriesByNodeKind3,  gCourseIntroEntriesByNodeKind4,  gCourseIntroEntriesByNodeKind5,
    gCourseIntroEntriesByNodeKind6,  gCourseIntroEntriesByNodeKind7,  gCourseIntroEntriesByNodeKind8,
    gCourseIntroEntriesByNodeKind9,  gCourseIntroEntriesByNodeKind10, gCourseIntroEntriesByNodeKind11,
    gCourseIntroEntriesByNodeKind12, gCourseIntroEntriesByNodeKind13, gCourseIntroEntriesByNodeKind14,
    gCourseIntroEntriesByNodeKind0,  gCourseIntroEntriesByNodeKind16, gCourseIntroEntriesByNodeKind0,
    gCourseIntroEntriesByNodeKind0,  gCourseIntroEntriesByNodeKind0,  gCourseIntroEntriesByNodeKind0,
    gCourseIntroEntriesByNodeKind21, gCourseIntroEntriesByNodeKind22, gCourseIntroEntriesByNodeKind0};
u16 gCourseIntroSubBgPalette[2];
u16 gCourseIntroMainBgPalette[2];

void RunCourseLoadThread(CourseIntroScreen *courseIntroScreen) {
    courseIntroScreen->LoadCourseFiles();
    SetupCourseEntries(courseIntroScreen->mCreationParam);
}

Process *CreateCourseIntroScreen(void) {
    return new CourseIntroScreen();
}

CourseIntroScreen::CourseIntroScreen() {}

CourseIntroScreen::~CourseIntroScreen() {}

s32 CourseIntroScreen::TryInitOnCreate() {
    gSleepFlags |= 0x20;
    gSoundRequestBlockFlags |= 1;
    reg_GX_POWCNT = (reg_GX_POWCNT & ~0x20e) | 0x20e;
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
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1000;
    gDispcntLayerBits = 0x10;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 3;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    GX_LoadBGPltt(gCourseIntroMainBgPalette, 0, 2);
    void *layoutFile = LoadFileToHeapAndStoreCache(FILE_UISTUDIO_UI_O_1P_COURSE_DEMO_U_BNCL);
    u32 heapBlockSize = GetHeapBlockSize(gMainHeap, layoutFile);
    mLayoutFileCopy = AllocFromHeapEx(gMainHeap, heapBlockSize, -4);
    MI_CpuCopy8(layoutFile, mLayoutFileCopy, heapBlockSize);
    FreeBlockIfNotNull(layoutFile);
    gLayoutFiles[0] = (LayoutFile *) mLayoutFileCopy;
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0x1c000;
    LoadFileTableToObjVramOnce(2);
    void *paletteBuffer = AllocBufferFromCurrentHeap(0x200);
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_1P_COURSE_IN_DEMO_O_U_NCL_BIN, paletteBuffer);
    FlushCacheRangeOrAll(paletteBuffer, 0x200);
    GX_LoadOBJPltt(paletteBuffer, 0, 0x200);
    ForwardFreeToCurrentHeap(paletteBuffer);
    GXS_LoadBGPltt(gCourseIntroSubBgPalette, 0, 2);
    mStartTick = OS_GetTick();
    gScreenTransitionHolder.mScreenTransition.DisableSubScreenBothSlots();
    gTransitionFrameCountOverride = 0x10;
    StartThreadOrRunDirectly((void (*)(u32)) RunCourseLoadThread, (u32) this, 0x11, NULL, 0x2000);
    return 1;
}

s32 CourseIntroScreen::Release() {
    if (TryFreeThreadStackIfTerminated() == 0) {
        return 0;
    }
    gSoundRequestBlockFlags &= ~1;
    gSleepFlags &= ~0x20;
    FreeToHeapWrapper(gMainHeap, mLayoutFileCopy);
    if (gRequestedKind != 3) {
        ReleaseOverlaysAndSlotFilesBothSets();
    }
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    return 1;
}

void CourseIntroScreen::NotifyEndRequested() {}

s32 CourseIntroScreen::DrawObject() {
    OamSourceEntry entryCopy[7];
    AddMainOamEntriesAtEntryPos(30, gCourseIntroEntriesByWorld[gSaveCache.mWorldIndex], 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    AddMainOamEntriesAtEntryPos(31, gCourseIntroEntriesByNodeKind[gNodeKind], 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    AddMainOamEntriesAtEntryPos(29, gFileTableSlot2Tables0Entry26, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    OamSourceEntry *baseEntry = gCourseIntroEntriesDefault;
    if (GetSlotCharacter(0) == 1) {
        baseEntry = gCourseIntroEntriesCharacterOne;
    }
    s32 number = GetSlotLivesRemaining(0);
    s32 tensDigit = number / 10;
    MI_CpuCopy8(baseEntry, entryCopy, sizeof(entryCopy));
    entryCopy[0].mTh = gDigitEntries[number % 10]->mT;
    if (tensDigit > 0) {
        entryCopy[1].mTh = gDigitEntries[tensDigit]->mT;
    } else {
        entryCopy[1].mXh = 0x100;
    }
    AddMainOamEntriesAtEntryPos(32, entryCopy, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    return 1;
}

s32 CourseIntroScreen::AdvanceOnExecute() {
    if (OS_GetTick() - mStartTick > 0xee8f6) {
        RequestObjectAndFadeOut(3, mCreationParam);
    }
    return 1;
}
