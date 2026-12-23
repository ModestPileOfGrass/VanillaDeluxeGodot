#include "ov010/content_object.h"
#include "main/smoothed_value.h"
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

ProcessKindRecord gAttributeEdgeMarkerLeftRecord = {{CreateAttributeEdgeMarkerLeft, 0x110, 0x118}, 0};
ProcessKindRecord gAttributeEdgeMarkerRightRecord = {{CreateAttributeEdgeMarker, 0x111, 0x119}, 0};

Process *CreateAttributeEdgeMarkerLeft(void) {
    return new AttributeEdgeMarker();
}

Process *CreateAttributeEdgeMarker(void) {
    return new AttributeEdgeMarker();
}

s32 AttributeEdgeMarker::TryInitOnCreate() {
    u32 initWord = mCreationParam;
    RectRecord *rect = FindRectById(mContainingRectId, NULL);
    AttributeRect record;
    record.mContainingTop = rect->mTop;
    record.mContainingBottom = rect->mTop + rect->mHeight;
    record.mContainingLeft = rect->mLeft;
    record.mContainingRight = rect->mLeft + rect->mWidth;
    record.mFillTop = rect->mTop;
    if (initWord & 0xf0000000) {
        record.mTop = -mPos.y >> 12;
        record.mTop -= (s16) (initWord & 0xff);
        record.mFillBottom = record.mTop + 0xc0;
        record.mBottom = record.mFillBottom;
        if ((initWord & 0xff) == 0) {
            record.mTop -= 16;
        }
        record.mTop -= 16;
    } else {
        record.mFillBottom = -mPos.y >> 12;
        record.mBottom = record.mFillBottom;
        record.mBottom += (s16) (initWord & 0xff);
        record.mTop = record.mBottom - 0xc0;
        if ((initWord & 0xff) == 0) {
            record.mTop -= 16;
        }
    }
    record.mFlags = ATTRIBUTE_RECT_FLAG_TOP_EDGE | ATTRIBUTE_RECT_FLAG_BOTTOM_EDGE | ATTRIBUTE_RECT_FLAG_ROWS_ABOVE |
                    ATTRIBUTE_RECT_FLAG_ROWS_BELOW;
    record.mFlags |= 0x800;
    if (mKindNumber == PROCESS_KIND_ATTRIBUTE_EDGE_MARKER_LEFT) {
        record.mLeft = mPos.x >> 12;
        record.mRight = 0;
        gTileMapView->AddAttributeRect(&record, mContainingRectId, 1, (u8) ((initWord >> 8) & 0xf));
    }
    if (mKindNumber == PROCESS_KIND_ATTRIBUTE_EDGE_MARKER_RIGHT) {
        u8 listIndex = (initWord >> 8) & 0xf;
        record.mLeft = 0;
        record.mRight = mPos.x >> 12;
        record.mRight += (s16) ((initWord & 0xf00) >> 4);
        gTileMapView->AddAttributeRect(&record, mContainingRectId, 2, listIndex);
    }
    if (gLastEntryFlagsPointer != NULL) {
        *gLastEntryFlagsPointer |= 1;
    }
    return 0;
}
