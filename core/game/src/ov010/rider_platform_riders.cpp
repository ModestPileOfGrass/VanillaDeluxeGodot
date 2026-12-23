#include "ov010/model_projectile_fourth_kind_model.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "ov000/reactive_object.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/rider_platform.h"
#include "ov010/platform_ref.h"
#include "ov010/load_three_part_quad_texture_file.h"
#include "ov010/common.h"
#include "ov010/rider_platform_riders.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/line_attachment.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "func_step.h"

BOOL RiderPlatform::TryCreateModelsOrLocateTexture() {
    return mThreePartQuad.TryLocateTextureById(0xc70b0596);
}

void RiderPlatform::FlushAndDraw() {
    Vector roundedPos(mPos);
    roundedPos.x &= -0x1000;
    roundedPos.y &= -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&roundedPos, &mDrawOffset, mLength, mRotation.mAngleZ);
}

s32 RiderPlatform::SetCurrentFunc(RiderPlatformFn newFunc, s32 argument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(argument);
    }
    return 1;
}

void RiderPlatform::AdvanceCurrentFunc(s32 argument) {
    (this->*mCurrentFunc)(argument);
}

void RiderPlatform::UpdateRiders() {
    s32 offset;
    mRiderOffsetSum = 0;
    u8 *riderFlags = mRiderFlags;
    riderFlags[0] = 0;
    riderFlags[1] = 0;
    LineAttachment *entry = mLine.mFirstRider;
    while (entry != NULL) {
        ColliderObject *carried = entry->mOwner;
        if (carried->mGroup == 1) {
            s32 index = carried->mOwnerSlot;
            if ((u32) index < 2) {
                mRiderFlags[index] = 1;
                offset = entry->mLineDistance - mLineHalfLength;
                offset = (u32) offset;
                mRiderOffsetSum += offset;
            }
        }
        entry = entry->mNextObject;
    }
}

s32 RiderPlatform::AdvanceLineAndRiders(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mDrawFunc = &RiderPlatform::FlushAndDraw;
        mLine.AddToList();
        u8 *flags = mRiderFlags;
        flags[0] = 0;
        flags[1] = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        UpdateRiders();
        mLine.mAngle = mRotation.mAngleZ;
        mLine.RefreshPointsFromOwner();
    }
    return 1;
}

s32 RiderPlatform::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mPendingReactions = 1;
    mRotation.mAngleZ = 0;
    mRiderOffsetSum = 0;
    mRemoveFromListPending = 1;
    u8 *flags = mRiderFlags;
    flags[0] = 0;
    flags[1] = 0;
    s32 size = mCreationParam & 7;
    mLength = size << 16;
    mDrawOffset.x = -size << 15;
    mDrawOffset.y = 0x8000;
    mDrawOffset.z = 0;
    mThreePartQuad.SetupWithFlipBits(0);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    s32 scaledSize = size << 3;
    s32 lineHalfLength = (scaledSize << 12) + 0x4000;
    mLineHalfLength = lineHalfLength;
    mLine.SetupFromArgs(this, 0, 0, 0x8000, lineHalfLength, -lineHalfLength, mRotation.mAngleZ, 0, NULL);
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = (scaledSize << 1) + 0x10;
    mEndBoundsSize.mY = (scaledSize << 1) + 0x10;
    mViewBoundsSize.mX = (scaledSize << 1) + 0x10;
    mViewBoundsSize.mY = (scaledSize << 1) + 0x10;
    mCurrentFunc = 0;
    SetCurrentFunc(&RiderPlatform::AdvanceLineAndRiders, 0);
    return 1;
}

BOOL RiderPlatform::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    return TRUE;
}

s32 RiderPlatform::DrawObject() {
    (this->*mDrawFunc)();
    return 1;
}

s32 RiderPlatform::Release() {
    if (mRemoveFromListPending == 0) {
        return 1;
    }
    mLine.RemoveFromList();
    mRemoveFromListPending = 0;
    return 0;
}

u32 RiderPlatform::IsAnyRiderOn() {
    u8 *flagCursor = mRiderFlags;
    u8 *flagEnd = mRiderFlags + 2;
    u32 anyFlag = 0;
    do {
        anyFlag |= *flagCursor;
        flagCursor++;
    } while (flagCursor < flagEnd);
    return anyFlag;
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline RiderPlatform::~RiderPlatform() {}
