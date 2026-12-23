#include "ov010/horizontal_mover.h"
#include "ov010/vertical_mover.h"
#include "ov010/koopa_troopa.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/slot_shakes.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov000/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov000/course_scene.h"

static inline BOOL IsValueEqual(s32 value, s32 expected) {
    return value == expected;
}

void VerticalMover::ResolveTopContact(VerticalMover *mover, SlotPlayer *other) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    s32 otherKind = other->mGroup;
    if (IsValueEqual(otherKind, 2) != 0) {
        other->mPushedSideBits = other->mPushedSideBits | 4;
        return;
    }
    s32 isKindOne = IsValueEqual(otherKind, 1);
    if (isKindOne == 0) {
        return;
    }
    if (isKindOne == 0) {
        return;
    }
    if (mover->mVelocity.y > 0) {
        other->mMoverPushedSideBits = other->mMoverPushedSideBits | 1;
    }
}

void VerticalMover::ResolveUndersideContact(VerticalMover *mover, SlotPlayer *other) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    s32 otherKind = other->mGroup;
    if (IsValueEqual(otherKind, 2) != 0) {
        other->mPushedSideBits = other->mPushedSideBits | 8;
        return;
    }
    if (IsValueEqual(otherKind, 1) == 0) {
        return;
    }
    if (mover->mVelocity.y < 0) {
        other->mMoverPushedSideBits = other->mMoverPushedSideBits | 2;
    }
}

void VerticalMover::ResolveSideContact(VerticalMover *mover, ReactiveObject *other) {
    s32 centerHorizontal;
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    if (IsValueEqual(other->mGroup, WORLD_OBJECT_GROUP_REACTIVE_OBJECT) != 0) {
        centerHorizontal = mover->mHalfLength + mover->mPos.x;
        centerHorizontal = (u32) centerHorizontal;
        if (other->mPos.x < centerHorizontal) {
            other->mPushedSideBits = other->mPushedSideBits | 2;
        } else {
            other->mPushedSideBits = other->mPushedSideBits | 1;
        }
    }
}
