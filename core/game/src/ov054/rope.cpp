#include "ov054/rope.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov010/hanging_strip.h"
#include "ov054/common.h"
#include "registers.h"
#include "inverse_sqrt.h"
#include "fixed_vector_math_3.h"

BOOL LoadRopeNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ROPE_NSBTX, 0);
    return TRUE;
}

BOOL Rope::TryLocateRopeTexture() {
    return mTexture.LocateTexture(FindSlotFileData(FILE_ENEMY_ROPE_NSBTX)) != 0;
}

s32 Rope::ComputeThickness(s32 denom, s32 numer) {
    s32 slope = FX_Div(numer, denom);
    s32 slopeSquared = MUL_FIXED12_ROUNDED(slope, slope);
    s32 root = ComputeInverseSqrt(slopeSquared + 0x1000);
    return MUL_FIXED12_ROUNDED(root, slopeSquared + 0x1000) << 2;
}

void Rope::UpdateThicknesses() {
    PlaneVector *segment = mCurvePoints;
    PlaneVector *lastSegment = mCurveEnd - 1;
    s32 *thickness = mThicknesses;
    s32 lastThickness;
    for (; segment < lastSegment; segment++, thickness++) {
        s32 horizontal = segment[1].mX - segment[0].mX;
        if (horizontal >= 0 && horizontal < 0x1000) {
            horizontal = 0x1000;
        } else if (horizontal < 0 && horizontal > -0x1000) {
            horizontal = -0x1000;
        }
        lastThickness = ComputeThickness(horizontal, segment[1].mY - segment[0].mY);
        *thickness = lastThickness;
    }
    *thickness = lastThickness;
}

void Rope::ClampThicknesses() {
    PlaneVector *point = mCurvePoints;
    PlaneVector *lastPoint = mCurveEnd - 1;
    PlaneVector *prevPoint = point;
    s32 *thickness = mThicknesses;
    s32 *prevThickness = thickness;
    s32 firstPointY = point[0].mY;
    s32 secondPointY = point[1].mY;
    if (secondPointY < firstPointY) {
        s32 secondEdgeY = secondPointY - thickness[1];
        if (secondEdgeY > firstPointY - thickness[0]) {
            thickness[0] = firstPointY - secondEdgeY;
        }
    }
    point++;
    thickness++;
    while (point < lastPoint) {
        s32 pointY = point[0].mY;
        s32 nextPointY = point[1].mY;
        if (nextPointY < pointY) {
            s32 nextEdgeY = nextPointY - thickness[1];
            if (nextEdgeY > pointY - thickness[0]) {
                thickness[0] = pointY - nextEdgeY;
            }
        } else {
            s32 prevPointY = prevPoint[0].mY;
            if (prevPointY < pointY) {
                s32 prevEdgeY = prevPointY - prevThickness[0];
                if (prevEdgeY > pointY - thickness[0]) {
                    thickness[0] = pointY - prevEdgeY;
                }
            }
        }
        point++;
        prevPoint++;
        thickness++;
        prevThickness++;
    }
    s32 lastPointY = point[0].mY;
    s32 beforeLastPointY = prevPoint[0].mY;
    if (beforeLastPointY < lastPointY) {
        s32 beforeLastEdgeY = beforeLastPointY - prevThickness[0];
        if (beforeLastEdgeY > lastPointY - thickness[0]) {
            thickness[0] = lastPointY - beforeLastEdgeY;
        }
    }
}

void Rope::UpdateCurve() {
    static PlaneVector inputPoints[5];
    s32 startDoubledDeltaY;
    s32 startDoubledDeltaX;
    s32 endDoubledDeltaY;
    s32 endDeltaX;
    s32 endSumY;
    switch (mCurveKind) {
        case 1:
            startDoubledDeltaX = mControlPoints[0].mX;
            startDoubledDeltaX -= mControlPoints[1].mX;
            startDoubledDeltaX <<= 1;
            inputPoints[0].mX = startDoubledDeltaX + mControlPoints[1].mX;
            startDoubledDeltaY = mControlPoints[0].mY;
            startDoubledDeltaY -= mControlPoints[1].mY;
            startDoubledDeltaY <<= 1;
            inputPoints[0].mY = startDoubledDeltaY + mControlPoints[1].mY;
            inputPoints[1].mX = mControlPoints[1].mX;
            inputPoints[1].mY = mControlPoints[1].mY;
            endDeltaX = mControlPoints[3].mX;
            endDeltaX -= mControlPoints[1].mX;
            inputPoints[2].mX = (endDeltaX << 1) + mControlPoints[1].mX;
            endDoubledDeltaY = mControlPoints[3].mY;
            endDoubledDeltaY -= mControlPoints[1].mY;
            endDoubledDeltaY <<= 1;
            inputPoints[2].mY = endDoubledDeltaY + mControlPoints[1].mY;
            mCurveEnd = WriteCurveFromControlPoints(&inputPoints[0], &inputPoints[3], &mCurvePoints[0], 4, 0x400);
            break;
        case ROPE_CURVE_KIND_MIDPOINT_ENDS: {
            inputPoints[0].mX = (mControlPoints[0].mX + mControlPoints[1].mX) >> 1;
            inputPoints[0].mY = (mControlPoints[0].mY + mControlPoints[1].mY) >> 1;
            inputPoints[1].mX = mControlPoints[1].mX;
            inputPoints[1].mY = mControlPoints[1].mY;
            inputPoints[2].mX = (mControlPoints[3].mX + mControlPoints[1].mX) >> 1;
            inputPoints[2].mY = (mControlPoints[3].mY + mControlPoints[1].mY) >> 1;
            mCurvePoints[0].mX = mControlPoints[0].mX;
            mCurvePoints[0].mY = mControlPoints[0].mY;
            mCurveEnd = WriteCurveFromControlPoints(&inputPoints[0], &inputPoints[3], &mCurvePoints[1], 4, 0x400);
            PlaneVector *finalPoint = mCurveEnd;
            mCurveEnd = finalPoint + 1;
            finalPoint->mX = mControlPoints[3].mX;
            finalPoint->mY = mControlPoints[3].mY;
            break;
        }
        default: {
            inputPoints[0].mX = (mControlPoints[0].mX + mControlPoints[1].mX) >> 1;
            inputPoints[0].mY = (mControlPoints[0].mY + mControlPoints[1].mY) >> 1;
            inputPoints[1].mX = mControlPoints[1].mX;
            inputPoints[1].mY = mControlPoints[1].mY;
            inputPoints[2].mX = (mControlPoints[2].mX + mControlPoints[1].mX) >> 1;
            inputPoints[2].mY = (mControlPoints[2].mY + mControlPoints[1].mY) >> 1;
            inputPoints[3].mX = mControlPoints[2].mX;
            inputPoints[3].mY = mControlPoints[2].mY;
            inputPoints[4].mX = (mControlPoints[3].mX + mControlPoints[2].mX) >> 1;
            endSumY = mControlPoints[3].mY;
            endSumY += mControlPoints[2].mY;
            inputPoints[4].mY = endSumY >> 1;
            mCurvePoints[0].mX = mControlPoints[0].mX;
            mCurvePoints[0].mY = mControlPoints[0].mY;
            mCurveEnd = WriteCurveFromControlPoints(&inputPoints[0], &inputPoints[5], &mCurvePoints[1], 4, 0x400);
            PlaneVector *finalPoint = mCurveEnd;
            mCurveEnd = finalPoint + 1;
            finalPoint->mX = mControlPoints[3].mX;
            finalPoint->mY = mControlPoints[3].mY;
            break;
        }
    }
    UpdateThicknesses();
    ClampThicknesses();
}

void Rope::InitTextureParams() {
    u32 imageParam;
    u32 paletteBase;
    mCurveKind = 0;
    mTexture.TryReadImageParam(&imageParam, 0);
    imageParam = imageParam & ~0xf0000;
    imageParam = imageParam | 0x10000;
    mTexImageParam = imageParam;
    mTexture.TryReadPaletteBase(&paletteBase, 0);
    mTexPlttBase = paletteBase;
}

void Rope::Draw(Vector *translation) {
    s32 translationZ;
    s32 translationY;
    s32 translationX;
    PlaneVector *point;
    s32 *thickness;
    u16 firstTexCoord;
    u16 texCoord;
    PlaneVector *curveEnd;
    if (mCurveKind == 0) {
        return;
    }
    UpdateCurve();
    point = mCurvePoints;
    curveEnd = mCurveEnd;
    translationZ = translation->z;
    translationY = translation->y;
    translationX = translation->x;
    reg_G3_MTX_TRANS = translationX;
    reg_G3_MTX_TRANS = translationY;
    reg_G3_MTX_TRANS = translationZ;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
    reg_G3_TEXIMAGE_PARAM = mTexImageParam;
    reg_G3_TEXPLTT_BASE = mTexPlttBase;
    reg_G3_BEGIN_VTXS = 3;
    thickness = mThicknesses;
    firstTexCoord = (s16) (point->mX >> 7);
    reg_G3_TEXCOORD = firstTexCoord;
    reg_G3_VTX_16 = (u16) (s16) (point->mX >> 6) | (u16) (s16) (point->mY >> 6) << 16;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = firstTexCoord | 0x800000;
    reg_G3_VTX_XY = (u16) (s16) (point->mX >> 6) | (u16) (s16) ((point->mY - *thickness) >> 6) << 16;
    point++;
    thickness++;
    while (point < curveEnd) {
        texCoord = (s16) (point->mX >> 7);
        reg_G3_TEXCOORD = texCoord;
        reg_G3_VTX_XY = (u16) (s16) (point->mX >> 6) | (u16) (s16) (point->mY >> 6) << 16;
        reg_G3_TEXCOORD = texCoord | 0x800000;
        reg_G3_VTX_XY = (u16) (s16) (point->mX >> 6) | (u16) (s16) ((point->mY - *thickness) >> 6) << 16;
        point++;
        thickness++;
    }
    reg_G3_END_VTXS = 0;
}
