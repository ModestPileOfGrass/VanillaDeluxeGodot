#include "coop.h"  // PORT: coop
#include "ov071/balloon_teresa.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "neighbor_slope_rules.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/main_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"
#include "main/sub_screen_animation.h"
#include "ov071/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/display_and_geometry_init.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "main/rect_records.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mKind: how this Balloon Teresa is drawn and which condition it follows.
#define BALLOON_TERESA_KIND_IMAGE 0
#define BALLOON_TERESA_KIND_MODEL 1
#define BALLOON_TERESA_KIND_MODEL_SHRINK_ON_FLAG 2
#define BALLOON_TERESA_KIND_MODEL_SMALL 3

// mSequenceKind: which image sequence AdvanceImageSequence plays.
#define BALLOON_TERESA_SEQUENCE_KIND_NORMAL 0
#define BALLOON_TERESA_SEQUENCE_KIND_ROTATE 1
#define BALLOON_TERESA_SEQUENCE_KIND_FIXED_IMAGE 2

// mStopKind: why the approach stopped moving.
#define BALLOON_TERESA_STOP_KIND_NONE 0
#define BALLOON_TERESA_STOP_KIND_STOPPED 1
#define BALLOON_TERESA_STOP_KIND_TARGET_OFF_RECT 2

const s16 gRotationPerCallSlow[] = {0x100, -0x100};
const s16 gRotationLimitSlow[] = {0x2000, -0x2000};
const s16 gRotationPerCallFast[] = {0x400, -0x400};
const s16 gRotationLimitFast[] = {0x2000, -0x2000};
const u16 gImageSequenceNormal[] = {0, 1, 2, 1};
BalloonTeresaFn gBalloonTeresaDefaultFuncEntry = &BalloonTeresa::AdvanceApproachSlotObject;
const u16 gImageSequenceRotate[] = {4, 5, 6, 0, 6, 5, 4, 0};
const ColliderParams gBalloonTeresaColliderParams = {0, 0x7000, 0x12000, 0x12000, 4,
                                                     0, 0x83,   4,       0,       ResolveEnemyOrPlayerContact};
const s32 gTargetOffsetByIndex[] = {0, 0x8000, 0x10000, -0x8000, 0xc000, -0x10000, 0x8000, -0x4000};
const s32 gMaxSpeedVertical[] = {0xa00, -0xa00, 0x1400, -0x1400, 0x800, -0x800, 0x3000, -0x3000, 0x600, -0x600};
const s32 gAccelPerCallHorizontal[] = {0x20, -0x20, 0x80, -0x80, 0xc0, -0xc0, 0x100, -0x100, 0x20, -0x20};
const s32 gAccelPerCallHorizontalDiagonal[] = {0x20, -0x20, 0x80, -0x80, 0xc0, -0xc0, 0x100, -0x100, 0x20, -0x20};
const s32 gMaxSpeedHorizontal[] = {0xa00, -0xa00, 0x1400, -0x1400, 0x1000, -0x1000, 0x1000, -0x1000, 0x600, -0x600};
const s32 gMaxSpeedHorizontalDiagonal[] = {0xa00, -0xa00, 0x1400, -0x1400, 0xc00, -0xc00, 0xc00, -0xc00, 0x600, -0x600};
const s32 gAccelPerCallVertical[] = {0x20, -0x20, 0x80, -0x80, 0x40, -0x40, 0x100, -0x100, 0x20, -0x20};
ProcessKindRecord gBalloonTeresaRecord = {{CreateBalloonTeresa, 0x29, 0x37}, LoadBalloonTeresaObjVramFiles};
ProcessKindRecord gModelBalloonTeresaRecord = {{CreateModelBalloonTeresa, 0x2a, 0x38}, LoadBalloonTeresaFiles};
BalloonTeresaFn gBalloonTeresaShrinkFuncEntry = &BalloonTeresa::AdvanceShrinkOnFlag;
BalloonTeresaFn gBalloonTeresaGrowFuncEntry = &BalloonTeresa::AdvanceGrowWhileApproaching;

Process *CreateBalloonTeresa(void) {
    return new BalloonTeresa;
}

Process *CreateModelBalloonTeresa(void) {
    return new ModelBalloonTeresa;
}

BOOL LoadBalloonTeresaFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BALLOON_TERESA_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BALLOON_TERESA_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BALLOON_TERESA_NSBTP, 0);
    return TRUE;
}

BOOL LoadBalloonTeresaObjVramFiles(void) {
    LoadFileTableToObjVramOnce(22);
    return TRUE;
}

BOOL BalloonTeresa::SetCurrentFunc(BalloonTeresaFn *newFuncEntry) {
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

void BalloonTeresa::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gBalloonTeresaDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void BalloonTeresa::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    BalloonTeresa *colliderOwner = (BalloonTeresa *) collider->mOwner;
    if (reactiveObject->IsAnyInvulnerableTimerRunning()) {
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    if (colliderOwner->mUsesModel != 0) {
        return;
    }
    if (coop_rules_slots() == 1) {
        mReflectTimer = 2;
    }
}

void BalloonTeresa::AdvanceImageSequence() {
    if (mSequenceKind == BALLOON_TERESA_SEQUENCE_KIND_NORMAL) {
        mImageShownFrames = mImageShownFrames + 1;
        if (mImageShownFrames >= 8) {
            mImageShownFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 4) {
                mSequenceIndex = 0;
            }
        }
        mImageIndex = gImageSequenceNormal[mSequenceIndex];
    } else if (mSequenceKind == BALLOON_TERESA_SEQUENCE_KIND_ROTATE) {
        if (mRotateTimer != 0) {
            return;
        }
        mImageShownFrames = mImageShownFrames + 1;
        if (mImageShownFrames >= 2) {
            mImageShownFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 3) {
                mSequenceIndex = 0;
                mIsRotating = 0;
                mFacing = mFacing ^ 1;
                mImageIndex = gImageSequenceNormal[mSequenceIndex];
                mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_NORMAL;
                return;
            }
        }
        mImageIndex = gImageSequenceRotate[mSequenceIndex + (u8) (mFacing << 2)];
    } else {
        mImageIndex = 3;
    }
}

void BalloonTeresa::SkipApproachIfSeqVariablePositive() {
    if (gSeqVariables[2] > 0) {
        mIsApproachSkipped = 1;
        mUnk_58c = 0;
        mUnk_590 = 0;
    }
}

BOOL BalloonTeresa::IsInsideViewBounds() {
    BoundsRect boundsRect;
    boundsRect.mOffsetX = mBoundsOffset.mX << 12;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = mViewBoundsSize.mX << 11;
    boundsRect.mHalfHeight = mViewBoundsSize.mY << 11;
    return IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0;
}

BOOL BalloonTeresa::TryFinishRotation() {
    if (mIsRotating != 0) {
        if (mKind == BALLOON_TERESA_KIND_MODEL) {
            if (AdvanceRotationToLimit(gRotationLimitFast, gRotationPerCallFast) != 0) {
                mIsRotating = 0;
                return TRUE;
            }
        } else {
            if (AdvanceRotationToLimit(gRotationLimitSlow, gRotationPerCallSlow) != 0) {
                mIsRotating = 0;
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL BalloonTeresa::IsObjectInConfineRect(WorldObject *object) {
    return IsObjectInRect(object, mConfineRectId) != 0;
}

BOOL BalloonTeresa::TryClampPosIntoConfineRect() {
    s32 zoneRect[4];
    if (IsObjectInRect(this, mConfineRectId) == 0) {
        FindZoneRectById(mConfineRectId, zoneRect);
        s32 zoneRectRight = zoneRect[0] + zoneRect[2];
        s32 zoneRectBottom = zoneRect[1] - zoneRect[3];
        if (zoneRect[1] <= mPos.y) {
            mPos.y = zoneRect[1];
        }
        if (mPos.y <= zoneRectBottom) {
            mPos.y = zoneRectBottom;
        }
        if (zoneRect[0] >= mPos.x) {
            mPos.x = zoneRect[0];
        }
        if (zoneRect[0] >= zoneRectRight) {
            mPos.x = zoneRect[0];
        }
        return TRUE;
    }
    return FALSE;
}

void BalloonTeresa::UpdateGrowEmitters() {
    s32 scaleAboveMin = (mScale.x - 0xc00) >> 4;
    s16 emitterParamA = scaleAboveMin * 18 + 0x4400;
    s16 emitterParamB = scaleAboveMin * 25 + 0x6000;
    if (mFacing == FACING_RIGHT) {
        mFirstGrowEmitterHandle =
            KeepOrAddEmitterEntry(mFirstGrowEmitterHandle, 12, mGrowEmitterPos, NULL, NULL, &emitterParamA, NULL);
        mSecondGrowEmitterHandle =
            KeepOrAddEmitterEntry(mSecondGrowEmitterHandle, 13, mGrowEmitterPos, NULL, NULL, &emitterParamB, NULL);
    } else {
        mThirdGrowEmitterHandle =
            KeepOrAddEmitterEntry(mThirdGrowEmitterHandle, 14, mGrowEmitterPos, NULL, NULL, &emitterParamA, NULL);
        mFourthGrowEmitterHandle =
            KeepOrAddEmitterEntry(mFourthGrowEmitterHandle, 15, mGrowEmitterPos, NULL, NULL, &emitterParamB, NULL);
    }
}

void BalloonTeresa::UpdateShrinkEmitters() {
    s32 scaleAboveMin = (mScale.x - 0xc00) >> 4;
    s16 emitterParamA = scaleAboveMin * 42 + 0x3000;
    s16 emitterParamB = scaleAboveMin * 11 + 0x990;
    if (mFacing == FACING_RIGHT) {
        mFirstShrinkEmitterHandle = KeepOrAddEmitterEntryEx(mFirstShrinkEmitterHandle, 0x11, mShrinkEmitterPos, NULL,
                                                            NULL, &emitterParamA, &emitterParamB, NULL);
    } else {
        mSecondShrinkEmitterHandle = KeepOrAddEmitterEntryEx(mSecondShrinkEmitterHandle, 0x12, mShrinkEmitterPos, NULL,
                                                             NULL, &emitterParamA, &emitterParamB, NULL);
    }
}

void BalloonTeresa::UpdateShrinkSound() {
    mGrowSoundTimer = 0;
    if (mShrinkSoundTimer != 0) {
        mShrinkSoundTimer--;
    }
    if (mShrinkSoundTimer != 0) {
        return;
    }
    mShrinkSoundTimer = 8;
    StartSoundId(SE_EMY_FO_CHASE, &mPos);
}

void BalloonTeresa::UpdateGrowSound() {
    mShrinkSoundTimer = 0;
    if (mGrowSoundTimer != 0) {
        mGrowSoundTimer--;
    }
    if (mGrowSoundTimer != 0) {
        return;
    }
    if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) != 0x4000) {
        return;
    }
    StartSoundId(SE_EMY_FO_GLOW_UP, &mPos);
    mGrowSoundTimer = 3;
}

BOOL BalloonTeresa::AdvanceTowardSlotObject() {
    s32 slotObjectPosX;
    s32 slotObjectPosY;
    s32 slotObjectCenterOffsetY;
    s32 absDeltaYToTarget;
    u8 slotObjectFacing;
    BOOL result;
    s32 usesModel;
    s32 targetY;
    Vector *slotObjectPosPtr;
    SlotPlayer *nearestSlotObject;
    Vector *slotObjectCenterOffsetPtr;
    s32 slotObjectDeltaX;
    s32 deltaYToTarget;
    u8 nearestHorizontalSignBit;
    u8 horizontalTableIndex;
    u8 shouldAccelerateX;
    u8 targetFacing;
    u8 usesDiagonalTables;
    nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    slotObjectFacing = nearestSlotObject->mFacing;
    result = FALSE;
    slotObjectPosPtr = &nearestSlotObject->mPos;
    Vector slotObjectPos;
    slotObjectPos.x = slotObjectPosPtr->x;
    slotObjectPos.y = slotObjectPosPtr->y;
    slotObjectPos.z = slotObjectPosPtr->z;
    Vector slotObjectCenterOffset;
    slotObjectCenterOffsetPtr = &nearestSlotObject->mCenterOffset;
    slotObjectCenterOffset.x = slotObjectCenterOffsetPtr->x;
    slotObjectCenterOffset.y = slotObjectCenterOffsetPtr->y;
    slotObjectCenterOffset.z = slotObjectCenterOffsetPtr->z;
    usesModel = mUsesModel;
    slotObjectPosX = slotObjectPos.x;
    slotObjectPosY = slotObjectPos.y;
    slotObjectCenterOffsetY = slotObjectCenterOffset.y;
    if (usesModel == 0) {
        targetY = slotObjectPosY + slotObjectCenterOffsetY;
        targetY += gTargetOffsetByIndex[mTargetOffsetIndex];
    } else {
        targetY = slotObjectPosY + slotObjectCenterOffsetY;
        targetY -= 0x8000;
    }
    slotObjectDeltaX = (slotObjectPosX - mPos.x) >> 12;
    if ((slotObjectFacing ^ nearestHorizontalSignBit) == 0) {
        if (usesModel == 0 && mStopTimer != 0) {
            return FALSE;
        }
        targetFacing = 0;
        if (slotObjectDeltaX < 0) {
            targetFacing++;
        }
        if (mFacing != targetFacing) {
            if (mIsRotating == 0) {
                mIsRotating = 1;
                if (mUsesModel != 0) {
                    mFacing = mFacing ^ 1;
                } else {
                    mSequenceIndex = 0;
                    mImageShownFrames = 0;
                    mRotateTimer = 16;
                }
            }
        }
        if (mFirstTimer == 0 && mIsRotating == 0) {
            horizontalTableIndex = targetFacing + mSpeedTableIndex * 2;
            shouldAccelerateX = 0;
            usesDiagonalTables = 0;
            if (mKind == BALLOON_TERESA_KIND_MODEL && mVelocity.y != 0) {
                usesDiagonalTables = 1;
                if (targetFacing != 0) {
                    s32 diagonalMaxSpeedXLeft = gMaxSpeedHorizontalDiagonal[horizontalTableIndex];
                    if (mVelocity.x >= diagonalMaxSpeedXLeft) {
                        shouldAccelerateX++;
                    } else {
                        mVelocity.x = diagonalMaxSpeedXLeft;
                    }
                } else {
                    s32 diagonalMaxSpeedXRight = gMaxSpeedHorizontalDiagonal[horizontalTableIndex];
                    if (mVelocity.x <= diagonalMaxSpeedXRight) {
                        shouldAccelerateX++;
                    } else {
                        mVelocity.x = diagonalMaxSpeedXRight;
                    }
                }
                if (shouldAccelerateX != 0) {
                    mVelocity.x = mVelocity.x + gAccelPerCallHorizontalDiagonal[horizontalTableIndex];
                }
            }
            if (usesDiagonalTables == 0) {
                if (targetFacing != 0) {
                    s32 maxSpeedXLeft = gMaxSpeedHorizontal[horizontalTableIndex];
                    if (mVelocity.x >= maxSpeedXLeft) {
                        shouldAccelerateX++;
                    } else {
                        mVelocity.x = maxSpeedXLeft;
                    }
                } else {
                    s32 maxSpeedXRight = gMaxSpeedHorizontal[horizontalTableIndex];
                    if (mVelocity.x <= maxSpeedXRight) {
                        shouldAccelerateX++;
                    } else {
                        mVelocity.x = maxSpeedXRight;
                    }
                }
                if (shouldAccelerateX != 0) {
                    mVelocity.x = mVelocity.x + gAccelPerCallHorizontal[horizontalTableIndex];
                }
            }
        }
        deltaYToTarget = (targetY - (mPos.y + 0x8000)) >> 12;
        absDeltaYToTarget = deltaYToTarget < 0 ? -deltaYToTarget : deltaYToTarget;
        if (absDeltaYToTarget < 4) {
            mVelocity.y = 0;
        } else if (mFirstTimer == 0 && mIsRotating == 0) {
            u8 verticalDirectionBit = 0;
            if (deltaYToTarget < 0) {
                verticalDirectionBit++;
            }
            long verticalTableIndex = (u8) (verticalDirectionBit + mSpeedTableIndex * 2);
            u8 shouldAccelerateY = 0;
            if (verticalDirectionBit != 0) {
                s32 maxSpeedYDown = gMaxSpeedVertical[verticalTableIndex];
                if (mVelocity.y > maxSpeedYDown) {
                    shouldAccelerateY++;
                } else {
                    mVelocity.y = maxSpeedYDown;
                }
            } else {
                s32 maxSpeedYUp = gMaxSpeedVertical[verticalTableIndex];
                if (mVelocity.y < maxSpeedYUp) {
                    shouldAccelerateY++;
                } else {
                    mVelocity.y = maxSpeedYUp;
                }
            }
            if (shouldAccelerateY != 0) {
                mVelocity.y = mVelocity.y + gAccelPerCallVertical[verticalTableIndex];
            }
        }
        AdvancePosByVelocity();
    } else {
        result = TRUE;
    }
    return result;
}

void BalloonTeresa::UpdateScaleAndCollider(s32 scaleRequest) {
    if (mUsesModel != 0) {
        TryFinishRotation();
        if (mKind == BALLOON_TERESA_KIND_MODEL) {
            s32 scaleAction = 0;
            s32 noScaleAction = 0;
            if (scaleRequest == 0) {
                mUniformScale = mUniformScale - 0x40;
                scaleAction = 1;
                if (mUniformScale <= 0xc00) {
                    mUniformScale = 0xc00;
                    scaleAction = noScaleAction;
                }
            } else if (scaleRequest == 1) {
                mUniformScale = mUniformScale + 0x10;
                scaleAction = 2;
                if (mUniformScale >= 0x3000) {
                    mUniformScale = 0x3000;
                    scaleAction = noScaleAction;
                }
            }
            s32 uniformScale = mUniformScale;
            mScale.x = uniformScale;
            mScale.y = uniformScale;
            mScale.z = uniformScale;
            mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0x12000);
            mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0x12000);
            mColliderOffsetVertical = mNodeOffset.y;
            if (scaleAction == 1) {
                StartSoundIdUnlessRunning(SE_EMY_FO_FADE_AWAY, &mPos);
                if (mModel.mAnimationIndex != 1) {
                    mModel.StartAnimation(1, 0, 0x800, 0);
                    mBalloonTeresaNsbtp.StartAnimation(0, 0, 0x800, 0);
                }
                UpdateShrinkSound();
                UpdateShrinkEmitters();
            } else if (scaleAction == 2) {
                UpdateGrowSound();
                if (mModel.mAnimationIndex != 2) {
                    mModel.StartAnimation(2, 0, 0x800, 0);
                    mBalloonTeresaNsbtp.StartAnimation(1, 0, 0x800, 0);
                }
                UpdateGrowEmitters();
            } else {
                if (mModel.mAnimationIndex != 0) {
                    mModel.StartAnimation(0, 0, 0x800, 0);
                    mBalloonTeresaNsbtp.StartAnimation(0, 0, 0x800, 0);
                }
                if (mStopKind != BALLOON_TERESA_STOP_KIND_TARGET_OFF_RECT) {
                    if (mUniformScale == 0xc00) {
                        UpdateShrinkSound();
                    }
                }
            }
        }
    } else {
        mSineAngle = mSineAngle + 0x400;
        mSineOffset = MUL_FIXED12_ROUNDED(FX_SinIdx((u16) mSineAngle), 0x3000);
        mColliderOffsetVertical = MUL_FIXED12_ROUNDED(mSineOffset, mScale.y);
    }
    mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
    mCollider.mParams.mOffsetY = mColliderOffsetVertical;
    mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
    mCollider.mParams.mHalfHeight = mColliderSizeVertical;
}

void BalloonTeresa::UpdateApproachSlotObject() {
    u32 stopKind = BALLOON_TERESA_STOP_KIND_NONE;
    u32 scaleRequest = 0;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    Vector *slotObjectPosPtr = &nearestSlotObject->mPos;
    Vector slotObjectPos;
    slotObjectPos.x = slotObjectPosPtr->x;
    slotObjectPos.y = slotObjectPosPtr->y;
    slotObjectPos.z = slotObjectPosPtr->z;
    if (((slotObjectPos.x - mPos.x) >> 12) != 0) {
        if (AdvanceTowardSlotObject() == 0) {
            if (mUsesModel == 0) {
                if (mIsRotating != 0) {
                    if (mRotateTimer == 0) {
                        mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_ROTATE;
                    }
                } else {
                    if (mStopTimer != 0) {
                        mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_FIXED_IMAGE;
                    } else {
                        mSequenceKind = stopKind;
                    }
                }
                if (mStopTimer == 1) {
                    StartSoundIdStacked(SE_EMY_TERESA, &mPos);
                }
            } else {
                if (mStopKind != BALLOON_TERESA_STOP_KIND_NONE) {
                    StartSoundIdStacked(SE_EMY_TERESA, &mPos);
                }
            }
        } else {
            mStopTimer = 16;
            stopKind = BALLOON_TERESA_STOP_KIND_STOPPED;
        }
    } else {
        mStopTimer = 16;
        stopKind = BALLOON_TERESA_STOP_KIND_STOPPED;
    }
    if (stopKind != BALLOON_TERESA_STOP_KIND_NONE) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mFirstTimer = 4;
        mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_FIXED_IMAGE;
        scaleRequest = 1;
    }
    mStopKind = stopKind;
    UpdateScaleAndCollider(scaleRequest);
}

void BalloonTeresa::UpdateApproachInsideRect() {
    u32 stopKind = BALLOON_TERESA_STOP_KIND_NONE;
    u32 scaleRequest = 0;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    Vector *slotObjectPosPtr = &nearestSlotObject->mPos;
    Vector slotObjectPos;
    slotObjectPos.x = slotObjectPosPtr->x;
    slotObjectPos.y = slotObjectPosPtr->y;
    slotObjectPos.z = slotObjectPosPtr->z;
    s32 slotObjectDeltaX = (slotObjectPos.x - mPos.x) >> 12;
    if (IsObjectInConfineRect(nearestSlotObject) == 0) {
        stopKind = BALLOON_TERESA_STOP_KIND_TARGET_OFF_RECT;
    } else if (slotObjectDeltaX == 0) {
        stopKind = BALLOON_TERESA_STOP_KIND_STOPPED;
    } else if (AdvanceTowardSlotObject() != 0) {
        stopKind = BALLOON_TERESA_STOP_KIND_STOPPED;
    } else {
        TryClampPosIntoConfineRect();
    }
    if (stopKind != BALLOON_TERESA_STOP_KIND_NONE) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mFirstTimer = 4;
        scaleRequest = stopKind;
    }
    mStopKind = stopKind;
    UpdateScaleAndCollider(scaleRequest);
}

BOOL BalloonTeresa::AdvanceApproachSlotObject() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        if (mUsesModel == 0) {
            mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_NORMAL;
            mIsRotating = 0;
        } else {
            mModel.StartAnimation(0, 0, 0x800, 0);
            mBalloonTeresaNsbtp.StartAnimation(0, 0, 0x800, 0);
        }
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mKind == BALLOON_TERESA_KIND_MODEL) {
            if (IsInsideViewBounds() != 0) {
                mSpeedTableIndex = 3;
            } else {
                mSpeedTableIndex = 2;
            }
        }
        if (mIsConfinedToRect == 0) {
            if (mKind == BALLOON_TERESA_KIND_IMAGE) {
                if (mIsApproachSkipped == 0) {
                    UpdateApproachSlotObject();
                }
            } else {
                UpdateApproachSlotObject();
            }
        } else {
            UpdateApproachInsideRect();
        }
        if (mKind == BALLOON_TERESA_KIND_MODEL_SHRINK_ON_FLAG) {
            if ((mFlagMask & gFlags) != 0) {
                SetCurrentFunc(&gBalloonTeresaShrinkFuncEntry);
            }
        }
        if (mUsesModel != 0) {
            mBalloonTeresaNsbtp.AdvanceAnimationFrame();
            mModel.mFrameIndexCounter.AdvanceFrame();
        } else {
            AdvanceImageSequence();
        }
    }
    return TRUE;
}

BOOL BalloonTeresa::AdvanceShrinkOnFlag() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mUniformScale = 0x3000;
    } else if (funcStep != FUNC_STEP_EXIT) {
        mUniformScale = mUniformScale - 0x400;
        if (mUniformScale <= 0x1200) {
            mUniformScale = 0x1200;
            SetCurrentFunc(&gBalloonTeresaGrowFuncEntry);
        }
        s32 uniformScale = mUniformScale;
        mScale.x = uniformScale;
        mScale.y = uniformScale;
        mScale.z = uniformScale;
        mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0x12000);
        mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0x12000);
        mColliderOffsetVertical = mNodeOffset.y;
        mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
        mCollider.mParams.mOffsetY = mColliderOffsetVertical;
        mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
        mCollider.mParams.mHalfHeight = mColliderSizeVertical;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL BalloonTeresa::AdvanceGrowWhileApproaching() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        UpdateApproachSlotObject();
        mUniformScale = mUniformScale + 13;
        if (mUniformScale >= 0x3000) {
            mUniformScale = 0x3000;
            SetCurrentFunc(&gBalloonTeresaDefaultFuncEntry);
        }
        s32 uniformScale = mUniformScale;
        mScale.x = uniformScale;
        mScale.y = uniformScale;
        mScale.z = uniformScale;
        mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0x12000);
        mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0x12000);
        mColliderOffsetVertical = mNodeOffset.y;
        mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
        mCollider.mParams.mOffsetY = mColliderOffsetVertical;
        mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
        mCollider.mParams.mHalfHeight = mColliderSizeVertical;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL BalloonTeresa::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdFileData = FindSlotFileData(FILE_ENEMY_BALLOON_TERESA_NSBMD);
    NNSG3dResFileHeader *nsbcaFileData = FindSlotFileData(FILE_ENEMY_BALLOON_TERESA_NSBCA);
    if (mModel.TryInitModelAndAnm(nsbmdFileData, nsbcaFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbtpFileData = FindSlotFileData(FILE_ENEMY_BALLOON_TERESA_NSBTP);
    if (mBalloonTeresaNsbtp.InitAnimationObjectAndCounter(&mModel.mRenderObject, nsbtpFileData, 0,
                                                          mModel.mTextureResource)) {
        return TRUE;
    }
    return FALSE;
}

s32 BalloonTeresa::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_BALLOON_TERESA) {
        mKind = BALLOON_TERESA_KIND_IMAGE;
        mUsesModel = 0;
    } else {
        mKind = BALLOON_TERESA_KIND_MODEL;
        if (gCreationFlagHandles.mFlagHandleBytes[0] != 0 || gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
            mKind = BALLOON_TERESA_KIND_MODEL_SHRINK_ON_FLAG;
        }
        mUsesModel = 1;
        if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
            return 0;
        }
    }
    u32 creationParam = mCreationParam;
    mSpeedTableIndex = creationParam & 0xf;
    if (mSpeedTableIndex > 1) {
        mSpeedTableIndex = 1;
    }
    mCollider.SetupCollider(this, &gBalloonTeresaColliderParams, 0);
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mConfineRectId = 0;
    mIsConfinedToRect = 0;
    if (mKind == BALLOON_TERESA_KIND_MODEL || mKind == BALLOON_TERESA_KIND_MODEL_SHRINK_ON_FLAG) {
        mCreationParamNibble = (creationParam >> 4) & 0xf;
        if (mCreationParamNibble != 0) {
            mKind = BALLOON_TERESA_KIND_MODEL_SMALL;
            mSpeedTableIndex = 4;
            mUniformScale = 0x2000;
            mScale.x = 0x2000;
            mScale.y = 0x2000;
            mScale.z = 0x2000;
        } else {
            if (mKind == BALLOON_TERESA_KIND_MODEL) {
                mConfineRectId = creationParam >> 8;
                mIsConfinedToRect = (creationParam >> 16) & 0xf;
            }
            mSpeedTableIndex = 2;
            mUniformScale = 0x3000;
            mScale.x = 0x3000;
            mScale.y = 0x3000;
            mScale.z = 0x3000;
        }
        mCenterOffset.x = 0;
        mCenterOffset.y = 0;
        mCenterOffset.z = 0;
        mColliderOffsetHorizontal = 0;
        mColliderOffsetVertical = 0;
        mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0x12000);
        mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0x12000);
        mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        if (mKind == BALLOON_TERESA_KIND_MODEL) {
            mAlwaysInView = 1;
        }
    } else {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x8000;
        mCenterOffset.z = 0;
        mColliderOffsetHorizontal = 0;
        mColliderOffsetVertical = 0;
        mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0x9000);
        mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0x9000);
        mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
        mTargetOffsetIndex = gNextTargetOffsetIndex;
        gNextTargetOffsetIndex = (mTargetOffsetIndex + 1) & 7;
    }
    mCollider.AddToColliderList();
    mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
    mCollider.mParams.mOffsetY = mColliderOffsetVertical;
    mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
    mCollider.mParams.mHalfHeight = mColliderSizeVertical;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mSequenceKind = BALLOON_TERESA_SEQUENCE_KIND_NORMAL;
    mSequenceIndex = 0;
    mImageIndex = 0;
    mImageShownFrames = 0;
    mSineOffset = 0;
    mUnk_54c = mPos.y;
    mSineAngle = 0;
    mVelocity.y = 0;
    mFirstTimer = 0;
    mShrinkSoundTimer = 0;
    mGrowSoundTimer = 0;
    mFirstShrinkEmitterHandle = 0;
    mSecondShrinkEmitterHandle = 0;
    mFirstGrowEmitterHandle = 0;
    mSecondGrowEmitterHandle = 0;
    mThirdGrowEmitterHandle = 0;
    mFourthGrowEmitterHandle = 0;
    mRotateTimer = 0;
    mStopTimer = 0;
    mUnk_596 = 0;
    mIsApproachSkipped = 0;
    mUnk_58c = 0;
    mUnk_508.x = mPos.x;
    mUnk_508.y = mPos.y;
    mUnk_508.z = mPos.z;
    mUnk_538.x = mPos.x;
    mUnk_538.y = mPos.y;
    mUnk_538.z = mPos.z;
    mUnk_508.y = mUnk_508.y + 0x8000;
    SetCurrentFunc(&gBalloonTeresaDefaultFuncEntry);
    return 1;
}

BOOL BalloonTeresa::TryRequestEndOutOfEndBounds() {
    BoundsRect boundsRect;
    boundsRect.mOffsetX = mBoundsOffset.mX << 12;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
    boundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideRectById(&mPos, &boundsRect, mContainingRectId) == 0) {
        return FALSE;
    }
    RequestEndAndAdjustEntry(mDefeated);
    return TRUE;
}

BOOL BalloonTeresa::AdvanceNormalState() {
    if (mKind != BALLOON_TERESA_KIND_IMAGE) {
        AdvanceCurrentFuncOrDefault();
    } else {
        SkipApproachIfSeqVariablePositive();
        if (mRotateTimer != 0) {
            mRotateTimer--;
        }
        if (mStopTimer != 0) {
            mStopTimer--;
        }
        AdvanceCurrentFuncOrDefault();
    }
    BOOL isDefaultFunc = mCurrentFuncEntry == &gBalloonTeresaDefaultFuncEntry;
    if (isDefaultFunc) {
        if (mKind == BALLOON_TERESA_KIND_MODEL) {
            TryRequestEndOutOfEndBounds();
        } else {
            RequestEndIfOutOfBounds(0);
        }
    }
    if (mReflectTimer != 0) {
        mReflectTimer--;
    }
    return TRUE;
}

s32 BalloonTeresa::DrawObject() {
    if (mUsesModel != 0) {
        AnimatedModelObject::DrawObject();
        Vector nodePos;
        mModel.TryGetNodePosition(0, &nodePos);
        mNodeOffset = ComputeVectorDifference(nodePos, mPos);
        mNodeOffset.y = mNodeOffset.y - 0x6000;
        mModel.TryGetNodePosition(4, &mShrinkEmitterPos);
        mModel.TryGetNodePosition(3, &mGrowEmitterPos);
    } else {
        Vector drawPos(mPos);
        Rotation drawRotation(mRotation);
        drawPos.y = drawPos.y + mSineOffset;
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        u8 oamFlags = 0;
        if (mSequenceKind != BALLOON_TERESA_SEQUENCE_KIND_ROTATE) {
            oamFlags = mFacing != FACING_RIGHT;
        }
        u8 extraOamFlags = ComputeStateDrawFlags(0);
        PlaneVector drawScale(0x1000, 0x1000);
        RotationCenter rotationCenter;
        rotationCenter.mCenterX = 0;
        rotationCenter.mCenterY = 0;
        oamFlags |= extraOamFlags;
        AddMainOamEntriesScrolled(gBalloonTeresaImageEntries[mImageIndex], drawPos.x, drawPos.y, oamFlags, 0, 3,
                                  &drawScale, mRotation.mAngleX, &rotationCenter, 0);
    }
    return 1;
}
