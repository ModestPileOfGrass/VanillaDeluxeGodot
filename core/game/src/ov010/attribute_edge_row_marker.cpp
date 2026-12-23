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

ProcessKindRecord gAttributeEdgeRowMarkerLeftRecord = {{CreateAttributeEdgeRowMarkerLeft, 0x112, 0x11a}, 0};
ProcessKindRecord gAttributeEdgeRowMarkerRightRecord = {{CreateAttributeEdgeRowMarkerRight, 0x113, 0x11b}, 0};
ProcessKindRecord gKindRecord283 = {{CreateAttributeEdgeRowMarkerKind283, 0x11b, 0x11f}, 0};
ProcessKindRecord gAttributeEdgeRowMarkerRecord = {{CreateAttributeEdgeRowMarker, 0x11c, 0x120}, 0};

Process *CreateAttributeEdgeRowMarkerLeft(void) {
    return new AttributeEdgeRowMarker();
}

Process *CreateAttributeEdgeRowMarkerRight(void) {
    return new AttributeEdgeRowMarker();
}

Process *CreateAttributeEdgeRowMarkerKind283(void) {
    return new AttributeEdgeRowMarker();
}

Process *CreateAttributeEdgeRowMarker(void) {
    return new AttributeEdgeRowMarker();
}

s32 AttributeEdgeRowMarker::TryInitOnCreate() {
    u32 initWord = mCreationParam;
    RectRecord *rect = FindRectById(mContainingRectId, NULL);
    AttributeRect record;
    record.mContainingTop = rect->mTop;
    record.mContainingBottom = rect->mTop + rect->mHeight;
    record.mContainingLeft = rect->mLeft;
    record.mContainingRight = rect->mLeft + rect->mWidth;
    record.mFillBottom = -mPos.y >> 12;
    if (initWord & 0xf0000000) {
        record.mFillTop = record.mFillBottom;
        record.mFillTop -= 16;
        record.mTop = record.mFillTop;
        record.mTop -= (s16) (initWord & 0xff);
        record.mFillBottom = rect->mTop + rect->mHeight;
        record.mFlags = ATTRIBUTE_RECT_FLAG_TOP_EDGE;
        record.mBottom = record.mFillBottom;
        if ((initWord & 0xff) == 0) {
            record.mTop -= 16;
        }
        if ((record.mTop & 0xf) == 0 && (initWord & 0xff) != 0) {
            record.mTop -= 16;
        }
        if (!(initWord & 0x1000)) {
            record.mFlags |= ATTRIBUTE_RECT_FLAG_ROWS_ABOVE;
        }
    } else {
        record.mFillTop = rect->mTop;
        record.mTop = record.mFillTop;
        if (mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_LEFT ||
            mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_RIGHT) {
            record.mBottom = record.mFillBottom + (s16) (initWord & 0xff);
        } else {
            record.mBottom = record.mFillBottom;
            record.mBottom += (s16) (initWord & 0xff);
        }
        record.mFlags = ATTRIBUTE_RECT_FLAG_BOTTOM_EDGE;
        if (!(initWord & 0x1000)) {
            record.mFlags |= ATTRIBUTE_RECT_FLAG_ROWS_BELOW;
        }
    }
    if (mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_LEFT || mKindNumber == 0x11b) {
        if (mKindNumber == 0x11b) {
            record.mFlags |= ATTRIBUTE_RECT_FLAG_BOUND_GATED;
        }
        record.mLeft = mPos.x >> 12;
        record.mRight = 0;
        gTileMapView->AddAttributeRect(&record, mContainingRectId, 1, (u8) ((initWord >> 8) & 0xf));
    }
    if (mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_RIGHT ||
        mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_RIGHT_GATED) {
        if (mKindNumber == PROCESS_KIND_EDGE_ROW_MARKER_RIGHT_GATED) {
            record.mFlags |= ATTRIBUTE_RECT_FLAG_BOUND_GATED;
        }
        record.mLeft = 0;
        record.mRight = mPos.x >> 12;
        gTileMapView->AddAttributeRect(&record, mContainingRectId, 2, (u8) ((initWord >> 8) & 0xf));
    }
    if (gLastEntryFlagsPointer != NULL) {
        *gLastEntryFlagsPointer |= 1;
    }
    return 0;
}
