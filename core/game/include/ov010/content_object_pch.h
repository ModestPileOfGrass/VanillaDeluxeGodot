#pragma once

#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "types.h"
#include "autoload_2/process_kinds.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov011/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov010/transient.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov123/child_block_parent.h"

static inline BOOL IsCurrentFuncSame(SlotPlayer *slotPlayer, SlotPlayerFn expectedFunc) {
    return slotPlayer->mCurrentFunc == expectedFunc;
}

static inline BOOL IsNetOrPeaPlantWaitAnimationCurrent(SlotPlayer *slotPlayer) {
    return IsCurrentFuncSame(slotPlayer, &SlotPlayer::AdvanceNetOrPeaPlantWaitAnimation);
}
