#include "main/sub_oam_entries.h"
#include "ov129/multi_lives_indicator_icon_entries.h"
#include "ov129/multi_jump_scene.h"
#include "ov129/multi_lives_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/player_counter_tally.h"
#include "ov129/multi_character.h"
#include "ov129/live_pool.h"
#include "ov129/entries_and_counters.h"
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
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov127/common.h"
#include "ov129/pen_markers.h"

OamSourceEntry *gMultiLivesIndicatorEntry = gMultiLivesIndicatorEntries;
OamSourceEntry *gIconEntryLists[2] = {gIconEvenEntries, gIconOddEntries};
OamSourceEntry gMultiLivesIndicatorEntries[1] = {{0x41f800f8, 0xffff001e}};
OamSourceEntry gIconEvenEntries[4] = {
    {0x41f100f4, 0x1015}, {0x180f4, 0x1017}, {0x1f14004, 0x1012}, {0x10004, 0xffff1014}};
OamSourceEntry gIconOddEntries[4] = {
    {0x1f14004, 0x3032}, {0x10004, 0x3034}, {0x41f100f4, 0x300f}, {0x180f4, 0xffff3011}};
