#include "main/sub_oam_entries.h"
#include "ov129/ring_piece_taken_count_entries.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/ring_piece_sequence_tables.h"
#include "ov129/ring_piece_next_player_box_entries.h"
#include "ov129/ring_piece_center_image_entries.h"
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

OamSourceEntry *gTakenCountEntries[4] = {gTakenCount0Entries, gTakenCount1Entries, gTakenCount2Entries,
                                         gTakenCount3Entries};
OamSourceEntry gTakenCount1Entries[4] = {
    {0x1080f8, 0x3154}, {0x400000f0, 0x3118}, {0x400500f7, 0x3156}, {0x41ef00f0, 0xffff211e}};
OamSourceEntry gTakenCount2Entries[4] = {
    {0x1080f8, 0x3154}, {0x41fd00f0, 0x311a}, {0x400500f7, 0x3156}, {0x41ef00f0, 0xffff211e}};
OamSourceEntry gTakenCount3Entries[4] = {
    {0x1080f8, 0x3154}, {0x400500f7, 0x3156}, {0x41ff00f0, 0x311c}, {0x41ef00f0, 0xffff211e}};
OamSourceEntry gTakenCount0Entries[4] = {
    {0x1080f8, 0x3154}, {0x41ff00f0, 0x3158}, {0x400500f7, 0x3156}, {0x41ef00f0, 0xffff211e}};
