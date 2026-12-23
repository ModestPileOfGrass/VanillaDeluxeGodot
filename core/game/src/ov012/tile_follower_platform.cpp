#include "ov012/goal_flag.h"
#include "ov012/yajirusi.h"
#include "main/smoothed_value.h"
#include "types.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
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
#include "ov000/common.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov010/tile_follower.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "func_step.h"

ProcessKindRecord gTileFollowerPlatformRecord = {{CreateTileFollowerPlatform, 0xb6, 0xdd}, LoadFileAndResetNextZIndex};
// Row picked by bit 16 of the creation word, column by bits 24 and 25: the speed of the tile follower.
const s16 gTileFollowerPlatformSpeeds[2][4] = {{0x1000, 0x1800, 0x2000, 0x3000}, {-0x1000, -0x1800, -0x2000, -0x3000}};

static inline BOOL IsScaleStateEqual(s32 value, s32 compareValue) {
    return value == compareValue;
}

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateTileFollowerPlatform(void) {
    return new TileFollowerPlatform();
}

BOOL TileFollowerPlatform::SetCurrentFunc(TileFollowerPlatformFn newFunc, s32 funcArgument) {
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

void TileFollowerPlatform::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL TileFollowerPlatform::IsPlayerOnLine() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        if (attachment->mOwner->mGroup == 1) {
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

void TileFollowerPlatform::StartTileFollower() {
    u32 creationValue = mCreationParam;
    s32 speed = gTileFollowerPlatformSpeeds[(creationValue & 0x10000) >> 16][(creationValue & 0x3000000) >> 24];
    s32 y = mPos.y;
    s32 x = mPos.x;
    {
        PlaneVector startPos;
        startPos.mX = x;
        startPos.mY = y;
        mTileFollower.InitAtPosWithSpeed(&startPos, speed, 0);
    }
    {
        PlaneVector rightOffset;
        rightOffset.mX = 0x18000;
        rightOffset.mY = 0;
        mTileFollower.SetBlockOffset(&rightOffset, 1);
    }
    {
        PlaneVector leftOffset;
        leftOffset.mX = -0x18000;
        leftOffset.mY = 0;
        mTileFollower.SetBlockOffset(&leftOffset, 2);
    }
    mTileFollower.StartOnLeftTileOrFall();
}

BOOL TileFollowerPlatform::AdvanceHiddenState(s32 funcArgument) {
    s32 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        StartScaleShrink();
        mLine.RemoveFromList();
    } else if (funcStep == FUNC_STEP_EXIT) {
        mPos.x = mStartPos.x;
        mPos.y = mStartPos.y;
        mPos.z = mStartPos.z;
        mLine.AddToList();
        StartScaleWave();
    } else if ((gFlags & mFlagMask) != 0) {
        if ((mCreationParam & 0x100000) >> 20 != 0) {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceUntilRiddenThenFollow, 0);
        } else {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceFollowTiles, 0);
        }
    }
    return TRUE;
}

BOOL TileFollowerPlatform::AdvanceUntilRiddenThenFollow(s32 funcArgument) {
    s32 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceHiddenState, 0);
        } else {
            if (IsPlayerOnLine() != 0) {
                SetCurrentFunc(&TileFollowerPlatform::AdvanceFollowTiles, 0);
            }
            mLine.RefreshPointsFromOwner();
        }
    }
    return TRUE;
}

BOOL TileFollowerPlatform::AdvanceFollowTiles(s32 funcArgument) {
    s32 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        StartTileFollower();
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mFlagGated != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceHiddenState, 0);
        } else {
            mTileFollower.AdvanceUnlessStopped();
            {
                PlaneVector followerPos = mTileFollower.GetPos();
                mPos.x = followerPos.mX;
                mPos.y = followerPos.mY;
            }
            mLine.RefreshPointsFromOwner();
        }
    }
    return TRUE;
}

s32 TileFollowerPlatform::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    mThreePartQuad.SetupWithFlipBits(0);
    ResetScale();
    mLine.SetupFromArgs(this, 0, 0, 0x8000, 0x24000, -0x24000, 0, 0, NULL);
    mLine.mLineFlags = POINT_LINE_FLAG_COMPARE_Y_MOVEMENT;
    u32 creationValue = mCreationParam;
    mCurrentFunc = 0;
    u32 flagGated = creationValue & 0x10000000;
    mFlagGated = flagGated;
    if (flagGated != 0) {
        mStartPos.x = mPos.x;
        mStartPos.y = mPos.y;
        mStartPos.z = mPos.z;
        if ((gCreationFlagMask & gFlags) != 0) {
            mLine.AddToList();
            SetScaleFull();
            if ((creationValue & 0x100000) >> 20 != 0) {
                SetCurrentFunc(&TileFollowerPlatform::AdvanceUntilRiddenThenFollow, 0);
            } else {
                SetCurrentFunc(&TileFollowerPlatform::AdvanceFollowTiles, 0);
            }
        } else {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceHiddenState, 0);
        }
    } else {
        mLine.AddToList();
        SetScaleFull();
        if ((creationValue & 0x100000) >> 20 != 0) {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceUntilRiddenThenFollow, 0);
        } else {
            SetCurrentFunc(&TileFollowerPlatform::AdvanceFollowTiles, 0);
        }
    }
    return 1;
}

BOOL TileFollowerPlatform::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    AdvanceScale();
    return TRUE;
}

s32 TileFollowerPlatform::DrawObject() {
    if (IsScaleStateEqual(mScaleState, 0)) {
        return 1;
    }
    Vector drawPos(mPos);
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    static Vector quadOffset(-0x20000, 0x8000, 0);
    mThreePartQuad.DrawQuadsOfLength(&drawPos, &quadOffset, 0x40000, 0);
    return 1;
}

s32 TileFollowerPlatform::Release() {
    mLine.RemoveFromList();
    return 1;
}
