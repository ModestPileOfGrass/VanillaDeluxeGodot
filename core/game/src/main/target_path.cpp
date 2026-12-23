#include "main/view_bounds_checks.h"
#include "fixed12.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/frame_counter.h"
#include "ov000/course_scene.h"
#include "main/file_slot.h"
#include "main/slot_input.h"
#include "autoload_2/vector_arithmetic.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"

TargetPath::TargetPath() {}

TargetPath::~TargetPath() {}

void TargetPath::StartPath(Vector *target, Vector *source, s32 peakOffset, s32 callLimit) {
    Vector difference = ComputeVectorDifference(*target, *source);
    s32 callLimitFixed;
    s32 speedPerCall;

    mCallCount = 0;
    mTargetPos.x = target->x;
    mTargetPos.y = target->y;
    mTargetPos.z = target->z;
    mPeakOffset = peakOffset;
    mLastOffset = 0;
    mCallLimit = callLimit;
    mOffsetScale = FX_Div(mPeakOffset << 3, (mCallLimit * mCallLimit) << 12) >> 1;
    callLimitFixed = mCallLimit << 12;
    speedPerCall = FX_Div(difference.y, callLimitFixed);
    if (speedPerCall < 0) {
        speedPerCall = -speedPerCall;
    }
    mSpeedPerCallY = speedPerCall;
    speedPerCall = FX_Div(difference.x, callLimitFixed);
    if (speedPerCall < 0) {
        speedPerCall = -speedPerCall;
    }
    mSpeedPerCallX = speedPerCall;
}

BOOL TargetPath::AdvancePath(Vector *pos) {
    s32 offset;
    if (mCallCount < mCallLimit) {
        mCallCount++;
        offset = MUL_FIXED12_ROUNDED(mCallCount * (mCallLimit - mCallCount) << 1 << 11, mOffsetScale);
        ApproachTargetValue2(&pos->x, mTargetPos.x, mSpeedPerCallX);
        pos->y -= mLastOffset;
        ApproachTargetValue2(&pos->y, mTargetPos.y, mSpeedPerCallY);
        pos->y += offset;
        mLastOffset = offset;
        return FALSE;
    }
    return TRUE;
}
