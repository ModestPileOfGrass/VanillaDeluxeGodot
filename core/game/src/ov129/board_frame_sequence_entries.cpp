#include "main/sub_oam_entries.h"
#include "ov129/board_frame_sequence_entries.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_placed_cell_marker_images.h"
#include "ov129/board_piece_kind_images.h"
#include "ov129/board_hint_marker_image.h"
#include "ov129/board_queue_piece_images_by_kind.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov129/player_cycle.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"

OamSourceEntry gBoardFixedPosEntryListFirstInRow15[1] = {{0x81f500e0, 0xffff5084}};
FrameSequenceTable gBoardFixedPosSequenceTable = {gBoardFixedPosSequenceRows, 0x15};
OamSourceEntry gBoardFixedPosEntryListFirstInRow8[1] = {{0x81f500e0, 0xffff5088}};
OamSourceEntry gBoardFixedPosEntryListFirstInRow3[1] = {{0x81ed00e0, 0xffff508c}};
OamSourceEntry gBoardFixedPosEntryListFirstInRow0[2] = {{0x81e500e0, 0x5090}, {0x400580e0, 0xffff5094}};
OamSourceEntry gBoardFixedPosEntryListFirstInRow1[2] = {{0x81e500e0, 0x5095}, {0x400580e0, 0xffff5099}};
FrameSequenceRow gBoardFixedPosSequenceRows[21] = {
    gBoardFixedPosEntryListFirstInRow0,  5, 0, gBoardFixedPosEntryListFirstInRow1,  4, 0,
    gBoardFixedPosEntryListFirstInRow0,  2, 0, gBoardFixedPosEntryListFirstInRow3,  4, 0,
    gBoardFixedPosEntryListFirstInRow1,  4, 0, gBoardFixedPosEntryListFirstInRow0,  3, 0,
    gBoardFixedPosEntryListFirstInRow1,  4, 0, gBoardFixedPosEntryListFirstInRow0,  2, 0,
    gBoardFixedPosEntryListFirstInRow8,  3, 0, gBoardFixedPosEntryListFirstInRow1,  4, 0,
    gBoardFixedPosEntryListFirstInRow0,  5, 0, gBoardFixedPosEntryListFirstInRow3,  3, 0,
    gBoardFixedPosEntryListFirstInRow1,  2, 0, gBoardFixedPosEntryListFirstInRow3,  4, 0,
    gBoardFixedPosEntryListFirstInRow8,  4, 0, gBoardFixedPosEntryListFirstInRow15, 4, 0,
    gBoardFixedPosEntryListFirstInRow8,  4, 0, gBoardFixedPosEntryListFirstInRow15, 4, 0,
    gBoardFixedPosEntryListFirstInRow3,  4, 0, gBoardFixedPosEntryListFirstInRow8,  4, 0,
    gBoardFixedPosEntryListFirstInRow15, 4, 0};
