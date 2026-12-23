#include "ov010/curve_weight.h"
#include "ov010/quad_grid.h"

s32 ComputeAngleFromSineRatio(s32 numerator, s32 denominator) {
    s32 signSource = numerator ^ denominator;
    s32 low;
    s32 scaledNumerator;
    s32 high;
    s32 stepsLeft;
    s32 boundsSum;
    s16 sine;
    if (numerator < 0) {
        numerator = -numerator;
    }
    if (denominator < 0) {
        denominator = -denominator;
    }
    if (denominator <= numerator) {
        low = 0x4000;
    } else {
        scaledNumerator = numerator << 12;
        high = 0x4000;
        stepsLeft = 12;
        low = 0;
        do {
            boundsSum = high + low;
            sine = FX_SinCosTable_[(boundsSum >> 5) * 2];
            sine = (s32) sine;
            if (scaledNumerator < sine * denominator) {
                high = boundsSum >> 1;
            } else {
                low = boundsSum >> 1;
            }
            stepsLeft--;
        } while (stepsLeft > 0);
    }
    if (signSource < 0) {
        low = -low;
    }
    return low;
}

PlaneVector *WriteCurvePoints(PlaneVector &pos, PlaneVector *secondPoint, PlaneVector *thirdPoint, PlaneVector *out,
                                           s32 count, s32 step) {
    PlaneVector *outEnd = out + count;
    s32 curveParam = 0;
    do {
        s64 firstWeight = GetCurveWeightFirst(curveParam);
        s64 middleWeight = GetCurveWeightMiddle(curveParam);
        s64 lastWeight = GetCurveWeightLast(curveParam);
        out->mX = ComputeWeightedSum(pos.mX, secondPoint->mX, thirdPoint->mX, firstWeight, middleWeight, lastWeight);
        out->mY = ComputeWeightedSum(pos.mY, secondPoint->mY, thirdPoint->mY, firstWeight, middleWeight, lastWeight);
        out++;
        curveParam += step;
    } while (out < outEnd);
    return out;
}

PlaneVector *WriteCurveFromControlPoints(PlaneVector *firstPoint, PlaneVector *controlEnd, PlaneVector *out, s32 count,
                                         s32 step) {
    PlaneVector *thirdPoint = firstPoint + 2;
    PlaneVector *secondPoint = firstPoint + 1;
    for (; thirdPoint < controlEnd; thirdPoint++) {
        out = WriteCurvePoints(*firstPoint, secondPoint, thirdPoint, out, count, step);
        firstPoint++;
        secondPoint++;
    }
    out->mX = (firstPoint->mX + secondPoint->mX) >> 1;
    out->mY = (firstPoint->mY + secondPoint->mY) >> 1;
    return out + 1;
}

s64 GetCurveWeightFirst(s32 curveParam) {
    return (s64) ((0x1000 - curveParam) * (0x1000 - curveParam)) << 7;
}

s64 GetCurveWeightMiddle(s32 curveParam) {
    return ((s64) ((0x1000 - curveParam) * curveParam) << 8) + 0x80000000LL;
}

s64 GetCurveWeightLast(s32 curveParam) {
    return (s64) (curveParam * curveParam) << 7;
}

s32 ComputeWeightedSum(s32 firstValue, s32 middleValue, s32 lastValue, s64 firstWeight, s64 middleWeight,
                       s64 lastWeight) {
    u32 firstTerm;
    u32 middleTerm;
    firstTerm = firstWeight * (s64) firstValue + 0x80000000LL >> 32;
    middleTerm = middleWeight * (s64) middleValue + 0x80000000LL >> 32;
    return firstTerm + middleTerm + (s32) (lastWeight * (s64) lastValue + 0x80000000LL >> 32);
}
