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
#include "registers.h"
#include "background_pointer_getters.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_arctangent.h"

void HangingStrip::UpdateLengthScale() {
    s32 scale;
    s32 targetScale;
    s32 scaleVelocity = mLengthScaleVelocity;
    scale = mLengthScale + scaleVelocity;
    if (mIsCappedAtTarget != 0) {
        if (mState == 2) {
            mState = 0;
            mSideOffset = 0;
        }
        targetScale = mTargetLengthScale;
        if (scale > targetScale) {
            scaleVelocity = (s32) ((s64) (-scaleVelocity) * 0xc00 + 0x800 >> 12);
            scale = targetScale;
            if (mState == 1) {
                mState = 2;
                mSideOffset = 0x400;
            }
        }
        scaleVelocity += 0x20;
    } else {
        targetScale = scaleVelocity;
        targetScale += (s32) ((s64) (mTargetLengthScale - scale) * 12 + 0x800 >> 12);
        scaleVelocity = (s32) ((s64) targetScale * 0xf85 + 0x800 >> 12);
    }
    mLengthScaleVelocity = scaleVelocity;
    mLengthScale = scale;
    mPointSpacing = (s32) ((s64) scale * mSpacingFactor + 0x800 >> 12);
}

void HangingStrip::UpdateOffsetsAndVelocities() {
    s32 *velocityPtr = mVelocities;
    s32 *curvaturePtr = mCurvatures;
    s32 *velocityCursor = velocityPtr + 1;
    s32 *velocityEnd = velocityPtr + 31;
    s32 *offsetCursor = mOffsetsX;
    do {
        s32 y = offsetCursor[1];
        s32 x = offsetCursor[0];
        *velocityCursor = *velocityCursor + MUL_FIXED12_ROUNDED(y, -20) + MUL_FIXED12_ROUNDED(x - y, 0xcc);
        offsetCursor++;
        velocityCursor++;
    } while (velocityCursor < velocityEnd);
    s32 *qSecond;
    s32 *eSecond;
    s32 *pSecond;
    s32 *rSecond;
    *curvaturePtr = 0;
    qSecond = velocityPtr + 1;
    eSecond = velocityPtr + 30;
    pSecond = mOffsetsX;
    rSecond = curvaturePtr + 1;
    do {
        *qSecond += MUL_FIXED12_ROUNDED(pSecond[2] - pSecond[1], 0xcc);
        *rSecond = pSecond[0] / 2 + pSecond[2] / 2 - pSecond[1];
        pSecond++;
        qSecond++;
        rSecond++;
    } while (qSecond < eSecond);
    *rSecond = pSecond[0] - pSecond[1];
    if (mSideOffset != 0) {
        s32 tableAngle;
        s32 *sideCursor;
        s32 *sideEnd;
        s32 scaledSideOffset;
        scaledSideOffset = MUL_FIXED12_ROUNDED(mSideOffset, mPointSpacing);
        sideCursor = velocityPtr + 31;
        sideEnd = velocityPtr + 22;
        tableAngle = 0;
        while (sideCursor > sideEnd) {
            s32 tableValue = FX_CosIdx(tableAngle);
            sideCursor--;
            s32 velocity = *sideCursor;
            s32 velocityStep = MUL_FIXED12_ROUNDED(scaledSideOffset, tableValue);
            velocity += velocityStep;
            if (velocityStep < 0) {
                if (velocityStep > velocity) {
                    velocity = velocityStep;
                }
            } else if (velocityStep < velocity) {
                velocity = velocityStep;
            }
            *sideCursor = velocity;
            tableAngle += 0x71c;
        }
    }
    s32 clampLimit;
    s32 velocityFactor;
    s32 *clampEnd;
    s32 *clampVelocityCursor;
    s32 *clampOffsetCursor;
    s32 *curvatureCursor;
    s32 totalOffsetDelta;
    clampVelocityCursor = velocityPtr + 1;
    clampEnd = velocityPtr + 31;
    clampLimit = MUL_FIXED12_ROUNDED(mPointSpacing, 0xcc);
    velocityFactor = 0xe66;
    totalOffsetDelta = 0;
    clampOffsetCursor = mOffsetsX;
    curvatureCursor = curvaturePtr + 1;
    do {
        s32 nextVelocity = MUL_FIXED12_ROUNDED(*clampVelocityCursor, velocityFactor);
        if (nextVelocity < 0) {
            if (clampOffsetCursor[1] < 0) {
                if (nextVelocity < -clampLimit) {
                    nextVelocity = -clampLimit;
                }
            }
        } else if (clampOffsetCursor[1] > 0) {
            if (nextVelocity > clampLimit) {
                nextVelocity = clampLimit;
            }
        }
        clampLimit += MUL_FIXED12_ROUNDED(mPointSpacing, 0xcc);
        *clampVelocityCursor = nextVelocity;
        clampOffsetCursor[1] = clampOffsetCursor[1] + nextVelocity;
        clampOffsetCursor[1] = clampOffsetCursor[1] + MUL_FIXED12_ROUNDED(*curvatureCursor, 0x4cc);
        s32 offsetDelta = clampOffsetCursor[0] - clampOffsetCursor[1];
        if (offsetDelta < 0) {
            offsetDelta = -offsetDelta;
        }
        clampVelocityCursor++;
        velocityFactor += 12;
        totalOffsetDelta += offsetDelta;
        clampOffsetCursor++;
        curvatureCursor++;
    } while (clampVelocityCursor < clampEnd);
    u16 angleIndex = FX_Atan2Idx(totalOffsetDelta, mPointSpacing * 30);
    mSpacingFactor = FX_CosIdx(angleIndex);
}

void HangingStrip::UpdateStripPointPairs() {
    s32 stripY = -0x78000;
    s32 pointSpacing = mPointSpacing;
    PlaneVector *pointCursor = mStripPoints;
    s32 *offsetCursor = mOffsetsX;
    PlaneVector *pointEnd = pointCursor + 62;
    do {
        s32 offsetX = *(offsetCursor++);
        pointCursor[0].mX = offsetX + 0x1000;
        pointCursor[0].mY = stripY;
        pointCursor[1].mX = offsetX - 0x1000;
        pointCursor[1].mY = stripY;
        pointCursor += 2;
        stripY -= pointSpacing;
    } while (pointCursor < pointEnd);
}

void HangingStrip::FlushAndDrawStrip() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    s32 z = mTranslation.z;
    s32 y = mTranslation.y;
    s32 x = mTranslation.x;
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
    PlaneVector *stripPointCursor = mStripPoints;
    s32 firstY = stripPointCursor[0].mY + 0x80000;
    s32 firstX = stripPointCursor[0].mX;
    u16 firstYPacked = (u16) ((s16) (firstY >> 6));
    reg_G3_VTX_16 = (u16) ((s16) (firstX >> 6)) | (firstYPacked << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_VTX_XY = (u16) ((s16) (stripPointCursor[1].mX >> 6)) | (firstYPacked << 16);
    PlaneVector *pointEnd = stripPointCursor + 62;
    while (stripPointCursor < pointEnd) {
        s32 pointX = stripPointCursor[0].mX;
        s32 pointY = stripPointCursor[0].mY;
        reg_G3_VTX_XY = (u16) ((s16) (pointX >> 6)) | ((u16) ((s16) (pointY >> 6)) << 16);
        s32 nextPointX = stripPointCursor[1].mX;
        s32 nextPointY = stripPointCursor[1].mY;
        reg_G3_VTX_XY = (u16) ((s16) (nextPointX >> 6)) | ((u16) ((s16) (nextPointY >> 6)) << 16);
        stripPointCursor += 2;
    }
    reg_G3_END_VTXS = 0;
}

void HangingStrip::InitAtPosition(Vector *position, u8 isCappedAtTarget) {
    mIsCappedAtTarget = isCappedAtTarget;
    s32 y = position->y + 0x78000;
    s32 z = position->z;
    s32 x = position->x;
    mTranslation.x = x;
    mTranslation.y = y;
    mTranslation.z = z;
    MIi_CpuClear32(0, mOffsetsX, 0x7c);
    MIi_CpuClear32(0, mVelocities, 0x7c);
    MIi_CpuClear32(0, mCurvatures, 0x7c);
    mSideOffset = 0;
    mPointSpacing = 0x1000;
    mLengthScaleVelocity = 0;
    mLengthScale = 0x1000;
    mTargetLengthScale = 0x1000;
    mSpacingFactor = 0x1000;
    mUnk_488 = 0;
    mState = 1;
    UpdateStripPointPairs();
    mDrawFunc = &HangingStrip::FlushAndDrawStrip;
}

void HangingStrip::Update() {
    UpdateLengthScale();
    UpdateOffsetsAndVelocities();
    UpdateStripPointPairs();
}

void HangingStrip::GetPointPastEndAndAngle(s32 *outX, s32 *outY, u16 *outAngle, s32 distance) {
    PlaneVector *stripPoints = mStripPoints;
    u16 angle = FX_Atan2Idx(stripPoints[61].mX - stripPoints[51].mX, stripPoints[51].mY - stripPoints[61].mY);
    s32 pastEndX;
    s32 pastEndY;
    *outAngle = angle;
    s32 tableIndex = angle >> 4;
    s32 xFactor = FX_SinCosTable_[tableIndex * 2];
    s32 yFactor = FX_SinCosTable_[tableIndex * (u32) 2 + 1];
    pastEndX = (stripPoints[61].mX + stripPoints[60].mX >> 1) + ((s32) ((s64) distance * xFactor + 0x800 >> 12) << 3);
    *outX = pastEndX + mTranslation.x;
    s32 neg14 = -stripPoints[61].mY;
    pastEndY = -(neg14 + ((u32) (distance * (s64) yFactor + 0x800 >> 12) << 3));
    *outY = pastEndY + mTranslation.y;
}

void HangingStrip::Draw() {
    (this->*mDrawFunc)();
}

void HangingStrip::StartLengthShrink() {
    mLengthScaleVelocity = -0x100;
    mState = 1;
}
