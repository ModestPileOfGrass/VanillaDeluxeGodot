#include "ov128/ribbon.h"
#include "types.h"
#include "ov128/ribbon_set.h"
#include "ov128/ribbon_character.h"
#include "main/file_slot.h"
#include "autoload_2/vector.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "ov128/common.h"
#include "ov130/mgvs_sound_ids.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "background_pointer_getters.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "timing.h"

s32 gApplyCrossedPitchCenter = 280;
s32 gSetupSmallOffsetPitchCenter = 280;
s32 gSetupCrossedPitchEnd = -310;
s32 gApplySmallOffsetPitchEnd = -310;
s32 gApplySmallOffsetPitchCenter = 280;

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline s32 ComputeVectorDotProduct(Vector *firstVec, const Vec3 &secondVec) {
    return VEC_DotProduct(firstVec, &secondVec);
}

static inline s32 MultiplyFixed12Rounded(s32 firstFactor, s32 secondFactor) {
    return ((s64) firstFactor * secondFactor + 0x800) >> 12;
}

void Ribbon::SetupFromPoints(TouchPoint *firstPoint, TouchPoint *secondPoint) {
    mFirstPoint.mPosX = firstPoint->mPosX;
    mFirstPoint.mPosY = firstPoint->mPosY;
    mSecondPoint.mPosX = secondPoint->mPosX;
    mSecondPoint.mPosY = secondPoint->mPosY;
    firstPoint->mPosX = firstPoint->mPosX - 128;
    firstPoint->mPosY = -firstPoint->mPosY;
    secondPoint->mPosX = secondPoint->mPosX - 128;
    secondPoint->mPosY = -secondPoint->mPosY;
    const TouchPoint &firstView = *firstPoint;
    const TouchPoint &secondView = *secondPoint;
    if (firstView.mPosX > secondView.mPosX) {
        TouchPoint swapPoint;
        swapPoint.mPosX = firstPoint->mPosX;
        swapPoint.mPosY = firstPoint->mPosY;
        firstPoint->mPosX = secondPoint->mPosX;
        firstPoint->mPosY = secondPoint->mPosY;
        secondPoint->mPosX = swapPoint.mPosX;
        secondPoint->mPosY = swapPoint.mPosY;
    }
    Vector firstVec(firstPoint->mPosX << 12, firstPoint->mPosY << 12, 0);
    Vector secondVec(secondPoint->mPosX << 12, secondPoint->mPosY << 12, 0);
    mCenter = (ComputeVectorSum(firstVec, secondVec)).ComputeMultiplied(2048);
    mDirection = ComputeVectorDifference(secondVec, firstVec);
    mDirection.Normalize();
    mCrossDirection = mDirection.ComputeCrossProduct(Vector(0, 0, 4096));
    if (mCrossDirection.y < 0) {
        mCrossDirection.x = -mCrossDirection.x;
        mCrossDirection.y = -mCrossDirection.y;
    }
    mCrossedPos.x = 0;
    mCrossedPos.y = 0;
    mCrossedPos.z = 0;
    mCrossedVelocity.x = -mCrossDirection.x;
    mCrossedVelocity.y = -mCrossDirection.y;
    mCrossedVelocity.z = -mCrossDirection.z;
    mCrossedVelocity.MultiplyInPlace(2048);
    SubtractVectorInPlace(&firstVec, mCenter);
    SubtractVectorInPlace(&secondVec, mCenter);
    s32 length = firstVec.ComputeDistanceTo(&secondVec);
    mHalfLength = length >> 1;
    s32 thirdLength = length / 3;
    Vec3 *gridPoint = mGridPoints;
    Vec3 *initialGridPoint = mInitialGridPoints;
    for (s32 row = 0; row < 4; row++) {
        s32 rowOffset = row * 256 - 384;
        for (s32 column = 0; column < 4; column++) {
            s32 secondWeight = column * 0x555;
            s32 columnOffset = column * 256 - 384;
            s32 complement = 4096 - secondWeight;
            s32 columnFactor = 4096 - (384 - (columnOffset < 0 ? -columnOffset : columnOffset));
            s32 rowFactor = 4096 - (384 - (rowOffset < 0 ? -rowOffset : rowOffset));
            s32 combinedFactor = MultiplyFixed12Rounded(columnFactor, rowFactor);
            s32 x = (((s64) secondWeight * combinedFactor + 0x800) >> 12);
            gridPoint->x = (((s64) secondVec.x * x + 0x800) >> 12);
            gridPoint->x +=
                (s32) (((s64) firstVec.x * (s32) (((s64) complement * combinedFactor + 0x800) >> 12) + 0x800) >> 12);
            gridPoint->y = (((s64) secondVec.y * x + 0x800) >> 12);
            gridPoint->y +=
                (s32) (((s64) firstVec.y * (s32) (((s64) complement * combinedFactor + 0x800) >> 12) + 0x800) >> 12);
            gridPoint->z = row * thirdLength - mHalfLength;
            gridPoint->z = (((s64) gridPoint->z * MUL_FIXED12_ROUNDED(combinedFactor, combinedFactor) + 0x800) >> 12);
            *initialGridPoint = *gridPoint;
            gridPoint++;
            initialGridPoint++;
        }
    }
    mAngle = 0;
    mAngleStep = 5120;
    mAlpha = 31;
    RefreshGridOffsets(&mCrossedPos, &mCrossedVelocity);
    UpdateGridNormals();
    RibbonCharacter *crossedTarget = NULL;
    mScale = Vector(4096, 4096, 4096);
    s32 bestCrossPosition = 0;
    s32 z = 0;
    Vector bestTargetOffset(0, 0, 0);
    Vector bestTargetVelocity(0, 0, 0);
    for (s32 targetIndex = 0; targetIndex < 5; targetIndex++) {
        if (gRibbonTargets[targetIndex] == NULL) {
            continue;
        }
        if (gRibbonTargets[targetIndex]->IsCrossable() == 0) {
            continue;
        }
        Vector targetOffsetFromCenter(*gRibbonTargets[targetIndex]->GetPosition());
        Vector targetVelocity(*gRibbonTargets[targetIndex]->GetVelocity());
        SubtractVectorInPlace(&targetOffsetFromCenter, mCenter);
        s32 alongPosition = ComputeVectorDotProduct(&mDirection, targetOffsetFromCenter);
        s32 crossPosition = ComputeVectorDotProduct(&mCrossDirection, targetOffsetFromCenter);
        s32 crossSpeed = ComputeVectorDotProduct(&mCrossDirection, targetVelocity);
        ComputeVectorDotProduct(&mDirection, targetVelocity);
        if (crossSpeed < 256 && crossPosition <= bestCrossPosition && crossPosition > -147456 &&
            alongPosition > -mHalfLength && alongPosition < mHalfLength) {
            bestTargetOffset.x = targetOffsetFromCenter.x;
            bestTargetOffset.y = targetOffsetFromCenter.y;
            bestTargetOffset.z = targetOffsetFromCenter.z;
            crossedTarget = gRibbonTargets[targetIndex];
            bestTargetVelocity.x = targetVelocity.x;
            bestTargetVelocity.y = targetVelocity.y;
            bestTargetVelocity.z = targetVelocity.z;
            bestCrossPosition = crossPosition;
            z = alongPosition;
        }
    }
    if (crossedTarget != NULL) {
        mCrossedPos.x = bestTargetOffset.x;
        mCrossedPos.y = bestTargetOffset.y;
        mCrossedPos.z = bestTargetOffset.z;
        mCrossedVelocity.x = bestTargetVelocity.x;
        mCrossedVelocity.y = bestTargetVelocity.y;
        mCrossedVelocity.z = bestTargetVelocity.z;
        s32 alongRatio = FX_Div((z < 0 ? -z : z), mHalfLength);
        if (MultiplyFixed12Rounded((z < 0 ? -z : z), mHalfLength) < 0x400000) {
            s32 soundPitch =
                (gSetupSmallOffsetPitchEnd * alongRatio + gSetupSmallOffsetPitchCenter * (4096 - alongRatio)) >> 12;
            crossedTarget->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_SMALL_OFFSET;
            StartSoundAndSetupTracks(NCS_SE_MGS_TRP_SUPER, 6, 0, soundPitch,
                                     ComputeSoundPanFromFixedX(mCenter.x + 0x80000));
        } else {
            s32 soundPitch =
                (gSetupCrossedPitchEnd * alongRatio + gSetupCrossedPitchCenter * (4096 - alongRatio)) >> 12;
            crossedTarget->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_CROSSED;
            StartSoundAndSetupTracks(NCS_SE_MGS_TRPOL1, 6, 0, soundPitch,
                                     ComputeSoundPanFromFixedX(mCenter.x + 0x80000));
        }
        crossedTarget->mCrossDirection.x = mCrossDirection.x;
        crossedTarget->mCrossDirection.y = mCrossDirection.y;
        crossedTarget->mCrossDirection.z = mCrossDirection.z;
        crossedTarget->mCrossOffset = z;
        crossedTarget->mCrossHalfLength = mHalfLength;
        mStatus = 3;
        RefreshGridOffsets(&mCrossedPos, &mCrossedVelocity);
        SetAlphaFadeHandlerFunc();
        return;
    } else {
        mTimer = 10 * FRAMES_PER_SECOND;
        mStatus = 1;
        SetApplyTargetsAndMoveHandlerFunc();
    }
}

static inline void SubtractVec3FromVectorForTargets(Vector *firstVec, Vec3 &secondVec) {
    VEC_Subtract(firstVec, &secondVec, firstVec);
}

static inline s32 func_ov128_020c3350_inlineB(Vector *firstVec, Vec3 &secondVec) {
    return VEC_DotProduct(firstVec, &secondVec);
}

static inline s32 MultiplyFx32RoundedForTargets(s32 firstFactor, s32 secondFactor) {
    return ((s64) firstFactor * secondFactor + 0x800) >> 12;
}

BOOL Ribbon::ApplyCrossedTargets() {
    s32 firstSign;
    s32 secondTestFirstSign;
    for (s32 j = 0; j < 5; j++) {
        if (gRibbonTargets[j] == NULL) {
            continue;
        }
        if (gRibbonTargets[j]->IsCrossable() == 0) {
            continue;
        }
        Vector targetOffsetFromCenter(*gRibbonTargets[j]->GetPosition());
        Vector previousOffsetFromCenter(*gRibbonTargets[j]->GetPrevPosition());
        Vector targetMovement = ComputeVectorDifference(targetOffsetFromCenter, previousOffsetFromCenter);
        SubtractVec3FromVectorForTargets(&targetOffsetFromCenter, mCenter);
        SubtractVec3FromVectorForTargets(&previousOffsetFromCenter, mCenter);
        s32 alongPosition = func_ov128_020c3350_inlineB(&mDirection, targetOffsetFromCenter);
        s32 crossPosition = func_ov128_020c3350_inlineB(&mCrossDirection, targetOffsetFromCenter);
        s32 previousAlongPosition = func_ov128_020c3350_inlineB(&mDirection, previousOffsetFromCenter);
        s32 previousCrossPosition = func_ov128_020c3350_inlineB(&mCrossDirection, previousOffsetFromCenter);
        func_ov128_020c3350_inlineB(&mCrossDirection, targetMovement);
        func_ov128_020c3350_inlineB(&mDirection, targetMovement);
        PlaneVector previousPoint(previousAlongPosition, previousCrossPosition);
        PlaneVector currentPoint(alongPosition, crossPosition);
        PlaneVector negativeEnd(-mHalfLength, 0);
        PlaneVector positiveEnd(mHalfLength, 0);
        PlaneVector negativeEndSpan = ComputePairDifference(&negativeEnd, &positiveEnd.mX);
        PlaneVector previousSpan = ComputePairDifference(&negativeEnd, &previousPoint.mX);
        PlaneVector currentSpan = ComputePairDifference(&negativeEnd, &currentPoint.mX);
        s32 didCross = 0;
        firstSign = negativeEndSpan.ComputeCrossProduct(&previousSpan.mX);
        s32 secondSign = negativeEndSpan.ComputeCrossProduct(&currentSpan.mX);
        if (firstSign < -1) {
            firstSign = -1;
        } else if (firstSign > 1) {
            firstSign = 1;
        }
        if (secondSign < -1) {
            secondSign = -1;
        } else if (secondSign > 1) {
            secondSign = 1;
        }
        if (firstSign * secondSign <= 0 && firstSign > secondSign) {
            negativeEndSpan = ComputePairDifference(&previousPoint, &currentPoint.mX);
            previousSpan = ComputePairDifference(&previousPoint, &negativeEnd.mX);
            currentSpan = ComputePairDifference(&previousPoint, &positiveEnd.mX);
            secondTestFirstSign = negativeEndSpan.ComputeCrossProduct(&previousSpan.mX);
            secondSign = negativeEndSpan.ComputeCrossProduct(&currentSpan.mX);
            if (secondTestFirstSign < -1) {
                secondTestFirstSign = -1;
            } else if (secondTestFirstSign > 1) {
                secondTestFirstSign = 1;
            }
            if (secondSign < -1) {
                secondSign = -1;
            } else if (secondSign > 1) {
                secondSign = 1;
            }
            if (secondTestFirstSign * secondSign <= 0) {
                didCross = 1;
            }
        }
        if (didCross != 0) {
            mCrossedPos.x = targetOffsetFromCenter.x;
            mCrossedPos.y = targetOffsetFromCenter.y;
            mCrossedPos.z = targetOffsetFromCenter.z;
            mCrossedVelocity.x = targetMovement.x;
            mCrossedVelocity.y = targetMovement.y;
            mCrossedVelocity.z = targetMovement.z;
            s32 alongRatio = FX_Div((alongPosition < 0 ? -alongPosition : alongPosition), mHalfLength);
            if (MultiplyFx32RoundedForTargets((alongPosition < 0 ? -alongPosition : alongPosition), mHalfLength) <
                0x400000) {
                s32 soundPitch =
                    (gApplySmallOffsetPitchEnd * alongRatio + gApplySmallOffsetPitchCenter * (4096 - alongRatio)) >> 12;
                gRibbonTargets[j]->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_SMALL_OFFSET;
                StartSoundAndSetupTracks(NCS_SE_MGS_TRP_SUPER, 6, 0, soundPitch,
                                         ComputeSoundPanFromFixedX(mCenter.x + 0x80000));
            } else {
                s32 soundPitch =
                    (gApplyCrossedPitchEnd * alongRatio + gApplyCrossedPitchCenter * (4096 - alongRatio)) >> 12;
                gRibbonTargets[j]->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_CROSSED;
                StartSoundAndSetupTracks(NCS_SE_MGS_TRPOL1, 6, 0, soundPitch,
                                         ComputeSoundPanFromFixedX(mCenter.x + 0x80000));
            }
            gRibbonTargets[j]->mCrossDirection = mCrossDirection;
            gRibbonTargets[j]->mCrossOffset = alongPosition;
            gRibbonTargets[j]->mCrossHalfLength = mHalfLength;
            mAngle = 0;
            RefreshGridOffsets(&mCrossedPos, &mCrossedVelocity);
            if (--mCrossesRemaining == 0) {
                mStatus = 3;
                SetAlphaFadeHandlerFunc();
                return TRUE;
            }
            mColorIndex++;
            continue;
        } else {
            Vector offsetPlusHalfLength =
                ComputeVectorSum(targetOffsetFromCenter, mDirection.ComputeMultiplied(mHalfLength));
            Vector offsetMinusHalfLength =
                ComputeVectorDifference(targetOffsetFromCenter, mDirection.ComputeMultiplied(mHalfLength));
            if (offsetPlusHalfLength.y < 0 && offsetPlusHalfLength.y > -0x30000) {
                if (offsetPlusHalfLength.x > -0x8000 && offsetPlusHalfLength.x < 0) {
                    if (targetMovement.x > 0) {
                        gRibbonTargets[j]->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_ENDPOINT;
                    }
                }
            } else if (offsetMinusHalfLength.y < 0 && offsetMinusHalfLength.y > -0x30000 &&
                       offsetMinusHalfLength.x > 0 && offsetMinusHalfLength.x < 0x8000) {
                if (targetMovement.x < 0) {
                    gRibbonTargets[j]->mRibbonContactKind = RIBBON_TARGET_CONTACT_KIND_ENDPOINT;
                }
            }
        }
    }
    return FALSE;
}

void Ribbon::SetApplyTargetsAndMoveHandlerFunc() {
    mHandlerFunc = &Ribbon::AdvanceApplyTargetsAndMoveGrid;
}

void Ribbon::AdvanceApplyTargetsAndMoveGrid() {
    ApplyCrossedTargets();
    mAngle = mAngle + mAngleStep;
    s32 sineValue = FX_SinIdx(mAngle);
    s32 scaledCrossX = (((s64) mCrossDirection.x * -sineValue + 0x800) >> 12);
    s32 scaledCrossY = (((s64) mCrossDirection.y * -sineValue + 0x800) >> 12);
    Vec3 *initialPoint = mInitialGridPoints;
    Vec3 *gridPoint = mGridPoints;
    s32 *gridOffset = mGridOffsets;
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 4; column++) {
            *gridPoint = *initialPoint;
            gridPoint->x += (s32) (((s64) *gridOffset * scaledCrossX + 0x800) >> 12);
            gridPoint->y += (s32) (((s64) *gridOffset * scaledCrossY + 0x800) >> 12);
            ApproachTargetValue(gridOffset, 0, 256);
            initialPoint++;
            gridPoint++;
            gridOffset++;
        }
    }
    UpdateGridNormals();
    if (mPolygonId == 3) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    SetAlphaFadeAndGrowHandlerFunc();
}

void Ribbon::SetAlphaFadeHandlerFunc() {
    mHandlerFunc = &Ribbon::AdvanceAlphaFadeAndMoveGrid;
}

void Ribbon::AdvanceAlphaFadeAndMoveGrid() {
    if (gElapsedFrames & 1) {
        if (ApproachTargetValueByte(&mAlpha, 0, 1) != 0) {
            mStatus = 0;
        }
    }
    mAngle = mAngle + mAngleStep;
    s32 sineValue = FX_SinIdx(mAngle);
    s32 scaledCrossX = (((s64) mCrossDirection.x * -sineValue + 0x800) >> 12);
    s32 scaledCrossY = (((s64) mCrossDirection.y * -sineValue + 0x800) >> 12);
    Vec3 *initialPoint = mInitialGridPoints;
    Vec3 *gridPoint = mGridPoints;
    s32 *gridOffset = mGridOffsets;
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 4; column++) {
            *gridPoint = *initialPoint;
            gridPoint->x += (s32) (((s64) *gridOffset * scaledCrossX + 0x800) >> 12);
            gridPoint->y += (s32) (((s64) *gridOffset * scaledCrossY + 0x800) >> 12);
            ApproachTargetValue(gridOffset, 0, 256);
            initialPoint++;
            gridPoint++;
            gridOffset++;
        }
    }
    UpdateGridNormals();
}

s32 gSetupSmallOffsetPitchEnd = -310;
s32 gApplyCrossedPitchEnd = -310;
s32 gSetupCrossedPitchCenter = 280;

void Ribbon::SetAlphaFadeAndGrowHandlerFunc() {
    mHandlerFunc = &Ribbon::AdvanceAlphaFadeAndGrowScale;
}

void Ribbon::AdvanceAlphaFadeAndGrowScale() {
    if (ApproachTargetValueByte(&mAlpha, 0, 1) != 0) {
        mStatus = 0;
        return;
    }
    mScale.x += 128;
    mScale.y += 128;
    mScale.z += 128;
    UpdateGridNormals();
}

void Ribbon::AdvanceHandlerFunc() {
    (this->*mHandlerFunc)();
}

static inline void WriteVertexXYZUnsigned(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = (u16) z;
}

void Ribbon::DrawVertexGrid() {
    MtxFx43 scaleViewMatrix;
    MtxFx43 translationViewMatrix;
    WriteTranslationMatrix(&gScratchMatrix, mCenter.x, mCenter.y, mCenter.z);
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &translationViewMatrix);
    ConcatScaleMatrix(&gScratchMatrix, mScale.x, mScale.y, mScale.z);
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &scaleViewMatrix);
    reg_G3_MTX_MODE = 2;
    G3_LoadMtx43(&translationViewMatrix);
    reg_G3_MTX_MODE = 1;
    G3_LoadMtx43(&scaleViewMatrix);
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_TEXIMAGE_PARAM = 0x8da70000 | gRibbonTextureOffset >> 3;
    reg_G3_TEXPLTT_BASE = gRibbonTexPlttOffset >> 4;
    reg_G3_POLYGON_ATTR = (mAlpha << 16) | (((mPolygonId + 1) << 24) | 130);
    reg_G3_DIF_AMB = gRibbonDiffuseColors[mColorIndex] | (gRibbonAmbientColors[mColorIndex] << 16);
    reg_G3_SPE_EMI = 0x8000;
    for (s32 rowIndex = 0; rowIndex < 3; rowIndex++) {
        Vec3 *currentRowPoint = &mGridPoints[rowIndex * 4];
        Vec3 *nextRowPoint = &mGridPoints[(rowIndex + 1) * 4];
        u32 *currentRowNormal = &mGridPackedNormals[rowIndex * 4];
        u32 *nextRowNormal = &mGridPackedNormals[(rowIndex + 1) * 4];
        reg_G3_BEGIN_VTXS = 2;
        for (s32 column = 0; column < 4; column++) {
            reg_G3_TEXCOORD = gRibbonTextureCoords[rowIndex * 4 + column];
            reg_G3_NORMAL = -*currentRowNormal & 0x3fffffff;
            currentRowNormal++;
            WriteVertexXYZUnsigned(currentRowPoint->x >> 8, currentRowPoint->y >> 8, currentRowPoint->z >> 8);
            currentRowPoint++;
            reg_G3_TEXCOORD = gRibbonTextureCoords[(rowIndex + 1) * 4 + column];
            reg_G3_NORMAL = -*nextRowNormal & 0x3fffffff;
            nextRowNormal++;
            WriteVertexXYZUnsigned(nextRowPoint->x >> 8, nextRowPoint->y >> 8, nextRowPoint->z >> 8);
            nextRowPoint++;
        }
        reg_G3_END_VTXS = 0;
    }
    for (s32 rowIndex = 0; rowIndex < 3; rowIndex++) {
        Vec3 *currentRowPoint = &mGridPoints[rowIndex * 4];
        Vec3 *nextRowPoint = &mGridPoints[(rowIndex + 1) * 4];
        u32 *currentRowNormal = &mGridPackedNormals[rowIndex * 4];
        u32 *nextRowNormal = &mGridPackedNormals[(rowIndex + 1) * 4];
        reg_G3_BEGIN_VTXS = 2;
        for (s32 column = 0; column < 4; column++) {
            reg_G3_TEXCOORD = gRibbonTextureCoords[(rowIndex + 1) * 4 + column];
            reg_G3_NORMAL = *nextRowNormal;
            nextRowNormal++;
            WriteVertexXYZUnsigned(nextRowPoint->x >> 8, nextRowPoint->y >> 8, nextRowPoint->z >> 8);
            nextRowPoint++;
            reg_G3_TEXCOORD = gRibbonTextureCoords[rowIndex * 4 + column];
            reg_G3_NORMAL = *currentRowNormal;
            currentRowNormal++;
            WriteVertexXYZUnsigned(currentRowPoint->x >> 8, currentRowPoint->y >> 8, currentRowPoint->z >> 8);
            currentRowPoint++;
        }
        reg_G3_END_VTXS = 0;
    }
}

void Ribbon::UpdateGridNormals() {
    Vec3 *point = mGridPoints;
    Vec3 *normal = mGridNormals;
    u32 *packedNormal = mGridPackedNormals;
    for (s32 row = 0; row < 4; row++) {
        for (s32 column = 0; column < 4; column++) {
            Vec3 columnDelta = {0, 0, 0};
            Vec3 rowDelta = {0, 0, 0};
            if (column == 0) {
                VEC_Subtract(point, point + 1, &columnDelta);
            } else if (column == 3) {
                VEC_Subtract(point - 1, point, &columnDelta);
            } else {
                VEC_Subtract(point - 1, point + 1, &columnDelta);
            }
            if (row == 0) {
                VEC_Subtract(point, point + 4, &rowDelta);
            } else if (row == 3) {
                VEC_Subtract(point - 4, point, &rowDelta);
            } else {
                VEC_Subtract(point - 4, point + 4, &rowDelta);
            }
            VEC_CrossProduct(&columnDelta, &rowDelta, normal);
            VEC_Normalize(normal, normal);
            normal->x = (((s64) normal->x * 4088 + 0x800) >> 12);
            normal->y = (((s64) normal->y * 4088 + 0x800) >> 12);
            normal->z = (((s64) normal->z * 4088 + 0x800) >> 12);
            *packedNormal =
                ((normal->x >> 3) & 0x3ff) | (((normal->y >> 3) & 0x3ff) << 10) | (((normal->z >> 3) & 0x3ff) << 20);
            point++;
            normal++;
            packedNormal++;
        }
    }
}

void Ribbon::RefreshGridOffsets(Vector *hitPoint, Vector *hitNormal) {
    s32 row;
    s64 normalDot = -VEC_DotProduct(hitNormal, &mCrossDirection);
    s32 *offset = mGridOffsets;
    Vec3 *point = mInitialGridPoints;
    const s32 *weight = gRibbonGridWeights;
    for (row = 0; row < 4; row++) {
        for (s32 column = 0; column < 4; column++) {
            Vec3 delta;
            VEC_Subtract(point, hitPoint, &delta);
            s32 halfLength = mHalfLength;
            s32 ratio = FX_Div(halfLength, halfLength + VEC_Mag(&delta));
            s32 scaledDot = ((normalDot * *weight + 0x800) >> 12);
            *offset = (((s64) scaledDot * ratio + 0x800) >> 12);
            point++;
            weight++;
            offset++;
        }
    }
}

const u16 gRibbonDiffuseColors[4] = {0x7fff, 0x13ff, 0x11f, 0};
const u16 gRibbonAmbientColors[4] = {0x3def, 0x18c, 0x318c, 0};
const s16 gScriptedSwipeEndX[2] = {232, 0};
const s16 gScriptedSwipeStartX[2] = {24, 0};
const s32 gRibbonTextureCoords[16] = {0,         341,       682,       1023,      0x1550000, 0x1550155,
                                      0x15502aa, 0x15503ff, 0x2aa0000, 0x2aa0155, 0x2aa02aa, 0x2aa03ff,
                                      0x3ff0000, 0x3ff0155, 0x3ff02aa, 0x3ff03ff};
const s16 gScriptedSwipeY[2] = {176, 0};
const s32 gRibbonGridWeights[16] = {0,      0x6000, 0x6000, 0,      0x6000, 0x9000, 0x9000, 0x6000,
                                    0x6000, 0x9000, 0x9000, 0x6000, 0,      0x6000, 0x6000, 0};
