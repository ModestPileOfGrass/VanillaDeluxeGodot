#include "ov010/course_camera.h"
#include "fixed12.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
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
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/hanging_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "angle.h"

class PointValueStaticInitStub {
public:
    PointValueStaticInitStub();
};

inline PointValueStaticInitStub::PointValueStaticInitStub() {}

static PointValueStaticInitStub sUnk02123414;

void ResetPointValues(void) {
    for (s32 i = 0; i < 32; i++) {
        gPointValues[i].mFlagTableIndex = POINT_VALUE_FLAG_TABLE_INDEX_UNUSED;
        gPointValues[i].mX = 0;
        gPointValues[i].mY = 0;
        gPointValues[i].mValue = 0;
    }
}

u16 GetPointValue(u32 positionX, u32 positionY) {
    u16 x = positionX >> 12;
    u16 y = positionY >> 12;
    u16 flagTableIndex = gFlagTableIndex;
    for (s32 i = 0; i < 32; i++) {
        if (flagTableIndex == gPointValues[i].mFlagTableIndex && x == gPointValues[i].mX && y == gPointValues[i].mY) {
            return gPointValues[i].mValue;
        }
    }
    return 0;
}

void SetPointValue(u32 positionX, u32 positionY, u16 value) {
    u16 x = positionX >> 12;
    u16 y = positionY >> 12;
    u16 flagTableIndex = gFlagTableIndex;
    s32 freeIndex = 32;
    for (s32 i = 0; i < 32; i++) {
        if (flagTableIndex == gPointValues[i].mFlagTableIndex && x == gPointValues[i].mX && y == gPointValues[i].mY) {
            gPointValues[i].mValue = value;
            return;
        }
        if (gPointValues[i].mFlagTableIndex == POINT_VALUE_FLAG_TABLE_INDEX_UNUSED) {
            freeIndex = i;
        }
    }
    if (freeIndex < 32) {
        gPointValues[freeIndex].mFlagTableIndex = flagTableIndex;
        gPointValues[freeIndex].mX = x;
        gPointValues[freeIndex].mY = y;
        gPointValues[freeIndex].mValue = value;
        return;
    }
}

s32 BulgeCurveStrip::UpdateExtentAmplitude() {
    s32 amplitude = mExtentAmplitude + mExtentAmplitudePerCall;
    if (amplitude < 0) {
        amplitude = 0;
    }
    mExtentAmplitude = amplitude;
    return amplitude;
}

void BulgeCurveStrip::RefreshExtent() {
    s32 amplitude = UpdateExtentAmplitude();
    s32 term = MUL_FIXED12_ROUNDED(amplitude, FX_SinIdx((u16) (mExtentAngle - 0x4000)));
    if (term > 0) {
        term = -term;
    }
    mExtent = term + mMaxExtent;
}

void BulgeCurveStrip::RefreshWaveEndAngle() {
    s32 sine = FX_SinIdx(mWaveAngle);
    mWaveEndAngle = (((u32) (sine * mWaveAmplitude) << 4) >> 16) - 0x4000;
}

void BulgeCurveStrip::UpdateRiseOffset() {
    s32 riseVelocity = mRiseVelocity - 0x400;
    if (riseVelocity < -0x2000) {
        riseVelocity = -0x2000;
    }
    mRiseVelocity = riseVelocity;
    s32 riseOffset = mRiseOffset + riseVelocity;
    if (riseOffset < 0) {
        riseOffset = 0;
    }
    mRiseOffset = riseOffset;
}

void BulgeCurveStrip::ReduceWaveAmplitude(s32 shift, s32 constantStep) {
    s16 amplitude = mWaveAmplitude;
    s16 step = 0;
    step -= amplitude;
    s16 negatedAmplitude = step;
    if (step < 0) {
        step = -step;
    }
    step >>= shift;
    step += constantStep;
    if (negatedAmplitude < 0) {
        step = -step;
    }
    amplitude += step;
    s16 negatedResult = 0;
    negatedResult -= amplitude;
    if ((s16) (negatedAmplitude ^ negatedResult) < 0) {
        amplitude = 0;
    }
    mWaveAmplitude = amplitude;
}

void BulgeCurveStrip::AdvanceWaveEndAngleOnly() {
    RefreshWaveEndAngle();
}

void BulgeCurveStrip::AdvanceFirstQuarter() {
    mExtentAngle = mExtentAngle + 0x180;
    RefreshExtent();
    if (mExtentAngle >= 0x4000) {
        mSideCount = mSideCount + 1;
        mWaveAngle = 0;
        if (mIsDecayedAfterFirstQuarter != 0) {
            mUpdateFunc = &BulgeCurveStrip::AdvanceDecayedCycle;
            mExtentAmplitudePerCall = -0x400;
        } else {
            mWaveAmplitude = 0x1000;
            mUpdateFunc = &BulgeCurveStrip::AdvanceWaveCycle;
        }
    } else {
        s16 amplitude = mWaveAmplitude;
        if (amplitude < 0) {
            amplitude = 0;
        }
        mWaveAmplitude = amplitude;
        RefreshWaveEndAngle();
    }
    mPrevExtentAngle = mExtentAngle;
}

void BulgeCurveStrip::AdvanceWaveCycle() {
    mExtentAngle = mExtentAngle + 0x180;
    RefreshExtent();
    if ((mPrevExtentAngle < 0x4000 && mExtentAngle >= 0x4000) ||
        (mPrevExtentAngle < 0xc000 && mExtentAngle >= 0xc000)) {
        mSideCount = mSideCount + 1;
        if (mIsWaveAnglePerCallRandom != 0) {
            mWaveAnglePerCall = (s32) AdvanceRandomAndSetCaller() >> 22;
        }
    }
    RefreshWaveEndAngle();
    mPrevExtentAngle = mExtentAngle;
}

void BulgeCurveStrip::AdvanceDecayedCycle() {
    mExtentAngle = mExtentAngle + 0x180;
    RefreshExtent();
    ReduceWaveAmplitude(7, 2);
    if ((mPrevExtentAngle < 0x4000 && mExtentAngle >= 0x4000) ||
        (mPrevExtentAngle < 0xc000 && mExtentAngle >= 0xc000)) {
        mSideCount = mSideCount + 1;
    }
    RefreshWaveEndAngle();
    mPrevExtentAngle = mExtentAngle;
}

void BulgeCurveStrip::AdvanceRetract() {
    s32 extent = mExtent;
    extent = extent - ((extent >> 3) + 0x200);
    if (extent < 0) {
        extent = 0;
    }
    mExtent = extent;
    s32 height = mPosition.y;
    s32 targetHeight = mTargetPosY;
    s32 nextHeight = height + (((targetHeight - height) >> 3) + 0x200);
    if (nextHeight > targetHeight) {
        nextHeight = targetHeight;
    }
    mPosition.y = nextHeight;
    ReduceWaveAmplitude(3, 2);
    RefreshWaveEndAngle();
    if (mExtent > 0) {
        return;
    }
    if (mWaveAmplitude != 0) {
        return;
    }
    if (mPosition.y >= mTargetPosY) {
        mFinished = 1;
    }
}

void BulgeCurveStrip::InitAtPosition(Vector *position, s32 startExtent, s32 maxExtent) {
    mPosition.x = position->x;
    if (startExtent == 0) {
        startExtent = 0x40000;
    }
    mPosition.y = position->y;
    mPosition.z = position->z;
    if (maxExtent == 0) {
        maxExtent = 0x80000;
    }
    mExtent = startExtent;
    mMaxExtent = maxExtent;
    mExtentAmplitude = maxExtent - startExtent;
    mExtentAmplitudePerCall = 0;
    mIsWaveAnglePerCallRandom = 0;
    mIsDecayedAfterFirstQuarter = 0;
    mRiseVelocity = 0;
    mRiseOffset = 0;
    mUpdateFunc = &BulgeCurveStrip::AdvanceWaveEndAngleOnly;
    mWaveAngle = 0;
    mWaveAnglePerCall = 0x100;
    mExtentAngle = 0;
    mPrevExtentAngle = 0;
    mWaveEndAngle = ANGLE_THREE_QUARTER_TURN;
    mWaveAmplitude = 0;
    mTargetPosY = mPosition.y + 0x10000;
    mFinished = 0;
    InitControlPoints(maxExtent - 0x1000, mExtent, mWaveEndAngle, 0);
}

void BulgeCurveStrip::Update() {
    mWaveAngle = mWaveAngle + mWaveAnglePerCall;
    (this->*mUpdateFunc)();
    mEndDistance = mExtent;
    mEndAngle = mWaveEndAngle;
    RefreshControlPoints();
    UpdateRiseOffset();
}

void BulgeCurveStrip::FlushAndDraw() {
    if (mFinished != 0) {
        return;
    }
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    DrawCurveStripAt(&mPosition);
}

void BulgeCurveStrip::GetEndOffset(PlaneVector *endOffset) {
    PlaneVector *ownEndOffset = &mEndOffset;
    endOffset->mX = ownEndOffset->mX;
    endOffset->mY = ownEndOffset->mY;
    endOffset->mY = endOffset->mY + mRiseOffset;
}

void BulgeCurveStrip::StartCycle(u8 isWaveAnglePerCallRandom, u8 isDecayedAfterFirstQuarter) {
    mUpdateFunc = &BulgeCurveStrip::AdvanceFirstQuarter;
    mIsWaveAnglePerCallRandom = isWaveAnglePerCallRandom;
    mIsDecayedAfterFirstQuarter = isDecayedAfterFirstQuarter;
}

void BulgeCurveStrip::StartDecayedCycle() {
    if (mRiseOffset != 0) {
        return;
    }
    mUpdateFunc = &BulgeCurveStrip::AdvanceDecayedCycle;
    mExtentAmplitudePerCall = -0x400;
    mExtentAmplitude = mMaxExtent - mExtent;
    mWaveAnglePerCall = 0x100;
    mExtentAngle = 0;
    mPrevExtentAngle = 0;
    mRiseVelocity = 0x2000;
}

void BulgeCurveStrip::StartRetract() {
    mUpdateFunc = &BulgeCurveStrip::AdvanceRetract;
}

PointValue gPointValues[32];
