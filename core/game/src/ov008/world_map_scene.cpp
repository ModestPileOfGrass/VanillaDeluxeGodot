#include "ov054/world_map_oam_entries.h"
#include "ov008/world_map_scene.h"
#include "autoload_3/course_node_bits.h"
#include "ov008/world_map_camera.h"
#include "ov008/world_map.h"
#include "ov008/common.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "ov008/world_select_camera.h"
#include "ov008/world_select_ring.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed12.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/touch_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sound_requests.h"
#include "main/screen_transition_process.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/line_attachment.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "main/slot_players.h"
#include "main/common.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov000/selection_rows.h"
#include "ov008/save_slot_scene.h"
#include "ov008/roaming_model.h"
#include "ov008/load_files_and_mat_texture_params.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "heap_block_free_and_resize.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/file_ids.h"
#include "main/input_repeat.h"
#include "ov000/camera_process.h"
#include "timing.h"
#include "angle.h"
#include "sequence_archive_slot_control.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_MENU_STATE,
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER,
    HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE,
    HANDLER_DRAW_ENTRIES,
};

enum {
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER2,
    HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE2,
    HANDLER_ADVANCE_MAP_STATE,
    HANDLER_DRAW_ENTRIES2,
};

enum {
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER3,
    HANDLER_NOP_STATE_HANDLER,
};

enum {
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER4,
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER5,
};

enum {
    HANDLER_INIT_SELECTION_ROWS_WRAPPER,
    HANDLER_ADVANCE_ROW_OFFSETS_OR_SCROLL_SHRINK,
    HANDLER_UPLOAD_SHOW_BGS_START_SHRINK_WRAPPER,
    HANDLER_DRAW_ENTRIES3,
};

enum {
    HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE3,
    HANDLER_ADVANCE_SELECTION_INPUT_WRAPPER,
    HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE4,
    HANDLER_ADVANCE_INITIAL_STATE,
};

enum {
    HANDLER_ADVANCE_ROW_OFFSETS_OR_SCROLL_SHRINK2,
    HANDLER_RECORD_TOUCHED_ENTRY,
    HANDLER_DRAW_ENTRIES4,
    HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE5,
    HANDLER_DRAW_SELECTION_ROWS_WRAPPER6,
};

s32 gIsWorldTouchEnabled;
WorldMapPathPosition gWorld7DragonPositions[4] = {
    {10, -0xe0000, 0, -0x16000}, {11, -0x60000, 0, -0x16000}, {12, -0x20000, 0, -0x24000}, {0}};
u8 gWorld8ScriptPair3[8] = {0x14, 0x19, 0xb, 0x20, 0x15, 0x7, 0xff, 0x0};
ProcessKind gWorldMapSceneRecord = {(Process * (*) (void) ) CreateWorldMapScene, 0x9, 0x126};
WorldMapNodePosition gWorld1KinokoPositions[8] = {{0, -0x160000, 0, -0x21000},  {8, -0x60000, 0, -0x5d000},
                                                  {10, 0xa0000, 0, -0x5d000},   {11, 0xe0000, 0, 0x23000},
                                                  {13, 0x1a0000, 0, -0x1d000},  {0x11, -0x120000, 0, -0x5d000},
                                                  {0x12, -0xa0000, 0, 0x23000}, {-1}};
u8 gMenuSubState __attribute__((aligned(4)));
WorldMapNodeExit gWorld5Node17Exits[4] = {{0x10, 0x11, 0x43}, {0x12, 0x12, 0x2}, {0x15, 0x16, 0x1}, {0xff}};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup1(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_ENTRIES                        ? &WorldMapScene::DrawEntries
           : use == HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE ? &WorldMapScene::AdvanceBySelectionScreenState
           : use == HANDLER_ADVANCE_MENU_STATE                ? &WorldMapScene::AdvanceMenuState
                                                              : &WorldMapScene::DrawSelectionRowsWrapper;
}
WorldMapNodeExit gWorld4Node18Exits[2] = {{0xa, 0x13, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld5Node19Exits[3] = {{0x10, 0x14, 0x40}, {0x17, 0x1a, 0x10}, {0xff}};
WorldMapNodeExit gWorld3Node14Exits[2] = {{0x7, 0xf, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld5Node23Exits[3] = {{0xb, 0x18, 0x42}, {0x13, 0x1a, 0x50}, {0xff}};
WorldMapPath gWorld6Paths[26] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa},
                                 {0xb},
                                 {0xc, 0x5, 0x2},
                                 {0xd},
                                 {0xe},
                                 {0xf, 0x5, 0x2},
                                 {0xf, 0x0, 0x80},
                                 {0x10, 0x5, 0x2},
                                 {0x11, 0x5, 0x2},
                                 {0x12, 0x5, 0x2},
                                 {0x13},
                                 {0x14},
                                 {0x15, 0x0, 0x40},
                                 {0x16, 0x0, 0x40},
                                 {0x17, 0x0, 0x40},
                                 {0x18, 0x0, 0x40}};
const s32 gDigitEntryIndices[2] = {0x16, 0x17};
WorldMapNodeExit gWorld5Node16Exits[4] = {{0x6, 0x10, 0x43}, {0x11, 0x11, 0x1}, {0x13, 0x14, 0x2}, {0xff}};
WorldMapNodeExit gWorld7Node8Exits[3] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0xff}};
WorldMapPathPosition gWorld6DragonPositions[6] = {{12, -0xe0000, 0, 0x32000},   {15, -0x20000, 0, -0x23000},
                                                  {0x11, 0x60000, 0, -0x19000}, {0x12, 0xe0000, 0, -0x19000},
                                                  {0x13, 0x160000, 0, 0x32000}, {0}};
WorldMapNodeExit gWorld6Node7Exits[4] = {{0x6, 0x6, 0x43}, {0x8, 0x7, 0x1}, {0x12, 0x12, 0x2}, {0xff}};
WorldMapNodeExit gWorld1Node1Exits[4] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0x11, 0x15, 0x2}, {0xff}};
s32 gTargetWorldIndex;
u8 gMenuEntryIndices[4][2] = {{0x0, 0x0}, {0xff, 0x1}, {0x1, 0x2}, {0x2, 0x3}};
WorldMapNodeExit gWorld4Node10Exits[4] = {{0x9, 0x9, 0x43}, {0xb, 0xa, 0x1}, {0x12, 0x13, 0x2}, {0xff}};
WorldMapNodeExit gWorld5Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld6Node11Exits[4] = {{0xa, 0xa, 0x42}, {0xc, 0xb, 0x1}, {0x13, 0x15, 0x40}, {0xff}};
WorldMapNodeExit gWorld1Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0x12, 0xa}, {0xff}};
WorldMapNodeExit gWorld1Node3Exits[4] = {{0x2, 0x2, 0x43}, {0xe, 0x3, 0x1}, {0x8, 0xb, 0x2}, {0xff}};
WorldMapNodeExit gWorld8Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
WorldMapNode gWorld7Nodes[18] = {
    {gWorld7Node0Exits, 0xb9, 0x0, 0x0, 0x8},   {gWorld7Node1Exits, 0x81, 0x0, 0x1, 0x9},
    {gWorld7Node2Exits, 0x90, 0x0, 0xc, 0x9},   {gWorld7Node3Exits, 0x82, 0x0, 0x2, 0x9},
    {gWorld7Node4Exits, 0x84, 0x0, 0x3, 0x9},   {gWorld7Node5Exits, 0x93, 0x0, 0xd, 0xb},
    {gWorld7Node6Exits, 0x86, 0x0, 0x4, 0x9},   {gWorld7Node7Exits, 0x87, 0x0, 0x5, 0x9},
    {gWorld7Node8Exits, 0x8e, 0x0, 0x9, 0x9},   {gWorld7Node9Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld7Node10Exits, 0x95, 0x0, 0xe, 0x1d}, {gWorld7Node11Exits, 0xb2, 0x0, 0x13, 0x8},
    {gWorld7Node12Exits, 0xb1, 0x0, 0x11, 0x8}, {gWorld7Node13Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld7Node14Exits, 0xb0, 0x0, 0x12, 0x8}, {gWorld7Node15Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld7Node16Exits, 0x8a, 0x0, 0x6, 0x9},  {gWorld7Node17Exits, 0x8d, 0x0, 0x7, 0x9}};
WorldMapNodePosition gWorld5BuildingPositions[3] = {{5, 0x20000, 0, -0x22000}, {11, 0x2a0000, 0, -0x2d000}, {-1}};
WorldMapNodeExit gWorld4Node1Exits[4] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0xd, 0xc}, {0xff}};
WorldMapNodeExit gWorld7Node17Exits[3] = {{0x10, 0x13, 0x43}, {0x9, 0x14, 0x1}, {0xff}};
WorldMapNodeExit gWorld4Node12Exits[2] = {{0x2, 0xb, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld6Node13Exits[4] = {{0x1, 0xc, 0x43}, {0x3, 0xe, 0x1}, {0xe, 0xd, 0x2}, {0xff}};
TargetHorizontalLimit gTargetHorizontalLimits[8] = {{-0x11d000, 0x220000}, {-0xdd000, 0x220000}, {-0xdd000, 0x220000},
                                                    {-0xdd000, 0x220000},  {-0xdd000, 0x2a0000}, {-0xdd000, 0x220000},
                                                    {-0xdd000, 0x1a0000},  {-0xdd000, 0xe0000}};
WorldMapNodeRevealPosition gWorld7NodePositionsAndReveals[18] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0xa, 0x0, 0x0}, {0x1, 0xa, 0x0, 0x0}}, {2, 2}, -0xe0},
    {{{0x2, 0x0, 0x0, 0x0}, {0xd, 0xe, 0x0, 0x0}}, {3, 5}, -0xa0},
    {{{0x3, 0xb, 0x0, 0x0}, {0x3, 0xb, 0x0, 0x0}}, {4, 4}, -0x60},
    {{{0x4, 0xc, 0x0, 0x0}, {0x4, 0xc, 0x0, 0x0}}, {5, 5}, -0x20},
    {{{0x5, 0x0, 0x0, 0x0}, {0x5, 0x0, 0x0, 0x0}}, {6, 6}, 0x60},
    {{{0x6, 0x0, 0x0, 0x0}, {0xf, 0x10, 0x9, 0x0}}, {7, 10}, 0xa0},
    {{{0x12, 0x0, 0x0, 0x0}, {0x7, 0x0, 0x0, 0x0}}, {16, 8}, 0xe0},
    {{{0x8, 0x9, 0x0, 0x0}, {0x8, 0x9, 0x0, 0x0}}, {10, 10}, 0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x160},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xe0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x20, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x20, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0, 0, -0x40},
    {{{0x11, 0x0, 0x0, 0x0}, {0x13, 0x0, 0x0, 0x0}}, {6, 17}, 0xe0, 0, 0x40},
    {{{0x14, 0x9, 0x0, 0x0}, {0x14, 0x9, 0x0, 0x0}}, {10, 10}, 0x120, 0, 0x40}};
WorldMapNodeExit gWorld7Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
u8 gWorld1ScriptPair2[8] = {0x14, 0x1a, 0x12, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapPath gWorld3Paths[23] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x5, 0x0, 0x80},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9, 0x5, 0x2},
                                 {0xa},
                                 {0xb},
                                 {0xc, 0x0, 0x1},
                                 {0xc, 0x0, 0x80},
                                 {0xd, 0x5, 0x2},
                                 {0xe, 0x0, 0x1},
                                 {0xf, 0x5, 0x2},
                                 {0x10, 0x0, 0x1},
                                 {0x11, 0x0, 0x1},
                                 {0x12, 0x0, 0x40},
                                 {0x13, 0x0, 0x40},
                                 {0x14, 0x0, 0x40}};
WorldMapNodeExit gWorld1Node14Exits[4] = {{0x3, 0x3, 0x43}, {0x4, 0x4, 0x1}, {0x12, 0x16, 0x40}, {0xff}};
WorldMapNodeExit gWorld1Node17Exits[2] = {{0x1, 0x15, 0x40}, {0xff, 0x0, 0x0}};
u8 gIsEnterPending __attribute__((aligned(4)));
WorldMapNodeRevealPosition gWorld5NodePositionsAndReveals[24] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0x2, 0xc, 0x0}, {0x1, 0x2, 0xc, 0x0}}, {3, 3}, -0xe0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xa0},
    {{{0x3, 0x4, 0x0, 0x0}, {0xb, 0x19, 0xf, 0x0}}, {5, 12}, -0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x20},
    {{{0x5, 0xe, 0x6, 0x10}, {0x0, 0x0, 0x0, 0x0}}, {7, 7}, 0x20},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xa0},
    {{{0x7, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {8, 8}, 0xa0, 0, -0x40},
    {{{0x8, 0x9, 0x0, 0x0}, {0x15, 0x0, 0x0, 0x0}}, {10, 20}, 0x160, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0, 0, -0x41},
    {{{0xa, 0x17, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {11, 11}, 0x260},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x2a0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0x12},
    {{{0xd, 0x4, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {5, 5}, -0x60, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0x12, -0x41},
    {{{0x11, 0x12, 0x16, 0x0}, {0x14, 0x1a, 0x18, 0x0}}, {18, 19}, 0xe0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0, 0, 0x40},
    {{{0x13, 0x9, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {10, 10}, 0x1a0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0, 0x12},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1e0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x2a0, 0x12, 0x40}};
WorldMapPathPosition *gCurrentDragonPositions;
WorldMapNodeExit gWorld6Node19Exits[4] = {{0x9, 0x13, 0x43}, {0xb, 0x15, 0x1}, {0x14, 0x14, 0x2}, {0xff}};
WorldMapNode gWorld2Nodes[20] = {
    {gWorld2Node0Exits, 0xb9, 0x0, 0x0, 0x8},    {gWorld2Node1Exits, 0x15, 0x0, 0x1, 0x9},
    {gWorld2Node2Exits, 0x18, 0x0, 0x2, 0x9},    {gWorld2Node3Exits, 0x1a, 0x0, 0x3, 0x9},
    {gWorld2Node4Exits, 0x1c, 0x0, 0x4, 0x9},    {gWorld2Node5Exits, 0x25, 0x0, 0xd, 0xb},
    {gWorld2Node6Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld2Node7Exits, 0x1e, 0x0, 0x5, 0x9},
    {gWorld2Node8Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld2Node9Exits, 0x20, 0x0, 0x6, 0x9},
    {gWorld2Node10Exits, 0x28, 0x0, 0xe, 0x1d},  {gWorld2Node11Exits, 0xb1, 0x0, 0x11, 0x8},
    {gWorld2Node12Exits, 0x22, 0x0, 0x9, 0x9},   {gWorld2Node13Exits, 0x2b, 0x0, 0x10, 0x8},
    {gWorld2Node14Exits, 0xb9, 0x0, 0xf},        {gWorld2Node15Exits, 0xb2, 0x0, 0x13, 0x8},
    {gWorld2Node16Exits, 0xb1, 0x0, 0x11, 0x8},  {gWorld2Node17Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld2Node18Exits, 0xb1, 0x0, 0x11, 0x8},  {gWorld2Node19Exits, 0xb9, 0x0, 0xf}};
WorldMapNodeExit gWorld6Node2Exits[3] = {{0x1, 0x1, 0x40}, {0x3, 0x2, 0x1}, {0xff}};
WorldMapNodeExit gWorld5Node18Exits[3] = {{0x9, 0x13, 0x2}, {0x11, 0x12, 0x40}, {0xff}};
ChoicePanel gWorldMapChoicePanel;
WorldMapPath gWorld2Paths[24] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa, 0x5, 0x2},
                                 {0xb, 0x0, 0x1},
                                 {0xc, 0x0, 0x1},
                                 {0xd, 0x0, 0x1},
                                 {0xe, 0x5, 0x2},
                                 {0xf, 0x0, 0x1},
                                 {0x10, 0x0, 0x1},
                                 {0x11, 0x5, 0x2},
                                 {0x12, 0x5, 0x2},
                                 {0x13, 0x0, 0x1},
                                 {0x14, 0x0, 0x4},
                                 {0x15, 0x0, 0x40},
                                 {0x16, 0x0, 0x40},
                                 {0x17, 0x0, 0x40}};
WorldMapNodeExit gWorld2Node16Exits[3] = {{0x4, 0xf, 0x43}, {0x9, 0x10, 0x1}, {0xff}};
u8 gWorld8ScriptPair2[16] = {0x13, 0x1a, 6, 0x20, 7, 0, 8, 0, 9, 0, 10, 0, 0x14, 5, 0xff};
u8 gIsCharacterModelDrawn __attribute__((aligned(4)));
const s32 gRoamingExtraAmplitudes[2] = {0, 0x14000};
WorldMapNodeExit gWorld2Node6Exits[4] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x1}, {0x11, 0x11, 0x2}, {0xff}};
u8 gIsWorldMapTimerExpired __attribute__((aligned(4)));
WorldMapNodeExit gWorld2Node8Exits[4] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0x12, 0x12, 0x2}, {0xff}};
s32 gCameraHorizontal;
u8 gWorld3RoamingEntries[2][2] = {{0x4, 0x1}, {0x8, 0x1}};
WorldMapNodeExit gWorld4Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
WorldMapPath *gCurrentPaths;
u8 *gWorld6ScriptPairs[4] = {gWorld6ScriptPair0, gWorld6ScriptPair1, gWorld6ScriptPair2, gWorld6ScriptPair3};
u8 gIsChoicePanelStarted __attribute__((aligned(4)));
WorldMap *gWorldMap;
WorldMapNodeExit gWorld2Node12Exits[4] = {{0x3, 0xb, 0x42}, {0xd, 0xc, 0x3}, {0xe, 0xd, 0x1}, {0xff}};
WorldMapPath gWorld8Paths[22] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6, 0x0, 0x1},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa},
                                 {0xb},
                                 {0xc, 0x5, 0x2},
                                 {0xc, 0x0, 0x80},
                                 {0xc, 0x0, 0x80},
                                 {0xd, 0x5, 0x2},
                                 {0xe, 0x5, 0x2},
                                 {0xe, 0x0, 0x80},
                                 {0xf, 0x0, 0x40},
                                 {0x10, 0x0, 0x40},
                                 {0x11, 0x0, 0x40},
                                 {0x12, 0x0, 0x40}};
WorldMapNodeExit gWorld6Node20Exits[2] = {{0x13, 0x14, 0x40}, {0xff, 0x0, 0x0}};
s32 gOamEntryPosByCourseBit[3] = {3, 4, 5};
WorldMapNodeExit gWorld1Node13Exits[2] = {{0x6, 0x11, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodePosition gWorld1BuildingPositions[3] = {{4, 0x20000, 0, -0x20000}, {7, 0x220000, 0, -0x2d000}, {-1}};
WorldMapNodePosition gWorld8KinokoPositions[5] = {{0, -0x120000, 0, -0x1c000},
                                                  {13, 0x60000, 0, 0x24000},
                                                  {0x10, -0x60000, 0, -0x5c000},
                                                  {0x11, 0x20000, 0, -0x5c000},
                                                  {-1}};
Vector gCameraTargetPos;
WorldMapNodeRevealPosition gWorld1NodePositionsAndReveals[19] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x160},
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {2, 2}, -0x120},
    {{{0x2, 0x0, 0x0, 0x0}, {0xa, 0x16, 0x4, 0x0}}, {3, 4}, -0xe0},
    {{{0x3, 0x4, 0xb, 0x0}, {0x3, 0x4, 0xb, 0x0}}, {4, 4}, -0x60},
    {{{0x5, 0x0, 0x0, 0x0}, {0xc, 0x0, 0x0, 0x0}}, {5, 9}, 0x20},
    {{{0x6, 0x7, 0xd, 0xf}, {0x6, 0x7, 0xd, 0xf}}, {6, 6}, 0xa0},
    {{{0x8, 0x11, 0x9, 0x0}, {0x8, 0x11, 0x9, 0x0}}, {7, 7}, 0x160, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xa0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0, 0, 0x40},
    {{{0xe, 0x10, 0x9, 0x0}, {0xe, 0x10, 0x9, 0x0}}, {7, 7}, 0x120, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x20},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1e0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xa0, 0, 0x40}};
const s32 gEntryOffsetYByStep[7] = {0, -1, -1, -1, -1, 0, 1};
WorldMapPathPosition gWorld1DragonPositions[5] = {{11, -0x62000, 0, -0x16000},
                                                  {13, 0xa0000, 0, -0x16000},
                                                  {15, 0x120000, 0, 0x18000},
                                                  {0x11, 0x160000, 0, -0x10000},
                                                  {0}};
WorldMapNode gWorld1Nodes[19] = {
    {gWorld1Node0Exits, 0xb9, 0x0, 0x0, 0x8},     {gWorld1Node1Exits, 0x0, 0x0, 0x1, 0x9},
    {gWorld1Node2Exits, 0x3, 0x0, 0x2, 0x9},      {gWorld1Node3Exits, 0x6, 0x0, 0x3, 0x9},
    {gWorld1Node4Exits, 0xe, 0x0, 0xd, 0xb},      {gWorld1Node5Exits, 0x7, 0x0, 0x4, 0x9},
    {gWorld1Node6Exits, 0xa, 0x0, 0x5, 0x9},      {gWorld1Node7Exits, 0x11, 0x0, 0xe, 0x1d},
    {gWorld1Node8Exits, 0xb0, 0x0, 0x12, 0x8},    {gWorld1Node9Exits, 0x14, 0x0, 0x10, 0x8},
    {gWorld1Node10Exits, 0xb2, 0x0, 0x13, 0x8},   {gWorld1Node11Exits, 0xb1, 0x0, 0x11, 0x8},
    {gWorld1Node12Exits, 0xc, 0xb, 0x9, 0x9},     {gWorld1Node13Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld1Node14Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld1Node15Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld1Node16Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld1Node17Exits, 0xb3, 0x0, 0x17, 0x8},
    {gWorld1Node18Exits, 0xb1, 0x0, 0x11, 0x8}};
WorldMapNodeExit gWorld2Node18Exits[2] = {{0x8, 0x12, 0x40}, {0xff, 0x0, 0x0}};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup2(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_ENTRIES2                  ? &WorldMapScene::DrawEntries
           : use == HANDLER_ADVANCE_MAP_STATE            ? &WorldMapScene::AdvanceMapState
           : use == HANDLER_DRAW_SELECTION_ROWS_WRAPPER2 ? &WorldMapScene::DrawSelectionRowsWrapper
                                                         : &WorldMapScene::AdvanceBySelectionScreenState;
}
WorldMapNodeExit gWorld7Node4Exits[4] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0xd, 0xc, 0x2}, {0xff}};
WorldMapNodePosition gWorld2BuildingPositions[3] = {{5, 0xa0000, 0, -0x22000}, {10, 0x220000, 0, -0x2d000}, {-1}};
u8 gWorld6ScriptPair1[12] = {0x17, 0x18, 5, 0x20, 6, 0, 7, 0, 0x18, 5, 0xff};
WorldMapNodeExit gWorld7Node5Exits[4] = {{0x4, 0x4, 0x43}, {0x6, 0x5, 0x1}, {0xe, 0xe, 0x40}, {0xff}};
WorldMapNodeExit gWorld2Node19Exits[3] = {{0xa, 0x13, 0x2}, {0xe, 0x14, 0x50}, {0xff}};
WorldMapNodeExit gWorld2Node15Exits[2] = {{0x4, 0xe, 0x40}, {0xff, 0x0, 0x0}};
u8 gWorld2ScriptPair1[16] = {0x16, 0x18, 5, 0x20, 6, 0, 7, 0, 8, 0, 9, 0, 0x17, 6, 0xff};
WorldMapNodeExit gWorld7Node7Exits[4] = {{0x6, 0x6, 0x43}, {0x8, 0x7, 0x1}, {0x10, 0x12, 0x40}, {0xff}};
u8 gUnreadRoamingKind __attribute__((aligned(4)));
u32 gWorldMapSeqIds[10] = {0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x1d, 0x70};
WorldMapPathPosition gWorld2DragonPositions[5] = {{10, -0xa0000, 0, -0x19000},
                                                  {14, 0x60000, 0, -0x19000},
                                                  {0x11, 0xe0000, 0, -0x19000},
                                                  {0x12, 0x1a0000, 0, -0x19000},
                                                  {0}};
WorldMapNodeExit gWorld3Node4Exits[4] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0xd, 0xd}, {0xff}};
u8 *gWorld2ScriptPairs[3] = {gWorld2ScriptPair0, gWorld2ScriptPair1, gWorld2ScriptPair2};
WorldMapNodeExit gWorld2Node7Exits[3] = {{0x6, 0x6, 0x43}, {0x8, 0x7, 0x1}, {0xff}};
WorldMapNodeExit gWorld6Node5Exits[3] = {{0x4, 0x4, 0x43}, {0x6, 0x5, 0x1}, {0xff}};
WorldMapNodeExit gWorld3Node7Exits[4] = {{0x5, 0x5, 0x40}, {0x8, 0x7, 0x1}, {0xe, 0xf, 0x3}, {0xff}};
s32 gButtonComboLetterY = 0x59;
WorldMapNodeExit gWorld3Node8Exits[4] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0x11, 0x13}, {0xff}};
WorldMapNodeExit gWorld7Node11Exits[2] = {{0x1, 0xa, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld3Node9Exits[4] = {{0x8, 0x8, 0x42}, {0xa, 0x9, 0x1}, {0xf, 0x12, 0x40}, {0xff}};
u8 *gWorld1ScriptPairs[3] = {gWorld1ScriptPair0, gWorld1ScriptPair1, gWorld1ScriptPair2};
const ButtonComboStep gButtonComboSteps[8] = {
    {GetButtonComboPressedL, &gButtonComboLetterL}, {GetButtonComboPressedR, &gButtonComboLetterR},
    {GetButtonComboPressedL, &gButtonComboLetterL}, {GetButtonComboPressedR, &gButtonComboLetterR},
    {GetButtonComboPressedX, &gButtonComboLetterX}, {GetButtonComboPressedX, &gButtonComboLetterX},
    {GetButtonComboPressedY, &gButtonComboLetterY}, {GetButtonComboPressedY, &gButtonComboLetterY}};
WorldMapNodeExit gWorld3Node13Exits[3] = {{0x4, 0xd, 0x43}, {0xf, 0x10, 0x1}, {0xff}};
u8 gWorldFirstNodesLowSetMask __attribute__((aligned(4)));
WorldMapNodeExit gWorld5Node22Exits[2] = {{0xa, 0x17, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld3Node11Exits[4] = {{0x1, 0xa, 0x43}, {0xc, 0xb, 0x2}, {0x3, 0xc, 0x1}, {0xff}};
WorldMapNodePosition gWorld3BuildingPositions[3] = {{5, 0x60000, 0, -0x20000}, {10, 0x220000, 0, -0x28000}, {-1}};
WorldMapNodeRevealPosition gWorld3NodePositionsAndReveals[18] = {
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {0, 0}, -0xe0, -0x11},
    {{{0x2, 0x3, 0x0, 0x0}, {0x2, 0x3, 0x0, 0x0}}, {4, 4}, -0xa0, -0x11, -0x41},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x20, -0x11},
    {{{0x4, 0x0, 0x0, 0x0}, {0xd, 0x0, 0x0, 0x0}}, {5, 13}, 0x20},
    {{{0x5, 0x0, 0x0, 0x0}, {0x5, 0x0, 0x0, 0x0}}, {7, 7}, 0x60},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}},
    {{{0x7, 0xf, 0x0, 0x0}, {0x7, 0xf, 0x0, 0x0}}, {8, 8}, 0xe0, -0x11, -0x41},
    {{{0x8, 0x9, 0x0, 0x0}, {0x13, 0x0, 0x0, 0x0}}, {10, 17}, 0x160, 0, -0x41},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1e0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0xb, 0xc, 0x3, 0x0}, {0xb, 0xc, 0x3, 0x0}}, {4, 4}, -0x60, -0x11, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60},
    {{{0x10, 0x0, 0x0, 0x0}, {0x10, 0x0, 0x0, 0x0}}, {15, 15}, 0xa0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xa0, 0, -0x41},
    {{{0x11, 0x12, 0x9, 0x0}, {0x11, 0x12, 0x9, 0x0}}, {10, 10}, 0x120, -0x11, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0}};
u8 gWorld3ScriptPair2[8] = {0x16, 0x1a, 0x14, 0x20, 0xff, 0x0, 0x0, 0x0};
u8 gWorld8RoamingEntries[2][2] = {{0x2, 0x1}, {0x5, 0x0}};
s32 gViewOffsetZScale;
u8 gIsMapPaused __attribute__((aligned(4)));
WorldMapPathPosition gWorld3DragonPositions[4] = {
    {10, -0xde000, -0x10000, 0x30000}, {15, 0xbc000, 0, -0x40000}, {0x11, 0x120000, -0x10000, 0x29000}, {0}};
WorldMapNodePosition *gCurrentKinokoPositions;
u8 gWorld7ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x16, 4, 0xff};
u8 gIsTargetFromCameraHorizontal __attribute__((aligned(4)));
WorldMapNodeExit gWorld2Node17Exits[2] = {{0x6, 0x11, 0x40}, {0xff, 0x0, 0x0}};
u8 gWorld5ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x1c, 4, 0xff};
u8 gWorld1ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x13, 4, 0xff};
u8 *gWorld3ScriptPairs[3] = {gWorld3ScriptPair0, gWorld3ScriptPair1, gWorld3ScriptPair2};
WorldMapNodeExit gWorld4Node3Exits[3] = {{0x2, 0x2, 0x43}, {0x4, 0x3, 0x1}, {0xff}};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup3(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_SELECTION_ROWS_WRAPPER3 ? &WorldMapScene::DrawSelectionRowsWrapper
                                                       : &WorldMapScene::NopStateHandler;
}
WorldMapNodeExit gWorld6Node15Exits[2] = {{0x4, 0xf, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld3Node6Exits[1] = {{0xff, 0x0, 0x0}};
u8 gWorld7ScriptPair2[8] = {0x17, 0x1a, 0x15, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapNodeExit gWorld5Node1Exits[3] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0xff}};
WorldMapNodeExit gWorld5Node11Exits[3] = {{0xa, 0xa, 0x43}, {0x17, 0x18}, {0xff}};
u8 gWorld6ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x17, 4, 0xff};
u8 gWorld6ScriptPair3[16] = {0x18, 0x19, 8, 0x20, 9, 0, 10, 0, 11, 0, 0x19, 6, 0xff};
s8 gTouchedWorldIndex = -1;
WorldMapPathPosition gWorld4DragonPositions[6] = {{11, -0xa0000, 0, -0x19000},   {14, 0xa0000, 0, -0x19000},
                                                  {15, 0x80000, 0, -0x41000},    {0x12, 0x1a0000, 0, -0x19000},
                                                  {0x13, 0x1e0000, 0, -0x19000}, {0}};
u8 (*gCurrentRoamingEntries)[2];
WorldMapNodeExit gWorld3Node15Exits[4] = {{0xd, 0x10, 0x43}, {0x10, 0x11, 0x2}, {0x9, 0x12, 0x1}, {0xff}};
WorldMapNodeRevealPosition *gCurrentNodePositionsAndReveals;
WorldMapPath gWorld4Paths[23] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa},
                                 {0xb, 0x5, 0x2},
                                 {0xc, 0x0, 0x1},
                                 {0xd, 0x0, 0x1},
                                 {0xe, 0x5, 0x2},
                                 {0xf, 0x5, 0x2},
                                 {0x10},
                                 {0x11, 0x0, 0x1},
                                 {0x12, 0x5, 0x2},
                                 {0x13, 0x5, 0x2},
                                 {0x14, 0x0, 0x40},
                                 {0x15, 0x0, 0x40},
                                 {0x16, 0x0, 0x40}};
u8 gWindowDrawMode __attribute__((aligned(4)));
s32 gButtonComboLetterR = 0x52;
WorldMapNodeExit gWorld3Node16Exits[2] = {{0xf, 0x11, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld1Node8Exits[2] = {{0x3, 0xb, 0x40}, {0xff, 0x0, 0x0}};
WorldMapPathPosition gWorld5DragonPositions[6] = {{12, -0xa0000, 0, 0x32000},   {14, 0x20000, 0, 0x32000},
                                                  {0x10, 0xa0000, 0, 0x32000},  {0x16, 0x1c0000, 0, 0x3e000},
                                                  {0x17, 0x240000, 0, -0x2000}, {0}};
u8 gWorld2RoamingEntries[2][2] = {{0x4, 0x1}, {0x9, 0x1}};
WorldMapNodeExit gWorld3Node17Exits[2] = {{0x8, 0x13, 0x43}, {0xff, 0x0, 0x0}};
s32 gClampedCameraHorizontal;
u8 gWorld6ScriptPair2[8] = {0x19, 0x1a, 0x16, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapNodeExit gWorld4Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0xc, 0xb, 0x2}, {0xff}};
WorldMapNodeExit gWorld4Node4Exits[4] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0xd, 0xd, 0x40}, {0xff}};
u8 gBuildingIndex __attribute__((aligned(4)));
u8 gWorld4ScriptPair0[12] = {0, 0, 1, 0x20, 2, 0, 3, 0, 0x15, 4, 0xff};
ViewTableEntry gViewTable[8][2] = {{{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}},
                                   {{0x9000, 0x150000, -0x23000, 0x12000}, {-0x19000, 0x214000, -0x2b000, 0x14000}}};
WorldMapNodeExit gWorld4Node5Exits[4] = {{0x4, 0x4, 0x43}, {0x6, 0x5}, {0xe, 0xe, 0x2}, {0xff}};
u8 gWorld7ScriptPair1[16] = {0x16, 0x18, 5, 0x20, 6, 0, 7, 0, 8, 0, 9, 0, 0x17, 6, 0xff};
u8 *gWorld4ScriptPairs[3] = {gWorld4ScriptPair0, gWorld4ScriptPair1, gWorld4ScriptPair2};
s32 gState;
WorldMapNodeExit gWorld4Node14Exits[4] = {{0x5, 0xe, 0x40}, {0x7, 0x10, 0x1}, {0xf, 0xf, 0x3}, {0xff}};
s32 gCurrentFlags;
s32 gIsMapHandlersEnabled;
WorldMapNodeRevealPosition gWorld4NodePositionsAndReveals[19] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0x0, 0x0, 0x0}, {0xc, 0xd, 0x0, 0x0}}, {2, 4}, -0xe0},
    {{{0x2, 0xb, 0x0, 0x0}, {0x2, 0xb, 0x0, 0x0}}, {3, 3}, -0xa0},
    {{{0x3, 0x0, 0x0, 0x0}, {0x3, 0x0, 0x0, 0x0}}, {4, 4}, -0x20},
    {{{0x4, 0x5, 0xe, 0x0}, {0x4, 0x5, 0xe, 0x0}}, {6, 6}, 0x20},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xa0},
    {{{0x6, 0x7, 0x0, 0x0}, {0x6, 0x7, 0x0, 0x0}}, {8, 8}, 0xe0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0},
    {{{0x8, 0x0, 0x0, 0x0}, {0x11, 0x0, 0x0, 0x0}}, {9, 16}, 0x120},
    {{{0x9, 0x12, 0x0, 0x0}, {0x9, 0x12, 0x0, 0x0}}, {10, 10}, 0x1a0},
    {{{0xa, 0x13, 0x0, 0x0}, {0xa, 0x13, 0x0, 0x0}}, {11, 11}, 0x1e0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xa0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0, 0x40},
    {{{0xf, 0x10, 0x7, 0x0}, {0xf, 0x10, 0x7, 0x0}}, {8, 8}, 0xa0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x160, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1e0, 0, -0x40}};
WorldMapNodeExit gWorld6Node18Exits[2] = {{0x7, 0x12, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld8Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0x10, 0xf, 0x2}, {0xff}};
WorldMapNodeExit gWorld8Node4Exits[4] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0x11, 0x10, 0x2}, {0xff}};
WorldMapNodeExit gWorld8Node5Exits[4] = {{0x4, 0x4, 0x43}, {0x6, 0x5, 0x1}, {0xd, 0xc}, {0xff}};
WorldMapNodeExit gWorld8Node9Exits[3] = {{0x8, 0x8, 0x43}, {0xa, 0x9, 0x1}, {0xff}};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup4(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_SELECTION_ROWS_WRAPPER4 ? &WorldMapScene::DrawSelectionRowsWrapper
                                                       : &WorldMapScene::DrawSelectionRowsWrapper;
}
WorldMapNodeExit gWorld5Node3Exits[4] = {{0x2, 0x2, 0x43}, {0x4, 0x3, 0x1}, {0xc, 0xb}, {0xff}};
WorldMapNodeExit gWorld3Node12Exits[2] = {{0xb, 0xb, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld2Node13Exits[2] = {{0xc, 0xc, 0x41}, {0xff, 0x0, 0x0}};
s32 gButtonComboLetterL = 0x4c;
WorldMapNodeExit gWorld8Node12Exits[2] = {{0xb, 0xb, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld5Node12Exits[3] = {{0x3, 0xb, 0x42}, {0xf, 0x19, 0x10}, {0xff}};
u8 gWorld4RoamingEntries[2][2] = {{0x3, 0x1}, {0x9, 0x1}};
WorldMapNodeExit gWorld1Node10Exits[2] = {{0x5, 0xd, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld5Node7Exits[4] = {{0x6, 0x6, 0x40}, {0x8, 0x7, 0x1}, {0xf, 0xf, 0x3}, {0xff}};
WorldMapNodeExit gWorld5Node8Exits[4] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0x14, 0x15}, {0xff}};
WorldMapNodeExit gWorld5Node9Exits[4] = {{0x8, 0x8, 0x43}, {0xa, 0x9, 0x1}, {0x12, 0x13, 0x40}, {0xff}};
WorldMapNode gWorld5Nodes[24] = {
    {gWorld5Node0Exits, 0xb9, 0x0, 0x0, 0x8},    {gWorld5Node1Exits, 0x58, 0x0, 0x1, 0x9},
    {gWorld5Node2Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld5Node3Exits, 0x59, 0x0, 0x2, 0x9},
    {gWorld5Node4Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld5Node5Exits, 0x66, 0x0, 0xd, 0xb},
    {gWorld5Node6Exits, 0xb9, 0x0, 0x14, 0x100}, {gWorld5Node7Exits, 0x5b, 0x0, 0x3, 0x9},
    {gWorld5Node8Exits, 0x63, 0x0, 0xc, 0x9},    {gWorld5Node9Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld5Node10Exits, 0x5d, 0x0, 0x4, 0x9},   {gWorld5Node11Exits, 0x68, 0x0, 0xe, 0x1d},
    {gWorld5Node12Exits, 0xb9, 0x0, 0xf},        {gWorld5Node13Exits, 0x5e, 0x0, 0x9, 0x9},
    {gWorld5Node14Exits, 0xb1, 0x0, 0x11, 0x8},  {gWorld5Node15Exits, 0xb9, 0x0, 0xf},
    {gWorld5Node16Exits, 0x60, 0x0, 0xa, 0x9},   {gWorld5Node17Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld5Node18Exits, 0x61, 0x0, 0xb, 0x9},   {gWorld5Node19Exits, 0xb9, 0x0, 0xf},
    {gWorld5Node20Exits, 0x6a, 0x0, 0x10, 0x8},  {gWorld5Node21Exits, 0xb2, 0x0, 0x13, 0x8},
    {gWorld5Node22Exits, 0xb0, 0x0, 0x12, 0x8},  {gWorld5Node23Exits, 0xb9, 0x0, 0xf}};
WorldMapNodeExit gWorld8Node17Exits[2] = {{0x4, 0x10, 0x40}, {0xff, 0x0, 0x0}};
WorldMapTables gWorldMapTables[8] = {
    {gWorld1Nodes, gWorld1Paths, gWorld1RoamingEntries, gWorld1NodePositionsAndReveals, gWorld1DragonPositions,
     gWorld1BuildingPositions, gWorld1KinokoPositions, gWorld1ScriptPairs, 0x13, 0x17},
    {gWorld2Nodes, gWorld2Paths, gWorld2RoamingEntries, gWorld2NodePositionsAndReveals, gWorld2DragonPositions,
     gWorld2BuildingPositions, gWorld2KinokoPositions, gWorld2ScriptPairs, 0x14, 0x18},
    {gWorld3Nodes, gWorld3Paths, gWorld3RoamingEntries, gWorld3NodePositionsAndReveals, gWorld3DragonPositions,
     gWorld3BuildingPositions, gWorld3KinokoPositions, gWorld3ScriptPairs, 0x12, 0x17},
    {gWorld4Nodes, gWorld4Paths, gWorld4RoamingEntries, gWorld4NodePositionsAndReveals, gWorld4DragonPositions,
     gWorld4BuildingPositions, gWorld4KinokoPositions, gWorld4ScriptPairs, 0x13, 0x17},
    {gWorld5Nodes, gWorld5Paths, gWorld5RoamingEntries, gWorld5NodePositionsAndReveals, gWorld5DragonPositions,
     gWorld5BuildingPositions, gWorld5KinokoPositions, gWorld5ScriptPairs, 0x18, 0x1e},
    {gWorld6Nodes, gWorld6Paths, gWorld6RoamingEntries, gWorld6NodePositionsAndReveals, gWorld6DragonPositions,
     gWorld6BuildingPositions, gWorld6KinokoPositions, gWorld6ScriptPairs, 0x15, 0x1a},
    {gWorld7Nodes, gWorld7Paths, gWorld7RoamingEntries, gWorld7NodePositionsAndReveals, gWorld7DragonPositions,
     gWorld7BuildingPositions, gWorld7KinokoPositions, gWorld7ScriptPairs, 0x12, 0x18},
    {gWorld8Nodes, gWorld8Paths, gWorld8RoamingEntries, gWorld8NodePositionsAndReveals, gWorld8DragonPositions,
     gWorld8BuildingPositions, gWorld8KinokoPositions, gWorld8ScriptPairs, 0x13, 0x16}};
u8 gWorld8ScriptPair4[8] = {0x15, 0x1b, 0xb, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapNodeExit gWorld7Node13Exits[2] = {{0x4, 0xc, 0x40}, {0xff, 0x0, 0x0}};
s32 gMessageIndexBySubStateAndPanel[4][2] = {{14, 13}, {7, 7}, {7, 7}, {8, 8}};
s32 gFlatItemIndexByEntryFlag[4] = {0xb1, 0xb0, 0xb2, 0xb1};
WorldMapNodePosition *gCurrentBuildingPositions;
u8 gIsSaveChoiceEntered __attribute__((aligned(4)));
WorldMapNodeExit gWorld6Node1Exits[4] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x2}, {0xd, 0xc}, {0xff}};
WorldMapPathPosition gWorld8DragonPositions[4] = {
    {12, 0xa0000, 0, 0x28000}, {15, -0xa0000, 0, -0x16000}, {0x10, 0x20000, 0, -0x16000}, {0}};
WorldMapNodeExit gWorld6Node6Exits[4] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x1}, {0x11, 0x11, 0x2}, {0xff}};
WorldMapNodeExit gWorld1Node15Exits[4] = {{0x5, 0x6, 0x43}, {0x6, 0x7, 0x2}, {0xc, 0xf}, {0xff}};
const u32 gSubBg3ScreenFileIds[5] = {0x76a, 0x76c, 0x76b, 0x76d, 0x76e};
WorldMapNodeExit gWorld6Node9Exits[4] = {{0x8, 0x8, 0x43}, {0xa, 0x9, 0x2}, {0x13, 0x13}, {0xff}};
LoadedFile *gWorldMapMessageFile;
WorldMapNodeExit gWorld5Node20Exits[2] = {{0x8, 0x15, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld8Node16Exits[2] = {{0x2, 0xf, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld8Node11Exits[3] = {{0xa, 0xa, 0x43}, {0xc, 0xb}, {0xff}};
WorldMapNodeExit gWorld1Node5Exits[4] = {{0x4, 0x5, 0x43}, {0xf, 0x6, 0x1}, {0xa, 0xd, 0x2}, {0xff}};
s32 gCurrentPathCount;
WorldPair gWorldPairs[9] = {{0, 1, 0x800000},   {1, 2, 0x1000000},  {1, 3, 0x2000000},
                            {2, 4, 0x4000000},  {3, 4, 0x8000000},  {4, 5, 0x10000000},
                            {4, 6, 0x20000000}, {5, 7, 0x40000000}, {6, 7, -0x80000000}};
WorldMapNodePosition gWorld5KinokoPositions[5] = {{0, -0x120000, 0, -0x1f000},
                                                  {14, 0x60000, 0, 0x22000},
                                                  {0x15, 0x1e0000, 0, 0x22000},
                                                  {0x16, 0x220000, 0, -0x1f000},
                                                  {-1}};
WorldMapNodeRevealPosition gWorld8NodePositionsAndReveals[19] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {2, 2}, -0xe0},
    {{{0x2, 0xf, 0x0, 0x0}, {0x2, 0xf, 0x0, 0x0}}, {3, 3}, -0xa0},
    {{{0x3, 0x0, 0x0, 0x0}, {0x3, 0x0, 0x0, 0x0}}, {4, 4}, -0x20},
    {{{0x4, 0x10, 0x0, 0x0}, {0x4, 0x10, 0x0, 0x0}}, {5, 5}, 0x20},
    {{{0x5, 0xc, 0x0, 0x0}, {0x5, 0xc, 0x0, 0x0}}, {6, 6}, 0xa0},
    {{{0x6, 0x0, 0x0, 0x0}, {0x6, 0x0, 0x0, 0x0}}, {7, 7}, 0xe0},
    {{{0x7, 0xd, 0x0, 0x0}, {0x7, 0xd, 0x0, 0x0}}, {8, 8}, 0x220},
    {{{0x8, 0x0, 0x0, 0x0}, {0x8, 0x0, 0x0, 0x0}}, {9, 9}, 0x260},
    {{{0x9, 0x0, 0x0, 0x0}, {0x9, 0x0, 0x0, 0x0}}, {10, 10}, 0x2a0},
    {{{0xa, 0x0, 0x0, 0x0}, {0xa, 0x0, 0x0, 0x0}}, {11, 11}, 0x2e0},
    {{{0xb, 0x11, 0x0, 0x0}, {0xb, 0x11, 0x0, 0x0}}, {12, 12}, 0x320},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x420},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x20, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x360, 0, 0x40}};
WorldMapNodeExit gWorld1Node16Exits[4] = {{0x6, 0x8, 0x42}, {0xc, 0x10, 0x40}, {0x7, 0x9, 0x1}, {0xff}};
ScaleWave gScaleWave;
WorldMapNodeExit gWorld2Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0xb, 0xa, 0x2}, {0xff}};
WorldMapNodeExit gWorld2Node4Exits[5] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0xf, 0xe, 0x2}, {0x10, 0xf}, {0xff}};
WorldMapNodeExit gWorld2Node3Exits[4] = {{0x2, 0x2, 0x43}, {0x4, 0x3, 0x1}, {0xc, 0xb}, {0xff}};
WorldMapNodeExit gWorld6Node8Exits[3] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0xff}};
WorldMapNodeExit gWorld6Node10Exits[3] = {{0x9, 0x9, 0x40}, {0xb, 0xa, 0x1}, {0xff}};
WorldMapNode gWorld8Nodes[19] = {
    {gWorld8Node0Exits, 0xb9, 0x0, 0x0, 0x8},    {gWorld8Node1Exits, 0x97, 0x0, 0x1, 0x9},
    {gWorld8Node2Exits, 0x99, 0x0, 0x2, 0x9},    {gWorld8Node3Exits, 0xa7, 0x0, 0xd, 0xb},
    {gWorld8Node4Exits, 0x9c, 0x0, 0x3, 0x9},    {gWorld8Node5Exits, 0x9e, 0x0, 0x4, 0x9},
    {gWorld8Node6Exits, 0xab, 0x0, 0xe, 0x8d},   {gWorld8Node7Exits, 0xa0, 0x0, 0x5, 0x9},
    {gWorld8Node8Exits, 0xa2, 0x0, 0x6, 0x9},    {gWorld8Node9Exits, 0xa4, 0x0, 0x7, 0x9},
    {gWorld8Node10Exits, 0xa5, 0x0, 0x8, 0x9},   {gWorld8Node11Exits, 0xa9, 0x0, 0x15, 0x29},
    {gWorld8Node12Exits, 0xad, 0x0, 0x16, 0x59}, {gWorld8Node13Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld8Node14Exits, 0xb1, 0x0, 0x14},       {gWorld8Node15Exits, 0xb2, 0x0, 0x14},
    {gWorld8Node16Exits, 0xb2, 0x0, 0x13, 0x8},  {gWorld8Node17Exits, 0xb1, 0x0, 0x11, 0x8},
    {gWorld8Node18Exits, 0xb0, 0x0, 0x14}};
const RoamingOffset gRoamingOffsets[2] = {{0, 0, 0x14000}, {0, 0x12a00}};
WorldMapNodeExit gWorld7Node6Exits[5] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x1}, {0xf, 0xf, 0x2}, {0x10, 0x11}, {0xff}};
ButtonCombo gButtonCombo;
WorldMapNodePosition gWorld8BuildingPositions[5] = {
    {3, -0x20000, 0, -0x20000}, {11, 0x320000, 0, -0x20000}, {6, 0xe0000, 0, -0x30000}, {12, 0x420000}, {-1}};
WorldMapNode gWorld6Nodes[21] = {
    {gWorld6Node0Exits, 0xb9, 0x0, 0x0, 0x8},   {gWorld6Node1Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld6Node2Exits, 0x6b, 0x0, 0x1, 0x9},   {gWorld6Node3Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld6Node4Exits, 0x6d, 0x0, 0x2, 0x9},   {gWorld6Node5Exits, 0x7a, 0x0, 0xd, 0xb},
    {gWorld6Node6Exits, 0x6f, 0x0, 0x3, 0x9},   {gWorld6Node7Exits, 0x71, 0x0, 0x4, 0x9},
    {gWorld6Node8Exits, 0x7c, 0x0, 0x15, 0x29}, {gWorld6Node9Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld6Node10Exits, 0x72, 0x0, 0x5, 0x9},  {gWorld6Node11Exits, 0x74, 0x0, 0x6, 0x9},
    {gWorld6Node12Exits, 0x7e, 0x0, 0xe, 0x1d}, {gWorld6Node13Exits, 0x77, 0x0, 0x9, 0x9},
    {gWorld6Node14Exits, 0xb1, 0x0, 0x11, 0x8}, {gWorld6Node15Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld6Node16Exits, 0x80, 0x0, 0x14},      {gWorld6Node17Exits, 0xb2, 0x0, 0x13, 0x8},
    {gWorld6Node18Exits, 0xb1, 0x0, 0x11, 0x8}, {gWorld6Node19Exits, 0x79, 0x0, 0xa, 0x9},
    {gWorld6Node20Exits, 0xb0, 0x0, 0x12, 0x8}};
WorldMapNodeExit gWorld6Node12Exits[2] = {{0xb, 0xb, 0x43}, {0xff, 0x0, 0x0}};
WorldMapPath gWorld7Paths[24] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7, 0x0, 0x1},
                                 {0x8, 0x0, 0x1},
                                 {0x9},
                                 {0xa, 0x5, 0x2},
                                 {0xb, 0x5, 0x2},
                                 {0xc, 0x5, 0x2},
                                 {0xd, 0x0, 0x1},
                                 {0xe, 0x0, 0x1},
                                 {0xf, 0x0, 0x1},
                                 {0x10, 0x0, 0x1},
                                 {0x11},
                                 {0x12},
                                 {0x13, 0x0, 0x1},
                                 {0x14, 0x0, 0x1},
                                 {0x15, 0x0, 0x40},
                                 {0x16, 0x0, 0x40},
                                 {0x17, 0x0, 0x40}};
u8 gDisplayedValueDrawMode __attribute__((aligned(4)));
WorldMapNodeExit gWorld7Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0xe, 0xd}, {0xff}};
WorldMapNodeExit gWorld2Node5Exits[3] = {{0x4, 0x4, 0x43}, {0x6, 0x5, 0x1}, {0xff}};
WorldMapNodeExit gWorld7Node9Exits[5] = {
    {0x8, 0x8, 0x43}, {0xa, 0x9, 0x1}, {0xf, 0x10, 0x42}, {0x11, 0x14, 0x40}, {0xff}};
WorldMapNodeExit gWorld2Node14Exits[3] = {{0xc, 0xd, 0x43}, {0x13, 0x14, 0x10}, {0xff}};
s32 gWorldMapFlags;
s32 gCanvasMessageIndex;
WorldMapNodeExit gWorld3Node1Exits[4] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x2}, {0xb, 0xa}, {0xff}};
WorldMapNodeExit gWorld6Node16Exits[2] = {{0x5, 0x10, 0x42}, {0xff, 0x0, 0x0}};
WorldMapNodePosition gWorld2KinokoPositions[7] = {{0, -0x120000, 0, -0x1f000},
                                                  {11, -0xa0000, 0, -0x5f000},
                                                  {15, 0x60000, 0, -0x5f000},
                                                  {0x11, 0xe0000, 0, -0x5f000},
                                                  {0x10, 0x120000, 0, 0x22000},
                                                  {0x12, 0x1a0000, 0, -0x5f000},
                                                  {-1}};
s32 gDisplayedValueScale;
WorldMapNodeExit gWorld4Node11Exits[2] = {{0xa, 0xa, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld3Node2Exits[3] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x1}, {0xff}};
u8 gWorld5RoamingEntries[2][2] = {{0x5, 0x1}, {0xa, 0x0}};
WorldMapNodeExit gWorld1Node11Exits[2] = {{0xc, 0xe, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld3Node10Exits[2] = {{0x9, 0x9, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld4Node16Exits[2] = {{0x8, 0x11, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld1Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
u8 **gCurrentScriptPairs;
inline WorldMapSceneFn WorldMapScene::HandlerForGroup5(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_ENTRIES3                          ? &WorldMapScene::DrawEntries
           : use == HANDLER_UPLOAD_SHOW_BGS_START_SHRINK_WRAPPER ? &WorldMapScene::UploadShowBgsStartShrinkWrapper
           : use == HANDLER_INIT_SELECTION_ROWS_WRAPPER          ? &WorldMapScene::InitSelectionRowsWrapper
                                                                 : &WorldMapScene::AdvanceRowOffsetsOrScrollShrink;
}
const u32 gProgressFlagMasks[9] = {0x800000,   0x1000000,  0x2000000,  0x4000000, 0x8000000,
                                   0x10000000, 0x20000000, 0x40000000, 0x80000000};
WorldMapNodeExit gWorld4Node6Exits[3] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x2}, {0xff}};
u8 gWorld2ScriptPair2[8] = {0x17, 0x1a, 0x15, 0x20, 0xff, 0x0, 0x0, 0x0};
s32 gWindowScale;
u8 *gWorld7ScriptPairs[3] = {gWorld7ScriptPair0, gWorld7ScriptPair1, gWorld7ScriptPair2};
u8 gWorld1RoamingEntries[2][2] = {{0x3, 0x1}, {0x6, 0x1}};
WorldMapNodeRevealPosition gWorld2NodePositionsAndReveals[20] = {
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {2, 2}, -0xe0},
    {{{0x2, 0xa, 0x0, 0x0}, {0x2, 0xa, 0x0, 0x0}}, {3, 3}, -0xa0},
    {{{0x3, 0x0, 0x0, 0x0}, {0xb, 0x0, 0x0, 0x0}}, {4, 12}, -0x20},
    {{{0x4, 0xe, 0x0, 0x0}, {0xf, 0x10, 0x0, 0x0}}, {5, 9}, 0x60},
    {{{0x5, 0x6, 0x11, 0x0}, {0x5, 0x6, 0x11, 0x0}}, {7, 7}, 0xa0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0},
    {{{0x7, 0x8, 0x12, 0x0}, {0x7, 0x8, 0x12, 0x0}}, {9, 9}, 0x160},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0},
    {{{0x9, 0x0, 0x0, 0x0}, {0x9, 0x0, 0x0, 0x0}}, {10, 10}, 0x1e0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xa0, 0, -0x40},
    {{{0xd, 0x13, 0x14, 0x0}, {0xc, 0x0, 0x0, 0x0}}, {14, 13}, -0x20, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x20, 0x12, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x120, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220, 0x12, 0x40}};
WorldMapNodeExit gWorld8Node1Exits[3] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0xff}};
u8 gWorld3ScriptPair1[16] = {0x15, 0x18, 5, 0x20, 6, 0, 7, 0, 8, 0, 9, 0, 0x16, 6, 0xff};
OamSourceEntry *gStoredPowerSourceEntries[6] = {0,
                                                &gStoredPowerSourceEntries1,
                                                &gStoredPowerSourceEntries2,
                                                &gStoredPowerSourceEntries3,
                                                &gStoredPowerSourceEntries4,
                                                &gStoredPowerSourceEntries5};
WorldMapNodePosition gWorld7KinokoPositions[7] = {{0, -0x120000, 0, -0x1c000},
                                                  {11, -0xe0000, 0, -0x5c000},
                                                  {12, -0x60000, 0, -0x5c000},
                                                  {13, -0x20000, 0, -0x5c000},
                                                  {14, 0x20000, 0, 0x24000},
                                                  {15, 0xe0000, 0, -0x5c000},
                                                  {-1}};
WorldMapNodeExit gWorld8Node3Exits[3] = {{0x2, 0x2, 0x43}, {0x4, 0x3, 0x1}, {0xff}};
WorldMapNodeExit gWorld8Node6Exits[3] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x1}, {0xff}};
WorldMapNodeExit gWorld5Node21Exits[2] = {{0x11, 0x16, 0x43}, {0xff, 0x0, 0x0}};
u8 gWorld4ScriptPair2[8] = {0x16, 0x1a, 0x14, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapNodeExit gWorld8Node7Exits[3] = {{0x6, 0x6, 0x43}, {0x8, 0x7, 0x1}, {0xff}};
WorldMapNodeExit gWorld4Node7Exits[4] = {{0x6, 0x6, 0x40}, {0x8, 0x7, 0x1}, {0xe, 0x10, 0x42}, {0xff}};
s32 gCurrentNodeCount;
WorldMapNodeExit gWorld6Node17Exits[2] = {{0x6, 0x11, 0x40}, {0xff, 0x0, 0x0}};
u8 gIsRequirementMet __attribute__((aligned(4)));
WorldMapNodeExit gWorld8Node8Exits[3] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0xff}};
WorldMapNodeExit gWorld5Node2Exits[4] = {{0x1, 0x1, 0x43}, {0x3, 0x2, 0x2}, {0xd, 0xc}, {0xff}};
WorldMapNodeExit gWorld7Node12Exits[2] = {{0x3, 0xb, 0x40}, {0xff, 0x0, 0x0}};
u8 gSelectedChoiceIndex __attribute__((aligned(4)));
WorldMapNodeExit gWorld5Node4Exits[4] = {{0x3, 0x3, 0x42}, {0x5, 0x4, 0x1}, {0xd, 0xd, 0x40}, {0xff}};
WorldMapNodeExit gWorld5Node5Exits[4] = {{0x4, 0x4, 0x43}, {0x6, 0x5, 0x1}, {0xe, 0xe}, {0xff}};
WorldMapPath gWorld5Paths[30] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa},
                                 {0xb, 0x0, 0x1},
                                 {0xc, 0x5, 0x2},
                                 {0xd},
                                 {0xe, 0x5, 0x2},
                                 {0xf, 0x0, 0x1},
                                 {0x10, 0x5, 0x2},
                                 {0x11},
                                 {0x12},
                                 {0x13},
                                 {0x14, 0x0, 0x1},
                                 {0x15, 0x0, 0x1},
                                 {0x16, 0x5, 0x2},
                                 {0x17, 0x5, 0x2},
                                 {0x18, 0x0, 0x1},
                                 {0x19, 0x0, 0x4},
                                 {0x1a, 0x0, 0x4},
                                 {0x1b, 0x0, 0x40},
                                 {0x1c, 0x0, 0x40},
                                 {0x1d, 0x0, 0x40}};
WorldMapPath gWorld1Paths[23] = {{0x0},
                                 {0x1},
                                 {0x2},
                                 {0x3},
                                 {0x4},
                                 {0x5},
                                 {0x6},
                                 {0x7},
                                 {0x8},
                                 {0x9},
                                 {0xa, 0x0, 0x1},
                                 {0xb, 0x5, 0x2},
                                 {0xc, 0x0, 0x1},
                                 {0xd, 0x5, 0x2},
                                 {0xe},
                                 {0xf, 0x5, 0x2},
                                 {0x10},
                                 {0x11, 0x5, 0x2},
                                 {0x12, 0x0, 0x40},
                                 {0x13, 0x0, 0x40},
                                 {0x14, 0x0, 0x40},
                                 {0x15, 0x0, 0x1},
                                 {0x16, 0x0, 0x1}};
WorldMapNodeExit gWorld5Node15Exits[3] = {{0x7, 0xf, 0x41}, {0xc, 0x19, 0x50}, {0xff}};
s32 gWorldFileIds[8][16] = {
    {FILE_MAP_W1_NSBMD, FILE_MAP_W1_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W1_NSBTA, FILE_MAP_W1_NSBTP,
     FILE_MAP_W1_TREE_NSBMD, FILE_MAP_W1_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W1_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA,
     FILE_MAP_W1_CASTLE_NSBMD, FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W1_KINOKO_B_NSBMD, FILE_MAP_W1_KINOKO_G_NSBMD,
     FILE_MAP_W1_KINOKO_P_NSBMD, FILE_MAP_W1_KINOKO_R_NSBMD},
    {FILE_MAP_W2_NSBMD, FILE_MAP_W2_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W2_NSBTA, FILE_MAP_W2_NSBTP,
     FILE_MAP_W2_TREE_NSBMD, FILE_MAP_W2_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W2_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA,
     FILE_MAP_W2_CASTLE_NSBMD, FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W2_KINOKO_B_NSBMD, FILE_MAP_W2_KINOKO_G_NSBMD,
     FILE_MAP_W2_KINOKO_P_NSBMD, FILE_MAP_W2_KINOKO_R_NSBMD},
    {FILE_MAP_W3_NSBMD, FILE_MAP_W3_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W3_NSBTA, FILE_MAP_W3_NSBTP,
     FILE_MAP_W3_TREE_NSBMD, FILE_MAP_W3_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W3_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA,
     FILE_MAP_W1_CASTLE_NSBMD, FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W3_KINOKO_B_NSBMD, FILE_MAP_W3_KINOKO_G_NSBMD,
     FILE_MAP_W3_KINOKO_P_NSBMD, FILE_MAP_W3_KINOKO_R_NSBMD},
    {FILE_MAP_W4_NSBMD, FILE_MAP_W4_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W4_NSBTA, FILE_MAP_W4_NSBTP,
     FILE_MAP_W4_TREE_NSBMD, FILE_MAP_W4_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W2_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA,
     FILE_MAP_W2_CASTLE_NSBMD, FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W2_KINOKO_B_NSBMD, FILE_MAP_W2_KINOKO_G_NSBMD,
     FILE_MAP_W2_KINOKO_P_NSBMD, FILE_MAP_W2_KINOKO_R_NSBMD},
    {FILE_MAP_W5_NSBMD, FILE_MAP_W5_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W5_NSBTA, FILE_00DUMMY, FILE_MAP_W5_TREE_NSBMD,
     FILE_MAP_W5_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W5_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA, FILE_MAP_W5_CASTLE_NSBMD,
     FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W5_KINOKO_B_NSBMD, FILE_MAP_W5_KINOKO_G_NSBMD, FILE_MAP_W5_KINOKO_P_NSBMD,
     FILE_MAP_W5_KINOKO_R_NSBMD},
    {FILE_MAP_W6_NSBMD, FILE_MAP_W6_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W6_NSBTA, FILE_MAP_W6_NSBTP, FILE_00DUMMY,
     FILE_00DUMMY, FILE_00DUMMY, FILE_MAP_W2_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA, FILE_MAP_W2_CASTLE_NSBMD,
     FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W2_KINOKO_B_NSBMD, FILE_MAP_W2_KINOKO_G_NSBMD, FILE_MAP_W2_KINOKO_P_NSBMD,
     FILE_MAP_W2_KINOKO_R_NSBMD},
    {FILE_MAP_W7_NSBMD, FILE_MAP_W7_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W7_NSBTA, FILE_MAP_W7_NSBTP,
     FILE_MAP_W7_TREE_NSBMD, FILE_MAP_W7_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W7_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA,
     FILE_MAP_W7_CASTLE_NSBMD, FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W7_KINOKO_B_NSBMD, FILE_MAP_W7_KINOKO_G_NSBMD,
     FILE_MAP_W7_KINOKO_P_NSBMD, FILE_MAP_W7_KINOKO_R_NSBMD},
    {FILE_MAP_W8_NSBMD, FILE_MAP_W8_MOVE_NSBCA, FILE_00DUMMY, FILE_MAP_W8_NSBTA, FILE_00DUMMY, FILE_MAP_W8_TREE_NSBMD,
     FILE_MAP_W8_TREE_NSBCA, FILE_00DUMMY, FILE_MAP_W8_TOWER_NSBMD, FILE_MAP_W1_TOWER_NSBCA, FILE_MAP_W8_CASTLE_NSBMD,
     FILE_MAP_W1_CASTLE_NSBCA, FILE_MAP_W8_KINOKO_B_NSBMD, FILE_MAP_W8_KINOKO_G_NSBMD, FILE_MAP_W8_KINOKO_P_NSBMD,
     FILE_MAP_W8_KINOKO_R_NSBMD}};
WorldMapNodeExit gWorld8Node18Exits[2] = {{0xb, 0x11, 0x43}, {0xff, 0x0, 0x0}};
s32 gButtonComboLetterX = 0x58;
WorldMapNodeExit gWorld4Node15Exits[2] = {{0xe, 0xf, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld6Node3Exits[4] = {{0x2, 0x2, 0x42}, {0x4, 0x3, 0x1}, {0xd, 0xe, 0x40}, {0xff}};
WorldMapNode gWorld3Nodes[18] = {
    {gWorld3Node0Exits, 0xb9, 0x0, 0x0, 0x8},   {gWorld3Node1Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld3Node2Exits, 0x2c, 0x0, 0x1, 0x9},   {gWorld3Node3Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld3Node4Exits, 0x2e, 0x0, 0x2, 0x9},   {gWorld3Node5Exits, 0x3d, 0x0, 0xd, 0xb},
    {gWorld3Node6Exits, 0xb9, 0x0, 0x14},       {gWorld3Node7Exits, 0x30, 0x0, 0x3, 0x9},
    {gWorld3Node8Exits, 0x3a, 0x0, 0xc, 0x9},   {gWorld3Node9Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld3Node10Exits, 0x3f, 0x0, 0xe, 0x1d}, {gWorld3Node11Exits, 0x33, 0x0, 0x9, 0x9},
    {gWorld3Node12Exits, 0xb1, 0x0, 0x11, 0x8}, {gWorld3Node13Exits, 0x36, 0x0, 0xa, 0x9},
    {gWorld3Node14Exits, 0xb2, 0x0, 0x13, 0x8}, {gWorld3Node15Exits, 0x38, 0x0, 0xb, 0x9},
    {gWorld3Node16Exits, 0xb0, 0x0, 0x12, 0x8}, {gWorld3Node17Exits, 0x41, 0x0, 0x10, 0x8}};
WorldMapNodePosition gWorld6KinokoPositions[7] = {{0, -0x120000, 0, -0x1f000},
                                                  {14, -0xa0000, 0, -0x1f000},
                                                  {15, -0x20000, 0, -0x5f000},
                                                  {0x11, 0x60000, 0, -0x5f000},
                                                  {0x12, 0xe0000, 0, -0x5f000},
                                                  {0x14, 0x1a0000, 0, -0x1f000},
                                                  {-1}};
u8 *gWorld5ScriptPairs[3] = {gWorld5ScriptPair0, gWorld5ScriptPair1, gWorld5ScriptPair2};
u8 gWorld8ScriptPair1[12] = {0x12, 0x18, 3, 0x20, 4, 0, 5, 0, 0x13, 6, 0xff};
u8 gWorld4ScriptPair1[20] = {0x15, 0x18, 4, 0x20, 5, 0, 6, 0, 7, 0, 8, 0, 9, 0, 10, 0, 0x16, 6, 0xff};
WorldMapNodeExit gWorld1Node9Exits[2] = {{0x4, 0xc, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld8Node14Exits[2] = {{0x7, 0xd, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld5Node14Exits[2] = {{0x5, 0xe, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld2Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
u8 gIsScrolling __attribute__((aligned(4)));
WorldMapNodePosition gWorld6BuildingPositions[4] = {
    {5, 0x20000, 0, -0x22000}, {8, 0x120000, 0, -0x22000}, {12, 0x220000, 0, -0x2d000}, {-1}};
WorldMapNodeExit gWorld2Node9Exits[4] = {{0x8, 0x8, 0x43}, {0xa, 0x9, 0x1}, {0x10, 0x10, 0x40}, {0xff}};
WorldMapNodeExit gWorld1Node18Exits[3] = {{0x2, 0xa, 0x43}, {0xe, 0x16, 0x1}, {0xff}};
u8 gMaxSelectedIndexByPanel[4] = {0x2, 0x3, 0x0, 0x0};
u8 gWorld7RoamingEntries[2][2] = {{0x3, 0x1}, {0x7, 0x0}};
WorldMapNodeExit gWorld7Node10Exits[2] = {{0x9, 0x9, 0x43}, {0xff, 0x0, 0x0}};
const s16 gEntryOffsetYByFrame[22] = {0,  -1, -2, -2, -3, -3, -4, -4, -5, -5, -6,
                                      -6, -5, -5, -4, -4, -3, -3, -2, -2, -1, -1};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup6(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_INITIAL_STATE                ? &WorldMapScene::AdvanceInitialState
           : use == HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE4 ? &WorldMapScene::AdvanceBySelectionScreenState
           : use == HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE3 ? &WorldMapScene::AdvanceBySelectionScreenState
                                                               : &WorldMapScene::AdvanceSelectionInputWrapper;
}
WorldMapNodeExit gWorld3Node5Exits[3] = {{0x4, 0x4, 0x43}, {0x7, 0x5, 0x1}, {0xff}};
WorldMapNodeExit gWorld7Node14Exits[3] = {{0x2, 0xd, 0x43}, {0x5, 0xe, 0x1}, {0xff}};
WorldMapNodeExit gWorld7Node15Exits[3] = {{0x6, 0xf, 0x43}, {0x9, 0x10, 0x1}, {0xff}};
WorldMapNodeExit gWorld6Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
u8 gWorld5ScriptPair2[8] = {0x1d, 0x1a, 0x1b, 0x20, 0xff, 0x0, 0x0, 0x0};
WorldMapNodePosition gWorld7BuildingPositions[3] = {{5, 0x60000, 0, -0x20000}, {10, 0x1a0000, 0, -0x30000}, {-1}};
const u32 gFogTable[8] = {0xc080400,  0x1c181410, 0x2c282420, 0x3c383430,
                          0x4c484440, 0x5c585450, 0x6c686460, 0x7c787470};
WorldMapNode *gCurrentNodes;
WorldMapNodeExit gWorld4Node17Exits[2] = {{0x9, 0x12, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld4Node9Exits[4] = {{0x8, 0x8, 0x43}, {0xa, 0x9, 0x1}, {0x11, 0x12, 0x2}, {0xff}};
inline WorldMapSceneFn WorldMapScene::HandlerForGroup7(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_DRAW_SELECTION_ROWS_WRAPPER6            ? &WorldMapScene::DrawSelectionRowsWrapper
           : use == HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE5    ? &WorldMapScene::AdvanceBySelectionScreenState
           : use == HANDLER_DRAW_ENTRIES4                         ? &WorldMapScene::DrawEntries
           : use == HANDLER_ADVANCE_ROW_OFFSETS_OR_SCROLL_SHRINK2 ? &WorldMapScene::AdvanceRowOffsetsOrScrollShrink
                                                                  : &WorldMapScene::RecordTouchedEntry;
}
void (WorldMapScene::*gStateHandlerTable[])() = {WorldMapScene::HandlerForGroup6(HANDLER_ADVANCE_INITIAL_STATE),
                                                 WorldMapScene::HandlerForGroup2(HANDLER_ADVANCE_MAP_STATE),
                                                 WorldMapScene::HandlerForGroup1(HANDLER_ADVANCE_MENU_STATE),
                                                 &WorldMapScene::AdvanceSaveChoiceState,
                                                 WorldMapScene::HandlerForGroup3(HANDLER_NOP_STATE_HANDLER)};
WorldMapNodeExit gWorld8Node10Exits[3] = {{0x9, 0x9, 0x43}, {0xb, 0xa, 0x1}, {0xff}};
WorldMapNodePosition gWorld4KinokoPositions[7] = {{0, -0x120000, 0, -0x1f000},
                                                  {12, -0xa0000, 0, -0x5f000},
                                                  {13, -0x60000, 0, 0x22000},
                                                  {15, 0x60000, 0, -0x5f000},
                                                  {0x11, 0x1a0000, 0, -0x5f000},
                                                  {0x12, 0x1e0000, 0, -0x5f000},
                                                  {-1}};
WorldMapNodeExit gWorld5Node13Exits[3] = {{0x2, 0xc, 0x43}, {0x4, 0xd, 0x1}, {0xff}};
WorldMapNodeExit gWorld5Node10Exits[4] = {{0x9, 0x9, 0x42}, {0xb, 0xa, 0x1}, {0x16, 0x17, 0x3}, {0xff}};
WorldMapNodePosition gWorld3KinokoPositions[5] = {{0, -0x120000, 0, -0x20000},
                                                  {12, -0x60000, 0, -0x20000},
                                                  {14, 0xa0000, 0, -0x60000},
                                                  {0x10, 0x120000, 0, -0x20000},
                                                  {-1}};
WorldMapNodeExit gWorld6Node4Exits[4] = {{0x3, 0x3, 0x43}, {0x5, 0x4, 0x1}, {0xf, 0xf, 0x2}, {0xff}};
s32 gCameraShakeAmount;
WorldMapNodeExit gWorld1Node4Exits[4] = {{0xe, 0x4, 0x43}, {0x5, 0x5, 0x1}, {0x9, 0xc}, {0xff}};
WorldMapNodeExit gWorld1Node6Exits[4] = {{0xf, 0x7, 0x43}, {0x10, 0x8, 0x1}, {0xd, 0x11}, {0xff}};
u8 *gWorld8ScriptPairs[5] = {gWorld8ScriptPair0, gWorld8ScriptPair1, gWorld8ScriptPair2, gWorld8ScriptPair3,
                             gWorld8ScriptPair4};
u8 gWorld1ScriptPair1[16] = {0x13, 0x18, 5, 0x20, 6, 0, 7, 0, 8, 0, 9, 0, 0x14, 6, 0xff};
WorldMapNodeExit gWorld1Node7Exits[2] = {{0x10, 0x9, 0x43}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld8Node13Exits[2] = {{0x5, 0xc, 0x41}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld7Node1Exits[4] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0xb, 0xa, 0x2}, {0xff}};
WorldMapNodeExit gWorld7Node3Exits[4] = {{0x2, 0x2, 0x43}, {0x4, 0x3, 0x1}, {0xc, 0xb, 0x2}, {0xff}};
WorldMapNodeExit gWorld3Node3Exits[4] = {{0x2, 0x2, 0x42}, {0x4, 0x3, 0x1}, {0xb, 0xc, 0x40}, {0xff}};
OamSourceEntry *gWorldMapOamEntries[24] = {
    &gWorldMapOamEntries0,  gWorldMapOamEntries1,      gWorldMapOamEntries2,      gWorldMapOamEntries3,
    gWorldMapOamEntries4,   gWorldMapOamEntries5,      gWorldMapOamEntries6,      gWorldMapOamEntries7,
    gWorldMapOamEntries8,   gWorldMapOamEntries9,      gWorldMapOamEntries10,     gWorldMapOamEntries11,
    gWorldMapOamEntries12,  gWorldMapOamEntries13,     gWorldMapOamEntries14,     gWorldMapOamEntries15,
    gWorldMapOamEntries16,  gWorldMapSharedOamEntries, gWorldMapSharedOamEntries, gWorldMapSharedOamEntries,
    &gWorldMapOamEntries20, gWorldMapOamEntries21,     gWorldMapOamEntries22,     gWorldMapSharedOamEntries};
WorldMapNodeRevealPosition gWorld6NodePositionsAndReveals[21] = {
    {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x0}}, {0, 0}, -0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xe0},
    {{{0x2, 0x3, 0x0, 0x0}, {0x2, 0x3, 0x0, 0x0}}, {4, 4}, -0xe0, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x60},
    {{{0x4, 0xf, 0x0, 0x0}, {0x4, 0xf, 0x0, 0x0}}, {5, 5}, -0x20},
    {{{0x5, 0x0, 0x0, 0x0}, {0x5, 0x0, 0x0, 0x0}}, {6, 6}, 0x20},
    {{{0x6, 0x11, 0x0, 0x0}, {0x6, 0x11, 0x0, 0x0}}, {7, 7}, 0x60},
    {{{0x7, 0x12, 0x0, 0x0}, {0x7, 0x12, 0x0, 0x0}}, {8, 8}, 0xe0},
    {{{0x8, 0x9, 0x13, 0x0}, {0x8, 0x9, 0x13, 0x0}}, {10, 10}, 0x120},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x160},
    {{{0xa, 0x0, 0x0, 0x0}, {0xa, 0x0, 0x0, 0x0}}, {11, 11}, 0x160, 0, -0x40},
    {{{0xb, 0x0, 0x0, 0x0}, {0xb, 0x0, 0x0, 0x0}}, {12, 12}, 0x1e0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x220},
    {{{0xd, 0xe, 0x3, 0x0}, {0xd, 0xe, 0x3, 0x0}}, {4, 4}, -0xa0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0xa0},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, -0x20, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x60, 0, -0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0xe0, 0, -0x40},
    {{{0x14, 0x15, 0x0, 0x0}, {0x14, 0x15, 0x0, 0x0}}, {11, 11}, 0x1a0, 0, 0x40},
    {{{0x0, 0x0, 0x0, 0x0}, {0x0, 0x0, 0x0, 0x0}}, {0, 0}, 0x1a0}};
u8 gWorld8ScriptPair0[12] = {0, 0, 1, 0x20, 2, 0, 0x12, 4, 0xff};
u8 gWorld5ScriptPair1[20] = {0x1c, 0x18, 5, 0x20, 6, 0, 7, 0, 8, 0, 9, 0, 10, 0, 0x1d, 6, 0xff};
WorldMapNodeExit gWorld4Node13Exits[3] = {{0x1, 0xc, 0x43}, {0x4, 0xd, 0x1}, {0xff}};
u8 gWorld2ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x16, 4, 0xff};
WorldMapNode gWorld4Nodes[19] = {
    {gWorld4Node0Exits, 0xb9, 0x0, 0x0, 0x8},   {gWorld4Node1Exits, 0x42, 0x0, 0x1, 0x9},
    {gWorld4Node2Exits, 0x43, 0x0, 0x2, 0x9},   {gWorld4Node3Exits, 0x45, 0x0, 0x3, 0x9},
    {gWorld4Node4Exits, 0x53, 0x0, 0xd, 0xb},   {gWorld4Node5Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld4Node6Exits, 0x47, 0x0, 0x4, 0x9},   {gWorld4Node7Exits, 0xb9, 0x0, 0x14, 0x100},
    {gWorld4Node8Exits, 0x50, 0x0, 0xc, 0x9},   {gWorld4Node9Exits, 0x49, 0x0, 0x5, 0x9},
    {gWorld4Node10Exits, 0x4c, 0x0, 0x6, 0x9},  {gWorld4Node11Exits, 0x55, 0x0, 0xe, 0x1d},
    {gWorld4Node12Exits, 0xb1, 0x0, 0x11, 0x8}, {gWorld4Node13Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld4Node14Exits, 0x4e, 0x0, 0x9, 0x9},  {gWorld4Node15Exits, 0xb2, 0x0, 0x13, 0x8},
    {gWorld4Node16Exits, 0x57, 0x0, 0x10, 0x8}, {gWorld4Node17Exits, 0xb0, 0x0, 0x12, 0x8},
    {gWorld4Node18Exits, 0xb1, 0x0, 0x11, 0x8}};
WorldMapNodeExit gWorld3Node0Exits[2] = {{0x1, 0x0, 0x1}, {0xff, 0x0, 0x0}};
u8 gWorld6RoamingEntries[2][2] = {{0x8, 0x1}, {0xa, 0x0}};
WorldMapNodeExit gWorld5Node6Exits[4] = {{0x5, 0x5, 0x43}, {0x7, 0x6, 0x2}, {0x10, 0x10}, {0xff}};
WorldMapNodePosition gWorld4BuildingPositions[3] = {{4, 0x20000, 0, -0x22000}, {11, 0x220000, 0, -0x2d000}, {-1}};
WorldMapNodeExit gWorld8Node15Exits[2] = {{0x9, 0xe, 0x42}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld2Node11Exits[2] = {{0x2, 0xa, 0x40}, {0xff, 0x0, 0x0}};
WorldMapNodeExit gWorld1Node12Exits[4] = {{0xf, 0xf, 0x42}, {0xb, 0xe, 0x3}, {0x10, 0x10, 0x1}, {0xff}};
WorldMapNodeExit gWorld6Node14Exits[2] = {{0xd, 0xd, 0x40}, {0xff, 0x0, 0x0}};
ScaleWave::~ScaleWave() {}

ButtonCombo::~ButtonCombo() {}

WorldMapScene *CreateWorldMapScene(void) {
    return new WorldMapScene();
}

void ScaleWave::StartWave(s32 mode) {
    mAmplitude = 0x333;
    mScaleFactor = 0x1000;
    mWaveAngle = 0;
    mTimer = FRAMES_PER_SECOND / 2;
    mMode = mode;
    switch (mMode) {
        case 2:
            mTimer = 50;
            gTouchedWorldIndex = gSaveCache.mWorldIndex;
            break;
        case 0:
            gIsWorldTouchEnabled = 0;
            break;
        default:
            mAmplitude = 0x333;
            mWaveAngle = ANGLE_HALF_TURN;
            break;
    }
}

void ScaleWave::AdvanceWave() {
    if (gTouchedWorldIndex == -1) {
        return;
    }
    mScaleFactor = (MUL_FIXED12_ROUNDED(mAmplitude, FX_SinIdx((u16) (s16) mWaveAngle)) & ~0xff) + 0x1000;
    mWaveAngle = mWaveAngle + 0x1000;
    switch (mMode) {
        case 2:
            if (mTimer > 0) {
                mTimer = mTimer - 1;
                mDecayFrames = 0;
            }
            if (mTimer == 0) {
                mAmplitude = MUL_FIXED12_ROUNDED(mAmplitude, 0xf5c);
                mDecayFrames = mDecayFrames + 1;
            }
            if (gIsWorldTouchEnabled == 0) {
                return;
            }
            if (mDecayFrames <= 20) {
                return;
            }
            if (mTimer != 0) {
                return;
            }
            if (((0x1000 - mScaleFactor) << 4) != 0) {
                return;
            }
            mScaleFactor = 0x1000;
            mWaveAngle = 0;
            gTouchedWorldIndex = -1;
            break;
        case 0:
            if (mTimer >= 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer != 0) {
                return;
            }
            gTargetWorldIndex = gTouchedWorldIndex;
            StartSoundId(SE_SYS_WORLD_CHG, NULL);
            gIsWorldTouchEnabled = 0;
            break;
        default:
            if ((u32) mWaveAngle >= 0x10000) {
                gTouchedWorldIndex = -1;
            }
            break;
    }
}

void WorldMapScene::DrawSelectionState() {
    static void (WorldMapScene::*v1[11])() = {HandlerForGroup7(HANDLER_DRAW_ENTRIES4),
                                              HandlerForGroup2(HANDLER_DRAW_ENTRIES2),
                                              HandlerForGroup7(HANDLER_DRAW_SELECTION_ROWS_WRAPPER6),
                                              HandlerForGroup4(HANDLER_DRAW_SELECTION_ROWS_WRAPPER5),
                                              HandlerForGroup4(HANDLER_DRAW_SELECTION_ROWS_WRAPPER4),
                                              &WorldMapScene::DrawSelectionRowsWrapper,
                                              HandlerForGroup3(HANDLER_DRAW_SELECTION_ROWS_WRAPPER3),
                                              HandlerForGroup2(HANDLER_DRAW_SELECTION_ROWS_WRAPPER2),
                                              HandlerForGroup1(HANDLER_DRAW_SELECTION_ROWS_WRAPPER),
                                              HandlerForGroup5(HANDLER_DRAW_ENTRIES3),
                                              HandlerForGroup1(HANDLER_DRAW_ENTRIES)};
    (this->*v1[gSelectionScreenState])();
}

u8 gWorld3ScriptPair0[16] = {0, 0, 1, 0x20, 2, 0, 3, 0, 4, 0, 0x15, 4, 0xff};
WorldMapNodeExit gWorld7Node16Exits[4] = {{0x6, 0x11, 0x43}, {0x11, 0x13, 0x1}, {0x7, 0x12, 0x2}, {0xff}};
WorldMapNodeExit gWorld4Node8Exits[4] = {{0x7, 0x7, 0x43}, {0x9, 0x8, 0x1}, {0x10, 0x11}, {0xff}};
LightDirection gLightDirections[8] = {{-0xae0, -0x1000, -0xdc0}, {-0xae0, -0x1000, -0xdc0}, {-0xae0, -0x1000, -0xdc0},
                                      {-0xae0, -0x1000, -0xdc0}, {-0xae0, -0x1000, -0xdc0}, {-0xae0, -0x1000, -0xdc0},
                                      {-0xae0, -0x1000, -0xdc0}, {-0xae0, -0x1000, -0xdc0}};
void WorldMapScene::DrawEntries() {
    s32 i;
    if ((u8) (gWorldFirstNodesLowSetMask & (1 << gSaveCache.mWorldIndex)) != 0) {
        AddOamEntriesForLayoutEntry(&mEntries[0x18], &mEntries[0x18], 1, NULL, 0, -gSubBgScrollHorizontal, 0, 0, 0x10);
    }
    AddOamEntriesForLayoutEntry(&mEntries[0x13], &(mEntries + 0xa)[gSaveCache.mWorldIndex], 1, NULL, 0,
                                -gSubBgScrollHorizontal, 0, 0, 0x10);
    AddOamEntriesForLayoutEntry(&mEntries[0x12], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, 0, 0, 0x10);
    for (i = 0; i < 2; i++) {
        s32 number = GetSlotLivesRemaining(0);
        s32 digit;
        if (i != 0) {
            digit = number / 10;
        } else {
            digit = number % 10;
        }
        if (i == 0 || digit != 0) {
            AddOamEntriesForLayoutEntry(&mEntries[gDigitEntryIndices[i]], &mEntries[digit], 1, NULL, 0,
                                        -gSubBgScrollHorizontal, 0, 0, 0x10);
        }
    }
    AddOamEntriesForLayoutEntry(&(mEntries + 0x14)[gCharacterIndex], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, 0, 0,
                                0x10);
    for (s32 j = 0; j < 8; j++) {
        AddOamEntriesForLayoutEntry(&(mEntries + 0x2d)[j], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, 0, 0, 0x10);
    }
    u32 stepIndex = (u32) (mDrawFrames / 3) % 7;
    mDrawFrames++;
    AddOamEntriesForLayoutEntry(&(mEntries + 0x38)[gSaveCache.mWorldIndex], NULL, 1, NULL, 0, -gSubBgScrollHorizontal,
                                gEntryOffsetYByStep[stepIndex], 0, 0x10);
    for (s32 worldIndex = 0; worldIndex < 8; worldIndex++) {
        PlaneVector *selectedScale;
        if (worldIndex != gTouchedWorldIndex) {
            static PlaneVector v1(0x1000, 0x1000);
            selectedScale = &v1;
        } else {
            static PlaneVector waveScale;
            waveScale.mX = gScaleWave.mScaleFactor;
            waveScale.mY = gScaleWave.mScaleFactor;
            selectedScale = &waveScale;
        }
        PlaneVector scale = *selectedScale;
        s32 shiftedScaleDeficit = worldIndex != gTouchedWorldIndex ? 0 : (0x1000 - gScaleWave.mScaleFactor) << 4;
        u8 worldAddend = 0;
        s32 drawOffset = shiftedScaleDeficit >> 12;
        if ((u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_MAP_ENTERED) != 0) {
            switch (worldIndex) {
                case 0:
                case 7:
                    worldAddend = 0xfd;
                    break;
                case 1:
                case 5:
                    worldAddend = 0xfc;
                    break;
                case 2:
                case 3:
                    worldAddend = 0xfe;
                    break;
                case 4:
                case 6:
                    worldAddend = 0xff;
                    break;
            }
        }
        AddOamEntriesForLayoutEntry(&(mEntries + 0x25)[worldIndex], NULL, 1, &scale, 0,
                                    drawOffset - gSubBgScrollHorizontal, drawOffset, worldAddend, 0x10);
    }
    for (s32 flagIndex = 0; flagIndex < 9; flagIndex++) {
        u8 flagAddend;
        if ((gSaveCache.mProgressFlags & gProgressFlagMasks[flagIndex]) != 0) {
            flagAddend = 0xff;
        } else {
            flagAddend = 0;
        }
        AddOamEntriesForLayoutEntry(&(mEntries + 0x1c)[flagIndex], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, 0,
                                    flagAddend, 0x10);
    }
    s32 isAnyLaterWorldFlagged = 0;
    for (i = 1; i <= 7; i++) {
        if ((u16) (gSaveCache.mWorldFlags.mWords[i] & WORLD_FLAG_MAP_ENTERED) != 0) {
            isAnyLaterWorldFlagged = 1;
            break;
        }
    }
    if (isAnyLaterWorldFlagged == 0) {
        return;
    }
    AddOamEntriesForLayoutEntry(&mEntries[0x35], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, 0, 0, 0x10);
    u32 cycleFrame = (u32) mDrawFrames % 0x7e;
    s32 j = 0;
    if (cycleFrame < 0x42) {
        j = gEntryOffsetYByFrame[cycleFrame % 0x16];
    }
    AddOamEntriesForLayoutEntry(&mEntries[0x36], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, j, 0, 0x10);
    AddOamEntriesForLayoutEntry(&mEntries[0x37], NULL, 1, NULL, 0, -gSubBgScrollHorizontal, j, 0, 0x10);
}

WorldMapNodeExit gWorld2Node1Exits[3] = {{0x0, 0x0, 0x43}, {0x2, 0x1, 0x1}, {0xff}};
WorldMapNodeExit gWorld2Node10Exits[3] = {{0x9, 0x9, 0x43}, {0x13, 0x13, 0x40}, {0xff}};
void WorldMapScene::DrawSelectionRowsWrapper() {
    DrawSelectionRows();
}

void WorldMapScene::AdvanceSelectionState() {
    static void (WorldMapScene::*v1[11])() = {HandlerForGroup7(HANDLER_RECORD_TOUCHED_ENTRY),
                                              HandlerForGroup1(HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE),
                                              HandlerForGroup5(HANDLER_INIT_SELECTION_ROWS_WRAPPER),
                                              HandlerForGroup5(HANDLER_ADVANCE_ROW_OFFSETS_OR_SCROLL_SHRINK),
                                              HandlerForGroup6(HANDLER_ADVANCE_SELECTION_INPUT_WRAPPER),
                                              HandlerForGroup2(HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE2),
                                              HandlerForGroup6(HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE3),
                                              HandlerForGroup6(HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE4),
                                              HandlerForGroup7(HANDLER_ADVANCE_BY_SELECTION_SCREEN_STATE5),
                                              HandlerForGroup5(HANDLER_UPLOAD_SHOW_BGS_START_SHRINK_WRAPPER),
                                              HandlerForGroup7(HANDLER_ADVANCE_ROW_OFFSETS_OR_SCROLL_SHRINK2)};
    (this->*v1[gSelectionScreenState])();
}

static inline BOOL IsFirstTouchJustPressed(void) {
    return gTouchDown[0] != 0 && gTouchChanged[0] != 0;
}

void WorldMapScene::RecordTouchedEntry() {
    if (gTouchedWorldIndex != -1) {
        return;
    }
    if (gIsWorldTouchEnabled == 0) {
        return;
    }
    if (!IsFirstTouchJustPressed()) {
        return;
    }
    s32 touchedIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
    switch (touchedIndex) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            if ((u16) (gSaveCache.mWorldFlags.mWords[touchedIndex] & WORLD_FLAG_MAP_ENTERED) == 0) {
                return;
            }
            gTouchedWorldIndex = touchedIndex & 7;
            if (touchedIndex != gSaveCache.mWorldIndex) {
                gScaleWave.StartWave(0);
                StartSoundId(SE_SYS_DECIDE, NULL);
            } else {
                gScaleWave.StartWave(1);
                StartSoundId(SE_SYS_DECIDE, NULL);
            }
            break;
    }
}

void WorldMapScene::AdvanceBySelectionScreenState() {
    switch (gSelectionScreenState) {
        case SELECTION_STATE_SCROLL_GROW:
            AdvanceScrollGrowHideBgsSetOffsets();
            break;
        case SELECTION_STATE_THIRD_ROW_OFFSET_GROW:
            AdvanceThirdRowOffsetGrow();
            break;
        case SELECTION_STATE_THIRD_ROW_OFFSET_SHRINK:
            AdvanceThirdRowOffsetShrink();
            break;
        case SELECTION_STATE_TIMER_THEN_ZERO_PROGRESS:
            AdvanceTimerThenZeroProgressOffsets();
            break;
        case SELECTION_STATE_ROW_OFFSETS_GROW_WRITE:
            AdvanceRowOffsetsGrowThenWrite();
            break;
    }
}

void WorldMapScene::InitSelectionRowsWrapper() {
    InitSelectionRows();
}

void WorldMapScene::AdvanceRowOffsetsOrScrollShrink() {
    if (gSelectionScreenState == SELECTION_STATE_ROW_OFFSETS_TO_ZERO) {
        AdvanceRowOffsetsToZero();
    } else {
        AdvanceScrollShrinkUntilZero();
    }
}

void WorldMapScene::AdvanceSelectionInputWrapper() {
    AdvanceSelectionInput();
}

void WorldMapScene::UploadShowBgsStartShrinkWrapper() {
    UploadShowBgsStartShrink();
}

s32 GetButtonComboPressedY(void) {
    return gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_Y;
}

s32 GetButtonComboPressedX(void) {
    return gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_X;
}

s32 GetButtonComboPressedR(void) {
    return gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_R;
}

s32 GetButtonComboPressedL(void) {
    return gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_L;
}

void ButtonCombo::ClearMatchedCount() {
    mMatchedCount = 0;
}

BOOL ButtonCombo::AdvanceMatch() {
    if (mMatchedCount < 8) {
        if (gButtonComboSteps[mMatchedCount].mMatchFunc() != 0) {
            mMatchedCount = mMatchedCount + 1;
        } else if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits != 0) {
            ClearMatchedCount();
            return FALSE;
        }
    }
    if (mMatchedCount >= 8) {
        if (gStuckWatchEnabled == 0) {
            gStuckWatchEnabled = 1;
            StartSoundId(SE_SYS_SCROLL_COMAND, NULL);
        } else {
            gStuckWatchEnabled = 0;
            StartSoundId(SE_SYS_WARNING, NULL);
        }
        ClearMatchedCount();
        return TRUE;
    }
    return FALSE;
}

void WorldMapScene::ClearMatchedCountWrapper() {
    gButtonCombo.ClearMatchedCount();
}

BOOL WorldMapScene::AdvanceButtonCombo() {
    if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHOICE_STARTED) == 0) {
        return FALSE;
    }
    return gButtonCombo.AdvanceMatch();
}

s32 WorldMapScene::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    u32 worldIndex = creationValue & 0xf;
    u32 pairBits = 0;
    s32 i;
    gWorldMapCreationValue = worldIndex | 0x4000;
    gSaveCache.mWorldIndex = worldIndex;
    gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_MAP_ENTERED;
    gTargetWorldIndex = worldIndex;
    for (i = 0; i < 9; i++) {
        if ((u16) (gSaveCache.mWorldFlags.mWords[gWorldPairs[i].mFirstWorldIndex] & WORLD_FLAG_MAP_ENTERED) != 0 &&
            (u16) (gSaveCache.mWorldFlags.mWords[gWorldPairs[i].mSecondWorldIndex] & WORLD_FLAG_MAP_ENTERED) != 0) {
            if (IsAnyFlaggedEntryHighBitSet(gWorldPairs[i].mFirstWorldIndex) != 0) {
                pairBits |= gWorldPairs[i].mBit;
            }
        }
    }
    gSaveCache.mProgressFlags |= pairBits;
    ShutDownConnection();
    gCurrentSlot = 0;
    gCourseSetupFlags = gCourseSetupFlags & 0x7fffffff;
    gCurrentNodes = gWorldMapTables[worldIndex].mNodes;
    gCurrentPaths = gWorldMapTables[worldIndex].mPaths;
    gCurrentRoamingEntries = gWorldMapTables[worldIndex].mRoamingEntries;
    gCurrentNodePositionsAndReveals = gWorldMapTables[worldIndex].mNodePositionsAndReveals;
    gCurrentDragonPositions = gWorldMapTables[worldIndex].mDragonPositions;
    gCurrentBuildingPositions = gWorldMapTables[worldIndex].mBuildingPositions;
    gCurrentKinokoPositions = gWorldMapTables[worldIndex].mKinokoPositions;
    gCurrentScriptPairs = gWorldMapTables[worldIndex].mScriptPairs;
    gCurrentNodeCount = gWorldMapTables[worldIndex].mNodeCount;
    gCurrentPathCount = gWorldMapTables[worldIndex].mPathCount;
    gCurrentFlags = gWorldMapTables[worldIndex].mFlags;
    gWorldMapFlags = 0;
    gIsMapHandlersEnabled = 0;
    gIsWorldTouchEnabled = 0;
    gUnreadRoamingKind = 0xff;
    gIsWorldMapTimerExpired = 0;
    gViewOffsetZScale = 0x1000;
    gCameraShakeAmount = 0;
    gIsEnterPending = 0;
    gIsSaveChoiceEntered = 0;
    mIsWindowVisible = 0;
    gIsCharacterModelDrawn = 1;
    gIsTargetFromCameraHorizontal = 0;
    gWorldFirstNodesLowSetMask = 0;
    mDrawScale.mX = 0x1000;
    mDrawScale.mY = 0x1000;
    mScaleAngle = 0xe434;
    gTouchedWorldIndex = -1;
    gIsRequirementMet = 0;
    gIsScrolling = 0;
    gDisplayedValueDrawMode = 1;
    gClampedCameraHorizontal = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosX << 12;
    if (gClampedCameraHorizontal < GetTargetMinHorizontal(worldIndex)) {
        gClampedCameraHorizontal = GetTargetMinHorizontal(worldIndex);
    } else if (gClampedCameraHorizontal > GetTargetMaxHorizontal(worldIndex)) {
        gClampedCameraHorizontal = GetTargetMaxHorizontal(worldIndex);
    }
    gCameraTargetPos.x = gClampedCameraHorizontal;
    gCameraTargetPos.y = 0;
    gCameraTargetPos.z = 0;
    if ((u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_ROAMING_ENTRIES_STORED) == 0) {
        gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_ROAMING_ENTRIES_STORED;
        for (i = 0; i < 2; i++) {
            gSaveCache.mRoamingEntries.mEntries[(u8) worldIndex][i][0] = gCurrentRoamingEntries[i][0];
            gSaveCache.mRoamingEntries.mEntries[(u8) worldIndex][i][1] = gCurrentRoamingEntries[i][1];
        }
    }
    s32 creationFlagBit = creationValue & 0x800;
    if (creationFlagBit != 0) {
        if (gTargetWorldIndex == gSaveCache.mLastWorldIndex) {
            gSaveCache.mCourseIndex = gSaveCache.mLastCourseIndex;
        } else {
            gSaveCache.mCourseIndex = 0;
        }
    }
    if ((creationValue & 0x1000) != 0) {
        gSceneStateFlags |= 0x10;
    }
    if ((creationValue & 0x4000) != 0) {
        if ((gSceneStateFlags & 1) == 0) {
            gCurrentFlags |= 0x80000000;
        }
    }
    if ((creationValue & 0x2000) != 0) {
        gSaveCache.mCourseIndex = 0;
        gSaveCache.mLastWorldIndex = worldIndex;
        gSaveCache.mLastCourseIndex = 0;
        switch (worldIndex) {
            case 1:
                CombineWorldFlagBitsThrough(0);
                break;
            case 2:
            case 3:
                CombineWorldFlagBitsThrough(1);
                break;
            case 4:
                CombineWorldFlagBitsThrough(3);
                break;
            case 5:
            case 6:
                CombineWorldFlagBitsThrough(4);
                break;
            case 7:
                CombineWorldFlagBitsThrough(6);
                break;
        }
    }
    if ((creationValue & 0x200) != 0) {
        u32 tableIndex;
        u8 nodeIndex;
        for (tableIndex = 0; tableIndex < 8; tableIndex++) {
            for (nodeIndex = 0; nodeIndex < (u8) gWorldMapTables[tableIndex].mNodeCount; nodeIndex++) {
                u8 nodeKind = gWorldMapTables[tableIndex].mNodes[nodeIndex].mKind;
                if (nodeKind >= 0x11 && nodeKind <= 0x13) {
                    gSaveCache.mFirstEntryFlags.mFlagsByEntry[tableIndex][nodeIndex] &= ~0xc0;
                }
            }
        }
    }
    if ((creationValue & 0x100) != 0) {
        gWorldMapFlags |= 0x80;
    }
    u32 stateBits = gSceneStateFlags;
    if ((stateBits & 4) != 0) {
        gWorldMapFlags |= 0x100;
    }
    if ((stateBits & 8) != 0) {
        RestoreSavedGameState();
        CopyGameCountersToCache();
    }
    RefreshEntryTotalsAndFlags();
    mDisplayedValue = ComputeTotalsDifference();
    mDecrementTimer = 0;
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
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
    gFrameHook = NULL;
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    gDispcntLayerBits = 0x11;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 3;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0xf080;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0xac00;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0xb400;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2_BG3OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    GXS_SetGraphicsMode(0);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x4e10;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x4c10;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4a10;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x910;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_1P_COURSE_SELECT_B_D_NCG_BIN, G2S_GetBG0CharPtr());
    s32 currentWorldIndex = gSaveCache.mWorldIndex;
    u32 mapFileId = GetSubBg0MapMaskFileId(currentWorldIndex);
    LoadCompressedFileInto(mapFileId, G2S_GetBG0ScrPtr());
    mapFileId = GetSubBg1MapFileId(currentWorldIndex);
    LoadCompressedFileInto(mapFileId, G2S_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_COURSE_SELECT_WAKU_D_NSC_BIN, G2S_GetBG2ScrPtr());
    s32 fileIdIndex = gSaveCache.mUnk_38;
    LoadCompressedFileInto(gSubBg3ScreenFileIds[fileIdIndex], G2S_GetBG3ScrPtr());
    MI_CpuFill8(SUB_BG0_SCR_U8() + 0x800, 0, 0x800);
    MI_CpuFill8(SUB_BG1_SCR_U8() + 0x800, 0, 0x800);
    MI_CpuFill8(SUB_BG2_SCR_U8() + 0x800, 0, 0x800);
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_1P_COURSE_SELECT_B_D_NCL_BIN, SUB_BG_PLTT_PTR);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1f00;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG0OFS = 0x40000;
    reg_G2S_DB_BG1OFS = 0x40000;
    reg_G2S_DB_BG2OFS = 0x40000;
    reg_G2S_DB_BG3OFS = 0;
    StartSubBgScrollWrites();
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    LoadSubObjAndMenuOptionFiles();
    UploadSubObjGraphicsAndPalette();
    gSelectionScreenState = 0;
    gSubBgScrollHorizontal = 0;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | ComputeLayoutDispcntBits(gLayoutBncdFiles[1]);
    mEntries = gLayoutFiles[1]->mEntries;
    if ((gCurrentFlags & 2) != 0) {
        reg_G3X_FOG_COLOR = 0x1f7fff;
        G3X_SetFogTable(gFogTable);
        G3X_SetFog(1, 0, 3, 0x1800);
    }
    gIsAlternateFileSlotsActive = 0;
    LoadFilesAndSetMatTexParams();
    LoadFilesAndTexPlttBase();
    LoadWorldMapFiles();
    AcquireScriptedCursorFiles();
    gLayoutFiles[0] = (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_U_BNCL, 0);
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0x80;
    LoadFileTableToObjVramOnce(0);
    LoadFileTableToObjVramOnce(1);
    LoadMainObjPalette(0x780, 0, 0);
    u8 *vramPtr = (u8 *) HW_OBJ_VRAM;
    u8 fillByte = 0xff;
    for (s32 byteIndex = 0; byteIndex < 0x80; byteIndex++) {
        MI_CpuCopy8(&fillByte, vramPtr, 1);
        vramPtr++;
    }
    gWorldMapMessageFile = AcquireHeapFileInActiveSlots(GetMessageFileId(0), 0);
    u32 progressFlags = gSaveCache.mProgressFlags;
    gCanvasMessageIndex = -1;
    gIsChoicePanelStarted = 0;
    if ((progressFlags & PROGRESS_FLAG_CHOICE_STARTED) != 0) {
        gIsChoicePanelStarted = 1;
    }
    mMaxSelectedIndex = gMaxSelectedIndexByPanel[gIsChoicePanelStarted];
    gWorldMapChoicePanel.HidePanel();
    gWorldMapChoicePanel.CreateOptionTexts();
    gWorldMapChoicePanel.SetupLinesLayout();
    gFadeInBlendPlane1 = 1;
    gFadeInBlendPlane2 = 0x3e;
    gFadeInBlendEv1 = 0x10;
    gFadeInBlendEv2 = 0x10;
    SetLightAndMaterialFromTable(0);
    mEmitterManagers.InitEmitterManagers(1);
    gCameraObject = (CameraPose *) CreateChildOrNullIfEndRequested(PROCESS_KIND_WORLD_MAP_CAMERA, this, 0, 0);
    gWorldMap = (WorldMap *) CreateWithStartValues(PROCESS_KIND_WORLD_MAP, worldIndex, NULL, NULL, NULL, NULL);
    CreateChildOrNullIfEndRequested(PROCESS_KIND_NODE_MARKER_PROCESS, this, 0, 0);
    if (creationFlagBit == 0) {
        SetSoundCharacterIndex(gCharacterIndex);
        ResetHeapLoadSeqListAndGroupZero(gWorldMapSeqIds);
    } else {
        gScaleWave.StartWave(2);
    }
    if (gCurrentNodes != NULL) {
        SetStuckWatchMode(gCurrentNodes[gSaveCache.mCourseIndex].mFlatItemIndex);
    }
    gState = 0;
    RefreshEntryTotalsAndFlags();
    return 1;
}

s32 WorldMapScene::Release() {
    ReleaseAllSlotFilesInBothSets();
    if (gRequestedKind != 9) {
        StopSeqAndAllSeqArcSlots();
    }
    StopSubBgScrollWrites();
    return 1;
}

void WorldMapScene::NotifyEndRequested() {}

s32 WorldMapScene::DrawObject() {
    u8 courseIndex = gSaveCache.mCourseIndex;
    u32 worldIndex = gSaveCache.mWorldIndex;
    s32 currentSlot = gCurrentSlot;
    DrawEmitterManagers();
    s32 shouldDrawWindow = 0;
    if (mIsWindowVisible != 0) {
        switch (gWindowDrawMode) {
            case 1: {
                u8 menuSubState = gMenuSubState;
                if (menuSubState == 2) {
                    break;
                }
                u8 selectedIndex = mSelectedIndex;
                s32 drawMode = 1;
                if (menuSubState != 0) {
                    selectedIndex = gSelectedChoiceIndex;
                    drawMode = 2;
                }
                if (gWindowScale == 0x1000) {
                    DrawLinesAndOptionsByMode(drawMode, selectedIndex);
                }
                shouldDrawWindow = 1;
                break;
            }
            case WINDOW_DRAW_MODE_CHOICE_EDGES:
                if (gWindowScale == 0x1000) {
                    DrawLinesAndOptionsByMode(2, gSelectedChoiceIndex);
                }
                shouldDrawWindow = 1;
                break;
            case WINDOW_DRAW_MODE_LINES_AND_OPTIONS_ONLY:
                if (gWindowScale == 0x1000) {
                    DrawLinesAndOptionsByMode(shouldDrawWindow, shouldDrawWindow);
                }
                shouldDrawWindow = 1;
                break;
            case WINDOW_DRAW_MODE_SHIFTED_LINES_OPTIONS:
                if (gWindowScale == 0x1000) {
                    DrawLinesAndOptionsByMode(3, shouldDrawWindow);
                }
                shouldDrawWindow = 1;
                break;
        }
    }
    if (shouldDrawWindow != 0) {
        gWorldMap->DrawWindow(gWindowScale);
    }
    AddMainOamEntriesAtEntryPos(1, (gWorldMapOamEntries + 1)[gSaveCache.mWorldIndex], 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    AddMainOamEntriesAtEntryPos(2, gWorldMapOamEntries[gNodeKind], 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    AddMainOamEntriesAtEntryPos(0, gWorldMapDigitEntryList30, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_HAS_COURSE_BITS) != 0) {
        u8 courseBit = 1;
        u32 courseBits = GetCourseLowBits(worldIndex, courseIndex);
        u8 rememberedBits = 0;
        if (IsRememberedCourseCurrent() != 0) {
            rememberedBits = gRememberedLowBits & ~courseBits;
            courseBits = courseBits | rememberedBits;
        }
        s32 j = 0;
        do {
            if ((courseBits & courseBit) != 0) {
                s32 isDrawn = 1;
                if ((rememberedBits & courseBit) != 0 && (gElapsedFrames & 8) != 0) {
                    isDrawn = 0;
                }
                if (isDrawn != 0) {
                    AddMainOamEntriesAtEntryPos(gOamEntryPosByCourseBit[j], &gCourseBitSetOamEntry, 0, 0, 0, 0, 0, NULL,
                                                0, 0, 0);
                }
            } else {
                AddMainOamEntriesAtEntryPos(gOamEntryPosByCourseBit[j], &gCourseBitClearOamEntry, 0, 0, 0, 0, 0, NULL,
                                            0, 0, 0);
            }
            courseBit = courseBit << 1;
            j++;
        } while (j < 3);
    }
    if (gDisplayedValueDrawMode != 0) {
        s32 valueEntryIdx;
        OamSourceEntry *valueEntries;
        if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT) != 0) {
            valueEntryIdx = 12;
            valueEntries = gWorldMapValueSkipCountEntries;
        } else if (mDisplayedValue < 100) {
            valueEntries = gWorldMapValueTwoDigitEntries;
            valueEntryIdx = 6;
        } else {
            valueEntries = gWorldMapValueThreeDigitEntries;
            valueEntryIdx = 6;
        }
        if (gDisplayedValueDrawMode == 2) {
            s32 scaleValue = gDisplayedValueScale;
            mDrawScale.mX = scaleValue;
            mDrawScale.mY = scaleValue;
        } else {
            s32 scaleValue = 0x1000;
            mDrawScale.mX = scaleValue;
            mDrawScale.mY = scaleValue;
        }
        if (mDrawScale.mX != 0) {
            AddMainOamEntriesAtEntryPos(valueEntryIdx, valueEntries, 0, 0, 0, &mDrawScale, 0, NULL, 0, 0, 0);
        }
        if (valueEntryIdx == 6) {
            s16 angleOffset = mScaleAngle - 0xe434;
            if (angleOffset < 0) {
                angleOffset = -angleOffset;
            }
            if (angleOffset > 0xccc || gIsRequirementMet != 0) {
                mScaleAngle += 0xccc;
            } else {
                mScaleAngle = 0xe434;
            }
            s32 pulseScale = MUL_FIXED12_ROUNDED(FX_SinIdx(mScaleAngle), 0x260) + 0x1180;
            mDrawScale.mX = pulseScale;
            mDrawScale.mY = pulseScale;
            AddMainOamEntriesAtEntryPos(10, &gWorldMapPulseOamEntry, 0, 0, 0, &mDrawScale, 0, NULL, 0, 0, 0);
        }
    }
    OamSourceEntry *storedPowerEntry = gStoredPowerSourceEntries[GetSlotStoredPower(currentSlot)];
    if (storedPowerEntry != NULL) {
        AddMainOamEntriesAtEntryPos(7, storedPowerEntry, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    }
    AddMainOamEntriesAtEntryPos(7, gWorldMapDigitEntryList35, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    if (gStuckWatchEnabled != 0) {
        u8 stuckWatchAddend;
        if (IsFlatItemTableEntrySet(gCurrentNodes[gSaveCache.mCourseIndex].mFlatItemIndex) != 0 &&
            (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][courseIndex] & 0x80) != 0) {
            stuckWatchAddend = 0;
        } else {
            stuckWatchAddend = 8;
        }
        AddMainOamEntriesAtEntryPos(11, &gStuckWatchOamEntry, 0, stuckWatchAddend, 0, 0, 0, NULL, 0, 0, 0);
    }
    DrawSelectionState();
    return 1;
}

void WorldMapScene::ProcessExecuteResult(s32 executeResult) {
    gScaleWave.AdvanceWave();
    ScreenTransitionProcess::ProcessExecuteResult(executeResult);
}

s32 WorldMapScene::AdvanceOnExecute() {
    UpdateSlotInputBits();
    mEmitterManagers.AdvanceEmitterManagers();
    (this->*gStateHandlerTable[gState])();
    if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT) == 0) {
        s32 targetValue = ComputeTotalsDifference();
        if (mDisplayedValue > targetValue) {
            if (mDecrementTimer == 0) {
                mDisplayedValue = mDisplayedValue - 1;
                mDecrementTimer = 4;
            } else {
                mDecrementTimer = mDecrementTimer - 1;
                StartSoundId(SE_SYS_STAR_COIN_DEC, NULL);
            }
        }
        if (mDisplayedValue < 100) {
            WriteDecimalDigitTiles(gWorldMapValueTwoDigitEntries, gWorldMapDigitEntryLists, mDisplayedValue, 2, 3);
        } else {
            WriteDecimalDigitTiles(gWorldMapValueThreeDigitEntries, gWorldMapDigitEntryLists, mDisplayedValue, 3, 3);
        }
    }
    return 1;
}

void WorldMapScene::AdvanceInitialState() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return;
    }
    if (gIsSaveChoiceEntered != 0) {
        gState = 3;
    } else {
        gState = 1;
        gIsMapHandlersEnabled = 1;
    }
    mIsWindowVisible = 1;
}

void WorldMapScene::AdvanceMapState() {
    s32 worldIndex;
    s32 courseIndex;
    s32 groupIndex;
    s32 subgroupIndex;
    s32 itemIndex;
    RefreshTouchState();
    worldIndex = gSaveCache.mWorldIndex;
    if (gIsWorldTouchEnabled != 0 && gTargetWorldIndex != worldIndex) {
        StopSeqAndRequestScene(9, gTargetWorldIndex | 0x800);
        gIsMapHandlersEnabled = 0;
    } else if (gIsWorldMapTimerExpired != 0) {
        courseIndex = gSaveCache.mCourseIndex;
        gSaveCache.mLastWorldIndex = worldIndex;
        gSaveCache.mLastCourseIndex = courseIndex;
        gIsMapHandlersEnabled = 0;
        if (IsRememberedCourseCurrent() != 0) {
            gPendingCourseLowBits = gRememberedLowBits;
        } else {
            gPendingCourseLowBits = 0;
            if ((gSceneStateFlags & 0x20) == 0) {
                gRememberedLowBits = 0;
            }
        }
        gUnreadCoinBits = 0;
        groupIndex = 0;
        subgroupIndex = 0;
        itemIndex = 0;
        if (courseIndex != 0) {
            SplitFlatItemIndex(gCurrentNodes[courseIndex].mFlatItemIndex, &groupIndex, &subgroupIndex, &itemIndex);
        } else {
            SplitFlatItemIndex(gFlatItemIndexByEntryFlag[gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][0]],
                               &groupIndex, &subgroupIndex, &itemIndex);
        }
        if (IsRememberedCourseCurrent() != 0) {
            gIsRememberedGameStateSet = 1;
        } else if ((gSceneStateFlags & 0x20) == 0) {
            ResetRememberedGameState();
        }
        CopyGameStateToSaved();
        gCourseNodeBits = gCurrentNodes[gSaveCache.mCourseIndex].mBits;
        u8 characterIndex = gCharacterIndex;
        SetupCourseAndRequestObject(0xd, 0, groupIndex, subgroupIndex, itemIndex, 0, 1, characterIndex, 1,
                                    GetSlotPower(0), 0xff, 1, 1, 0xff, 1, 0, -1);
    }
    AdvanceSelectionState();
}

void EnterMapMenuState(void) {
    gState = 2;
    gWindowDrawMode = 1;
    gWindowScale = 0;
    gIsMapPaused = 1;
    gIsEnterPending = 1;
    gIsMapHandlersEnabled = 0;
    SetCurrentSeqPaused(1);
    StartSoundId(SE_SYS_PAUSE, NULL);
    CreateCanvasForSubState();
}

void WorldMapScene::AdvanceMenuState() {
    if (gIsEnterPending != 0) {
        gIsEnterPending = 0;
        mSelectedIndex = 0;
        gMenuSubState = 0;
        mSaveStep = MENU_SAVE_STEP_SELECT_ANSWER;
        mMenuStep = MENU_STEP_GROW_WINDOW;
        ClearMatchedCountWrapper();
    }
    switch (mMenuStep) {
        case MENU_STEP_GROW_WINDOW:
            gWindowScale = gWindowScale + 0x200;
            if (gWindowScale >= 0x1000) {
                gWindowScale = 0x1000;
                mMenuStep = MENU_STEP_RUN_SUB_STATE;
            }
            break;
        case MENU_STEP_RUN_SUB_STATE:
            if (gMenuSubState == 0) {
                if (AdvanceButtonCombo() != 0) {
                    if (SetStuckWatchMode(gCurrentNodes[gSaveCache.mCourseIndex].mFlatItemIndex) != 0) {
                        if (gStuckWatchEnabled != 0) {
                            gWindowDrawMode = WINDOW_DRAW_MODE_SHIFTED_LINES_OPTIONS;
                            CreateWorldMapCanvasIfLayoutChanged(0xf, 0, gWorldMapMessageFile);
                            gMenuSubState = MENU_SUB_STATE_UNTIL_CONFIRMED;
                        }
                    }
                }
            }
            break;
        case MENU_STEP_START_CLOSE:
            StartSoundId(SE_SYS_PAUSE, 0);
            mMenuStep = MENU_STEP_SHRINK_WINDOW;
        case MENU_STEP_SHRINK_WINDOW:
            gWindowScale = gWindowScale - 0x200;
            if (gWindowScale > 0) {
                break;
            }
            gWindowScale = 0;
            gIsMapPaused = 0;
            gState = 1;
            gWindowDrawMode = 0;
            mSelectedIndex = 0;
            gMenuSubState = 0;
            gIsMapHandlersEnabled = 1;
            SetCurrentSeqPaused(0);
            break;
    }
    if (gWindowScale != 0x1000) {
        return;
    }
    u8 subState = gMenuSubState;
    switch (subState) {
        case 0: {
            u16 repeatBits = gRepeatBits[0];
            if ((repeatBits & 0x80) != 0) {
                if (mSelectedIndex < mMaxSelectedIndex) {
                    StartSoundId(SE_SYS_CURSOR, NULL);
                    mSelectedIndex = mSelectedIndex + 1;
                }
            } else if ((repeatBits & 0x40) != 0 && mSelectedIndex != 0) {
                StartSoundId(SE_SYS_CURSOR, NULL);
                mSelectedIndex = mSelectedIndex - 1;
            }
            u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if ((pressedBits & 8) != 0) {
                mClosePending = 1;
            } else if ((pressedBits & 1) != 0) {
                if (mSelectedIndex == GetMenuEntryIndex(0)) {
                    mClosePending = 1;
                } else {
                    StartSoundId(SE_SYS_DECIDE, NULL);
                    if (mSelectedIndex == GetMenuEntryIndex(1)) {
                        gMenuSubState = 1;
                        gSelectedChoiceIndex = 1;
                        mSaveStep = MENU_SAVE_STEP_SELECT_ANSWER;
                        mUnk_874 = 1;
                    } else if (mSelectedIndex == GetMenuEntryIndex(2)) {
                        gMenuSubState = MENU_SUB_STATE_SELECTION_SCREEN;
                        gSelectedChoiceIndex = 1;
                        StartScrollGrow();
                    } else if (mSelectedIndex == GetMenuEntryIndex(3)) {
                        gMenuSubState = MENU_SUB_STATE_CHOICE_THEN_REQUEST_SCENE;
                        gSelectedChoiceIndex = 1;
                    }
                }
            } else if ((pressedBits & 2) != 0) {
                mClosePending = 1;
            }
            break;
        }
        case 1:
            switch (mSaveStep) {
                case MENU_SAVE_STEP_SELECT_ANSWER: {
                    u16 repeatBits = gRepeatBits[0];
                    if (((repeatBits & 0x10) != 0 && gSelectedChoiceIndex == 0) ||
                        ((repeatBits & 0x20) != 0 && gSelectedChoiceIndex == 1)) {
                        StartSoundId(SE_SYS_CURSOR, NULL);
                        gSelectedChoiceIndex = gSelectedChoiceIndex ^ 1;
                    }
                    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                    if ((pressedBits & 1) != 0) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        if (gSelectedChoiceIndex != 0) {
                            gMenuSubState = 0;
                        } else {
                            gWindowDrawMode = WINDOW_DRAW_MODE_LINES_AND_OPTIONS_ONLY;
                            CreateWorldMapCanvasIfLayoutChanged(0xb, 0, gWorldMapMessageFile);
                            gIsEndFadeBitsActionEnabled = 0;
                            mSaveStep = MENU_SAVE_STEP_UNTIL_WRITE_TIMER;
                            mSaveWriteTimer = 0x78;
                            gSleepFlags |= 0x10;
                        }
                    } else if ((pressedBits & 2) != 0) {
                        StartSoundId(SE_SYS_BACK, NULL);
                        gMenuSubState = 0;
                    }
                    break;
                }
                case MENU_SAVE_STEP_UNTIL_WRITE_TIMER:
                    mSaveWriteTimer = mSaveWriteTimer - 1;
                    if (mSaveWriteTimer == 0) {
                        if (TryWriteMarkedSlotSaveBlockWrapper(gSaveCache.mSlotIndexBlock.mSlotIndex, &gSaveCache) !=
                            0) {
                            gWindowDrawMode = WINDOW_DRAW_MODE_SHIFTED_LINES_OPTIONS;
                            CreateWorldMapCanvasIfLayoutChanged(0xc, 0, gWorldMapMessageFile);
                            gIsEndFadeBitsActionEnabled = 1;
                            mSaveStep = MENU_SAVE_STEP_UNTIL_CONFIRMED;
                        } else {
                            RequestSaveResetSceneAndClearFlag(0xf);
                        }
                        gSleepFlags &= ~0x10;
                    }
                    break;
                case MENU_SAVE_STEP_UNTIL_CONFIRMED:
                    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
                        StartSoundId(SE_SYS_DECIDE, 0);
                        mMenuStep = MENU_STEP_SHRINK_WINDOW;
                    }
                    break;
            }
            break;
        case MENU_SUB_STATE_CHOICE_THEN_REQUEST_SCENE: {
            u16 repeatBits = gRepeatBits[0];
            if (((repeatBits & 0x10) != 0 && gSelectedChoiceIndex == 0) ||
                ((repeatBits & 0x20) != 0 && gSelectedChoiceIndex == 1)) {
                StartSoundId(SE_SYS_CURSOR, NULL);
                gSelectedChoiceIndex = gSelectedChoiceIndex ^ 1;
            }
            u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if ((pressedBits & 1) != 0) {
                StartSoundId(SE_SYS_DECIDE, NULL);
                if (gSelectedChoiceIndex == 0) {
                    StopSeqAndRequestScene(4, 0);
                    return;
                }
                gMenuSubState = 0;
            } else if ((pressedBits & 2) != 0) {
                StartSoundId(SE_SYS_BACK, NULL);
                gMenuSubState = 0;
            }
            break;
        }
        case MENU_SUB_STATE_SELECTION_SCREEN:
            AdvanceSelectionState();
            if (gSelectionScreenState == 0) {
                gMenuSubState = 0;
            }
            break;
        case MENU_SUB_STATE_UNTIL_CONFIRMED:
            if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
                StartSoundId(SE_SYS_DECIDE, NULL);
                gMenuSubState = 0;
                gWindowDrawMode = 1;
            }
            break;
    }
    if (subState != gMenuSubState) {
        CreateCanvasForSubState();
    }
    if (mClosePending != 0) {
        mClosePending = 0;
        mMenuStep = MENU_STEP_START_CLOSE;
    }
}

void EnterSaveChoiceState(void) {
    gState = 3;
    gWindowDrawMode = WINDOW_DRAW_MODE_CHOICE_EDGES;
    gWindowScale = 0;
    gIsSaveChoiceEntered = 1;
    gIsEnterPending = 1;
    gIsMapHandlersEnabled = 0;
    CreateWorldMapCanvasIfLayoutChanged(7, 1, gWorldMapMessageFile);
    StartSoundId(SE_SYS_WINDOW_OPEN, NULL);
}

void WorldMapScene::AdvanceSaveChoiceState() {
    if (gIsEnterPending != 0) {
        gIsEnterPending = 0;
        gSelectedChoiceIndex = 0;
        mSaveStep = SAVE_CHOICE_STEP_GROW_WINDOW;
        mUnk_874 = 1;
    }
    switch (mSaveStep) {
        case SAVE_CHOICE_STEP_GROW_WINDOW:
            gWindowScale = gWindowScale + 0x200;
            if (gWindowScale >= 0x1000) {
                gWindowScale = 0x1000;
                mSaveStep = SAVE_CHOICE_STEP_SELECT_ANSWER;
            }
            break;

        case SAVE_CHOICE_STEP_SELECT_ANSWER: {
            u16 repeatBits = gRepeatBits[0];
            if ((repeatBits & 0x10) != 0 && gSelectedChoiceIndex == 0 ||
                (repeatBits & 0x20) != 0 && gSelectedChoiceIndex == 1) {
                StartSoundId(SE_SYS_CURSOR, NULL);
                gSelectedChoiceIndex = gSelectedChoiceIndex ^ 1;
            }
            if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
                StartSoundId(SE_SYS_DECIDE, NULL);
                if (gSelectedChoiceIndex == 0) {
                    gWindowDrawMode = WINDOW_DRAW_MODE_LINES_AND_OPTIONS_ONLY;
                    CreateWorldMapCanvasIfLayoutChanged(0xb, 0, gWorldMapMessageFile);
                    gIsEndFadeBitsActionEnabled = 0;
                    mSaveStep = SAVE_CHOICE_STEP_UNTIL_WRITE_TIMER;
                    mSaveWriteTimer = 0x78;
                    gSleepFlags |= 0x10;
                } else {
                    StartSoundId(SE_SYS_WINDOW_CLOSE, 0);
                    mSaveStep = SAVE_CHOICE_STEP_SHRINK_WINDOW;
                }
            }
        }

        case SAVE_CHOICE_STEP_UNTIL_WRITE_TIMER:
            mSaveWriteTimer = mSaveWriteTimer - 1;
            if (mSaveWriteTimer != 0) {
                break;
            }
            if (TryWriteMarkedSlotSaveBlockWrapper(gSaveCache.mSlotIndexBlock.mSlotIndex, &gSaveCache) != 0) {
                gWindowDrawMode = WINDOW_DRAW_MODE_SHIFTED_LINES_OPTIONS;
                CreateWorldMapCanvasIfLayoutChanged(0xc, 0, gWorldMapMessageFile);
                gIsEndFadeBitsActionEnabled = 1;
                mSaveStep = SAVE_CHOICE_STEP_UNTIL_CONFIRMED;
            } else {
                RequestSaveResetSceneAndClearFlag(0xf);
            }
            gSleepFlags &= ~0x10;
            break;

        case SAVE_CHOICE_STEP_UNTIL_CONFIRMED:
            if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
                StartSoundId(SE_SYS_DECIDE, 0);
                mSaveStep = SAVE_CHOICE_STEP_SHRINK_WINDOW;
            }
            break;

        case SAVE_CHOICE_STEP_SHRINK_WINDOW:
            gWindowScale = gWindowScale - 0x200;
            if (gWindowScale > 0) {
                break;
            }
            gWindowScale = 0;
            gState = 1;
            gWindowDrawMode = 0;
            gIsMapHandlersEnabled = 1;
            gCanvasMessageIndex = -1;
            mSelectedIndex = 0;
            gMenuSubState = 0;
            CreateCanvasForSubState();
            break;
    }
}

s32 ComputeNextWorldIndex(s32 worldIndex) {
    s32 nextWorldIndex;
    s32 powerIndex = GetSlotPower(0);
    switch (worldIndex) {
        case 0:
            nextWorldIndex = 1;
            break;
        case 1:
            if (powerIndex != 4) {
                nextWorldIndex = 2;
            } else {
                nextWorldIndex = 3;
            }
            break;
        case 2:
            nextWorldIndex = 4;
            break;
        case 3:
            nextWorldIndex = 4;
            break;
        case 4:
            if (powerIndex != 4) {
                nextWorldIndex = 5;
            } else {
                nextWorldIndex = 6;
            }
            break;
        case 5:
            nextWorldIndex = 7;
            break;
        case 6:
            nextWorldIndex = 7;
            break;
        case 7:
            nextWorldIndex = 7;
            break;
    }
    return nextWorldIndex;
}

void CombineWorldFlagBitAndRequestScene(void) {
    s32 worldIndex = gSaveCache.mWorldIndex;
    gState = 4;
    gIsMapHandlersEnabled = 0;
    gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_SET_WITH_SCENE_REQUEST;
    if (worldIndex != 7) {
        worldIndex = ComputeNextWorldIndex(worldIndex);
    }
    StopSeqAndRequestScene(9, worldIndex | 0x3000);
}

void WorldMapScene::NopStateHandler() {}

s32 GetWorldFileId(s32 worldIndex, s32 columnIndex) {
    return gWorldFileIds[worldIndex][columnIndex];
}

s32 GetViewOffsetY(s32 worldIndex, s32 viewIndex) {
    return gViewTable[worldIndex][viewIndex].mViewOffsetY;
}

s32 GetViewOffsetZ(s32 worldIndex, s32 viewIndex) {
    return gViewTable[worldIndex][viewIndex].mViewOffsetZ;
}

s32 GetViewOffsetX(s32 worldIndex, s32 viewIndex) {
    return gViewTable[worldIndex][viewIndex].mViewOffsetX;
}

s32 GetAngleDegrees(s32 worldIndex, s32 viewIndex) {
    return gViewTable[worldIndex][viewIndex].mAngleDegrees;
}

s32 GetTargetMinHorizontal(s32 worldIndex) {
    return gTargetHorizontalLimits[worldIndex].mTargetMinHorizontal;
}

s32 GetTargetMaxHorizontal(s32 worldIndex) {
    s32 limit = gTargetHorizontalLimits[worldIndex].mTargetMaxHorizontal;
    if (worldIndex == 7 && (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[7][6] & 0x80) != 0) {
        limit = 0x420000;
    }
    return limit;
}

s32 GetLightDirectionX(s32 worldIndex) {
    return gLightDirections[worldIndex].mX;
}

s32 GetLightDirectionY(s32 worldIndex) {
    return gLightDirections[worldIndex].mY;
}

s32 GetLightDirectionZ(s32 worldIndex) {
    return gLightDirections[worldIndex].mZ;
}

s32 GetWorldSeqId(s32 worldIndex) {
    return gWorldMapSeqIds[worldIndex];
}

Vector GetRoamingOffset(s32 rowIndex) {
    return Vector(gRoamingOffsets[rowIndex].mX, gRoamingOffsets[rowIndex].mY, gRoamingOffsets[rowIndex].mZ);
}

s32 GetRoamingExtraAmplitude(s32 index) {
    return gRoamingExtraAmplitudes[index];
}

void RefreshEntryTotalsAndFlags(void) {
    gSaveCache.mFirstLowBitTotal = CountFirstLowBitsAndCombineFlags();
    gSaveCache.mSecondTotal = ComputeSecondTotalAndCombineFlags();
    CountFirstHighBitsAndCombineFlags();
    CountSecondHighBitsAndCombineFlags();
}

u32 CountFirstLowBitsAndCombineFlags(void) {
    WorldMapNode *entry;
    u32 totalSetCount = 0;
    u32 totalCount = 0;
    u8 worldIndex;
    for (worldIndex = 0; worldIndex < 8; worldIndex++) {
        u32 worldSetCount;
        u32 worldTotalCount;
        worldTotalCount = 0;
        u16 nodeCount = gWorldMapTables[worldIndex].mNodeCount;
        entry = gWorldMapTables[worldIndex].mNodes;
        worldSetCount = 0;
        u8 entryCount = nodeCount;
        for (u8 entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            if ((entry->mBits & WORLD_MAP_NODE_BIT_HAS_COURSE_BITS) != 0) {
                for (s32 i = 0; i < 3; i++) {
                    if ((u8) ((u8) (1 << i) & gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][entryIndex]) != 0) {
                        worldSetCount++;
                        totalSetCount++;
                    }
                    worldTotalCount++;
                    totalCount++;
                }
            }
            entry++;
        }
        if (worldSetCount == worldTotalCount) {
            gWorldFirstNodesLowSetMask |= (1 << worldIndex);
        }
    }
    if (totalSetCount == totalCount) {
        gSaveCache.mProgressFlags |= PROGRESS_FLAG_FIRST_NODES_LOW_SET;
    }
    return totalSetCount;
}

u32 ComputeSecondTotalAndCombineFlags(void) {
    WorldMapPath *entry;
    u32 secondTotal = 0;
    u32 requiredTotal = 0;
    u8 entryCount;
    u8 worldIndex;
    for (worldIndex = 0; worldIndex < 8; worldIndex++) {
        entryCount = gWorldMapTables[worldIndex].mPathCount;
        entry = gWorldMapTables[worldIndex].mPaths;
        for (u8 entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            if ((entry->mBits & WORLD_MAP_PATH_BIT_COUNT_GATED) != 0) {
                if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
                    secondTotal += entry->mRequiredCount;
                }
                requiredTotal += entry->mRequiredCount;
            }
            entry++;
        }
    }
    u32 progressFlags = gSaveCache.mProgressFlags;
    if ((progressFlags & PROGRESS_FLAG_CHILD_BLOCK_FIRST) != 0) {
        secondTotal += 20;
    }
    if ((progressFlags & PROGRESS_FLAG_CHILD_BLOCK_SECOND) != 0) {
        secondTotal += 20;
    }
    if ((progressFlags & PROGRESS_FLAG_CHILD_BLOCK_THIRD) != 0) {
        secondTotal += 20;
    }
    if ((progressFlags & PROGRESS_FLAG_CHILD_BLOCK_FOURTH) != 0) {
        secondTotal += 20;
    }
    if (secondTotal == requiredTotal + 0x50) {
        gSaveCache.mProgressFlags |= PROGRESS_FLAG_SECOND_TOTAL_REACHED;
    }
    return secondTotal;
}

u32 CountFirstHighBitsAndCombineFlags(void) {
    WorldMapNode *entry;
    u32 bit0HighSetCount = 0;
    u32 bit0Count = 0;
    u32 kind16HighSetCount = 0;
    u32 kind16Count = 0;
    u8 entryCount;
    u8 worldIndex;
    for (worldIndex = 0; worldIndex < 8; worldIndex++) {
        entryCount = gWorldMapTables[worldIndex].mNodeCount;
        entry = gWorldMapTables[worldIndex].mNodes;
        for (u8 entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            if ((entry->mBits & WORLD_MAP_NODE_BIT_HAS_COURSE_BITS) != 0) {
                bit0Count++;
                if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
                    bit0HighSetCount++;
                }
            }
            if (entry->mKind == WORLD_MAP_NODE_KIND_FIRST_KIND_HIGH_SET) {
                kind16Count++;
                if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
                    kind16HighSetCount++;
                }
            }
            entry++;
        }
    }
    if (bit0HighSetCount != bit0Count) {
        return bit0HighSetCount;
    }
    gSaveCache.mProgressFlags |= PROGRESS_FLAG_FIRST_NODES_HIGH_SET;
    if (kind16HighSetCount == kind16Count) {
        gSaveCache.mProgressFlags |= PROGRESS_FLAG_FIRST_KIND_HIGH_SET;
    }
    return bit0HighSetCount;
}

u32 CountSecondHighBitsAndCombineFlags(void) {
    WorldMapPath *entry;
    u32 topClearHighSetCount = 0;
    u32 topClearCount = 0;
    u32 bit1HighSetCount = 0;
    u32 bit1Count = 0;
    u8 entryCount;
    u8 worldIndex;
    for (worldIndex = 0; worldIndex < 8; worldIndex++) {
        entryCount = gWorldMapTables[worldIndex].mPathCount;
        entry = gWorldMapTables[worldIndex].mPaths;
        for (u8 entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            if ((entry->mBits & 0xc0) == 0) {
                topClearCount++;
                if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
                    topClearHighSetCount++;
                }
                if ((entry->mBits & WORLD_MAP_PATH_BIT_COUNT_GATED) != 0) {
                    if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
                        bit1HighSetCount++;
                    }
                    bit1Count++;
                }
            }
            entry++;
        }
    }
    if (topClearHighSetCount == topClearCount) {
        gSaveCache.mProgressFlags |= PROGRESS_FLAG_SECOND_PATHS_HIGH_SET;
    }
    if (bit1HighSetCount == bit1Count) {
        gSaveCache.mProgressFlags |= PROGRESS_FLAG_SECOND_REQUIRED_HIGH_SET;
    }
    return topClearHighSetCount;
}

void CombineWorldFlagBitsThrough(u32 lastWorldIndex) {
    u32 worldIndex = 0;
    do {
        gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAGS_ALL_SCRIPTS_STARTED;
        worldIndex++;
    } while (worldIndex <= lastWorldIndex);
}

u8 GetMenuEntryIndex(s32 entryIndex) {
    return gMenuEntryIndices[entryIndex][gIsChoicePanelStarted];
}

TextRenderCanvas *CreateWorldMapCanvasIfLayoutChanged(s32 messageIndex, s32 useOptionsLayout, void *messageFile) {
    gSelectedChoiceIndex = 1;
    s32 canvasMessageIndex = (s64) ((u32) gCanvasMessageIndex);
    if (canvasMessageIndex == messageIndex) {
        return NULL;
    }
    gCanvasMessageIndex = messageIndex;
    if (useOptionsLayout != 0) {
        gWorldMapChoicePanel.SetupOptionsLayout();
    } else {
        gWorldMapChoicePanel.SetupLinesLayout();
    }
    s32 messageIndexCopy = messageIndex;
    return gWorldMapChoicePanel.CreateLinesCanvas(messageFile, &messageIndexCopy);
}

void CreateCanvasForSubState(void) {
    u8 subState = gMenuSubState;
    u8 isChoicePanelStarted = gIsChoicePanelStarted;
    s32 messageIndex = gMessageIndexBySubStateAndPanel[subState][(s64) isChoicePanelStarted];
    TextRenderCanvas *canvas =
        CreateWorldMapCanvasIfLayoutChanged(messageIndex, (subState != 0) ? (1) : (0), gWorldMapMessageFile);
    if (canvas != NULL) {
        canvas->mColorPaletteIndices[2] = 0xb;
    }
}

void DrawLinesAndOptionsByMode(s32 drawMode, s32 selectedIndex) {
    switch (drawMode) {
        case 1:
        case 2:
            gWorldMapChoicePanel.DrawSelectedEdges(selectedIndex, 0, 0);
            break;
        case 3:
            AddShiftedOamEntry(0, 0);
            break;
    }
    gWorldMapChoicePanel.DrawLinesAndOptions(0, 0);
}

void StopSeqAndRequestScene(u32 sceneNumber, u32 sceneValue) {
    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
    RequestObjectAndFadeOut(sceneNumber, sceneValue);
}

BOOL IsAnyFlaggedEntryHighBitSet(s32 worldIndex) {
    WorldMapNode *entry = gWorldMapTables[worldIndex].mNodes;
    u8 entryCount = gWorldMapTables[worldIndex].mNodeCount;
    for (u8 entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        if ((entry->mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0 &&
            (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][entryIndex] & 0x80) != 0) {
            return TRUE;
        }
        entry++;
    }
    return FALSE;
}

WorldMapNodeExit *GetEntryRecords(s32 worldIndex, s32 entryIndex) {
    return gWorldMapTables[worldIndex].mNodes[entryIndex].mRecords;
}

u16 GetWorldNodeCount(s32 worldIndex) {
    return gWorldMapTables[worldIndex].mNodeCount;
}

u16 GetEntryBits(s32 worldIndex, s32 entryIndex, u32 mask) {
    return mask & gWorldMapTables[worldIndex].mNodes[entryIndex].mBits;
}

u8 GetPathBits(s32 worldIndex, s32 pathIndex, u32 mask) {
    return mask & gWorldMapTables[worldIndex].mPaths[pathIndex].mBits;
}
