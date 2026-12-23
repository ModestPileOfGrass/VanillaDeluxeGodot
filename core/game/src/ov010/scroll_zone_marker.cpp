#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/bumping_block.h"
#include "ov010/timed_bump.h"
#include "ov010/attribute_edge_row_marker.h"
#include "ov010/attribute_rect_marker.h"
#include "ov010/attribute_edge_marker.h"
#include "ov010/scroll_zone_marker.h"
#include "ov010/path_scroll_marker.h"
#include "ov010/scroll_edge_marker.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "fixed_vector_math_3.h"

ProcessKindRecord gScrollZoneMarkerRecord = {{CreateScrollZoneMarker, 0x11a, 0x11e}, 0};

Process *CreateScrollZoneMarker(void) {
    return new ScrollZoneMarker();
}

s32 ScrollZoneMarker::TryInitOnCreate() {
    u32 packedBytes = mCreationParam;
    ScrollZone zone;
    s32 signedOffset = packedBytes & 0xff;
    if (packedBytes & 0x80) {
        signedOffset |= ~0xff;
    }
    zone.mOffset = signedOffset << 12;
    zone.mLeft = mPos.x >> 12;
    zone.mRight = zone.mLeft + (s16) ((packedBytes >> 8) & 0xff);
    zone.mTop = -mPos.y >> 12;
    zone.mBottom = zone.mTop + (s16) ((packedBytes >> 16) & 0xff);
    zone.mOffsetRatio = FX_Div(signedOffset << 12, (zone.mRight - zone.mLeft) << 12);
    gTileMapView->AddScrollZone(&zone, mContainingRectId);
    if (gLastEntryFlagsPointer != NULL) {
        *gLastEntryFlagsPointer |= 1;
    }
    return 0;
}
