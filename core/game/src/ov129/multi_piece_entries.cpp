#include "main/sub_oam_entries.h"
#include "ov129/multi_piece_entries.h"
#include "ov129/multi_ball_scene.h"
#include "ov129/multi_ball_drifter_start_pos_entries.h"
#include "ov129/progress_entries_for_participant.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/multi_ball_decor_entry_table.h"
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

OamSourceEntry *gMultiPieceEntriesPointer = gMultiPieceEntries;
OamSourceEntry *gOwnRankEntries[4] = {gOwnRankEntry0, gOwnRankEntry1, gOwnRankEntry2, gOwnRankEntry3};
OamSourceEntry gMultiPieceEntries[2] = {{0x81f040f8, 0x1055}, {0x41f04002, 0xffff1079}};
OamSourceEntry gOwnRankEntry1[3] = {{0x800a80ff, 0x7114}, {0x41fc0000, 0x7150}, {0x81e000f0, 0xffff7104}};
OamSourceEntry gOwnRankEntry2[3] = {{0x800a80ff, 0x7114}, {0x41fc0000, 0x7152}, {0x81e000f0, 0xffff7108}};
OamSourceEntry gOwnRankEntry3[3] = {{0x800880ff, 0x7116}, {0x41fb0000, 0x7112}, {0x81e000f0, 0xffff710c}};
OamSourceEntry gOwnRankEntry0[3] = {{0x40080000, 0x7112}, {0x41fa0000, 0x7110}, {0x81e000f0, 0xffff7100}};
