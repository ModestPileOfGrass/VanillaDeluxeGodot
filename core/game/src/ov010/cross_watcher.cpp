#include "ov010/coin.h"
#include "ov010/rotating_platform.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "render_object_resources_5.h"
#include "ov010/slot_player.h"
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
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"

ProcessKindRecord gKindRecord49 = {{CreateCrossWatcher, 0x31, 0x3f}, 0};

Process *CreateCrossWatcher(void) {
    return new CrossWatcher();
}

s32 CrossWatcher::TryInitOnCreate() {
    u32 params = mCreationParam;
    mCrossLeftValue = params & 0x1f00;
    mCrossRightValue = (params & 0x1f) << 8;
    mCrossDivisor = ((params & 0xf000000) >> 24) << 3;
    u32 rangeUnits = (params & 0xe0) >> 5;
    mLeftX = mPos.x - (rangeUnits << 16);
    mRightX = mPos.x + (rangeUnits << 16);
    mBandHeight = params & 0xf0000;
    mDistanceLimitX = ((params & 0xf00000) >> 20) << 16;
    for (s32 slotIndex = 0; slotIndex < 2; slotIndex++) {
        SlotPlayer *slotObject = GetObjectBySlot(slotIndex);
        if (slotObject != NULL) {
            if (mPos.x > slotObject->mPos.x) {
                mOnLeft[2] = 1;
            } else {
                mOnLeft[2] = 0;
            }
        }
    }
    return 1;
}

s32 CrossWatcher::Release() {
    return 1;
}

void CrossWatcher::NotifyEndRequested() {}

s32 CrossWatcher::DrawObject() {
    return 1;
}

s32 CrossWatcher::AdvanceOnExecute() {
    if (!this->RequestEndIfOutOfBounds(0)) {
        for (s32 slotIndex = 0; slotIndex < 2; slotIndex++) {
            SlotPlayer *slotObject = GetObjectBySlot(slotIndex);
            if (slotObject != NULL) {
                u8 ownerSlot = slotObject->mOwnerSlot;
                s32 slotObjectX = slotObject->mPos.x;
                s32 slotObjectY = slotObject->mPos.y;
                if (mBandHeight == 0 || (slotObjectY >= mPos.y && slotObjectY < mPos.y + mBandHeight)) {
                    if (mOnLeft[slotIndex] != 0) {
                        if (slotObjectX > mRightX) {
                            if (mDistanceLimitX == 0 || slotObjectX < mPos.x + mDistanceLimitX) {
                                mOnLeft[slotIndex] = 0;
                                StartZoomChange(mCrossRightValue, mCrossDivisor, ownerSlot, 1);
                            }
                        }
                    } else if (slotObjectX < mLeftX) {
                        if (mDistanceLimitX == 0 || slotObjectX > mPos.x - mDistanceLimitX) {
                            mOnLeft[slotIndex] = 1;
                            StartZoomChange(mCrossLeftValue, mCrossDivisor, ownerSlot, 1);
                        }
                    }
                }
            }
        }
    }
    return 1;
}
