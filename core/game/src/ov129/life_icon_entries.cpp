#include "main/sub_oam_entries.h"
#include "ov129/life_icon_entries.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "ov129/multi_missile_scene.h"
#include "ov129/participant_kind_entries.h"
#include "types.h"
#include "ov129/common.h"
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
#include "ov127/upper_entry_records.h"

OamSourceEntry gLifeIcon0Entries[1] = {{0x81f880e8, 0xffff001a}};
OamSourceEntry gLifeIcon1Entries[1] = {{0x81f880e8, 0xffff401a}};
OamSourceEntry gLifeIcon2Entries[1] = {{0x81f880e8, 0xffff301a}};
OamSourceEntry gLifeIcon3Entries[1] = {{0x81f880e8, 0xffff201a}};
OamSourceEntry *gLifeIconEntryLists[4] = {gLifeIcon0Entries, gLifeIcon1Entries, gLifeIcon2Entries, gLifeIcon3Entries};
