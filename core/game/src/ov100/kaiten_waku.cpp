#include "ov100/kaiten_waku.h"
#include "fixed12.h"
#include "autoload_2/process_create_delete.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov100/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "neighbor_slope_rules.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL IsRotationAngleEqual(s32 value, s32 comparisonValue) {
    return value == comparisonValue;
}

Process *CreateKaitenWaku(void) {
    return new KaitenWaku();
}

Process *CreateKaitenAmi(void) {
    return new KaitenAmi();
}

BOOL KaitenWaku::TryPassExecuteGate() {
    if (ColliderObject::TryPassExecuteGate() == 0 ||
        ((gIsExecuteHoldActive | mIsExecuteHoldLatched) != 0 && mIsExecuteHoldSkipped == 0)) {
        mContactObjectCount = 0;
    }
    return ReactiveObject::TryPassExecuteGate();
}

void FlagKaitenWakuContact(Collider *wakuCollider, Collider *otherCollider) {
    KaitenWaku *waku;
    SlotPlayer *otherOwner = (SlotPlayer *) otherCollider->mOwner;
    waku = (KaitenWaku *) wakuCollider->mOwner;
    if (otherOwner->mGroup == 1) {
        if (wakuCollider->DoesContainCollider(&otherOwner->mCollider) == 0) {
            return;
        }
        s8 ownerSlot = otherOwner->mOwnerSlot;
        waku->mContactSlots[ownerSlot] = ownerSlot;
        if (waku->mIsTriggered != 0) {
            return;
        }
        if (otherOwner->IsNetOrPeaPlantWaitElseSetFlag() == 0) {
            return;
        }
        s32 horizontalOffset = otherOwner->mPos.x - waku->mPos.x;
        if (IsRotationAngleEqual(otherOwner->mRotationAngle, 0x8000) == 0) {
            if (horizontalOffset >= 0) {
                waku->mDirection = 1;
            } else {
                waku->mDirection = 0;
            }
        } else {
            if (horizontalOffset >= 0) {
                waku->mDirection = 0;
            } else {
                waku->mDirection = 1;
            }
        }
        waku->mIsTriggered = 1;
        gIsKaitenWakuTriggered = 1;
    } else if (otherOwner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if (wakuCollider->DoesContainCollider(otherCollider) == 0) {
            return;
        }
        ReactiveObject *contactObject = (ReactiveObject *) otherCollider->mOwner;
        if (contactObject->mKindNumber == PROCESS_KIND_NET_NOKONOKO ||
            contactObject->mKindNumber == PROCESS_KIND_BILIKYU) {
            waku->mContactObjectIds[waku->mContactObjectCount] = contactObject->mId;
            waku->mContactObjectCount++;
        }
    }
}

BOOL LoadKaitenWakuFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_WAKU_S_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KUROWAKU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KAITEN_WAKU_NSBMD, 0);
    LoadIKaitenAmiNsbtx();
    return TRUE;
}

BOOL KaitenWaku::SetCurrentFunc(KaitenWakuFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

KaitenWakuFn gKaitenWakuHandler = &KaitenWaku::AdvanceUntilTriggered;
KaitenWakuFn gFlipFuncEntry = &KaitenWaku::AdvanceFlip;

void KaitenWaku::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gKaitenWakuHandler);
    }
    (this->*(*mCurrentFuncEntry))();
}

void KaitenWaku::AttachPlayer(s32 slot) {
    SlotPlayer *player = GetObjectBySlot(slot);
    player->StartRotationAroundPoint(&mPos);
    mPlayerOffsetX[slot] = player->mPos.x - mPos.x;
    mPlayerOffsetY[slot] = player->mPos.y - mPos.y;
    mPlayerOffsetZ[slot] = player->mPos.z - mPos.z;
    mIsPlayerAttached[slot] = 1;
}

void KaitenWaku::StartFlip() {
    if (mIsTriggered == 0) {
        return;
    }
    if (mContactSlots[0] != -1) {
        AttachPlayer(0);
    }
    if (mContactSlots[1] != -1) {
        AttachPlayer(1);
    }
    s32 carriedCount = 0;
    for (s32 clearIndex = 0; clearIndex < 16; clearIndex++) {
        mCarriedObjectIds[clearIndex] = carriedCount;
    }
    for (s32 contactIndex = 0; contactIndex < 16; contactIndex++) {
        if (mContactObjectIds[contactIndex] != 0) {
            ReactiveObject *carriedObject = (ReactiveObject *) FindObjectById(mContactObjectIds[contactIndex]);
            if (carriedObject != NULL) {
                mCarriedObjectIds[carriedCount] = mContactObjectIds[contactIndex];
                s32 depthIndex = 0;
                if (carriedObject->mKindNumber == PROCESS_KIND_BILIKYU) {
                    depthIndex = 1;
                }
                if (carriedObject->mDepthIndex != 0) {
                    carriedObject->mPos.z = -gCarriedDepths[depthIndex];
                } else {
                    carriedObject->mPos.z = gCarriedDepths[depthIndex];
                }
                mCarriedOffsetX[carriedCount] = carriedObject->mPos.x - mPos.x;
                mCarriedOffsetY[carriedCount] = carriedObject->mPos.y - mPos.y;
                mCarriedOffsetZ[carriedCount] = carriedObject->mPos.z - mPos.z;
                mCarriedAngleY[carriedCount] = carriedObject->mRotation.mAngleY;
                carriedObject->EnterState4AndClearContactHandler();
                carriedCount++;
            }
        }
    }
    mRotationCenter.x = mPos.x;
    mRotationCenter.y = mPos.y;
    mRotationCenter.z = mPos.z;
    SetCurrentFunc(&gFlipFuncEntry);
}

s32 KaitenWaku::GetPerspectiveScale(s32 offset, s16 angle) {
    s32 sineProduct = MUL_FIXED12_ROUNDED(offset, FX_SinIdx((u16) (s16) -angle));
    s32 scale = (sineProduct >> 8) + 0x1000;
    if (scale > 0x1000) {
        scale = (sineProduct >> 7) + 0x1000;
    }
    return scale;
}

BOOL KaitenWaku::AdvanceUntilTriggered() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mIsTriggered = 0;
        mIsPlayerAttached[0] = 0;
        mIsPlayerAttached[1] = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        StartFlip();
    }
    return TRUE;
}

void KaitenWaku::UpdateCarriedObject(s32 angle, s32 carriedIndex) {
    ReactiveObject *carriedObject = (ReactiveObject *) FindObjectById(mCarriedObjectIds[carriedIndex]);
    if (carriedObject == NULL) {
        return;
    }
    carriedObject->mRotation.mAngleY = angle + mCarriedAngleY[carriedIndex];
    if (mIsStripKind != 0) {
        Vector carriedOffset(mCarriedOffsetX[carriedIndex], mCarriedOffsetY[carriedIndex],
                             mCarriedOffsetZ[carriedIndex]);
        Vector rotatedOffset;
        mStrip.ProjectRotatedPoint(&carriedOffset, &rotatedOffset);
        carriedObject->mPos.x = mRotationCenter.x + rotatedOffset.x;
        carriedObject->mPos.y = mRotationCenter.y + rotatedOffset.y;
        carriedObject->mPos.z = mRotationCenter.z + rotatedOffset.z;
        s32 scale = GetPerspectiveScale(mCarriedOffsetX[carriedIndex], mRotation.mAngleY);
        carriedObject->mScale.x = scale;
        carriedObject->mScale.y = scale;
        carriedObject->mScale.z = scale;
    } else {
        s32 tableIndex = (u16) angle >> 4;
        s32 sineValue = FX_SinCosTable_[tableIndex * 2];
        s32 cosineValue = FX_SinCosTable_[tableIndex * 2 + 1];
        s32 offsetHorizontal = mCarriedOffsetX[carriedIndex];
        s32 offsetDepth = mCarriedOffsetZ[carriedIndex];
        s32 sineHorizontal = ((s64) sineValue * offsetHorizontal + 0x800) >> 12;
        s32 cosineHorizontal = ((s64) cosineValue * offsetHorizontal + 0x800) >> 12;
        s32 sineDepth = ((s64) sineValue * offsetDepth + 0x800) >> 12;
        s32 cosineDepth = ((s64) cosineValue * offsetDepth + 0x800) >> 12;
        carriedObject->mPos.x = mRotationCenter.x + (cosineHorizontal + sineDepth);
        carriedObject->mPos.z = mRotationCenter.z + (cosineDepth - sineHorizontal);
        s32 scale = GetPerspectiveScale(offsetHorizontal, mRotation.mAngleY);
        carriedObject->mScale.x = scale;
        carriedObject->mScale.y = scale;
        carriedObject->mScale.z = scale;
    }
}

void KaitenWaku::UpdateCarriedObjects(s32 angle) {
    for (s32 carriedIndex = 0; carriedIndex < 16; carriedIndex++) {
        if (mCarriedObjectIds[carriedIndex] == 0) {
            return;
        }
        UpdateCarriedObject(angle, carriedIndex);
    }
}

void KaitenWaku::EndCarry(s32 angle) {
    for (s32 carriedIndex = 0; carriedIndex < 16; carriedIndex++) {
        if (mCarriedObjectIds[carriedIndex] != 0) {
            ReactiveObject *carriedObject = (ReactiveObject *) FindObjectById(mCarriedObjectIds[carriedIndex]);
            if (carriedObject != NULL) {
                carriedObject->mRotation.mAngleY = angle + mCarriedAngleY[carriedIndex];
                carriedObject->EnterNormalStateAndFlipDepthFacing();
            }
        }
    }
    gIsKaitenWakuTriggered = 0;
}

void KaitenWaku::UpdatePlayerPositions() {
    Vector projected;
    Vector offset;
    if (mIsStripKind != 0) {
        if (mIsPlayerAttached[0] != 0) {
            offset.x = mPlayerOffsetX[0];
            offset.y = mPlayerOffsetY[0];
            offset.z = mPlayerOffsetZ[0];
            mStrip.ProjectRotatedPoint(&offset, &projected);
            projected.x += mRotationCenter.x;
            projected.y += mRotationCenter.y;
            projected.z += mRotationCenter.z;
            (GetObjectBySlot(0))
                ->PlaceAtPositionWithAngle(mFlipAngle, GetPerspectiveScale(mPlayerOffsetX[0], mRotation.mAngleY),
                                           &projected);
        }
        if (mIsPlayerAttached[1] != 0) {
            offset.x = mPlayerOffsetX[1];
            offset.y = mPlayerOffsetY[1];
            offset.z = mPlayerOffsetZ[1];
            mStrip.ProjectRotatedPoint(&offset, &projected);
            projected.x += mRotationCenter.x;
            projected.y += mRotationCenter.y;
            projected.z += mRotationCenter.z;
            (GetObjectBySlot(1))
                ->PlaceAtPositionWithAngle(mFlipAngle, GetPerspectiveScale(mPlayerOffsetX[1], mRotation.mAngleY),
                                           &projected);
        }
    } else {
        if (mIsPlayerAttached[0] != 0) {
            (GetObjectBySlot(0))
                ->PlaceRotatedAroundCenter(mFlipAngle, GetPerspectiveScale(mPlayerOffsetX[0], mRotation.mAngleY), 0);
        }
        if (mIsPlayerAttached[1] != 0) {
            (GetObjectBySlot(1))
                ->PlaceRotatedAroundCenter(mFlipAngle, GetPerspectiveScale(mPlayerOffsetX[1], mRotation.mAngleY), 0);
        }
    }
}

void KaitenWaku::EndPlayerRotations() {
    if (mIsPlayerAttached[0] != 0) {
        (GetObjectBySlot(0))->StopRotationAroundPoint(mFlipAngle);
    }
    if (mIsPlayerAttached[1] != 0) {
        (GetObjectBySlot(1))->StopRotationAroundPoint(mFlipAngle);
    }
}

BOOL KaitenWaku::AdvanceFlip() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mFlipAngle = 0;
        mAngleTraveled = 0;
        if (mIsStripKind != 0) {
            StartSoundId(SE_OBJ_FENCE_TURN_L, &mPos);
        } else {
            StartSoundId(SE_OBJ_FENCE_TURN_S, &mPos);
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mIsStripKind != 0) {
            mFlipAngle += gKaitenAmiRotationSteps[mDirection];
            mRotation.mAngleY += gKaitenAmiRotationSteps[mDirection];
            s16 rotationStepMagnitude = gKaitenAmiRotationSteps[mDirection];
            if (rotationStepMagnitude < 0) {
                rotationStepMagnitude = -rotationStepMagnitude;
            }
            mAngleTraveled += rotationStepMagnitude;
        } else {
            mFlipAngle += gKaitenWakuRotationSteps[mDirection];
            mRotation.mAngleY += gKaitenWakuRotationSteps[mDirection];
            s16 rotationStepMagnitude = gKaitenWakuRotationSteps[mDirection];
            if (rotationStepMagnitude < 0) {
                rotationStepMagnitude = -rotationStepMagnitude;
            }
            mAngleTraveled += rotationStepMagnitude;
        }
        if (mIsStripKind != 0) {
            mStrip.mAngle = mFlipAngle;
        }
        UpdatePlayerPositions();
        UpdateCarriedObjects(mFlipAngle);
        BOOL isFlipDone = FALSE;
        if (mIsStripKind != 0) {
            s16 flipAngleMagnitude = mFlipAngle;
            if (flipAngleMagnitude < 0) {
                flipAngleMagnitude = -flipAngleMagnitude;
            }
            if ((u16) flipAngleMagnitude >= 0x8000) {
                isFlipDone = 1;
            }
        } else {
            if ((u32) mAngleTraveled >= 0x8000) {
                isFlipDone = 1;
            }
        }
        if (isFlipDone != FALSE) {
            mFlipAngle = -ANGLE_HALF_TURN;
            mAngleTraveled = 0;
            EndPlayerRotations();
            EndCarry(mFlipAngle);
            s16 angleYMagnitude = mRotation.mAngleY;
            if (angleYMagnitude < 0) {
                angleYMagnitude = -angleYMagnitude;
            }
            if (angleYMagnitude >= 0x4000) {
                mRotation.mAngleY = -ANGLE_HALF_TURN;
            } else {
                mRotation.mAngleY = 0;
            }
            SetCurrentFunc(&gKaitenWakuHandler);
        }
    }
    return TRUE;
}

BOOL KaitenWaku::TryCreateModelsOrLocateTexture() {
    if (mIsStripKind == 0) {
        if (mIWakuSNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_WAKU_S_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
        if (mBackModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_KUROWAKU_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else {
        if (mBackModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_KAITEN_WAKU_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
        if (mStrip.mTextureHolder.TryLocateIKaitenAmiTexture() == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 KaitenWaku::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_KAITEN_AMI) {
        mIsStripKind = 1;
    } else {
        mIsStripKind = 0;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (mIsStripKind == 0) {
        mCollider.SetupCollider(this, &gKaitenWakuColliderParams, COLLIDER_DEPTH_FILTER_ANY);
    } else {
        mStrip.InitWithAngle(0);
        mCollider.SetupCollider(this, &gKaitenAmiColliderParams, COLLIDER_DEPTH_FILTER_ANY);
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0;
    mBackPos.x = mPos.x;
    mBackPos.y = mPos.y;
    mBackPos.z = mPos.z;
    mBackPos.z -= 0x4000;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mIsPlayerAttached[0] = 0;
    mIsPlayerAttached[1] = 0;
    mIsTriggered = 0;
    mContactObjectCount = 0;
    mCollider.AddToColliderList();
    SetCurrentFunc(&gKaitenWakuHandler);
    return TRUE;
}

s32 KaitenWaku::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    if (mIsStripKind != 0) {
        mStrip.UpdateStripVertices();
    }
    RequestEndIfOutOfBounds(0);
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    for (s32 contactIndex = 0; contactIndex < 16; contactIndex++) {
        mContactObjectIds[contactIndex] = 0;
    }
    mContactObjectCount = 0;
    return TRUE;
}

s32 KaitenWaku::DrawObject() {
    Vector drawPos;
    s8 slot = (GetCurrentSlotObject())->mOwnerSlot;
    if (mIsStripKind != 0) {
        mStrip.FlushAndDrawStrip(&mPos);
    } else {
        drawPos.x = mPos.x;
        drawPos.y = mPos.y;
        drawPos.z = mPos.z;
        if (gZoom[slot] != gPrevZoom[slot]) {
            drawPos.x += 0x1000;
            drawPos.y -= 0x1000;
        }
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
        mIWakuSNsbmd.mDrawMatrix = gScratchMatrix;
        mIWakuSNsbmd.DrawWithScale(&mScale);
    }
    drawPos.x = mBackPos.x;
    drawPos.y = mBackPos.y;
    drawPos.z = mBackPos.z;
    if (gZoom[slot] != gPrevZoom[slot]) {
        drawPos.x += 0x1000;
        drawPos.y -= 0x1000;
    }
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    mBackModel.mDrawMatrix = gScratchMatrix;
    mBackModel.DrawWithScale(&mScale);
    return TRUE;
}

void KaitenWaku::NotifyEndRequested() {}

s32 KaitenWaku::Release() {
    return TRUE;
}

const s16 gKaitenWakuRotationSteps[2] = {0x600, -0x600};
const s16 gKaitenAmiRotationSteps[2] = {0x200, -0x200};
const s32 gCarriedDepths[2] = {0x7000, 0x14000};
const ColliderParams gKaitenWakuColliderParams = {0, -0x4000, 0x12000, 0x12000, 4,
                                                  0, 0x13,    0,       0,       FlagKaitenWakuContact};
const ColliderParams gKaitenAmiColliderParams = {0, 0, 0x60000, 0x20000, 4, 0, 0x13, 0, 0, FlagKaitenWakuContact};
ProcessKindRecord gKaitenAmiRecord = {{CreateKaitenAmi, 0x30, 0x3e}, LoadKaitenWakuFiles};
ProcessKindRecord gKaitenWakuRecord = {{CreateKaitenWaku, 0x2f, 0x3d}, LoadKaitenWakuFiles};
