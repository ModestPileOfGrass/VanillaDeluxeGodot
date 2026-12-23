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
#include "main/display_and_geometry_init.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"

ProcessKindRecord gScrollEdgeMarkerRecord = {{CreateScrollEdgeMarker, 0x115, 0x11d}, 0};

Process *CreateScrollEdgeMarker(void) {
    return new ScrollEdgeMarker();
}

s32 ScrollEdgeMarker::TryInitOnCreate() {
    u32 initWord = mCreationParam;
    s32 slot = gCurrentSlot;
    if (initWord & 0xf0000000) {
        u8 edgeKind = initWord & 1;
        if (initWord & 0x10000000) {
            edgeKind++;
            gScrollEdgeX[slot] = mPos.x;
        }
        if (mCreationParam & 0x20000000) {
            gScrollEdgeY[slot] = 0x10000 - mPos.y;
            edgeKind = 4;
        }
        gScrollEdgeKind[slot] = edgeKind;
    } else if (initWord & 0xff0) {
        s16 viewTopLimit;
        AttributeRect attributeRect;
        attributeRect.mBottom = -(mPos.y >> 12);
        s16 bottomRow = attributeRect.mBottom;
        bottomRow = (s32) bottomRow;
        viewTopLimit = -gSlotRectTopBottomNegatedFixed[slot][0] >> 12;
        s16 rectHeight = mCreationParam & 0xff0;
        attributeRect.mTop = bottomRow - rectHeight;
        if (viewTopLimit > attributeRect.mTop) {
            attributeRect.mTop = viewTopLimit;
        }
        if (mCreationParam & 1) {
            attributeRect.mLeft = mPos.x >> 12;
            attributeRect.mFlags = ATTRIBUTE_RECT_FLAG_LEFT_COLUMN;
        } else {
            attributeRect.mRight = mPos.x >> 12;
            attributeRect.mRight += 16;
            attributeRect.mFlags = ATTRIBUTE_RECT_FLAG_RIGHT_COLUMN;
        }
        gTileMapView->ApplyAttributeRect(&attributeRect);
    } else if (initWord & 1) {
        gTileMapView->InsertSortedScrollEdge(mPos.x, (u16) (initWord & 1), mContainingRectId, slot);
    } else {
        gTileMapView->InsertSortedScrollEdge(mPos.x + 0x10000, (u16) (initWord & 1), mContainingRectId, slot);
    }
    if (gLastEntryFlagsPointer != NULL) {
        *gLastEntryFlagsPointer |= 1;
    }
    return 0;
}

BOOL ScrollEdgeMarker::AdvanceNormalState() {
    this->RequestEndIfOutOfBounds(2);
    return TRUE;
}
