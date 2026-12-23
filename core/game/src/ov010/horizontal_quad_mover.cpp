#include "ov010/horizontal_quad_mover.h"
#include "main/smoothed_value.h"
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
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov010/tile_follower.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/slot_players.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "func_step.h"

static inline BOOL IsScaleStateValueEqual(s32 value, s32 expected) {
    return value == expected;
}

ProcessKindRecord gHorizontalQuadMoverKind162Record = {{CreateHorizontalQuadMoverKind162, 0xa2, 0xc9},
                                                       LoadFileAndResetNextZIndex};
ProcessKindRecord gHorizontalQuadMoverRecord = {{CreateHorizontalQuadMover, 0xa3, 0xca}, LoadFileAndResetNextZIndex};

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateHorizontalQuadMoverKind162(void) {
    return new HorizontalQuadMover();
}

Process *CreateHorizontalQuadMover(void) {
    return new HorizontalQuadMover();
}

BOOL HorizontalQuadMover::SetCurrentFunc(HorizontalQuadMoverFn newFunc, s32 funcArgument) {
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

void HorizontalQuadMover::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL HorizontalQuadMover::AdvanceHiddenState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartScaleShrink();
        mLine.RemoveFromList();
    } else if (step == FUNC_STEP_EXIT) {
        mOffsetX = 0;
        mVelocityX = 0;
        mFacing = mStartLimitIndex;
        StartScaleWave();
    } else if ((gFlags & mFlagMask) != 0) {
        SetCurrentFunc(&HorizontalQuadMover::AdvanceMovingState, 0);
    }
    return TRUE;
}

BOOL HorizontalQuadMover::AdvanceMovingState(s32 funcArgument) {
    s32 step;
    s32 fromIndex;
    s32 maxSpeed;
    s32 fromLimit;
    s32 toLimit;
    s32 approachCap;
    s32 toIndex;
    s32 stepX;
    s32 currentOffset;

    step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mLine.AddToList();
    } else if (step != FUNC_STEP_EXIT) {
        fromIndex = mFacing & 1;
        currentOffset = mOffsetX;
        maxSpeed = mMaxSpeed;
        toIndex = (fromIndex + 1) & 1;
        fromLimit = mLimitOffsetXs[fromIndex];
        toLimit = mLimitOffsetXs[toIndex];
        if (fromIndex != 0) {
            currentOffset = -currentOffset;
            fromLimit = -fromLimit;
            toLimit = -toLimit;
        }
        stepX = currentOffset - fromLimit;
        approachCap = ((toLimit - currentOffset) >> 4) + 0x200;
        stepX = (stepX >> 4) + 0x200;
        if (stepX >= approachCap) {
            stepX = approachCap;
        }
        if (stepX > maxSpeed) {
            stepX = maxSpeed;
        }
        currentOffset = currentOffset + stepX;
        if (currentOffset >= toLimit) {
            stepX = 0;
            currentOffset = toLimit;
            mFacing = toIndex;
        }
        if (fromIndex != 0) {
            stepX = -stepX;
            currentOffset = -currentOffset;
        }
        mVelocityX = stepX;
        mOffsetX = currentOffset;
        if (mFlagGated != 0) {
            if ((gFlags & mFlagMask) == 0) {
                SetCurrentFunc(&HorizontalQuadMover::AdvanceHiddenState, 0);
            }
        }
    }
    return TRUE;
}

const s16 gHorizontalQuadMoverMaxSpeeds[2] = {0x1000, 0x800};

s32 HorizontalQuadMover::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    u32 params = mCreationParam;
    s32 lengthUnits = (params & 0xf) + 1;
    if (lengthUnits < 2) {
        lengthUnits = 2;
    }
    mLength = lengthUnits << 16;
    mDrawOffset.x = -lengthUnits << 15;
    mDrawOffset.y = 0x8000;
    mDrawOffset.z = 0;
    mThreePartQuad.SetupWithFlipBits(0);
    ResetScale();
    s32 halfLength = lengthUnits << 15;
    mHalfLength = halfLength;
    mOverlapBox.mOffsetX = halfLength;
    mOverlapBox.mOffsetY = 0;
    mOverlapBox.mHalfWidth = halfLength;
    mOverlapBox.mHalfHeight = 0x8000;
    mOffsetX = 0;
    mCenterOffset.x = halfLength;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mLine.SetupFromArgs(this, halfLength, 0, 0x8000, halfLength + 0x4000, -(halfLength + 0x4000), 0, 0, NULL);
    mLine.AddToList();
    s32 limitUnits = (params & 0xf00) >> 8;
    u32 startLimitIndex = (params & 0x10000) >> 16;
    mStartLimitIndex = startLimitIndex;
    mFacing = startLimitIndex;
    if (startLimitIndex != 0) {
        mLimitOffsetXs[0] = -limitUnits << 16;
        mLimitOffsetXs[1] = 0;
    } else {
        mLimitOffsetXs[0] = 0;
        mLimitOffsetXs[1] = limitUnits << 16;
    }
    mMaxSpeed = gHorizontalQuadMoverMaxSpeeds[(params & 0x1000000) >> 24];
    mVelocityX = 0;
    mCurrentFunc = 0;
    u32 flagGated = params & 0x10000000;
    mFlagGated = flagGated;
    if (flagGated != 0) {
        if ((gCreationFlagMask & gFlags) != 0) {
            SetScaleFull();
            SetCurrentFunc(&HorizontalQuadMover::AdvanceMovingState, 0);
        } else {
            SetCurrentFunc(&HorizontalQuadMover::AdvanceHiddenState, 0);
        }
    } else {
        SetScaleFull();
        SetCurrentFunc(&HorizontalQuadMover::AdvanceMovingState, 0);
    }
    return 1;
}

BOOL HorizontalQuadMover::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    AdvanceScale();
    mLine.mOffset.mX = mHalfLength + mOffsetX;
    mLine.mOffset.mY = 0;
    mCenterOffset = Vector(mHalfLength + mOffsetX, 0, 0);
    mLine.RefreshPointsFromOwner();
    return TRUE;
}

s32 HorizontalQuadMover::DrawObject() {
    if (IsScaleStateValueEqual(mScaleState, 0)) {
        return 1;
    }
    Vector drawPos(mPos);
    drawPos.x = drawPos.x + mHalfLength;
    drawPos.x = drawPos.x + mOffsetX;
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&drawPos, &mDrawOffset, mLength, 0);
    return 1;
}

s32 HorizontalQuadMover::Release() {
    mLine.RemoveFromList();
    return 1;
}

BOOL HorizontalQuadMover::IsOutsideView() {
    if (mAlwaysInView != 0) {
        return FALSE;
    }
    if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return FALSE;
    }
    Vector overlapPos(mPos);
    overlapPos.x = overlapPos.x + mOffsetX;
    if (IsBoundsOutsideView(&overlapPos, &mOverlapBox, gCurrentSlot) != 0) {
        return TRUE;
    }
    return FALSE;
}
