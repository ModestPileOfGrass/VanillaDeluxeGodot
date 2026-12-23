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
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "func_step.h"

inline NinePartQuadObject::~NinePartQuadObject() {}

inline BoundedNinePartQuadObject::~BoundedNinePartQuadObject() {}

static inline void SetNopDrawFunc(VerticalMover *mover) {
    mover->mDrawFunc = &BoundedNinePartQuadObject::NopDraw;
}

static inline void SetFlushAndDrawFunc(VerticalMover *mover) {
    mover->mDrawFunc = &BoundedNinePartQuadObject::FlushAndDraw;
}

ProcessKindRecord gKindRecord165 = {{CreateVerticalMover, 0xa5, 0xcc}, LoadNinePartQuadFilesWrapper};

Process *CreateVerticalMover(void) {
    return new VerticalMover();
}

BOOL VerticalMover::SetCurrentFunc(VerticalMoverFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void VerticalMover::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL VerticalMover::AdvanceHiddenState(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        SetNopDrawFunc(this);
        mPos.y = mHomeY;
        mLimitIndex = mStartLimitIndex;
        mBounds.RemoveFromList();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            SetCurrentFunc(&VerticalMover::AdvanceMovingState, 0);
        }
    }
    return TRUE;
}

BOOL VerticalMover::AdvanceMovingState(s32 funcArgument) {
    s32 remainingVelocityLimit;
    s32 fromLimit;
    s32 direction;
    s32 toLimit;
    s32 otherDirection;
    s32 velocity;
    s32 maxSpeed;
    s32 funcStepOrPosY = mCurrentFuncStep;
    if (funcStepOrPosY == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStepOrPosY + 1;
        SetFlushAndDrawFunc(this);
        mBounds.AddToList();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (funcStepOrPosY == FUNC_STEP_EXIT) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else {
        direction = mLimitIndex & 1;
        funcStepOrPosY = mPos.y;
        maxSpeed = mMaxSpeed;
        otherDirection = (direction + 1) & 1;
        fromLimit = mLimitYs[direction];
        toLimit = mLimitYs[otherDirection];
        if (direction != 0) {
            funcStepOrPosY = -funcStepOrPosY;
            fromLimit = -fromLimit;
            toLimit = -toLimit;
        }
        velocity = funcStepOrPosY - fromLimit;
        remainingVelocityLimit = ((toLimit - funcStepOrPosY) >> 4) + 0x200;
        velocity = (velocity >> 4) + 0x200;
        if (velocity >= remainingVelocityLimit) {
            velocity = remainingVelocityLimit;
        }
        if (velocity > maxSpeed) {
            velocity = maxSpeed;
        }
        funcStepOrPosY = funcStepOrPosY + velocity;
        if (funcStepOrPosY >= toLimit) {
            velocity = 0;
            funcStepOrPosY = toLimit;
            mLimitIndex = otherDirection;
        }
        if (direction != 0) {
            velocity = -velocity;
            funcStepOrPosY = -funcStepOrPosY;
        }
        mVelocity.y = velocity;
        mPos.y = funcStepOrPosY;
        if (mFlagGated != 0) {
            if ((gFlags & mFlagMask) == 0) {
                SetCurrentFunc(&VerticalMover::AdvanceHiddenState, 0);
            }
        }
    }
    return TRUE;
}

const s16 gVerticalMoverMaxSpeeds[2] = {0x1000, 0x800};

s32 VerticalMover::TryInitOnCreate() {
    if (BoundedNinePartQuadObject::TryInitOnCreate() == 0) {
        return 0;
    }
    mHomeY = mPos.y;
    u32 initWord = mCreationParam;
    s32 distance = (initWord & 0xf00) >> 8;
    mBoundsOffset.mX = 0x40;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = 0x80;
    mEndBoundsSize.mY = (distance << 5) + 0x80;
    mViewBoundsSize.mX = 0x80;
    mViewBoundsSize.mY = (distance << 5) + 0x80;
    u32 startDirection = (initWord & 0x10000) >> 16;
    mStartLimitIndex = startDirection;
    mLimitIndex = startDirection;
    if (startDirection != 0) {
        mLimitYs[0] = -distance << 16;
        mLimitYs[1] = 0;
    } else {
        mLimitYs[0] = 0;
        mLimitYs[1] = distance << 16;
    }
    mLimitYs[0] = mLimitYs[0] + mPos.y;
    mLimitYs[1] = mLimitYs[1] + mPos.y;
    mMaxSpeed = gVerticalMoverMaxSpeeds[(initWord & 0x1000000) >> 24];
    mCurrentFunc = 0;
    u32 gatedFlag = initWord & 0x10000000;
    mFlagGated = gatedFlag;
    if (gatedFlag != 0) {
        SetCurrentFunc(&VerticalMover::AdvanceHiddenState, 0);
    } else {
        SetCurrentFunc(&VerticalMover::AdvanceMovingState, 0);
    }
    return 1;
}

BOOL VerticalMover::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    BoundedNinePartQuadObject::AdvanceNormalState();
    return TRUE;
}
