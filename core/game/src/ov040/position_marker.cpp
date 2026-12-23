#include "ov040/position_marker.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"

ProcessKindRecord gPositionMarkerRecord = {{CreatePositionMarker, 0x10a, 0x9c}, 0};

Process *CreatePositionMarker(void) {
    return new PositionMarker();
}

BOOL PositionMarker::AdvanceNormalState() {
    return TRUE;
}

s32 PositionMarker::TryInitOnCreate() {
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    return TRUE;
}
