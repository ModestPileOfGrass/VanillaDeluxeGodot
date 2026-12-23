#include "ov020/straight_quad_platform.h"
#include "ov020/common.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/slot_shakes.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov020/straight_quad_platform_creator.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

ProcessKindRecord gStraightQuadPlatformRecord = {{CreateStraightQuadPlatform, 0xb2, 0xd9}, LoadFileAndResetNextZIndex};

Process *CreateStraightQuadPlatform() {
    return new StraightQuadPlatform;
}

s32 StraightQuadPlatform::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    u32 creationValue = mCreationParam;
    mIsEndIfOutOfBoundsSkipped = (creationValue & 0x10000000) >> 28;
    const PlatformVelocityRecord *tableRow = &gPlatformVelocityRecords[creationValue & 3];
    mPos.x = mPos.x + tableRow->mStartOffsetX;
    mPos.y = mPos.y + tableRow->mStartOffsetY;
    mThreePartQuad.SetupWithFlipBits(0);
    mEndBoundsSize.mX = 0x40;
    mEndBoundsSize.mY = 0x180;
    mBoundsOffset.mX = 0x20;
    mBoundsOffset.mY = -8;
    mViewBoundsSize.mX = 0x40;
    mViewBoundsSize.mY = 0x10;
    mLine.SetupFromArgs(this, 0, 0, 0, 0x44000, -0x4000, 0, 0, NULL);
    mLine.AddToList();
    s32 rowVelocityY = tableRow->mVelocityY;
    s32 rowVelocityX = tableRow->mVelocityX;
    mVelocity.x = rowVelocityX;
    mVelocity.y = rowVelocityY;
    mVelocity.z = 0;
    rowVelocityY = tableRow->mVelocityY;
    rowVelocityX = tableRow->mVelocityX;
    mTargetVelocity.x = rowVelocityX;
    mTargetVelocity.y = rowVelocityY;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = 0;
    return TRUE;
}

BOOL StraightQuadPlatform::AdvanceNormalState() {
    if (mIsEndIfOutOfBoundsSkipped == 0) {
        if (RequestEndIfOutOfBounds(0)) {
            return TRUE;
        }
    }
    AdvanceVelocityY();
    AdvancePosByVelocity();
    mLine.RefreshPointsFromOwner();
    if (mVelocity.y > 0) {
        s32 lowestSlotTopBound = 0x7fffffff;
        u32 remainingSlotMask = GetSlotMask();
        for (s32 slotIndex = 0; slotIndex < 2; slotIndex++) {
            if (remainingSlotMask & 1) {
                s32 slotTableValue = gSlotTopBounds[slotIndex];
                if (slotTableValue < lowestSlotTopBound) {
                    lowestSlotTopBound = slotTableValue;
                }
            }
            remainingSlotMask = remainingSlotMask >> 1;
        }
        lowestSlotTopBound = -lowestSlotTopBound;
        if (mPos.y >= lowestSlotTopBound + 0x20000) {
            RequestEnd();
            return TRUE;
        }
    }
    BoundsRect boundsRect;
    boundsRect.mOffsetX = mBoundsOffset.mX << 12;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = 0x20000;
    boundsRect.mHalfHeight = 0x8000;
    if (IsBoundsOutsideRectById(&mPos, &boundsRect, mContainingRectId)) {
        RequestEnd();
    }
    return TRUE;
}

s32 StraightQuadPlatform::DrawObject() {
    static Vector origin(0, 0, 0);
    NNS_G3dGeFlushBuffer();
    Vector drawPos(mPos);
    CallWrapPositionFunc(&drawPos, NULL, 1);
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&drawPos, &origin, 0x40000, 0);
    return TRUE;
}

s32 StraightQuadPlatform::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
