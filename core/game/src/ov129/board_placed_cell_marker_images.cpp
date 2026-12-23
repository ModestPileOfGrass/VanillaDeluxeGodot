#include "main/sub_oam_entries.h"
#include "ov129/board_placed_cell_marker_images.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_frame_sequence_entries.h"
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

OamSourceEntry gPlacedCellMarkerFirstImage[1] = {{0x41f800f8, 0xffffd2a0}};
OamSourceEntry gPlacedCellMarkerSecondImage[1] = {{0x41f800f8, 0xffffe2a6}};
FrameSequenceTable gPlacedCellMarkerImage = {gPlacedCellMarkerRows, 2};
FrameSequenceRow gPlacedCellMarkerRows[2] = {gPlacedCellMarkerFirstImage,  0x78, 0,
                                             gPlacedCellMarkerSecondImage, 0xc,  0};
