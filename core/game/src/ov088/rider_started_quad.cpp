#include "ov088/rider_started_quad.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/slot_shakes.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "main/second_startup_screen.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "func_step.h"

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

const RiderStartedQuadVelocity gRiderStartedQuadVelocities[3][4] = {
    {{0, 0x1000}, {0, -0x1000}, {0x1000, 0}, {-0x1000, 0}},
    {{0, 0x800}, {0, -0x800}, {0x800, 0}, {-0x800, 0}},
    {{0, 0x400}, {0, -0x400}, {0x400, 0}, {-0x400, 0}},
};

Process *CreateRiderStartedQuad(void) {
    return new RiderStartedQuad();
}

BOOL RiderStartedQuad::SetCurrentFunc(RiderStartedQuadFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void RiderStartedQuad::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL RiderStartedQuad::TryCombineRiderPushedSideBit() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        SlotPlayer *owner = (SlotPlayer *) attachment->mOwner;
        if (owner->mGroup == 1) {
            owner->mMoverPushedSideBits = owner->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING;
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

BOOL RiderStartedQuad::AdvanceHiddenState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mDrawFunc = &RiderStartedQuad::NopDraw;
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            SetCurrentFunc(&RiderStartedQuad::AdvanceShownState, 0);
        }
    }
    return TRUE;
}

BOOL RiderStartedQuad::AdvanceShownState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mLine.AddToList();
        mDrawFunc = &RiderStartedQuad::FlushBufferAndDrawAtRoundedPosition;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            mLine.RemoveFromList();
            SetCurrentFunc(&RiderStartedQuad::AdvanceHiddenState, 0);
        } else if (TryCombineRiderPushedSideBit() != 0) {
            SetCurrentFunc(&RiderStartedQuad::AdvanceMovingState, 0);
        }
        mLine.RefreshPointsFromOwner();
    }
    return TRUE;
}

BOOL RiderStartedQuad::AdvanceMovingState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    s32 velocityY;
    const RiderStartedQuadVelocity *rowForTargetX;
    const RiderStartedQuadVelocity *rowForX;
    const RiderStartedQuadVelocity *rowForY;
    s32 targetVelocityY;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        u32 speedIndex = (mCreationParam & 0x3000000) >> 24;
        if (speedIndex >= 3) {
            speedIndex = 2;
        }
        u32 directionIndex = (mCreationParam & 0x30000) >> 16;
        const RiderStartedQuadVelocity *speedRow = gRiderStartedQuadVelocities[speedIndex];
        rowForY = speedRow + directionIndex;
        velocityY = rowForY->mVelocityY;
        rowForX = &speedRow[directionIndex];
        mVelocity.x = rowForX->mVelocityX;
        rowForTargetX = rowForX;
        mVelocity.y = velocityY;
        mVelocity.z = 0;
        targetVelocityY = rowForY->mVelocityY;
        mTargetVelocity.x = rowForTargetX->mVelocityX;
        mTargetVelocity.y = targetVelocityY;
        mTargetVelocity.z = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        if (mIsYClamped != 0) {
            if (mPos.y > -0x128000) {
                mPos.y = -0x128000;
            }
        }
        TryCombineRiderPushedSideBit();
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            mLine.RemoveFromList();
            SetCurrentFunc(&RiderStartedQuad::AdvanceHiddenState, 0);
        }
        mLine.RefreshPointsFromOwner();
    }
    return TRUE;
}

void RiderStartedQuad::NopDraw() {}

ProcessKindRecord gRiderStartedQuadRecord = {{CreateRiderStartedQuad, 0xae, 0xd5}, LoadFileAndResetNextZIndex};

void RiderStartedQuad::FlushBufferAndDrawAtRoundedPosition() {
    Vector position = mPos;
    position.x = position.x & -0x1000;
    position.y = position.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&position, &mDrawOffset, mLength, 0);
}

s32 RiderStartedQuad::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mVerticalAcceleration = 0;
    u32 creationValue = mCreationParam;
    u32 lengthUnits = (creationValue & 0xf) + 1;
    if (lengthUnits < 2) {
        lengthUnits = 2;
    }
    mLength = lengthUnits << 16;
    mDrawOffset.x = -lengthUnits << 15;
    mDrawOffset.y = 0x8000;
    mDrawOffset.z = 0;
    mThreePartQuad.SetupWithFlipBits(0);
    s32 edgeOffset = (lengthUnits << 15) + 0x4000;
    mLine.SetupFromArgs(this, 0, 0, 0x8000, edgeOffset, -edgeOffset, 0, 0, NULL);
    mIsYClamped = (creationValue & 0x100000) >> 20;
    mCurrentFunc = 0;
    u32 flagGated = creationValue & 0x100;
    mFlagGated = flagGated;
    if (flagGated != 0) {
        mHomePos.x = mPos.x;
        mHomePos.y = mPos.y;
        mHomePos.z = mPos.z;
        SetCurrentFunc(&RiderStartedQuad::AdvanceHiddenState, 0);
    } else {
        SetCurrentFunc(&RiderStartedQuad::AdvanceShownState, 0);
    }
    return TRUE;
}

BOOL RiderStartedQuad::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    return TRUE;
}

s32 RiderStartedQuad::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 RiderStartedQuad::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
