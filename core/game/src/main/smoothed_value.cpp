#include "main/smoothed_value.h"
#include "main/file_slot.h"
#include "autoload_2/object_lists.h"
#include "main/sound_requests.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "types.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"

void ClearFlagsAndTimers(void) {
    s32 i;
    gFlags = 0;
    for (i = 0; i < 64; i++) {
        gFlagTimers[i] = 0;
        gFlagTimerBits[i] = 0;
    }
}

void ClearFlagRangesAndStoreCourseValue(s32 storeWholeHalfword) {
    ApplyPendingFlagTimers();
    u64 flags = gFlags;
    s32 i;
    for (i = 8; i <= 15; i++) {
        flags &= ~(1ULL << i);
        gFlagTimers[i] = 0;
        gFlagTimerBits[i] = 0;
    }

    gFlags = flags;
    for (i = 40; i <= 63; i++) {
        flags &= ~(1ULL << i);
        gFlagTimers[i] = 0;
        gFlagTimerBits[i] = 0;
    }

    gFlags = flags;
    s32 courseValue = gCourseTables[0].mRecord->mCourseFlags;
    if (storeWholeHalfword != 0) {
        *((u16 *) (&gFlags)) = courseValue;
    } else {
        *((u8 *) (&gFlags) + 1) = courseValue >> 8;
    }
}

void ApplyPendingFlagTimers(void) {
    s32 i;
    s32 appliedAny = 0;
    for (i = 0; i < 64; i++) {
        if (gFlagTimers[i] != 0) {
            gFlagTimers[i] = 0;
            if (gFlagTimerBits[i] & 1) {
                gFlags |= 1ULL << i;
            } else {
                gFlags &= ~(1ULL << i);
            }
            appliedAny = 1;
            gFlagTimerBits[i] = 0;
        }
    }
    if (appliedAny != 0) {
        if (gForcedSeqStartCount > 1) {
            gForcedSeqStartCount = 1;
        }
        RequestSoundEndIfLastRequest(18);
    }
}

void UpdateFlagTimers(void) {
    s32 i;
    u32 x = 17;
    Vector *y = NULL;
    u32 soundId = 16;
    Vector *z = NULL;
    for (i = 0; i < 64; i++) {
        if (gFlagTimers[i] != 0) {
            gFlagTimers[i]--;
            if (gFlagTimers[i] == 0) {
                if (gFlagTimerBits[i] & 1) {
                    RequestSoundEndIfLastRequest(18);
                    gFlags |= 1ULL << i;
                } else {
                    RequestSoundEndIfLastRequest(18);
                    gFlags &= ~(1ULL << i);
                }
            } else if (gFlagTimerBits[i] & 2) {
                s32 timerValue = gFlagTimers[i];
                if (timerValue == 64 || timerValue == 128 || timerValue == 192) {
                    StartSoundId(x, y);
                } else if ((timerValue & 63) == 0) {
                    StartSoundId(soundId, z);
                }
            }
        }
    }
}

void SmoothedValue::Reset(s32 pullFraction, s32 slowdownFraction, s32 startValue, s32 maxSpeed) {
    mPullFraction = pullFraction;
    mSlowdownFraction = slowdownFraction;
    mValue = startValue;
    mTarget = startValue;
    mTarget = startValue;
    mSpeedPerCall = 0;
    mMaxSpeed = maxSpeed;
    mSlowdownPerCall = 0;
    mRecomputesRemaining = 0;
    mRecomputePending = 0;
    mReached = 0;
}

s32 SmoothedValue::AdvanceSpringToTarget(s32 target, s32 forceRetarget) {
    if (forceRetarget != 0 || (mTarget != target && mSlowdownPerCall == 0)) {
        mTarget = target;
        mRecomputesRemaining = 16;
        mRecomputePending = 1;
        mReached = 0;
    }
    if (mRecomputePending != 0) {
        mRecomputePending = 0;
        mSpeedPerCall = (((s64) mPullFraction * (target - mValue) + 0x800) >> 12);
        if (mSpeedPerCall > mMaxSpeed) {
            mSpeedPerCall = mMaxSpeed;
        }
        s32 step = mSpeedPerCall;
        s32 stepSize = step < 0 ? -step : step;
        if (stepSize < mPullFraction || mRecomputesRemaining == 0) {
            mSpeedPerCall = 0;
            mSlowdownPerCall = 0;
            mValue = target;
            mRecomputesRemaining = 16;
            mReached = 1;
        } else {
            mSlowdownPerCall = (((s64) step * mSlowdownFraction + 0x800) >> 12);
            mRecomputesRemaining--;
        }
    }
    if (mSlowdownPerCall != 0) {
        mValue = mValue + mSpeedPerCall;
        s32 previousStep = mSpeedPerCall;
        mSpeedPerCall = previousStep - mSlowdownPerCall;
        if ((mSpeedPerCall ^ previousStep) & 0x80000000) {
            mRecomputePending = 1;
            mSlowdownPerCall = 0;
        }
    }
    return mValue;
}

s32 SmoothedValue::AdvanceFractionToTarget(s32 target, s32 fraction, s32 maxStep, s32 minStep) {
    if (mTarget != target) {
        mTarget = target;
        mReached = 0;
    }
    if (ApproachTargetValueByFraction(&mValue, target, fraction, maxStep, minStep) == 0) {
        mReached = 1;
    }
    return mValue;
}

u64 gFlags;
u8 gFlagTimerBits[64];
s32 gFlagTimers[64];
