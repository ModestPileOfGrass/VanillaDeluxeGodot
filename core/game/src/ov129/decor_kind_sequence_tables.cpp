#include "main/sub_oam_entries.h"
#include "ov129/decor_kind_sequence_tables.h"
#include "ov129/piece_sequence_frame_images.h"
#include "ov129/multi_ball_scene.h"
#include "ov129/multi_ball_drifter_start_pos_entries.h"
#include "ov129/multi_piece_entries.h"
#include "ov129/progress_entries_for_participant.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/multi_ball_decor_entry_table.h"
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

OamSourceEntry *gDecorKind0To2Image = gDecorKind0To2Entries;
OamSourceEntry gDecorKind0To2Entries[1] = {{0xc1f080e0, 0xffff4005}};
FrameSequenceTable gFirstAndSecondSequenceTables[2] = {gFirstSequenceTableRows, 6, gSecondSequenceTableRows, 6};
OamSourceEntry gFirstSequenceTableFrame5Image[2] = {{0x401400fe, 0x584e}, {0xc1e040f3, 0xffff588d}};
OamSourceEntry gSecondSequenceTableFrame5Image[2] = {{0x51dc00fe, 0x584e}, {0xd1e040f3, 0xffff588d}};
OamSourceEntry gFirstSequenceTableFrame4Image[3] = {
    {0x400f00fa, 0x584e}, {0x81fd00f3, 0x5891}, {0x81e300f3, 0xffff588d}};
OamSourceEntry gSecondSequenceTableFrame4Image[3] = {
    {0x51e100fa, 0x584e}, {0x91e300f3, 0x5891}, {0x91fd00f3, 0xffff588d}};
OamSourceEntry gFirstSequenceTableFrame3Image[3] = {
    {0x400800f4, 0x584e}, {0x81fb00f1, 0x5891}, {0x81e500f1, 0xffff588d}};
OamSourceEntry gSecondSequenceTableFrame3Image[3] = {
    {0x51e800f4, 0x584e}, {0x91e500f1, 0x5891}, {0x91fb00f1, 0xffff588d}};
OamSourceEntry gSecondSequenceTableFrame0Image[5] = {
    {0x100480fc, 0x584d}, {0x51fc00e8, 0x540d}, {0x51f700d6, 0x544e}, {0x91f000dd, 0x5409}, {0x91f000ee, 0xffff5889}};
OamSourceEntry gSecondSequenceTableFrame1Image[5] = {
    {0x100480fc, 0x584d}, {0x51fa00ec, 0x540d}, {0x51f500da, 0x544e}, {0x91ee00e1, 0x5809}, {0x91f000ee, 0xffff5889}};
