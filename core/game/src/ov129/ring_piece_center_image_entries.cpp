#include "main/sub_oam_entries.h"
#include "ov129/ring_piece_center_image_entries.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/ring_piece_sequence_tables.h"
#include "ov129/ring_piece_next_player_box_entries.h"
#include "ov129/ring_piece_taken_count_entries.h"
#include "types.h"
#include "ov129/common.h"
#include "ov127/part_dropper.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov129/player_cycle.h"
#include "ov129/entries_and_counters.h"

OamSourceEntry gCenterImageEntry0[1] = {{0xc1e000e0, 0xffff0000}};
OamSourceEntry gCenterImageEntry1[1] = {{0xc1e000e0, 0xffff0008}};
OamSourceEntry gCenterImageEntry2[1] = {{0xc1e000e0, 0xffff0010}};
OamSourceEntry gCenterImageEntry3[1] = {{0xc1e000e0, 0xffff1018}};
OamSourceEntry gCenterImageEntry4[1] = {{0xc1d800e0, 0xffff1100}};
OamSourceEntry *gCenterImageEntries[5] = {gCenterImageEntry0, gCenterImageEntry1, gCenterImageEntry2,
                                          gCenterImageEntry3, gCenterImageEntry4};
