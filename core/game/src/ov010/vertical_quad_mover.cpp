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

ProcessKindRecord gKindRecord161 = {{CreateVerticalQuadMover, 0xa1, 0xc8}, LoadFileAndResetNextZIndex};

inline ThreePartQuadObject::~ThreePartQuadObject() {}
inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateVerticalQuadMover(void) {
    return new VerticalQuadMover();
}

BOOL VerticalQuadMover::SetCurrentFunc(VerticalQuadMoverFn newFunc, s32 funcArgument) {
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

void VerticalQuadMover::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL VerticalQuadMover::AdvanceHiddenState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartScaleShrink();
        mLine.RemoveFromList();
    } else if (step == FUNC_STEP_EXIT) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        mLimitIndex = mStartLimitIndex;
        StartScaleWave();
    } else if ((gFlags & mFlagMask) != 0) {
        SetCurrentFunc(&VerticalQuadMover::AdvanceMovingState, 0);
    }
    return TRUE;
}

BOOL VerticalQuadMover::AdvanceMovingState(s32 funcArgument) {
    s32 approachCap;
    s32 fromLimit;
    s32 fromIndex;
    s32 toLimit;
    s32 toIndex;
    s32 stepY;
    s32 maxSpeed;
    s32 stepThenVerticalPosition = mCurrentFuncStep;
    if (stepThenVerticalPosition == FUNC_STEP_ENTER) {
        mCurrentFuncStep = stepThenVerticalPosition + 1;
        mLine.AddToList();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (stepThenVerticalPosition != FUNC_STEP_EXIT) {
        fromIndex = mLimitIndex & 1;
        stepThenVerticalPosition = mPos.y;
        maxSpeed = mMaxSpeed;
        toIndex = (fromIndex + 1) & 1;
        fromLimit = mLimitYs[fromIndex];
        toLimit = mLimitYs[toIndex];
        if (fromIndex != 0) {
            stepThenVerticalPosition = -stepThenVerticalPosition;
            fromLimit = -fromLimit;
            toLimit = -toLimit;
        }
        stepY = stepThenVerticalPosition - fromLimit;
        approachCap = ((toLimit - stepThenVerticalPosition) >> 4) + 0x200;
        stepY = (stepY >> 4) + 0x200;
        if (stepY >= approachCap) {
            stepY = approachCap;
        }
        if (stepY > maxSpeed) {
            stepY = maxSpeed;
        }
        stepThenVerticalPosition = stepThenVerticalPosition + stepY;
        if (stepThenVerticalPosition >= toLimit) {
            stepThenVerticalPosition = toLimit;
            mLimitIndex = toIndex;
        }
        if (fromIndex != 0) {
            stepThenVerticalPosition = -stepThenVerticalPosition;
        }
        mPos.y = stepThenVerticalPosition;
        if (mFlagGated != 0) {
            if ((gFlags & mFlagMask) == 0) {
                SetCurrentFunc(&VerticalQuadMover::AdvanceHiddenState, 0);
            }
        }
    }
    return TRUE;
}

const s16 gVerticalQuadMoverMaxSpeeds[2] = {0x1000, 0x800};

s32 VerticalQuadMover::TryInitOnCreate() {
    if (ThreePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    s32 lengthUnits = (mCreationParam & 7) + 1;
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
    mCenterOffset.x = halfLength;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    s32 edgeOffset = halfLength + 0x4000;
    mLine.SetupFromArgs(this, halfLength, 0, 0x8000, edgeOffset, -edgeOffset, 0, 0, NULL);
    mLine.AddToList();
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    u32 params = mCreationParam;
    s32 limitUnits = (params & 0xf00) >> 8;
    mBoundsOffset.mX = 0x40;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = 0x80;
    mEndBoundsSize.mY = (limitUnits << 5) + 0x10;
    mViewBoundsSize.mX = 0x80;
    mViewBoundsSize.mY = (limitUnits << 5) + 0x10;
    u32 startLimitIndex = (params & 0x10000) >> 16;
    mStartLimitIndex = startLimitIndex;
    mLimitIndex = startLimitIndex;
    if (startLimitIndex != 0) {
        mLimitYs[0] = -limitUnits << 16;
        mLimitYs[1] = 0;
    } else {
        mLimitYs[0] = 0;
        mLimitYs[1] = limitUnits << 16;
    }
    mLimitYs[0] = mLimitYs[0] + mPos.y;
    mLimitYs[1] = mLimitYs[1] + mPos.y;
    mMaxSpeed = gVerticalQuadMoverMaxSpeeds[(params & 0x1000000) >> 24];
    mCurrentFunc = 0;
    u32 flagGated = params & 0x10000000;
    mFlagGated = flagGated;
    if (flagGated != 0) {
        if ((gCreationFlagMask & gFlags) != 0) {
            SetScaleFull();
            SetCurrentFunc(&VerticalQuadMover::AdvanceMovingState, 0);
        } else {
            SetCurrentFunc(&VerticalQuadMover::AdvanceHiddenState, 0);
        }
    } else {
        SetScaleFull();
        SetCurrentFunc(&VerticalQuadMover::AdvanceMovingState, 0);
    }
    return 1;
}

BOOL VerticalQuadMover::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    AdvanceScale();
    mLine.RefreshPointsFromOwner();
    return TRUE;
}

s32 VerticalQuadMover::DrawObject() {
    if (IsScaleStateValueEqual(mScaleState, 0)) {
        return 1;
    }
    Vector drawPos(mPos);
    drawPos.x = drawPos.x - mDrawOffset.x;
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mThreePartQuad.DrawQuadsOfLength(&drawPos, &mDrawOffset, mLength, 0);
    return 1;
}

s32 VerticalQuadMover::Release() {
    mLine.RemoveFromList();
    return 1;
}
