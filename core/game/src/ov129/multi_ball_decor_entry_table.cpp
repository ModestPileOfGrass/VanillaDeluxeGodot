#include "main/sub_oam_entries.h"
#include "ov129/multi_ball_decor_entry_table.h"
#include "ov129/multi_ball_scene.h"
#include "ov129/multi_ball_drifter_start_pos_entries.h"
#include "ov129/multi_piece_entries.h"
#include "ov129/progress_entries_for_participant.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/decor_kind_sequence_tables.h"
#include "types.h"
#include "ov129/common.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "parent_start_and_heap_forwarding.h"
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
#include "ov130/mgvs_sound_ids.h"

OamSourceEntry *gMultiBallDecorEntryTable[2] = {gMultiBallDecorEntryTable0, gMultiBallDecorEntryTable1};
OamSourceEntry gMultiBallDecorEntryTable0[8] = {{0x41f900e0, 0x504e}, {0x41f400f2, 0x500d},    {0x1f40005, 0x504d},
                                                {0x1f3000d, 0x506d},  {0x81f000e7, 0x5009},    {0x81f000f8, 0x5089},
                                                {0x81e280e5, 0x601d}, {0x41f280e5, 0xffff601f}};
OamSourceEntry gMultiBallDecorEntryTable1[10] = {
    {0x51f700e0, 0x504e}, {0x41dc00ed, 0x601a}, {0x1ec80ed, 0x601c},  {0x1dc40fd, 0x605a},  {0x1ec00fd, 0x605c},
    {0x51fc00f2, 0x500d}, {0x10040005, 0x504d}, {0x1005000d, 0x506d}, {0x91f000e7, 0x5009}, {0x91f000f8, 0xffff5089}};
