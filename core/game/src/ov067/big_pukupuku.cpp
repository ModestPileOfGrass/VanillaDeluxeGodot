#include "ov067/big_pukupuku.h"
#include "main/save_blocks.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/slot_players.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "model_set_and_texture_getters.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov067/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "model_material_set.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

BigPukupukuFn gVelocityYFromTablesFuncEntry = &BigPukupuku::AdvanceVelocityYFromTablesAndMove;

BigPukupukuFn gBigPukupukuHandler = &BigPukupuku::AdvanceUntilNearestInBoxThenChase;

u16 gBigPukupukuTexPlttBase;
const u16 gBigPukupukuTexPlttOffsets[2] = {0, 0x20};
const s16 gBigPukupukuAngleYByFacing[2] = {0x4000, -0x4000};
const s32 gBigPukupukuVelocityXByFacing[2] = {0x400, -0x400};
const s32 gBigPukupukuVelocityYIncrements[2] = {-0x20, 0x20};
const s32 gBigPukupukuHorizontalVelocities[2] = {0x800, -0x800};
const s32 gBobVelocityLimitsKindZero[2] = {-0x400, 0x400};
const s32 gBigPukupukuCornerOffsetXByFacing[2] = {0x68000, -0x68000};
const s32 gBobVelocityStepsKindZero[2] = {-0x100, 0x100};
const s32 gBobVelocityLimitsKindNonzero[2] = {-0x100, 0x100};
const ColliderParams gBigPukupukuColliderParams = {0, 0,    0x16000, 0x16000, 5,
                                                   0, 0x93, 0x406,   0,       ResolveEnemyOrPlayerContact};

ProcessKindRecord gBigPukupukuRecord = {{CreateBigPukupuku, 0x1d, 0x29}, LoadBigPukupukuFilesAndTexPlttBase};

Process *CreateBigPukupuku(void) {
    return new BigPukupuku;
}

BOOL LoadBigPukupukuFilesAndTexPlttBase(void) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialSet;
    NNSG3dResMatData *materialData;

    LoadedFile *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_BIG_PUKUPUKU_NSBMD, 0);
    if (modelFile != NULL) {
        modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
        model = PTR_AT(NNSG3dResMdl, modelSet, modelDictEntry->mUnk_04);
        materialSet = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
        NNSG3dResDictEntryHeader *materialDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
        materialData = PTR_AT(NNSG3dResMatData, materialSet, materialDictEntry->mUnk_04);
        gBigPukupukuTexPlttBase = materialData->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BIG_PUKUPUKU_NSBCA, 0);
    return TRUE;
}

BOOL BigPukupuku::SetCurrentFunc(BigPukupukuFn *newFuncEntry) {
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

void BigPukupuku::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gVelocityYFromTablesFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL BigPukupuku::ClampHeightToLimit() {
    s32 heightLimit = gSurfaceHeights[gCurrentSlot];
    heightLimit = heightLimit - 0x30000;
    if (mPos.y >= heightLimit) {
        mPos.y = heightLimit;
        return TRUE;
    }
    return FALSE;
}

void BigPukupuku::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    SlotPlayer *slotPlayer = reactiveObject;
    BOOL anyInvulnerableTimer = slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
    if (anyInvulnerableTimer != 0) {
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
}

s32 BigPukupuku::ReactToHazard() {
    mCollider.RemoveFromColliderList();
    mTargetVelocity.y = -0x1000;
    StartDefeatedFlight(gBigPukupukuHorizontalVelocities[mHazardSide], 0x1800, -0x100, 0);
    return StartSoundId(SE_EMY_KAME_KERU, &mPos);
}

void BigPukupuku::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    mTargetVelocity.y = -0x1000;
    mVelocity.y = 0x1800;
    mVerticalAcceleration = -0x100;
}

void BigPukupuku::ReactToEnemyContact() {
    mCollider.RemoveFromColliderList();
    mTargetVelocity.y = -0x1000;
    StartDefeatedFlight(gBigPukupukuHorizontalVelocities[mFacing], 0x1800, -0x100, 0);
}

void BigPukupuku::ReactToProjectile() {
    mCollider.RemoveFromColliderList();
    CreateCoinAtCenter();
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mTargetVelocity.y = -0x1000;
    StartDefeatedFlight(gBigPukupukuHorizontalVelocities[mFacing], 0x1800, -0x100, 0);
}

BOOL BigPukupuku::AdvanceVelocityYFromTablesAndMove() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if ((gCourseFrames & 7) == 0) {
            u8 tableIndex = mBobTableIndex & 1;
            if (mBobKind != 0) {
                mVelocity.y = mVelocity.y + gBigPukupukuVelocityYIncrements[tableIndex];
                if (mVelocity.y == gBobVelocityLimitsKindNonzero[tableIndex]) {
                    mBobTableIndex++;
                }
            } else {
                mVelocity.y = mVelocity.y + gBobVelocityStepsKindZero[tableIndex];
                if (mVelocity.y == gBobVelocityLimitsKindZero[tableIndex]) {
                    mBobTableIndex++;
                }
            }
        }
        if (mChaseState == 0) {
            Vector velocityDirection(mVelocity);
            velocityDirection.z = 0;
            velocityDirection = NormalizeUnlessZero(velocityDirection);
            s16 targetAngle;
            if (mFacing != FACING_RIGHT) {
                targetAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
            } else {
                targetAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
            }
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x40);
        }
        AdvancePosByVelocity();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL BigPukupuku::AdvanceUntilNearestInBoxThenChase() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mTimer = 0;
    } else if (step != FUNC_STEP_EXIT) {
        SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
        u8 stateAtEntry = mChaseState;
        if (stateAtEntry == 0 || stateAtEntry == 2) {
            if (mTimer != 0) {
                mTimer--;
            }
            if (mChaseState == 2) {
                Vector velocityDirection(mVelocity);
                velocityDirection.z = 0;
                velocityDirection = NormalizeUnlessZero(velocityDirection);
                s16 targetAngle;
                if (mFacing != FACING_RIGHT) {
                    targetAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
                } else {
                    targetAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
                }
                if (ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x100) != 0) {
                    mChaseState = 0;
                }
            }
            Vector maxXMinYCorner(0, mPos.y - 0x60000, 0);
            Vector *nearestPosPtr = &nearestSlotObject->mPos;
            Vector minXMaxYCorner(0, mPos.y + 0x60000, 0);
            if (mFacing == FACING_RIGHT) {
                maxXMinYCorner.x = mPos.x + gBigPukupukuCornerOffsetXByFacing[mFacing];
                minXMaxYCorner.x = mPos.x;
            } else {
                minXMaxYCorner.x = mPos.x + gBigPukupukuCornerOffsetXByFacing[mFacing];
                maxXMinYCorner.x = mPos.x;
            }
            if (maxXMinYCorner.x >= nearestPosPtr->x && minXMaxYCorner.x <= nearestPosPtr->x &&
                maxXMinYCorner.y <= nearestPosPtr->y && minXMaxYCorner.y >= nearestPosPtr->y && mTimer == 0) {
                mChaseState = 1;
                mModel.StartAnimation(0, 0, 0x2000, 0);
            }
            AdvanceVelocityYFromTablesAndMove();
            ClampHeightToLimit();
        } else {
            Vector *nearestPosPtr = &nearestSlotObject->mPos;
            Vector nearestPosCopy = *nearestPosPtr;
            s32 deltaX = nearestPosCopy.x - mPos.x;
            s32 deltaY = nearestPosCopy.y - mPos.y;
            s16 targetAngle;
            if (mFacing != FACING_RIGHT) {
                targetAngle = ComputeAngleFromComponents(deltaX, -deltaY) + 0x4000;
            } else {
                targetAngle = ComputeAngleFromComponents(deltaX, deltaY) - 0x4000;
            }
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x100);
            Vector moveVector = ComputeVectorDifference(nearestPosCopy, mPos);
            moveVector.z = 0;
            moveVector = NormalizeUnlessZero(moveVector);
            moveVector.MultiplyInPlace(0xc00);
            s32 velocityX = moveVector.x;
            s32 velocityY = moveVector.y;
            mVelocity.x = velocityX;
            mVelocity.y = velocityY;
            mVelocity.z = 0;
            AdvancePosByVelocity();
            PlaneVector absDelta;
            s32 absDeltaX = nearestPosCopy.x - mPos.x;
            if (absDeltaX < 0) {
                absDeltaX = -absDeltaX;
            }
            absDelta.mX = absDeltaX;
            s32 absDeltaY = nearestPosCopy.y - mPos.y;
            if (absDeltaY < 0) {
                absDeltaY = -absDeltaY;
            }
            absDelta.mY = absDeltaY;
            if (absDelta.mX < 0x2000 && absDelta.mY < 0x2000) {
                mTimer = 8;
                mChaseState = 2;
            }
            ClampHeightToLimit();
            if (mFacing == FACING_RIGHT) {
                if (mPos.x >= nearestPosCopy.x) {
                    mChaseState = 2;
                }
                if (mPos.x + 0x60000 < nearestPosCopy.x) {
                    mChaseState = 2;
                }
            } else {
                if (mPos.x < nearestPosCopy.x) {
                    mChaseState = 2;
                }
                if (mPos.x - 0x60000 >= nearestPosCopy.x) {
                    mChaseState = 2;
                }
            }
            if (mChaseState == 2) {
                mVelocity.x = gBigPukupukuHorizontalVelocities[mFacing];
                mVelocity.y = 0;
                mVelocity.z = 0;
                mBobTableIndex = 0;
                mModel.StartAnimation(0, 0, 0x800, 0);
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL BigPukupuku::TryCreateModelsOrLocateTexture() {
    return mModel.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_BIG_PUKUPUKU_NSBMD),
                                     FindSlotFileData(FILE_ENEMY_BIG_PUKUPUKU_NSBCA), 0, 0, 0) != 0;
}

s32 BigPukupuku::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mVariant = creationValue & 0xf;
    mBobKind = (creationValue >> 12) & 0xf;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x6000;
    mCenterOffset.z = 0;
    if (mVariant == 0) {
        if (GetNearestHorizontalSignBit(this, &mPos) == 0) {
            return FALSE;
        }
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x4330;
    mScale.y = 0x4330;
    mScale.z = 0x4330;
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.SetupCollider(this, &gBigPukupukuColliderParams, 0);
    mCollider.AddToColliderList();
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mIndexBitIndex = (-((mPos.y + 0x10000) >> 12)) >> 4;
    SetIndexBit(mIndexBitIndex);
    mModel.StartAnimation(0, 0, 0x800, 0);
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gBigPukupukuAngleYByFacing[mFacing];
    if (mBobKind != 0) {
        mVelocity.x = gBigPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else {
        mVelocity.x = gBigPukupukuHorizontalVelocities[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
    }
    mBobTableIndex = 0;
    mChaseState = 0;
    mPaletteIndex = 0;
    if (mVariant == 0) {
        SetCurrentFunc(&gVelocityYFromTablesFuncEntry);
    } else if (mVariant == 1) {
        mPaletteIndex = 1;
        mBobKind = 0;
        mVelocity.x = gBigPukupukuHorizontalVelocities[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetCurrentFunc(&gBigPukupukuHandler);
    } else {
        SetCurrentFunc(&gVelocityYFromTablesFuncEntry);
    }
    return TRUE;
}

BOOL BigPukupuku::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer--;
    }
    return TRUE;
}

void BigPukupuku::NotifyBeforeDraw() {
    NNSG3dResMatData *matData = mModel.GetMatData(0);
    u16 paletteOffset = gBigPukupukuTexPlttOffsets[mPaletteIndex];
    matData->mTexPlttBase = paletteOffset + gBigPukupukuTexPlttBase;
}

void BigPukupuku::NotifyEndRequested() {
    ClearIndexBit(mIndexBitIndex);
}

s32 BigPukupuku::Release() {
    return TRUE;
}
