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
#include "autoload_2/vector_arithmetic.h"
#include "registers.h"
#include "fixed_vector_math_2.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"

void BulgeCurveStrip::RefreshControlPoints() {
    s32 i = mEndAngle >> 4;
    s32 endDistance = mEndDistance;
    s32 cosine;
    s64 sine = FX_SinCosTable_[(i * 2)];
    cosine = (s64) FX_SinCosTable_[i * 2 + 1];
    mEndOffset.mX = (s32) ((s64) ((s64) endDistance) * cosine + 0x800 >> 12);
    mEndOffset.mY = (endDistance * sine + 0x800 >> 12);
    s32 halfCurveLength = mCurveLength >> 1;
    s32 squaredDifference = (s32) ((s64) halfCurveLength * (s64) halfCurveLength + 0x800 >> 12) -
                            (s32) ((endDistance >> 1) * (s64) (endDistance >> 1) + 0x800 >> 12);
    if (squaredDifference < 0) {
        squaredDifference = 0;
    }
    s32 sideDistance = FX_Sqrt(squaredDifference);
    if (mSideCount & 1) {
        sideDistance = -sideDistance;
    }
    mControlPoints[1].mX = (s32) ((s64) sideDistance * sine + 0x800 >> 12);
    mControlPoints[1].mY = (s32) ((s64) sideDistance * -cosine + 0x800 >> 12);
    mControlPoints[1].mX = mControlPoints[1].mX + (mEndOffset.mX >> 1);
    mControlPoints[1].mY = mControlPoints[1].mY + (mEndOffset.mY >> 1);
    mControlPoints[0].mX = -mControlPoints[1].mX;
    mControlPoints[0].mY = -mControlPoints[1].mY;
    {
        PlaneVector difference = ComputePairDifference(&mEndOffset, &mControlPoints[1].mX);
        mControlPoints[2].mX = difference.mX;
        mControlPoints[2].mY = difference.mY;
    }
    mControlPoints[2].mX = mControlPoints[2].mX << 1;
    mControlPoints[2].mY = mControlPoints[2].mY << 1;
    mControlPoints[2].mX = mControlPoints[2].mX + mControlPoints[1].mX;
    mControlPoints[2].mY = mControlPoints[2].mY + mControlPoints[1].mY;
}

void BulgeCurveStrip::InitControlPoints(s32 curveLength, s32 endDistance, u16 endAngle, s32 sideCount) {
    mCurveLength = curveLength;
    mEndDistance = endDistance;
    mEndAngle = endAngle;
    mSideCount = sideCount;
    RefreshControlPoints();
}

void BulgeCurveStrip::DrawCurveStripAt(Vector *position) {
    PlaneVector *curveEnd =
        WriteCurveFromControlPoints(mControlPoints, &mControlPoints[3], &mControlPoints[3], 8, 0x200);
    s32 z = position->z;
    s32 y = position->y;
    s32 x = position->x;
    reg_G3_MTX_TRANS = x;
    reg_G3_MTX_TRANS = y;
    reg_G3_MTX_TRANS = z;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_BEGIN_VTXS = 3;
    PlaneVector *curvePoint = &mControlPoints[3];
    s32 firstX = curvePoint->mX;
    s32 firstOffsetX = firstX + 0x1000;
    s32 firstOffsetY = curvePoint->mY + 0x80000;
    u16 firstScaledY = (u16) ((s16) (firstOffsetY >> 6));
    reg_G3_VTX_16 = (u16) ((s16) (firstOffsetX >> 6)) | (firstScaledY << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_VTX_XY = (u16) ((s16) ((firstX - 0x1000) >> 6)) | (firstScaledY << 16);
    while (curvePoint < curveEnd) {
        s32 offsetX = curvePoint->mX + 0x1000;
        u16 scaledY = (u16) ((s16) (curvePoint->mY >> 6));
        reg_G3_VTX_XY = (u16) ((s16) (offsetX >> 6)) | (scaledY << 16);
        reg_G3_VTX_XY = (u16) ((s16) ((offsetX - 0x2000) >> 6)) | (scaledY << 16);
        curvePoint++;
    }
    reg_G3_END_VTXS = 0;
}

void TipCurveStrip::DrawCurveStrip() {
    PlaneVector *curveEnd =
        WriteCurveFromControlPoints(mControlPoints, &mControlPoints[4], &mControlPoints[4], 4, 0x400);
    reg_G3_BEGIN_VTXS = 3;
    PlaneVector *curvePoint = &mControlPoints[4];
    s32 firstOffsetX = curvePoint->mX + 0x1000;
    s32 y = curvePoint->mY + 0x80000;
    u16 firstScaledY = (u16) ((s16) (y >> 5));
    reg_G3_VTX_16 = (u16) ((s16) (firstOffsetX >> 5)) | (firstScaledY << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_VTX_XY = (u16) ((s16) ((firstOffsetX - 0x2000) >> 5)) | (firstScaledY << 16);
    do {
        s32 offsetX = curvePoint->mX + 0x1000;
        u16 scaledY = (u16) ((s16) (curvePoint->mY >> 5));
        reg_G3_VTX_XY = (u16) ((s16) (offsetX >> 5)) | (scaledY << 16);
        reg_G3_VTX_XY = (u16) ((s16) ((offsetX - 0x2000) >> 5)) | (scaledY << 16);
        curvePoint++;
    } while (curvePoint < curveEnd);
    reg_G3_END_VTXS = 0;
}

void TipCurveStrip::DrawTipQuad() {
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_VTX_16 = 0x40000080;
    reg_G3_VTX_16 = 0;
    reg_G3_VTX_XY = 0x4000ff80;
    u16 scaledY = (s16) (mOffset.y >> 5);
    u16 leftX = (s16) ((mOffset.x - 0x1000) >> 5);
    reg_G3_VTX_XY = leftX | (scaledY << 16);
    u16 rightX = (s16) ((mOffset.x + 0x1000) >> 5);
    reg_G3_VTX_XY = rightX | (scaledY << 16);
    reg_G3_END_VTXS = 0;
}

void TipCurveStrip::NopUpdate() {}

void TipCurveStrip::AdvanceLengthToTarget() {
    s32 velocity = mLengthVelocity + 0x400;
    s32 targetLength = mTargetLength;
    if (velocity > 0x4000) {
        velocity = 0x4000;
    }
    s32 newLength = mLength + velocity;
    if (newLength >= targetLength) {
        velocity = MUL_FIXED12_ROUNDED(velocity, -0xc00);
        newLength = targetLength;
    }
    mLength = newLength;
    mLengthVelocity = velocity;
    s32 i = (u16) (mDirectionAngle - 0x4000) >> 4;
    mOffset.x = MUL_FIXED12_ROUNDED(newLength, FX_SinCosTable_[i * 2 + 1]);
    mOffset.y = MUL_FIXED12_ROUNDED(newLength, FX_SinCosTable_[i * 2]);
}

void TipCurveStrip::AdvanceWaveDirection() {
    u16 phase = mWaveAngle + 0x400;
    s32 i = phase >> 4;
    mWaveAngle = phase;
    u32 angle = (u32) (FX_SinCosTable_[i * 2] << 13) >> 16;
    s32 j = (u16) (angle - 0x4000) >> 4;
    mDirectionAngle = angle;
    mLength = mTargetLength;
    s32 length = mLength;
    mOffset.x = MUL_FIXED12_ROUNDED(length, FX_SinCosTable_[j * 2 + 1]);
    mOffset.y = MUL_FIXED12_ROUNDED(length, FX_SinCosTable_[j * 2]);
}

void TipCurveStrip::AdvanceZigzag() {
    u16 limit = 0x4000;
    u16 angle = mZigzagAngle;
    u16 step = limit;
    step -= angle;
    step >>= 4;
    step += 0x40;
    u16 newAngle = angle + step;
    if (newAngle >= 0x4000) {
        mFinished = 1;
        mUpdateFunc = &TipCurveStrip::NopUpdate;
        newAngle = limit;
    }
    s32 i = (u16) (newAngle - 0x4000) >> 4;
    mZigzagAngle = newAngle;
    PlaneVector amplitudeVector(MUL_FIXED12_ROUNDED(mAmplitude, FX_SinCosTable_[i * 2 + 1]),
                                MUL_FIXED12_ROUNDED(mAmplitude, FX_SinCosTable_[i * 2]));
    mControlPoints[0].mX = -amplitudeVector.mX >> 1;
    mControlPoints[0].mY = -amplitudeVector.mY >> 1;
    PlaneVector *pointPtr = mControlPoints;
    PlaneVector *pointsEnd = &mControlPoints[3];
    do {
        pointPtr[1].mX = pointPtr[0].mX;
        pointPtr[1].mY = pointPtr[0].mY;
        pointPtr[1].mX += amplitudeVector.mX;
        pointPtr[1].mY += amplitudeVector.mY;
        amplitudeVector.mX = -amplitudeVector.mX;
        pointPtr++;
    } while (pointPtr < pointsEnd);
    s32 j = mDirectionAngle >> 4;
    s32 cosine = FX_SinCosTable_[j * 2 + 1];
    s32 sine = FX_SinCosTable_[j * 2];
    PlaneVector *rotatedPtr = mControlPoints;
    PlaneVector *rotatedEnd = &mControlPoints[4];
    do {
        PlaneVector rotated(MUL_FIXED12_ROUNDED(rotatedPtr->mX, cosine) - MUL_FIXED12_ROUNDED(rotatedPtr->mY, sine),
                            MUL_FIXED12_ROUNDED(rotatedPtr->mX, sine) + MUL_FIXED12_ROUNDED(rotatedPtr->mY, cosine));
        *rotatedPtr = rotated;
        rotatedPtr++;
    } while (rotatedPtr < rotatedEnd);
    mDrawFunc = &TipCurveStrip::DrawCurveStrip;
}

void TipCurveStrip::InitAtPosition(Vector *position) {
    mPosition.x = position->x;
    mPosition.y = position->y;
    mPosition.z = position->z;
    mOffset.x = 0;
    mOffset.y = 0;
    mOffset.z = 0;
    mUpdateFunc = &TipCurveStrip::NopUpdate;
    mDrawFunc = &TipCurveStrip::DrawTipQuad;
    mLengthVelocity = 0;
    mLength = 0;
    mTargetLength = 0;
    mDirectionAngle = 0;
    mWaveAngle = 0;
    mZigzagAngle = 0;
    mFinished = 0;
}

void TipCurveStrip::Update() {
    (this->*mUpdateFunc)();
}

void TipCurveStrip::FlushAndDraw() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    s32 z = mPosition.z;
    s32 y = mPosition.y;
    s32 x = mPosition.x;
    reg_G3_MTX_TRANS = x;
    reg_G3_MTX_TRANS = y;
    reg_G3_MTX_TRANS = z;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_TEXIMAGE_PARAM = 0;
    (this->*mDrawFunc)();
}

Vector TipCurveStrip::GetOffsetPosition() {
    return ComputeVectorSum(mOffset, mPosition);
}

void TipCurveStrip::StartZigzag() {
    mAmplitude = mLength >> 1;
    mUpdateFunc = &TipCurveStrip::AdvanceZigzag;
}
