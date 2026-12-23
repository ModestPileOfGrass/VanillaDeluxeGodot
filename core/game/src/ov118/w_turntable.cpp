#include "ov118/w_turntable.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov010/hanging_strip.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/smoothed_value.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "neighbor_slope_rules.h"
#include "autoload_2/process_create_delete.h"
#include "ov118/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "autoload_3/scratch_matrix.h"
#include "main/line_attachment.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/course_scene.h"
#include "main/sound_ids.h"

// mState and the index of gStateEnterFuncs and gStateAdvanceFuncs.
#define WTURNTABLE_STATE_FIND_OBJECT 0
#define WTURNTABLE_STATE_ROTATE_AFTER_FIND 1
#define WTURNTABLE_STATE_FIND_AFTER_GONE 2
#define WTURNTABLE_STATE_ROTATE_AFTER_GONE 3

// mStep during AdvanceRotateNodesAndFlip.
#define WTURNTABLE_FLIP_STEP_STOP_RIDER 0
#define WTURNTABLE_FLIP_STEP_ROTATE_NODES 1
#define WTURNTABLE_FLIP_STEP_HOLD_NODES 2
#define WTURNTABLE_FLIP_STEP_ROTATE_NO_RIDER 10
#define WTURNTABLE_FLIP_STEP_FLIP 30

void SetVertexCoord(u16 *outCoord, s32 value) {
    *outCoord = value >> 6;
}

void DrawVertexStrip(u16 *bottomCoord, Vector *pos, PlaneVector *controlPoints, PlaneVector *controlPointsEnd,
                     PlaneVector *curvePoints) {
    PlaneVector *curveEnd = WriteCurveFromControlPoints(controlPoints, controlPointsEnd, curvePoints, 4, 0x400);
    s32 posZ = pos->z;
    s32 posY = pos->y;
    s32 posX = pos->x;
    reg_G3_MTX_TRANS = posX;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_DIF_AMB = 0x8000;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x100080;
    reg_G3_TEXIMAGE_PARAM = 0;
    reg_G3_BEGIN_VTXS = 3;
    reg_G3_COLOR = 0x3ff;
    u16 firstVertexX = (s16) ((curvePoints->mX) >> 6);
    u16 firstVertexY = (s16) ((curvePoints->mY) >> 6);
    reg_G3_VTX_16 = firstVertexX | (firstVertexY << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_COLOR = 0x210;
    reg_G3_VTX_XY = firstVertexX | (*bottomCoord << 16);
    curvePoints++;
    do {
        reg_G3_COLOR = 0x3ff;
        u16 vertexX = (s16) ((curvePoints->mX) >> 6);
        u16 vertexY = (s16) ((curvePoints->mY) >> 6);
        reg_G3_VTX_XY = vertexX | (vertexY << 16);
        reg_G3_COLOR = 0x210;
        curvePoints++;
        reg_G3_VTX_XY = vertexX | (*bottomCoord << 16);
    } while (curvePoints < curveEnd);
    reg_G3_END_VTXS = 0;
}

Process *CreateWTurntable(void) {
    return new WTurntable;
}

BOOL WTurntable::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_W_TURNTABLE_NSBMD);
    return mWTurntableNsbmd.InitModelRenderObject(modelFileData, 0, 0) != 0;
}

s32 WTurntable::Release() {
    mLine.RemoveFromList();
    return TRUE;
}

BOOL WTurntable::AdvanceNormalState() {
    AdvanceState();
    s32 horizontalOffset = mJointPos.x - mPos.x;
    s32 verticalOffset = mJointPos.y - mPos.y;
    if (mState != WTURNTABLE_STATE_ROTATE_AFTER_GONE) {
        mLine.SetupFromArgs(this, horizontalOffset, verticalOffset, -0x1000, 0x10000, -0x10000, 0, 0, NULL);
        mLine.AddToList();
        mLine.RefreshPointsFromOwner();
    } else {
        mLine.RemoveFromList();
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void WTurntable::EnterFindObject() {
    mRiderCarry = 0;
}

void WTurntable::AdvanceFindObject() {
    s32 riderDistance;
    BOOL isRiderFound = FALSE;
    SlotPlayer *rider = FindMatchingObject(&riderDistance);
    if (rider != NULL) {
        if (mWasRiderAbsent != 0) {
            mRider = rider;
            gCourseSceneFlags = gCourseSceneFlags | 1;
            mGroupMask = mGroupMask & ~4;
            SetState(WTURNTABLE_STATE_ROTATE_AFTER_FIND);
            if (mUnk_5db == 0) {
                if ((mFacing & 1) == 0) {
                    mRiderDistance = riderDistance;
                } else {
                    mRiderDistance = -(mLine.mStartDistance + riderDistance);
                }
            } else if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
                mRiderDistance = -riderDistance;
            } else {
                mRiderDistance = riderDistance;
            }
            Vector *riderPositionPtr = &rider->mPos;
            Rotation *riderRotationPtr = &(rider)->mRotation;
            mTargetPos.x = riderPositionPtr->x;
            mTargetPos.y = riderPositionPtr->y;
            mTargetPos.z = riderPositionPtr->z;
            mTargetAngle.mAngleX = riderRotationPtr->mAngleX;
            mTargetAngle.mAngleY = riderRotationPtr->mAngleY;
            mTargetAngle.mAngleZ = riderRotationPtr->mAngleZ;
        }
        isRiderFound = TRUE;
    }
    if (isRiderFound != 0) {
        mWasRiderAbsent = 0;
    } else {
        mWasRiderAbsent = 1;
    }
}

static inline BOOL IsNotSlotPlayerGroup(SlotPlayer *object) {
    if (object->mGroup == 1) {
        return FALSE;
    }
    return TRUE;
}

void WTurntable::EnterRotateNodesAndFlip() {
    if (mRiderCarry >= 0) {
        mStep = WTURNTABLE_FLIP_STEP_STOP_RIDER;
    } else {
        mLine.RemoveFromList();
        mStep = WTURNTABLE_FLIP_STEP_ROTATE_NO_RIDER;
    }
    mFlipTimer = 0x40;
}

void WTurntable::AdvanceRotateNodesAndFlip() {
    BOOL isFlipDone = FALSE;
    u16 step = mStep;
    if (step == WTURNTABLE_FLIP_STEP_STOP_RIDER) {
        SlotPlayer *rider = mRider;
        if (FindMatchingObject(NULL) == rider) {
            if (rider->RequestStop() != 1) {
                return;
            }
            mStep = WTURNTABLE_FLIP_STEP_ROTATE_NODES;
            mLine.RemoveFromList();
            return;
        }
        if (mRiderCarry < 0) {
            return;
        }
        SetState(WTURNTABLE_STATE_FIND_OBJECT);
        return;
    }
    if (step == WTURNTABLE_FLIP_STEP_ROTATE_NODES) {
        mTargetPos.y = mJointPos.y;
        s16 *secondNodeAngleZPtr = &mSecondNodeAngle.mAngleZ;
        mFirstNodeAngle.mAngleZ = mFirstNodeAngle.mAngleZ + 0x100;
        mSecondNodeAngle.mAngleZ -= 0x100;
        if ((u16) mSecondNodeAngle.mAngleZ != 0xfc00) {
            return;
        }
        mSecondNodeAngle.mAngleZ += 0x100;
        mStepTimer = 2;
        mStep = WTURNTABLE_FLIP_STEP_HOLD_NODES;
        return;
    }
    if (step == WTURNTABLE_FLIP_STEP_HOLD_NODES) {
        mTargetPos.y = mJointPos.y;
        mStepTimer = mStepTimer - 1;
        if (mStepTimer != 0) {
            return;
        }
        StartSoundId(SE_OBJ_TURN_LIFT, &mPos);
        mStep = WTURNTABLE_FLIP_STEP_FLIP;
        return;
    }
    if (step == WTURNTABLE_FLIP_STEP_ROTATE_NO_RIDER) {
        mFirstNodeAngle.mAngleZ = mFirstNodeAngle.mAngleZ - 0x200;
        mSecondNodeAngle.mAngleZ = mSecondNodeAngle.mAngleZ + 0x200;
        if ((u16) mSecondNodeAngle.mAngleZ != 0x100) {
            return;
        }
        mFirstNodeAngle.mAngleZ = -0x4000;
        mSecondNodeAngle.mAngleZ = 0;
        StartSoundId(SE_OBJ_TURN_LIFT, &mPos);
        mStep = WTURNTABLE_FLIP_STEP_FLIP;
        return;
    }
    if (mRiderCarry >= 0) {
        mTargetAngle.mAngleY = mTargetAngle.mAngleY + gAnglePerFrameBySide[mFacing];
    }
    mRotation.mAngleY = mRotation.mAngleY + gAnglePerFrameBySide[mFacing];
    mFlipTimer = mFlipTimer - 1;
    if (mFlipTimer == 0) {
        isFlipDone = TRUE;
    }
    if (isFlipDone != 0) {
        mFacing = mFacing ^ 1;
        mRotation.mAngleY = gAngleBySide[mFacing];
        if (mRiderCarry >= 0) {
            mRider->mFacing = mRider->mFacing ^ 1;
            mRider->EnterDefaultAction();
        }
        if (mRiderCarry == 0) {
            gCourseSceneFlags = gCourseSceneFlags | 4;
            mGroupMask = mGroupMask | 4;
            SetState(WTURNTABLE_STATE_FIND_AFTER_GONE);
        } else {
            SetState(WTURNTABLE_STATE_FIND_OBJECT);
            mLine.AddToList();
        }
    }
    if (mStep == WTURNTABLE_FLIP_STEP_STOP_RIDER) {
        return;
    }
    if (mRiderCarry < 0) {
        return;
    }
    mTargetPos.y = mJointPos.y;
    mTargetPos.x = mJointPos.x;
    mTargetPos.z =
        MUL_FIXED12_ROUNDED(mRiderDistance, FX_CosIdx((u16) mRotation.mAngleY)) + 0x100000;
    mRider->SetFactorAnglesAndPosition(ComputeSineFactor(0x20000, mRotation.mAngleY), &mTargetAngle, &mTargetPos);
}

void WTurntable::EnterFindAfterObjectGone() {
    mStep = 0x5a;
}

void WTurntable::AdvanceFindAfterObjectGone() {
    s32 riderDistance;
    s32 unusedDistance;
    BOOL isRiderFound = FALSE;
    if (mStep == 0) {
        SlotPlayer *rider = FindMatchingObject(&riderDistance);
        SetState(WTURNTABLE_STATE_ROTATE_AFTER_GONE);
        mLine.RemoveFromList();
        if (rider != NULL) {
            if (mWasRiderAbsent != 0) {
                mRider = rider;
                if (mUnk_5db == 0) {
                    if ((mFacing & 1) == 0) {
                        mRiderDistance = riderDistance;
                    } else {
                        mRiderDistance = -(mLine.mStartDistance + riderDistance);
                    }
                } else if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
                    mRiderDistance = riderDistance;
                } else {
                    mRiderDistance = -riderDistance;
                }
                Vector *riderPositionPtr = &rider->mPos;
                Rotation *riderRotationPtr = &(rider)->mRotation;
                mTargetPos.x = riderPositionPtr->x;
                mTargetPos.y = riderPositionPtr->y;
                mTargetPos.z = riderPositionPtr->z;
                mTargetAngle.mAngleX = riderRotationPtr->mAngleX;
                mTargetAngle.mAngleY = riderRotationPtr->mAngleY;
                mTargetAngle.mAngleZ = riderRotationPtr->mAngleZ;
                mRiderCarry = 2;
            }
            isRiderFound = TRUE;
        } else {
            mRiderCarry = -1;
        }
    } else if (FindMatchingObject(&unusedDistance) == NULL) {
        mStep = isRiderFound;
    }
    if (isRiderFound != 0) {
        mWasRiderAbsent = 0;
    } else {
        mWasRiderAbsent = 1;
    }
}

void WTurntable::SetState(s32 state) {
    mState = state;
    mStateFunc = gStateAdvanceFuncs[state];
    mEnterPending = 1;
}

void WTurntable::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gStateEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
    s32 flagIndex = mSecondFlagHandle - 1;
    u64 flagMask = (u64) 1 << flagIndex;
    if ((gFlags & flagMask) != 0) {
        gFlags = gFlags & ~flagMask;
    }
}

s32 WTurntable::ComputeSineFactor(s32 amplitude, s32 angle) {
    s16 shiftedAngle = angle - 0x4000;
    if (shiftedAngle >= -0x4000 && shiftedAngle <= 0x4000) {
        return (MUL_FIXED12_ROUNDED(amplitude, FX_CosIdx((u16) shiftedAngle)) >> 7) + 0x1000;
    }
    s16 shiftedAngleOutsideRange = angle - 0x4000;
    s32 factor =
        (MUL_FIXED12_ROUNDED(amplitude, FX_CosIdx((u16) shiftedAngleOutsideRange)) >> 8) + 0x1000;
    if (factor < 0x800) {
        factor = 0x800;
    }
    return factor;
}

SlotPlayer *WTurntable::FindMatchingObject(s32 *outValue) {
    LineAttachment *listEntry = mLine.mFirstRider;
    while (listEntry != NULL) {
        SlotPlayer *object = (SlotPlayer *) listEntry->mOwner;
        if (IsNotSlotPlayerGroup(object) == 0) {
            if (mUnk_5db == 0) {
                if (outValue != NULL) {
                    *outValue = listEntry->mLineDistance;
                }
            } else if (outValue != NULL) {
                PlaneVector offsetToRider;
                Vector *riderPositionPtr = &object->mPos;
                Vector riderPosition = *riderPositionPtr;
                offsetToRider.mX = riderPosition.x - mPos.x;
                offsetToRider.mY = riderPosition.y - mPos.y;
                *outValue = offsetToRider.ComputeLength();
            }
            return object;
        }
        listEntry = listEntry->mNextObject;
    }
    return NULL;
}

BOOL LoadWTurntableNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_TURNTABLE_NSBMD, 0);
    return TRUE;
}

void WTurntable::SetCallbackUser(void *callbackUser) {
    mWTurntableNsbmd.mRenderObject.mPtrUser = callbackUser;
}

void ApplyNodeAngles(NNSG3dRS *nodeCallbackState) {
    WTurntable *turntable = (WTurntable *) nodeCallbackState->mRenderObj->mPtrUser;
    if (nodeCallbackState->mC[1] == 2) {
        nodeCallbackState->mJntAnmResult->mFlag = nodeCallbackState->mJntAnmResult->mFlag & ~2;
        WriteRotationMatrixZ(&gScratchMatrix, turntable->mFirstNodeAngle.mAngleZ);
        ConcatRotationMatrixY(&gScratchMatrix, turntable->mFirstNodeAngle.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, turntable->mFirstNodeAngle.mAngleX);
        CopyMatrix(gScratchMatrix.mAxes.mElements, nodeCallbackState->mJntAnmResult->mRot.mElements);
    }
    if (nodeCallbackState->mC[1] == 3) {
        nodeCallbackState->mJntAnmResult->mFlag = nodeCallbackState->mJntAnmResult->mFlag & ~2;
        WriteRotationMatrixZ(&gScratchMatrix, turntable->mSecondNodeAngle.mAngleZ);
        ConcatRotationMatrixY(&gScratchMatrix, turntable->mSecondNodeAngle.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, turntable->mSecondNodeAngle.mAngleX);
        CopyMatrix(gScratchMatrix.mAxes.mElements, nodeCallbackState->mJntAnmResult->mRot.mElements);
    }
}

void WTurntable::SetNodeCallback(NNSG3dSbcCallBackFunc nodeCallback) {
    mWTurntableNsbmd.SetRenderObjectCallback(nodeCallback, NULL, 6, 2);
}

void WTurntable::ComputeJointPos() {
    MtxFx43 nodeMatrix;
    mWTurntableNsbmd.TryGetNodeMatrix(3, &nodeMatrix);
    Vec3 jointOffset = gJointOffset;
    MTX_MultVec43(&jointOffset, &nodeMatrix, &mJointPos);
}

s32 WTurntable::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mWTurntableNsbmd.mDrawMatrix = gScratchMatrix;
    mWTurntableNsbmd.DrawWithScale(&mScale);
    ComputeJointPos();
    return TRUE;
}

s32 WTurntable::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    SetNodeCallback(ApplyNodeAngles);
    SetCallbackUser(this);
    mFirstNodeAngle.mAngleX = 0;
    mFirstNodeAngle.mAngleY = 0;
    mFirstNodeAngle.mAngleZ = -0x4000;
    mSecondNodeAngle.mAngleX = 0;
    mSecondNodeAngle.mAngleY = 0;
    mSecondNodeAngle.mAngleZ = 0;
    mPos.z = 0xc0000;
    WTurntableCreationView creationView;
    creationView.mWord = mCreationParam;
    mWasRiderAbsent = 1;
    SetState(WTURNTABLE_STATE_FIND_OBJECT);
    mPos.x = mPos.x + 0x8000;
    mFacing = (u8) creationView.mFields.mFacingBits & 1;
    mRotation.mAngleY = gAngleBySide[mFacing];
    mRotation.mAngleZ = 0;
    mLine.SetupFromArgs(this, 0, 0x1000, 0, 0x8000, -0x8000, 0, 0, &mScale);
    mLine.AddToList();
    mPendingReactions = 1;
    mEndBoundsSize.mX = 0x200;
    mEndBoundsSize.mY = 0x200;
    mViewBoundsSize.mX = 0x200;
    mViewBoundsSize.mY = 0x200;
    return TRUE;
}

WTurntableFn gStateEnterFuncs[4];
WTurntableFn gStateAdvanceFuncs[4];

struct Init {
    Init() {
        const WTurntableFn &advanceRotateNodesAndFlipAfterFindObject = &WTurntable::AdvanceRotateNodesAndFlip;
        const WTurntableFn &enterRotateNodesAndFlipAfterFindObject = &WTurntable::EnterRotateNodesAndFlip;
        const WTurntableFn &advanceFindAfterObjectGone = &WTurntable::AdvanceFindAfterObjectGone;
        const WTurntableFn &enterFindAfterObjectGone = &WTurntable::EnterFindAfterObjectGone;
        const WTurntableFn &advanceRotateNodesAndFlipAfterObjectGone = &WTurntable::AdvanceRotateNodesAndFlip;
        const WTurntableFn &advanceFindObject = &WTurntable::AdvanceFindObject;
        const WTurntableFn &enterRotateNodesAndFlipAfterObjectGone = &WTurntable::EnterRotateNodesAndFlip;
        const WTurntableFn &enterFindObject = &WTurntable::EnterFindObject;
        gStateEnterFuncs[WTURNTABLE_STATE_FIND_OBJECT] = enterFindObject;
        gStateEnterFuncs[WTURNTABLE_STATE_ROTATE_AFTER_FIND] = enterRotateNodesAndFlipAfterFindObject;
        gStateEnterFuncs[WTURNTABLE_STATE_FIND_AFTER_GONE] = enterFindAfterObjectGone;
        gStateEnterFuncs[WTURNTABLE_STATE_ROTATE_AFTER_GONE] = enterRotateNodesAndFlipAfterObjectGone;
        gStateAdvanceFuncs[WTURNTABLE_STATE_FIND_OBJECT] = advanceFindObject;
        gStateAdvanceFuncs[WTURNTABLE_STATE_ROTATE_AFTER_FIND] = advanceRotateNodesAndFlipAfterFindObject;
        gStateAdvanceFuncs[WTURNTABLE_STATE_FIND_AFTER_GONE] = advanceFindAfterObjectGone;
        gStateAdvanceFuncs[WTURNTABLE_STATE_ROTATE_AFTER_GONE] = advanceRotateNodesAndFlipAfterObjectGone;
    }
};


static Init sInit;

const s16 gAnglePerFrameBySide[2] = {0x200, -0x200};
const Vec3 gJointOffset = {-0x10000, 0xa000, 0};
s16 gAngleBySide[2] = {0, -0x8000};
ProcessKindRecord gWTurntableRecord = {{CreateWTurntable, 0xd2, 0x100}, LoadWTurntableNsbmd};
