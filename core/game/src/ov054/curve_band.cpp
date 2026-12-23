#include "ov054/curve_band.h"
#include "fixed12.h"
#include "types.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "ov010/hanging_strip.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "ov054/common.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"
#include "fixed_arctangent.h"

const s32 gPartTextureOffsets[3] = {0, -65536, -65536};

void LoadWTutaNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_TUTA_NSBTX, 0);
}

BOOL ThreePartCurveBand::TryLocateWTutaTexture() {
    return mTexture.LocateTexture(FindSlotFileData(FILE_ENEMY_W_TUTA_NSBTX)) != 0;
}

void ThreePartCurveBand::InitPartTextureParams() {
    WriteTextureParams(&mTexture, &mFirstPartTextureParams, 0, 0, 0);
    WriteTextureParams(&mTexture, &mSecondPartTextureParams, 0x10000, 1, 1);
    WriteTextureParams(&mTexture, &mThirdPartTextureParams, 0, 2, 2);
}

void ThreePartCurveBand::Draw(Vector *pos, ThreePartBandPoint *point, ThreePartBandPoint *bandPointsEnd) {
    ThreePartBandPoint *nextPoint;
    s32 part;
    s32 partStartDistance;
    s32 partTextureOffset;
    s32 distanceInPart;
    u16 segmentAngle;
    s16 vertexX;
    s16 vertexY;
    if (point == bandPointsEnd) {
        return;
    }
    nextPoint = point + 1;
    if (nextPoint == bandPointsEnd) {
        return;
    }
    PlaneVector pointDifference;
    pointDifference = ComputePairDifference(&nextPoint->mPos, &point->mPos.mX);
    {
        Vector translation(*pos);
        translation.x += 0x800;
        SetTranslateScaleAndAttr(translation, &gDrawScale);
    }
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_TRANS = -0x8000;
    reg_G3_MTX_TRANS = -0x8000;
    reg_G3_MTX_TRANS = 0;
    reg_G3_MTX_MODE = 2;
    part = point->mPart;
    partStartDistance = point->mDistance;
    SetTexImageParamAndPlttBase(&mFirstPartTextureParams + part);
    partTextureOffset = gPartTextureOffsets[part];
    reg_G3_BEGIN_VTXS = 2;
    distanceInPart = point->mDistance - partStartDistance;
    segmentAngle = FX_Atan2Idx(pointDifference.mY, pointDifference.mX);
    unsigned long firstVertexTexCoordBits;
    unsigned long secondVertexTexCoordBits;
    {
        s32 firstTableIndex = (u16) (s16) ((s16) segmentAngle + 0x4000) >> 4;
        PlaneVector firstSideOffset;
        firstSideOffset.mX = FX_SinCosTable_[firstTableIndex * 2 + 1];
        firstSideOffset.mX <<= 4;
        firstSideOffset.mY = FX_SinCosTable_[firstTableIndex * 2];
        firstSideOffset.mY <<= 4;
        u16 firstDistanceTexCoord;
        {
            PlaneVector firstPointPlusOffset = point->mPos.ComputeSum(&firstSideOffset.mX);
            firstDistanceTexCoord = (s16) (distanceInPart >> 8);
            vertexX = firstPointPlusOffset.mX >> 6;
            vertexY = firstPointPlusOffset.mY >> 6;
            u32 firstPlusPacked = (u16) vertexX | ((u16) vertexY << 16);
            firstVertexTexCoordBits = (u16) (s16) (partTextureOffset >> 8) << 16;
            reg_G3_TEXCOORD = firstDistanceTexCoord | firstVertexTexCoordBits;
            reg_G3_VTX_16 = firstPlusPacked;
            reg_G3_VTX_16 = 0;
        }
        {
            PlaneVector firstPointMinusOffset = ComputePairDifference(&point->mPos, &firstSideOffset.mX);
            vertexX = firstPointMinusOffset.mX >> 6;
            vertexY = firstPointMinusOffset.mY >> 6;
            u32 firstMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
            secondVertexTexCoordBits = (u16) (s16) ((partTextureOffset + 0x40000) >> 8) << 16;
            reg_G3_TEXCOORD = firstDistanceTexCoord | secondVertexTexCoordBits;
            reg_G3_VTX_XY = firstMinusPacked;
        }
    }
    point = nextPoint + 1;
    nextPoint += 2;
    for (; nextPoint < bandPointsEnd; nextPoint++) {
        pointDifference = ComputePairDifference(&nextPoint->mPos, &point->mPos.mX);
        s32 interiorDistanceInPart = point->mDistance - partStartDistance;
        u16 nextSegmentAngle = FX_Atan2Idx(pointDifference.mY, pointDifference.mX);
        s32 interiorTableIndex =
            (u16) (s16) (segmentAngle + (s16) ((((s16) ((s16) nextSegmentAngle - segmentAngle)) >> 1) + 0x4000)) >> 4;
        PlaneVector interiorSideOffset;
        interiorSideOffset.mX = FX_SinCosTable_[interiorTableIndex * 2 + 1];
        interiorSideOffset.mX <<= 4;
        interiorSideOffset.mY = FX_SinCosTable_[interiorTableIndex * 2];
        interiorSideOffset.mY <<= 4;
        s16 interiorPlusVertexX;
        s16 interiorPlusVertexY;
        u32 interiorMinusPacked;
        u16 interiorDistanceTexCoord;
        {
            PlaneVector interiorPointPlusOffset = point->mPos.ComputeSum(&interiorSideOffset.mX);
            interiorDistanceTexCoord = (s16) (interiorDistanceInPart >> 8);
            interiorPlusVertexX = interiorPointPlusOffset.mX >> 6;
            interiorPlusVertexY = interiorPointPlusOffset.mY >> 6;
            reg_G3_TEXCOORD = firstVertexTexCoordBits | interiorDistanceTexCoord;
            reg_G3_VTX_XY = (u16) interiorPlusVertexX | ((u16) interiorPlusVertexY << 16);
        }
        {
            PlaneVector interiorPointMinusOffset = ComputePairDifference(&point->mPos, &interiorSideOffset.mX);
            vertexX = interiorPointMinusOffset.mX >> 6;
            vertexY = interiorPointMinusOffset.mY >> 6;
            reg_G3_TEXCOORD = secondVertexTexCoordBits | interiorDistanceTexCoord;
            interiorMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_VTX_XY = interiorMinusPacked;
        }
        s32 pointPart = point->mPart;
        if (pointPart != part) {
            part = pointPart;
            reg_G3_END_VTXS = 0;
            SetTexImageParamAndPlttBase(&mFirstPartTextureParams + part);
            s32 pointPartTextureOffset = gPartTextureOffsets[part];
            partStartDistance = point->mDistance;
            firstVertexTexCoordBits = (u16) (s16) (pointPartTextureOffset >> 8) << 16;
            secondVertexTexCoordBits = (u16) (s16) ((pointPartTextureOffset + 0x40000) >> 8) << 16;
            reg_G3_BEGIN_VTXS = 2;
            reg_G3_TEXCOORD = firstVertexTexCoordBits;
            reg_G3_VTX_XY = (u16) interiorPlusVertexX | ((u16) interiorPlusVertexY << 16);
            reg_G3_TEXCOORD = secondVertexTexCoordBits;
            reg_G3_VTX_XY = interiorMinusPacked;
        }
        point = nextPoint;
        segmentAngle = nextSegmentAngle;
    }
    {
        s32 lastDistanceInPart = point->mDistance - partStartDistance;
        s32 lastTableIndex = (u16) (s16) ((s16) segmentAngle + 0x4000) >> 4;
        PlaneVector lastSideOffset;
        lastSideOffset.mX = FX_SinCosTable_[lastTableIndex * 2 + 1];
        lastSideOffset.mX <<= 4;
        lastSideOffset.mY = FX_SinCosTable_[lastTableIndex * 2];
        lastSideOffset.mY <<= 4;
        u16 lastDistanceTexCoord;
        {
            PlaneVector lastPointPlusOffset = point->mPos.ComputeSum(&lastSideOffset.mX);
            lastDistanceTexCoord = (s16) (lastDistanceInPart >> 8);
            vertexX = lastPointPlusOffset.mX >> 6;
            vertexY = lastPointPlusOffset.mY >> 6;
            u32 lastPlusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_TEXCOORD = firstVertexTexCoordBits | lastDistanceTexCoord;
            reg_G3_VTX_XY = lastPlusPacked;
        }
        {
            PlaneVector lastPointMinusOffset = ComputePairDifference(&point->mPos, &lastSideOffset.mX);
            vertexX = lastPointMinusOffset.mX >> 6;
            vertexY = lastPointMinusOffset.mY >> 6;
            u32 lastMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_TEXCOORD = secondVertexTexCoordBits | lastDistanceTexCoord;
            reg_G3_VTX_XY = lastMinusPacked;
        }
    }
    reg_G3_END_VTXS = 0;
}

void ThreePartCurveBand::RefreshExtendedLengths(s32 count) {
    s32 *leading = &mLeadingExtendedLength;
    s32 *write = leading + 1;
    mLeadingExtendedLength = 0;
    s32 *source = mSegmentLengths;
    s32 *copyEnd = write + count - 1;
    do {
        *write++ = *source++;
    } while (write < copyEnd);
    write[-1] = write[-1] << 1;
}

PlaneVector *ThreePartCurveBand::RefreshExtendedPoints(s32 count) {
    PlaneVector *extended = mExtendedPoints;
    PlaneVector *control = mControlPoints;
    PlaneVector *write = extended + 1;
    extended->mX = control->mX;
    PlaneVector *copyEnd = write + count - 1;
    extended->mY = control->mY;
    do {
        *write++ = *control++;
    } while (write < copyEnd);
    PlaneVector lastDifference = ComputePairDifference(control, &control[-1].mX);
    lastDifference.mX = lastDifference.mX << 1;
    lastDifference.mY = lastDifference.mY << 1;
    PlaneVector mirrored = lastDifference.ComputeSum(&control[-1].mX);
    write->mX = mirrored.mX;
    write->mY = mirrored.mY;
    return write + 1;
}

void ThreePartCurveBand::ResetPointsAndParams() {
    MIi_CpuClear32(0, mControlPoints, 0x30);
    MIi_CpuClear32(0, mSegmentLengths, 12);
    InitPartTextureParams();
}

void ThreePartCurveBand::FlushAndDraw(Vector *pos, s32 totalLength, s32 pointCount) {
    RefreshExtendedLengths(pointCount);
    PlaneVector *pointsEnd = RefreshExtendedPoints(pointCount);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    BuildPointsAndDraw(pos, mExtendedPoints, pointsEnd, &mLeadingExtendedLength, mBandPoints, totalLength);
}

void ExtendedCurveBand::RefreshExtendedLengths(s32 count) {
    s32 *leading = &mLeadingExtendedLength;
    s32 *write = leading + 1;
    mLeadingExtendedLength = 0;
    s32 *source = mSegmentLengths;
    s32 *copyEnd = write + count - 1;
    do {
        *write++ = *source++;
    } while (write < copyEnd);
    write[-1] = write[-1] << 1;
}

PlaneVector *ExtendedCurveBand::RefreshExtendedPoints(s32 count) {
    PlaneVector *extended = mExtendedPoints;
    PlaneVector *control = mControlPoints;
    PlaneVector *write = extended + 1;
    extended->mX = control->mX;
    PlaneVector *copyEnd = write + count - 1;
    extended->mY = control->mY;
    do {
        *write++ = *control++;
    } while (write < copyEnd);
    PlaneVector lastDifference = ComputePairDifference(control, &control[-1].mX);
    lastDifference.mX = lastDifference.mX << 1;
    lastDifference.mY = lastDifference.mY << 1;
    PlaneVector mirrored = lastDifference.ComputeSum(&control[-1].mX);
    write->mX = mirrored.mX;
    write->mY = mirrored.mY;
    return write + 1;
}

void ExtendedCurveBand::ResetPointsAndParams(u8 halfWidth, s32 textureHeight) {
    MIi_CpuClear32(0, mControlPoints, 0x30);
    MIi_CpuClear32(0, mSegmentLengths, 12);
    InitDrawParams(halfWidth, textureHeight, 0x10000, 2);
}

void ExtendedCurveBand::FlushAndDraw(Vector *pos, s32 pointCount) {
    RefreshExtendedLengths(pointCount);
    PlaneVector *pointsEnd = RefreshExtendedPoints(pointCount);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    BuildPointsAndDraw(pos, mExtendedPoints, pointsEnd, &mLeadingExtendedLength, mBandPoints, 0);
}

s32 ThreePartCurveBand::GetRoundedOffsetOr(PlaneVector *start, PlaneVector *end) {
    PlaneVector difference = ComputePairDifference(end, &start->mX);
    difference.mX += 0x80;
    difference.mX >>= 8;
    difference.mY += 0x80;
    difference.mY >>= 8;
    return difference.mX | difference.mY;
}

ThreePartBandPoint *ThreePartCurveBand::AddPointIfApart(ThreePartBandPoint *next, PlaneVector *pos,
                                                        ThreePartBandPoint **lastAdded, s32 distance) {
    if (*lastAdded == NULL) {
        next->mPos.mX = pos->mX;
        next->mPos.mY = pos->mY;
        *lastAdded = next;
        next->mDistance = distance;
        next++;
    } else if (GetRoundedOffsetOr(pos, &(*lastAdded)->mPos) != 0) {
        next->mPos.mX = pos->mX;
        next->mPos.mY = pos->mY;
        *lastAdded = next;
        next->mDistance = distance;
        next++;
    }
    return next;
}

ThreePartBandPoint *ThreePartCurveBand::RefreshBandPoints(PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                                                          ThreePartBandPoint *bandPoints) {
    s32 windowStartDistance;
    s32 startDistance;
    PlaneVector *curveEnd;
    s32 *distanceCursor;
    s32 totalDistance;
    s32 windowLength;
    PlaneVector *curveCursor;
    PlaneVector *nextCurvePoint;
    startDistance = windowStartDistance = 0;
    startDistance *= 2;
    windowStartDistance -= lengths[0];
    ThreePartBandPoint *lastAdded = NULL;
    do {
        curveEnd = WriteCurveFromControlPoints(points, points + 3, mCurvePoints, 8, 0x200);
        windowLength = lengths[0] + lengths[1];
        totalDistance = 0;
        curveCursor = mCurvePoints;
        distanceCursor = mCurveDistances;
        for (nextCurvePoint = curveCursor + 1; nextCurvePoint < curveEnd; curveCursor++, nextCurvePoint++) {
            totalDistance += curveCursor->ComputeDistanceTo(&nextCurvePoint->mX);
            *distanceCursor++ = totalDistance;
        }
        curveCursor = mCurvePoints;
        if (totalDistance < 0x100) {
            do {
                bandPoints = AddPointIfApart(bandPoints, curveCursor, &lastAdded, startDistance);
                curveCursor++;
            } while (curveCursor < curveEnd - 1);
        } else {
            distanceCursor = mCurveDistances;
            bandPoints = AddPointIfApart(bandPoints, curveCursor, &lastAdded, startDistance);
            curveCursor++;
            do {
                s64 ratio = FX_InvFx64c(*distanceCursor, totalDistance);
                s32 pointDistance = ((ratio * windowLength + 0x80000000LL) >> 32);
                pointDistance += startDistance;
                bandPoints = AddPointIfApart(bandPoints, curveCursor, &lastAdded, pointDistance);
                curveCursor++;
                distanceCursor++;
            } while (curveCursor < curveEnd - 1);
        }
        points++;
        windowStartDistance += lengths[0] * 2;
        startDistance = windowStartDistance + lengths[1];
        lengths++;
    } while (points < pointsEnd - 2);
    bandPoints = AddPointIfApart(bandPoints, curveCursor, &lastAdded, startDistance);
    return bandPoints;
}

void ThreePartCurveBand::InsertGapAt(ThreePartBandPoint *first, ThreePartBandPoint *end) {
    ThreePartBandPoint *dest = end + 1;
    if (end <= first) {
        return;
    }
    do {
        end--;
        dest--;
        dest->mPos.mX = end->mPos.mX;
        dest->mPos.mY = end->mPos.mY;
        dest->mDistance = end->mDistance;
        dest->mPart = end->mPart;
    } while (end > first);
}

ThreePartBandPoint *ThreePartCurveBand::AssignParts(ThreePartBandPoint *point, ThreePartBandPoint *bandEnd,
                                                    s32 totalLength) {
    if (point->mDistance < 0x20000) {
        ThreePartBandPoint *firstLoopLastPoint = bandEnd - 1;
        do {
            point->mPart = THREE_PART_BAND_PART_FIRST;
            s32 nextDistanceFirst = point[1].mDistance;
            if (nextDistanceFirst == 0x20000) {
                point++;
                break;
            }
            if (nextDistanceFirst > 0x20000) {
                PlaneVector firstSplitPos;
                firstSplitPos.mX = point[1].mPos.mX;
                firstSplitPos.mY = point[1].mPos.mY;
                firstSplitPos.mX = firstSplitPos.mX - point->mPos.mX;
                firstSplitPos.mY = firstSplitPos.mY - point->mPos.mY;
                firstSplitPos.mX = MUL_FIXED12_ROUNDED(firstSplitPos.mX, 0x20000 - point->mDistance);
                firstSplitPos.mX = FX_Div(firstSplitPos.mX, nextDistanceFirst - point->mDistance);
                firstSplitPos.mY = MUL_FIXED12_ROUNDED(firstSplitPos.mY, 0x20000 - point->mDistance);
                firstSplitPos.mY = FX_Div(firstSplitPos.mY, nextDistanceFirst - point->mDistance);
                firstSplitPos.mX = firstSplitPos.mX + point->mPos.mX;
                firstSplitPos.mY = firstSplitPos.mY + point->mPos.mY;
                if (GetRoundedOffsetOr(&firstSplitPos, &point[1].mPos) == 0) {
                    point++;
                } else if (GetRoundedOffsetOr(&firstSplitPos, &point->mPos) != 0) {
                    point++;
                    InsertGapAt(point, bandEnd);
                    bandEnd++;
                    point->mPos.mX = firstSplitPos.mX;
                    point->mPos.mY = firstSplitPos.mY;
                }
                point->mDistance = 0x20000;
                break;
            }
            point++;
            if (point == firstLoopLastPoint) {
                point->mPart = THREE_PART_BAND_PART_FIRST;
                return bandEnd;
            }
        } while (1);
    }
    s32 doubledTotalLength = totalLength * 2;
    if (point->mDistance < doubledTotalLength - 0x20000) {
        ThreePartBandPoint *secondLoopLastPoint = bandEnd - 1;
        do {
            point->mPart = THREE_PART_BAND_PART_SECOND;
            s32 nextDistanceSecond = point[1].mDistance;
            if (nextDistanceSecond == doubledTotalLength - 0x20000) {
                point++;
                break;
            }
            if (nextDistanceSecond > doubledTotalLength - 0x20000) {
                PlaneVector secondSplitPos;
                secondSplitPos.mX = point[1].mPos.mX;
                secondSplitPos.mY = point[1].mPos.mY;
                secondSplitPos.mX = secondSplitPos.mX - point->mPos.mX;
                secondSplitPos.mY = secondSplitPos.mY - point->mPos.mY;
                secondSplitPos.mX =
                    MUL_FIXED12_ROUNDED(secondSplitPos.mX, doubledTotalLength - 0x20000 - point->mDistance);
                secondSplitPos.mX = FX_Div(secondSplitPos.mX, nextDistanceSecond - point->mDistance);
                secondSplitPos.mY =
                    MUL_FIXED12_ROUNDED(secondSplitPos.mY, doubledTotalLength - 0x20000 - point->mDistance);
                secondSplitPos.mY = FX_Div(secondSplitPos.mY, nextDistanceSecond - point->mDistance);
                secondSplitPos.mX = secondSplitPos.mX + point->mPos.mX;
                secondSplitPos.mY = secondSplitPos.mY + point->mPos.mY;
                if (GetRoundedOffsetOr(&secondSplitPos, &point[1].mPos) == 0) {
                    point++;
                } else if (GetRoundedOffsetOr(&secondSplitPos, &point->mPos) != 0) {
                    point++;
                    InsertGapAt(point, bandEnd);
                    bandEnd++;
                    point->mPos.mX = secondSplitPos.mX;
                    point->mPos.mY = secondSplitPos.mY;
                }
                point->mDistance = doubledTotalLength - 0x20000;
                break;
            }
            point++;
            if (point == secondLoopLastPoint) {
                point->mPart = THREE_PART_BAND_PART_SECOND;
                return bandEnd;
            }
        } while (1);
    }
    do {
        point->mPart = THREE_PART_BAND_PART_THIRD;
        point++;
    } while (point < bandEnd);
    return bandEnd;
}

void ThreePartCurveBand::BuildPointsAndDraw(Vector *pos, PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                                            ThreePartBandPoint *bandPoints, s32 totalLength) {
    ThreePartBandPoint *bandEnd = RefreshBandPoints(points, pointsEnd, lengths, bandPoints);
    ThreePartBandPoint *partedEnd = AssignParts(bandPoints, bandEnd, totalLength);
    Draw(pos, bandPoints, partedEnd);
}

BandPoint *CurveBand::RefreshBandPoints(PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                                        BandPoint *bandPoints, s32 startDistance) {
    PlaneVector *curveEnd;
    s32 windowStartDistance;
    s32 windowLength;
    s32 totalDistance;
    s32 *distanceCursor;
    PlaneVector *curveCursor;
    PlaneVector *nextCurvePoint;
    windowStartDistance = startDistance - (lengths[0] >> 1);
    do {
        curveEnd = WriteCurveFromControlPoints(points, points + 3, mCurvePoints, 8, 0x200);
        windowLength = (lengths[0] >> 1) + (lengths[1] >> 1);
        totalDistance = 0;
        curveCursor = mCurvePoints;
        distanceCursor = mCurveDistances;
        for (nextCurvePoint = curveCursor + 1; nextCurvePoint < curveEnd; curveCursor++, nextCurvePoint++) {
            totalDistance += curveCursor->ComputeDistanceTo(&nextCurvePoint->mX);
            *distanceCursor++ = totalDistance;
        }
        curveCursor = mCurvePoints;
        if (totalDistance < 0x100) {
            do {
                bandPoints->mPos.mX = curveCursor->mX;
                bandPoints->mPos.mY = curveCursor->mY;
                bandPoints->mDistance = startDistance;
                curveCursor++;
                bandPoints++;
            } while (curveCursor < curveEnd - 1);
        } else {
            distanceCursor = mCurveDistances;
            bandPoints->mPos.mX = curveCursor->mX;
            bandPoints->mPos.mY = curveCursor->mY;
            bandPoints->mDistance = startDistance;
            curveCursor++;
            bandPoints++;
            do {
                bandPoints->mPos.mX = curveCursor->mX;
                bandPoints->mPos.mY = curveCursor->mY;
                s64 ratio = FX_InvFx64c(*distanceCursor, totalDistance);
                s32 pointDistance = ((ratio * windowLength + 0x80000000LL) >> 32);
                pointDistance += startDistance;
                bandPoints->mDistance = pointDistance;
                curveCursor++;
                distanceCursor++;
                bandPoints++;
            } while (curveCursor < curveEnd - 1);
        }
        windowStartDistance += lengths[0];
        points++;
        startDistance = windowStartDistance + (lengths[1] >> 1);
        lengths++;
    } while (points < pointsEnd - 2);
    bandPoints->mPos.mX = curveCursor->mX;
    bandPoints->mPos.mY = curveCursor->mY;
    bandPoints->mDistance = startDistance;
    return bandPoints + 1;
}

void CurveBand::BuildPointsAndDraw(Vector *pos, PlaneVector *points, PlaneVector *pointsEnd, s32 *lengths,
                                   BandPoint *bandPoints, s32 startDistance) {
    BandPoint *bandEnd = RefreshBandPoints(points, pointsEnd, lengths, bandPoints, startDistance);
    Draw(pos, bandPoints, bandEnd);
}

BOOL LoadTextureById(u32 fileId) {
    AcquireHeapFileInActiveSlots(fileId, 0);
    return TRUE;
}

BOOL CurveBand::TryLocateTextureById(u32 fileId) {
    return mTexture.LocateTexture(FindSlotFileData(fileId)) != 0;
}

s32 CurveBand::ComputeOffsetAndRoundedOr(PlaneVector *start, PlaneVector *end, PlaneVector *offsetOut) {
    PlaneVector difference = ComputePairDifference(end, &start->mX);
    offsetOut->mX = difference.mX;
    offsetOut->mY = difference.mY;
    difference.mX += 0x80;
    difference.mX >>= 8;
    difference.mY += 0x80;
    difference.mY >>= 8;
    return difference.mX | difference.mY;
}

void CurveBand::InitDrawParams(u8 halfWidth, s32 textureHeight, u32 textureFlags, s32 primitiveType) {
    mTextureHeight = textureHeight;
    mHalfWidth = halfWidth;
    mPrimitiveType = primitiveType;
    WriteTextureParams(&mTexture, &mTextureParams, textureFlags | 0x40000000, 0, 0);
}

void CurveBand::Draw(Vector *pos, BandPoint *point, BandPoint *bandPointsEnd) {
    PlaneVector pointOffset;
    s16 vertexY;
    s16 vertexX;
    BandPoint *nextPoint;
    for (nextPoint = point + 1; nextPoint < bandPointsEnd; nextPoint++) {
        if (ComputeOffsetAndRoundedOr(&point->mPos, &nextPoint->mPos, &pointOffset) != 0) {
            break;
        }
    }
    if (nextPoint == bandPointsEnd) {
        return;
    }
    {
        Vector translation(*pos);
        translation.x += 0x800;
        SetTranslateScaleAndAttr(translation, &gDrawScale);
    }
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_TRANS = -0x8000;
    reg_G3_MTX_TRANS = -0x8000;
    reg_G3_MTX_TRANS = 0;
    reg_G3_MTX_MODE = 2;
    SetTexImageParamAndPlttBase(&mTextureParams);
    s32 halfWidth = mHalfWidth;
    s32 textureHeight = mTextureHeight;
    reg_G3_BEGIN_VTXS = mPrimitiveType;
    u16 segmentAngle = FX_Atan2Idx(pointOffset.mY, pointOffset.mX);
    u32 heightTexCoordBits;
    {
        s32 firstTableIndex = (u16) (s16) ((s16) segmentAngle + 0x4000) >> 4;
        PlaneVector firstSideOffset(FX_SinCosTable_[firstTableIndex * 2 + 1], FX_SinCosTable_[firstTableIndex * 2]);
        firstSideOffset.mX *= halfWidth;
        firstSideOffset.mY *= halfWidth;
        {
            PlaneVector firstPointPlusOffset = point->mPos.ComputeSum(&firstSideOffset.mX);
            vertexY = firstPointPlusOffset.mY >> 6;
            vertexX = firstPointPlusOffset.mX >> 6;
            u32 firstPlusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_TEXCOORD = (u16) (s16) (point->mDistance >> 8);
            reg_G3_VTX_16 = firstPlusPacked;
            reg_G3_VTX_16 = 0;
        }
        {
            PlaneVector firstPointMinusOffset = ComputePairDifference(&point->mPos, &firstSideOffset.mX);
            u16 heightTexCoord = (s16) (textureHeight >> 8);
            vertexY = firstPointMinusOffset.mY >> 6;
            vertexX = firstPointMinusOffset.mX >> 6;
            u32 firstMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
            heightTexCoordBits = heightTexCoord << 16;
            reg_G3_TEXCOORD = (u16) (s16) (point->mDistance >> 8) | (heightTexCoord << 16);
            reg_G3_VTX_XY = firstMinusPacked;
        }
    }
    point = nextPoint;
    for (nextPoint++; nextPoint < bandPointsEnd; nextPoint++) {
        if (ComputeOffsetAndRoundedOr(&point->mPos, &nextPoint->mPos, &pointOffset) != 0) {
            u16 nextSegmentAngle = FX_Atan2Idx(pointOffset.mY, pointOffset.mX);
            s32 interiorTableIndex =
                (u16) (s16) (segmentAngle + (s16) ((((s16) ((s16) nextSegmentAngle - segmentAngle)) >> 1) + 0x4000)) >>
                4;
            PlaneVector interiorSideOffset(FX_SinCosTable_[interiorTableIndex * 2 + 1],
                                           FX_SinCosTable_[interiorTableIndex * 2]);
            interiorSideOffset.mX *= halfWidth;
            interiorSideOffset.mY *= halfWidth;
            {
                PlaneVector interiorPointPlusOffset = point->mPos.ComputeSum(&interiorSideOffset.mX);
                vertexY = interiorPointPlusOffset.mY >> 6;
                vertexX = interiorPointPlusOffset.mX >> 6;
                u32 interiorPlusPacked = (u16) vertexX | ((u16) vertexY << 16);
                reg_G3_TEXCOORD = (u16) (s16) (point->mDistance >> 8);
                reg_G3_VTX_XY = interiorPlusPacked;
            }
            {
                PlaneVector interiorPointMinusOffset = ComputePairDifference(&point->mPos, &interiorSideOffset.mX);
                vertexY = interiorPointMinusOffset.mY >> 6;
                vertexX = interiorPointMinusOffset.mX >> 6;
                u32 interiorMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
                segmentAngle = nextSegmentAngle;
                reg_G3_TEXCOORD = heightTexCoordBits | (u16) (s16) (point->mDistance >> 8);
                point = nextPoint;
                reg_G3_VTX_XY = interiorMinusPacked;
            }
        }
    }
    {
        s32 lastTableIndex = (u16) (s16) ((s16) segmentAngle + 0x4000) >> 4;
        PlaneVector lastSideOffset(FX_SinCosTable_[lastTableIndex * 2 + 1], FX_SinCosTable_[lastTableIndex * 2]);
        lastSideOffset.mX *= halfWidth;
        lastSideOffset.mY *= halfWidth;
        {
            PlaneVector lastPointPlusOffset = point->mPos.ComputeSum(&lastSideOffset.mX);
            vertexY = lastPointPlusOffset.mY >> 6;
            vertexX = lastPointPlusOffset.mX >> 6;
            u32 lastPlusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_TEXCOORD = (u16) (s16) (point->mDistance >> 8);
            reg_G3_VTX_XY = lastPlusPacked;
        }
        {
            PlaneVector lastPointMinusOffset = ComputePairDifference(&point->mPos, &lastSideOffset.mX);
            vertexY = lastPointMinusOffset.mY >> 6;
            vertexX = lastPointMinusOffset.mX >> 6;
            u32 lastMinusPacked = (u16) vertexX | ((u16) vertexY << 16);
            reg_G3_TEXCOORD = heightTexCoordBits | (u16) (s16) (point->mDistance >> 8);
            reg_G3_VTX_XY = lastMinusPacked;
        }
    }
    reg_G3_END_VTXS = 0;
}
