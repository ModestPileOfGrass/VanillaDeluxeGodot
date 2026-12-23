#include "ov089/falling_quad_platform.h"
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
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "main/sub_screen_animation.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "ov089/w_cannon.h"
#include "ov089/seesaw.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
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
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/line_attachment.h"
#include "func_step.h"

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

ProcessKindRecord gFallingQuadPlatformRecord = {{CreateFallingQuadPlatform, 0xad, 0xd4}, LoadFileAndResetNextZIndex};

Process *CreateFallingQuadPlatform(void) {
    return new FallingQuadPlatform;
}

BOOL FallingQuadPlatform::SetCurrentFunc(FallingQuadPlatformFn newFunc, s32 funcArgument) {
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

void FallingQuadPlatform::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL FallingQuadPlatform::IsPlayerOnLine() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        if (attachment->mOwner->mGroup == 1) {
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

BOOL FallingQuadPlatform::AdvanceUntilRiddenThenFall(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (IsPlayerOnLine() != 0) {
            SetCurrentFunc(&FallingQuadPlatform::AdvanceFall, 0);
        }
    }
    return TRUE;
}

BOOL FallingQuadPlatform::AdvanceFall(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x200;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
    }
    return TRUE;
}

s32 FallingQuadPlatform::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    s32 lengthUnits = ((mCreationParam & 3) + 1) * 2;
    mLength = lengthUnits << 16;
    mDrawOffset.x = -lengthUnits << 15;
    mDrawOffset.y = 0x8000;
    mDrawOffset.z = 0;
    mThreePartQuad.SetupWithFlipBits(0);
    s32 halfLength = lengthUnits << 15;
    mLine.SetupFromArgs(this, 0, 0, 0x8000, halfLength + 0x4000, -(halfLength + 0x4000), 0, 0, NULL);
    mLine.AddToList();
    mCurrentFunc = 0;
    SetCurrentFunc(&FallingQuadPlatform::AdvanceUntilRiddenThenFall, 0);
    return 1;
}

BOOL FallingQuadPlatform::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 FallingQuadPlatform::DrawObject() {
    Vector drawPos = mPos;
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&drawPos, &mDrawOffset, mLength, 0);
    return TRUE;
}

s32 FallingQuadPlatform::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
