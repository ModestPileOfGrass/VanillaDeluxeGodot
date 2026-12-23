#include "ov130/entry_cell_tables.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "main/g3x_init.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "sound_main_init_and_channel_locks.h"
#include "sound_archive_item_loading.h"
#include "stream_main_and_output_effects.h"
#include "sound_command_queue_7.h"
#include "ov130/menu_widgets.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "main/remembered_game_state.h"
#include "main/slot_players.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "autoload_2/vector.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "animation_object_calc.h"
#include "render_object_animation_objects.h"
#include "model_draw_state.h"
#include "parent_start_and_heap_forwarding.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "render_object_resources.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_init_function.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "main/input_repeat.h"
#include "ov130/common.h"

s16 gPickedTableIndex = -1;
s16 gSecondTextIndex = -1;
u16 gObjectIdToRequest = 0x152;
s16 gFirstTextIndex = -1;
s32 gPickedPlainRecordIndex = -1;
s32 gPickedRecordIndex = -1;
EntryCellRecord gEntryCellRecords[36] = {
    {0x169, 12, 40, 12, 0}, {0x172, 17, 45, 13, 0}, {0x17a, 18, 46, 14, 1}, {0x179, 19, 47, 15, 1},
    {0x17d, 24, 52, 16, 1}, {0x17e, 26, 54, 17, 0}, {0x17e, 26, 54, 17, 0}, {0x17e, 26, 54, 17, 0},
    {0x17e, 26, 54, 17, 0}, {0x180, 0, 28, 0, 1},   {0x166, 3, 31, 1, 1},   {0x173, 2, 30, 2, 0},
    {0x177, 16, 44, 3, 0},  {0x16c, 1, 29, 4, 2},   {0x16d, 11, 39, 5, 0},  {0x180, 0, 28, 0, 0},
    {0x180, 0, 28, 0, 0},   {0x180, 0, 28, 0, 0},   {0x175, 15, 43, 6, 0},  {0x16e, 8, 36, 7, 0},
    {0x174, 9, 37, 8, 2},   {0x17b, 20, 48, 9, 2},  {0x176, 21, 49, 10, 2}, {0x17c, 23, 51, 11, 0},
    {0x180, 0, 28, 0, 0},   {0x180, 0, 28, 0, 0},   {0x180, 0, 28, 0, 0},   {0x16a, 4, 32, 18, 1},
    {0x16f, 6, 34, 19, 0},  {0x168, 5, 33, 20, 0},  {0x171, 25, 53, 21, 0}, {0x167, 22, 50, 22, 0},
    {0x178, 7, 35, 23, 0},  {0x170, 14, 42, 24, 0}, {0x17f, 27, 55, 25, 0}, {0x180, 0, 28, 0, 0},
};
PlainEntryCell gPlainEntryCells[36] = {
    {0x15b, 0, 0, PLAIN_ENTRY_KIND_SIXTIETHS_ROWS, 0, 0, {1200, 1200, 1200, 1200, 1200}, 0, 0x44, 0x60},
    {0x157, 1, 1, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x49, 0x65},
    {0x165, 0, 2, PLAIN_ENTRY_KIND_CAPPED_ROWS, 999999, 0, {0, 0, 0, 0, 0}, 0, 0x4a, 0x66},
    {0x164, 0, 3, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x4b, 0x67},
    {0x163, 0, 4, PLAIN_ENTRY_KIND_SIXTIETHS_ROWS, 0, 0, {1200, 1200, 1200, 1200, 1200}, 0, 0x50, 0x6c},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x155, 0, 5, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x161, 0, 6, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3b, 0x57},
    {0x162, 0, 7, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3a, 0x56},
    {0x15e, 0, 8, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x48, 0x64},
    {0x15c, 0, 9, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x43, 0x5f},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x154, 0, 10, PLAIN_ENTRY_KIND_SINGLE_ROW, 9999, 1, {12, 0, 0, 0, 0}, 0, 0x40, 0x5c},
    {0x15d, 0, 11, PLAIN_ENTRY_KIND_SINGLE_ROW, 9999, 1, {10, 0, 0, 0, 0}, 0, 0x41, 0x5d},
    {0x15f, 0, 12, PLAIN_ENTRY_KIND_SINGLE_ROW, 9999, 1, {10, 0, 0, 0, 0}, 0, 0x53, 0x6f},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 13, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3c, 0x58},
    {0x158, 0, 14, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3e, 0x5a},
    {0x15a, 1, 15, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3d, 0x59},
    {0x156, 0, 16, PLAIN_ENTRY_KIND_CAPPED_ROWS, 999999, 0, {0, 0, 0, 0, 0}, 0, 0x51, 0x6d},
    {0x160, 0, 17, PLAIN_ENTRY_KIND_CAPPED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x3f, 0x5b},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
    {0x159, 0, 255, PLAIN_ENTRY_KIND_PREFIXED_ROWS, 9999, 0, {0, 0, 0, 0, 0}, 0, 0x38, 0x54},
};

s32 GetStartPressedBit(s32 entryIndex) {
    return gParticipantInputBits[entryIndex].mPressedBits & DOWN_AND_PRESSED_BITS_START;
}

u8 GetRecordTableIndex(s32 recordIndex) {
    return gPlainEntryCells[recordIndex].mTableIndex;
}

void PackRecordDefaultValues(void) {
    s32 recordIndex;
    s32 valueIndex;
    for (recordIndex = 0; recordIndex < 36; recordIndex++) {
        for (valueIndex = 0; valueIndex < 5; valueIndex++) {
            u32 tableIndex = GetRecordTableIndex(recordIndex);
            if (tableIndex != 255) {
                PackTableValue(tableIndex, valueIndex, gPlainEntryCells[recordIndex].mDefaultValues[valueIndex]);
            }
        }
    }
}
