#include "coop.h"  // PORT: coop
#include "ov000/sub_screen.h"
#include "registers.h"
#include "ov000/sub_screen_panel.h"
#include "types.h"
#include "main/frame_counter.h"
#include "ov052/settings_screen.h"
#include "ov011/slot_player_state.h"
#include "main/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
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
#include "ov000/sub_screen_panel_entries.h"
#include "main/touch_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "ov052/sub_screen_panel_box_oam_entries.h"
#include "ov054/world_and_node_kind_decimal_digit_oam_entries.h"
#include "main/sub_screen_animation.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/sound_requests.h"
#include "main/rect_records.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov000/tile_map_view_display_layers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "particle_system.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"

// Per slot: the state that selects the draw and advance handler.
s32 gSubScreenStateBySlot[2];
u8 gSlotEntrySetupPending[2];
u8 gUnreadSlotEntry[2];
u32 *gSubObjPaletteData;
u32 *gSubObjGraphicsData;
u32 *gMenuOptionGraphicsData;
u32 *gMenuOptionPaletteData;
u32 *gTenPaletteData;
u32 gSubObjGraphicsSize;
u32 gSubObjPaletteSize;
u32 gMenuOptionGraphicsSize;
u32 gMenuOptionPaletteSize;
u32 gTenPaletteSize;

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind ? 1 : 0;
}

static inline BOOL IsCourseBannerFlagsClear(void) {
    return gCourseGateFlags == 0;
}

static inline s32 GetLoopSlotCount(void) {
    return IsLinkSessionActive() ? 2 : 1;
}

SubScreen::SubScreen() {}

SubScreen::~SubScreen() {}

void SubScreen::InitSubScreen() {
    s32 slot;

    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1f00;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG1OFS = 0;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG3OFS = 0;
    for (slot = 0; slot < GetLoopSlotCount(); slot++) {
        gSubScreenStateBySlot[slot] = 0;
        LoadSubScreenGraphics(slot);
    }
    if (coop_campaign()) {  // PORT: coop
        gBoxStates[1] = 0;
        gBoxStateTimers[1] = 90;
        gBoxAngles[1] = 0;
        gBoxYOffsets[1] = 0;
    }
    gSelectionScreenState = 0;
    gSubBgScrollHorizontal = 0;
}

void SubScreen::LoadSubScreenGraphics(s32 slot) {
    mPanel.LoadSubScreenGraphics(slot);
}

void SubScreen::AdvanceSubScreen() {
    static SubScreenFn v1[1] = {&SubScreen::AdvanceButtonStateUnlessZero};
    static SubScreenFn menuOpenHandlers[10] = {
        &SubScreen::AdvanceBySelectionStateAndCopyState, &SubScreen::InitSelectionRowsAndCopyState,
        &SubScreen::AdvanceRowsOrScrollAndCopyState,     &SubScreen::AdvanceSelectionInputAndCopyState,
        &SubScreen::AdvanceBySelectionStateAndCopyState, &SubScreen::AdvanceBySelectionStateAndCopyState,
        &SubScreen::AdvanceBySelectionStateAndCopyState, &SubScreen::AdvanceBySelectionStateAndCopyState,
        &SubScreen::UploadGameShowBgsAndCopyState,       &SubScreen::AdvanceRowsOrScrollAndCopyState};
    s32 slot;

    for (slot = 0; slot < GetLoopSlotCount(); slot++) {
        if (gMenuOpen == 0) {
            (this->*v1[gSubScreenStateBySlot[slot]])(slot);
        } else if (gSubScreenStateBySlot[slot] != 0) {
            (this->*menuOpenHandlers[gSubScreenStateBySlot[slot] - 1])(slot);
            UploadSubObjPalettes(&mPanel);
        }
    }
    if (coop_campaign() && gMenuOpen == 0) mPanel.RefreshSlotPanel(1);  // PORT: coop, his stored item
}

// The early return does not run: the only table entry that calls this is used when gMenuOpen is 0.
void SubScreen::AdvanceButtonStateUnlessZero(s32 slot) {
    if (gMenuOpen != 0 && mPanel.mButtonState[slot] == 0) {
        return;
    }
    mPanel.AdvanceButtonState(slot);
}

void SubScreen::DrawSubScreen() {
    static SubScreenFn v1[11] = {&SubScreen::DrawByButtonStateWrapper, &SubScreen::DrawByButtonStateWrapper,
                                 &SubScreen::DrawSelectionRowsWrapper, &SubScreen::DrawSelectionRowsWrapper,
                                 &SubScreen::DrawSelectionRowsWrapper, &SubScreen::DrawSelectionRowsWrapper,
                                 &SubScreen::DrawSelectionRowsWrapper, &SubScreen::DrawSelectionRowsWrapper,
                                 &SubScreen::DrawSelectionRowsWrapper, &SubScreen::DrawByButtonStateWrapper,
                                 &SubScreen::DrawByButtonStateWrapper};
    s32 slot;

    for (slot = 0; slot < GetLoopSlotCount(); slot++) {
        (this->*v1[gSubScreenStateBySlot[slot]])(slot);
    }
}
