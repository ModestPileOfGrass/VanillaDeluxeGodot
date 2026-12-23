#include "ov098/sagging_rope.h"
#include "ov054/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "ov098/common.h"
#include "main/display_and_geometry_init.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "main/halt_screen_and_irq_wait.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"

Process *CreateSaggingRope(void) {
    return new SaggingRope();
}

s32 SaggingRope::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPos.z = 0x100000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    SaggingRopeParams params = *(SaggingRopeParams *) &mCreationParam;
    mHalfLength = (u8) params.mHalfLengthUnits << 15;
    if (mHalfLength == 0) {
        mHalfLength = 0x80000;
    }
    s32 endHeightUnits = (u8) params.mEndHeightUnits;
    if (endHeightUnits >= 8) {
        endHeightUnits -= 16;
    }
    mCurvePoints[0].mX = 0;
    mCurvePoints[0].mY = 0;
    mCurvePoints[1].mX = mHalfLength;
    mCurvePoints[1].mY = -0x8000;
    mCurvePoints[2].mX = mHalfLength;
    mCurvePoints[2].mY = -0x8000;
    mCurvePoints[3].mX = mHalfLength << 1;
    mCurvePoints[3].mY = endHeightUnits << 16;
    mCurve.SetupFromPoints(this, &PlaneVector(mCurvePoints[0]), &PlaneVector(mCurvePoints[3]),
                           &PlaneVector(mCurvePoints[1]), &PlaneVector(mCurvePoints[2]));
    mCurve.AddToList();
    mEndBounds[0].SetupFromArgs(this, mCurvePoints[0].mX, mCurvePoints[0].mY, 0x3000, 0x8000, -0x8000, 0, 0, NULL);
    mEndBounds[0].AddToList();
    mEndBounds[1].SetupFromArgs(this, mCurvePoints[3].mX, mCurvePoints[3].mY, 0x3000, 0x8000, -0x8000, 0, 0, NULL);
    mEndBounds[1].AddToList();
    PlaneVector pointOffset;
    mRopeNsbtx.InitTextureParams();
    mRopeNsbtx.mCurveKind = 1;
    mRopeNsbtx.mControlPoints[0].mX = mCurvePoints[0].mX;
    mRopeNsbtx.mControlPoints[0].mY = mCurvePoints[0].mY;
    pointOffset = ComputeInnerPointOffset(0);
    mRopeNsbtx.mControlPoints[1].mX = pointOffset.mX;
    mRopeNsbtx.mControlPoints[1].mY = pointOffset.mY;
    pointOffset = ComputeInnerPointOffset(1);
    mRopeNsbtx.mControlPoints[2].mX = pointOffset.mX;
    mRopeNsbtx.mControlPoints[2].mY = pointOffset.mY;
    mRopeNsbtx.mControlPoints[3].mX = mCurvePoints[3].mX;
    mRopeNsbtx.mControlPoints[3].mY = mCurvePoints[3].mY;
    mFirstSlotSag.Reset(0x400, 0x140, mCurvePoints[1].mY, 0x7fffffff);
    mSecondSlotSag.Reset(0x400, 0x140, mCurvePoints[2].mY, 0x7fffffff);
    mPrevContactSlots = 0;
    mPendingReactions = 1;
    return TRUE;
}

static inline s32 ComputeFixed12ProductForRope(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

BOOL SaggingRope::TryCreateModelsOrLocateTexture() {
    if (mRopeEndNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_ROPE_END_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mRopeNsbtx.TryLocateRopeTexture();
}

s32 SaggingRope::Release() {
    mCurve.RemoveFromList();
    mEndBounds[0].RemoveFromList();
    mEndBounds[1].RemoveFromList();
    return TRUE;
}

void SaggingRope::NotifyEndRequested() {}

s32 SaggingRope::DrawObject() {
    Vector drawPos;
    drawPos.x = mCurve.mStartPoint.mX;
    drawPos.y = mCurve.mStartPoint.mY - 0x5000;
    drawPos.z = mPos.z + 0x10000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    mRopeEndNsbmd.mDrawMatrix = gScratchMatrix;
    mRopeEndNsbmd.DrawWithScale(&mScale);
    drawPos.x = mCurve.mEndPoint.mX;
    drawPos.y = mCurve.mEndPoint.mY - 0x5000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    mRopeEndNsbmd.mDrawMatrix = gScratchMatrix;
    mRopeEndNsbmd.DrawWithScale(&mScale);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawPos.y -= 0x2000;
    mRopeNsbtx.Draw(&drawPos);
    return TRUE;
}

BOOL SaggingRope::AdvanceNormalState() {
    SlotPlayerState *contactObjects[2];
    s32 contactCount = 0;
    contactObjects[0] = NULL;
    contactObjects[1] = NULL;
    LineAttachment *contactNode = mCurve.mFirstRider;
    BOOL hasNoContact = TRUE;
    while (contactNode != NULL) {
        ColliderObject *contactObject = contactNode->mOwner;
        BOOL isKindOne = contactObject->mGroup == 1;
        if (isKindOne) {
            contactObjects[contactCount] = (SlotPlayerState *) contactObject;
            contactCount++;
        }
        contactNode = contactNode->mNextObject;
    }
    if (contactCount == 2) {
        if (contactObjects[0]->mPos.x > contactObjects[1]->mPos.x) {
            SlotPlayerState *first = contactObjects[0];
            contactObjects[0] = contactObjects[1];
            contactObjects[1] = first;
        }
    }
    u32 slotMask = 0;
    u8 slot;
    s32 contactIndex = 0;
    if (contactCount > 0) {
        hasNoContact = FALSE;
        for (; contactIndex < contactCount; contactIndex++) {
            s32 pointIndex = contactIndex + 1;
            slot = contactObjects[contactIndex]->mOwnerSlot;
            u8 slotBit = 1 << slot;
            mCurvePoints[pointIndex].mX = contactObjects[contactIndex]->mPos.x - mPos.x;
            slotMask |= slotBit;
            if ((mPrevContactSlots & slotBit) == 0) {
                (&mFirstSlotSag)[slot].mValue =
                    contactObjects[contactIndex]->mPos.y -
                    (mPos.y +
                     FX_Div(ComputeFixed12ProductForRope(mCurvePoints[pointIndex].mX, mCurve.mPointDifference.mY),
                            mCurve.mPointDifference.mX));
            }
            s32 alongOffset = mCurvePoints[pointIndex].mX;
            s32 targetSag = -0x18000;
            if (alongOffset < 0x10000) {
                targetSag = ((s64) (alongOffset >> 4) * -0x18000 + 0x800 >> 12);
            } else if (alongOffset > mCurvePoints[3].mX - 0x10000) {
                if (contactCount == 1) {
                    targetSag = ((s64) ((mCurvePoints[3].mX - alongOffset) >> 4) * -0x18000 + 0x800 >> 12);
                } else {
                    targetSag = ((s64) ((mCurvePoints[pointIndex + 1].mX - alongOffset) >> 4) * -0x18000 + 0x800 >> 12);
                }
            }
            mCurvePoints[pointIndex].mY = (&mFirstSlotSag)[slot].AdvanceFractionToTarget(targetSag, 0x400, 0x1000, 16);
            s32 sagRatio = FX_Div((&mFirstSlotSag)[slot].mValue, -0x18000);
            if (alongOffset > mHalfLength) {
                alongOffset = (mHalfLength << 1) - alongOffset;
            }
            s32 edgeFactor = ((s64) FX_Div(alongOffset, mHalfLength) * 0x1200 + 0x800 >> 12);
            if (edgeFactor > 0x1000) {
                edgeFactor = 0x1000;
            }
            s32 halfFactor = (((s64) edgeFactor << 11) + 0x800 >> 12);
            s32 scaledSag = ((s64) sagRatio * (halfFactor + 0x800) + 0x800 >> 12);
            contactObjects[contactIndex]->mNoGravityTimerMax = scaledSag * 22 >> 12;
            mPrevContactSlots |= slotBit;
        }
    }
    if (hasNoContact == 0) {
        if (contactCount == 1) {
            mCurvePoints[2].mX = mCurvePoints[1].mX;
            mCurvePoints[2].mY = mCurvePoints[1].mY;
            if ((slotMask & 1) != 0) {
                mSecondSlotSag = mFirstSlotSag;
            } else {
                mFirstSlotSag = mSecondSlotSag;
            }
            mRopeNsbtx.mCurveKind = ROPE_CURVE_KIND_MIDPOINT_ENDS;
        } else {
            mRopeNsbtx.mCurveKind = ROPE_CURVE_KIND_ALL_POINTS;
        }
        mPrevContactSlots = mPrevContactSlots & slotMask;
    } else {
        if (mPrevContactSlots != 0) {
            mPrevContactSlots = 0;
        }
        ApproachTargetValueByFraction(&mCurvePoints[1].mX, mHalfLength, 0x200, 0x1000, 16);
        ApproachTargetValueByFraction(&mCurvePoints[2].mX, mHalfLength, 0x200, 0x1000, 16);
        mCurvePoints[1].mY = mFirstSlotSag.AdvanceSpringToTarget(-0x8000, 0);
        mCurvePoints[2].mY = mSecondSlotSag.AdvanceSpringToTarget(-0x8000, 0);
        mRopeNsbtx.mCurveKind = 1;
    }
    mCurve.mFirstInnerOffset.mX = mCurvePoints[1].mX;
    mCurve.mFirstInnerOffset.mY = mCurvePoints[1].mY;
    mCurve.mSecondInnerOffset.mX = mCurvePoints[2].mX;
    mCurve.mSecondInnerOffset.mY = mCurvePoints[2].mY;
    mCurve.RefreshPointsFromOwner();
    PlaneVector pointOffset = ComputeInnerPointOffset(0);
    mRopeNsbtx.mControlPoints[1].mX = pointOffset.mX;
    mRopeNsbtx.mControlPoints[1].mY = pointOffset.mY;
    pointOffset = ComputeInnerPointOffset(1);
    mRopeNsbtx.mControlPoints[2].mX = pointOffset.mX;
    mRopeNsbtx.mControlPoints[2].mY = pointOffset.mY;
    mEndBounds[0].RefreshPointsFromOwner();
    mEndBounds[1].RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

PlaneVector SaggingRope::ComputeInnerPointOffset(s32 pointIndex) {
    PlaneVector offset;
    PlaneVector *innerPoint;
    if (pointIndex == 0) {
        innerPoint = &mCurve.mFirstInnerPoint;
        offset = *innerPoint;
    } else {
        innerPoint = &mCurve.mSecondInnerPoint;
        offset = *innerPoint;
    }
    s32 *originPtr = &mCurve.mStartPoint.mX;
    offset.mX = offset.mX - originPtr[0];
    offset.mY = offset.mY - originPtr[1];
    return offset;
}

BOOL LoadRopeEndNsbmdAndRopeNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ROPE_END_NSBMD, 0);
    LoadRopeNsbtx();
    return TRUE;
}
ProcessKindRecord gSaggingRopeRecord = {{CreateSaggingRope, 0xe8, 0xc3}, LoadRopeEndNsbmdAndRopeNsbtx};
