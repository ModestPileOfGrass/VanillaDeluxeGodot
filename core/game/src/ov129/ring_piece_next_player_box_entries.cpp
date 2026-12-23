#include "main/sub_oam_entries.h"
#include "ov129/ring_piece_next_player_box_entries.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/ring_piece_sequence_tables.h"
#include "ov129/ring_piece_taken_count_entries.h"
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

OamSourceEntry *gNextPlayerBoxEntries[2] = {gNextPlayerBoxFirstEntries, gNextPlayerBoxSecondEntries};
OamSourceEntry gNextPlayerBoxFirstEntries[7] = {{0x81e040f8, 0x3194},    {0x800040f8, 0x3198}, {0x801480f0, 0x3112},
                                                {0x800880f0, 0x3111},    {0x81f880f0, 0x3111}, {0x81e880f0, 0x3111},
                                                {0x81dc80f0, 0xffff3110}};
OamSourceEntry gNextPlayerBoxSecondEntries[7] = {{0x81e040f8, 0x71d4},    {0x800040f8, 0x71d8}, {0x801480f0, 0x6192},
                                                 {0x800880f0, 0x6191},    {0x81f880f0, 0x6191}, {0x81e880f0, 0x6191},
                                                 {0x81dc80f0, 0xffff6190}};
