#include "ov025/pukupuku.h"
#include "main/save_blocks.h"
#include "fixed12.h"
#include "ov025/common.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov000/tile_contact_find.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

#define PUKUPUKU_CHASE_STEP_CRUISE 0
#define PUKUPUKU_CHASE_STEP_HOME_IN 1
#define PUKUPUKU_CHASE_STEP_TURN_BACK 2

#define PUKUPUKU_CHASE_DELAY_FRAMES 8

PukupukuFn gPukupukuBobFuncEntry = &Pukupuku::AdvanceBobAndRotateToVelocity;
const s32 gPukupukuBobKindNonzeroStepY[] = {-0x20, 0x20};
const s32 gPukupukuBobStepY[] = {-0x1c0, 0x1c0};
const u16 gPukupukuCoinHistoryOffsets[] = {0x80, 0x68, 0x50, 0x38, 0x20, 0};
const s32 gPukupukuSurfaceHeightOffsets[] = {0x10000, 0x20000, 0x30000};
const s32 gPukupukuHopCreateVelocityXByFacing[] = {0xc00, -0xc00};
const s32 gPukupukuBobKindNonzeroEndY[] = {-0x100, 0x100};
const s32 gPukupukuBobKindZeroEndY[] = {-0x400, 0x400};
const ColliderParams gPukupukuColliderParams[] = {
    {0, 0x2000, 0x8000, 0x6000, 5, 0, 0x93, 0x406, 0, ResolveEnemyOrPlayerContact}};
const s32 gPukupukuVelocityXByFacing[] = {0x800, -0x800};
u16 gPukupukuTexPlttBase;
const s32 gPukupukuBobKindZeroStepY[] = {-0x100, 0x100};
const s16 gPukupukuRotateYawPerCallByFacing[] = {0x400, -0x400};
ProcessKindRecord gPukupukuRecord = {{CreatePukupuku, 0x1c, 0x28}, LoadPukupukuFilesAndTexPlttBase};
ProcessKindRecord gCoinTrailPukupukuRecord = {{CreateCoinTrailPukupuku, 0x1e, 0x2a}, LoadPukupukuFilesAndTexPlttBase};
const u8 gPukupukuCrawlSides[] = {0, 1, 2, 3};
PukupukuFn gPukupukuChaseFuncEntry = &Pukupuku::AdvanceChaseSlotObject;
PukupukuFn gPukupukuCrawlFuncEntry = &Pukupuku::AdvanceCrawl;
const s32 gPukupukuBobNonzeroVelocityXByFacing[] = {0x400, -0x400};
const s32 gPukupukuBobLimitY[] = {-0x600, 0x600};
const u16 gPukupukuTexPlttOffsets[] = {0, 2};
PukupukuFn gPukupukuHopFuncEntry = &Pukupuku::AdvanceHop;
PukupukuFn gPukupukuUntilNearFuncEntry = &Pukupuku::AdvanceUntilSlotObjectNear;
PukupukuFn gPukupukuAccelerateFuncEntry = &Pukupuku::AdvanceAccelerateAndBob;
const s32 gPukupukuChaseRangeXByFacing[] = {0x68000, -0x68000};
const s16 gPukupukuAngleYByFacing[] = {0x4000, -0x4000};
const TileBoundsRecord gPukupukuCrawlTileBounds = {0, 0, 0, {0}};
const s32 gPukupukuCrawlStartOffsetX[] = {0, 0x9000, 0, -0x9000};
const s32 gPukupukuCrawlStartOffsetY[] = {-1, 0, 0x14000, 0};
const s32 gPukupukuTargetVelocityXByFacing[] = {0xc00, -0xc00};
Process *CreatePukupuku(void) {
    return new Pukupuku;
}

Process *CreateCoinTrailPukupuku(void) {
    return new CoinTrailPukupuku;
}

BOOL LoadPukupukuFilesAndTexPlttBase(void) {
    void *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_PUKUPUKU_NSBMD, 0);
    if (modelFile != NULL) {
        NNSG3dResMdlSet *mdlSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelEntryHeader =
            PTR_AT(NNSG3dResDictEntryHeader, &mdlSet->mDict, mdlSet->mDict.mOfsEntry);
        NNSG3dResMdl *mdl = PTR_AT(NNSG3dResMdl, mdlSet, modelEntryHeader->mUnk_04);
        NNSG3dResMat *matBlock = PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat);
        NNSG3dResDictEntryHeader *materialEntryHeader =
            PTR_AT(NNSG3dResDictEntryHeader, &matBlock->mDict, matBlock->mDict.mOfsEntry);
        NNSG3dResMatData *matData = PTR_AT(NNSG3dResMatData, matBlock, materialEntryHeader->mUnk_04);
        gPukupukuTexPlttBase = matData->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PUKUPUKU_NSBCA, 0);
    return TRUE;
}

BOOL Pukupuku::SetCurrentFunc(PukupukuFn *newFuncEntry) {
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

void Pukupuku::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gPukupukuBobFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL Pukupuku::TryClampPosY() {
    s32 limitY = gSurfaceHeights[gCurrentSlot] - gPukupukuSurfaceHeightOffsets[mSurfaceOffsetIndex];
    if (mPos.y >= limitY) {
        mPos.y = limitY;
        return TRUE;
    }
    return FALSE;
}

void Pukupuku::StartDropTrailCoins() {
    if (mVariant - 4 > 1) {
        return;
    }
    for (s32 i = 0; i < 5; i++) {
        if (mTrailCoinIds[i] != 0) {
            Coin *createdObject = (Coin *) FindObjectById(mTrailCoinIds[i]);
            if (createdObject != NULL) {
                createdObject->StartDropFall(mFacing, i);
            }
        }
    }
}

void Pukupuku::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {
    Pukupuku *colliderOwner = (Pukupuku *) collider->mOwner;
    if (reactiveObject->mKindNumber == PROCESS_KIND_WATERLAND_UZU) {
        colliderOwner->mHasUzuContact = 1;
    }
}

void Pukupuku::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    BOOL isHopping = mCurrentFuncEntry == &gPukupukuHopFuncEntry;
    if (isHopping) {
        if (mBehaviorState == BEHAVIOR_STATE_DEFEATED_FLIGHT) {
            return;
        }
        s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
        if (stompResult != 0) {
            if (stompResult == 2) {
                return;
            }
            StartDefeatedFlight(0, 0, -0x300, 1);
            RequestStomp(reactiveObject);
            return;
        }
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
            return;
        }
        u8 rightOfOther = IsRightOfOther(reactiveObject);
        mReflectTimer = 2;
        mDrawAngleY = gPukupukuAngleYByFacing[rightOfOther];
    } else {
        if (reactiveObject->IsAnyInvulnerableTimerRunning()) {
            return;
        }
        if (GetBlueShellSlideKind(reactiveObject) == 1) {
            return;
        }
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
            return;
        }
        u8 rightOfOther = IsRightOfOther(reactiveObject);
        mReflectTimer = 2;
        mDrawAngleY = gPukupukuAngleYByFacing[rightOfOther];
    }
}

void Pukupuku::ReactToStomp() {
    mCollider.RemoveFromColliderList();
}

s32 Pukupuku::ReactToHazard() {
    if (mVariant == 2) {
        ReactiveObject::ReactToHazard();
        return;
    }
    mCollider.RemoveFromColliderList();
    mTargetVelocity.y = -0x1000;
    StartDefeatedFlight(gPukupukuVelocityXByFacing[mHazardSide], 0x1800, -0x100, 0);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
}

void Pukupuku::ReactToPlayerAttack() {
    mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
    StartDropTrailCoins();
    ReactiveObject::ReactToPlayerAttack();
    if (mVariant == 2) {
        mTargetVelocity.y = -0x4000;
        mVelocity.y = 0x3000;
        mVerticalAcceleration = -0x300;
    } else {
        mTargetVelocity.y = -0x1000;
        mVelocity.y = 0x1800;
        mVerticalAcceleration = -0x100;
    }
}

void Pukupuku::ReactToEnemyContact() {
    mCollider.RemoveFromColliderList();
    mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
    StartDropTrailCoins();
    if (mVariant == 2) {
        mTargetVelocity.y = -0x4000;
        StartDefeatedFlight(gPukupukuVelocityXByFacing[mFacing], 0x3000, -0x300, 0);
    } else {
        mTargetVelocity.y = -0x1000;
        StartDefeatedFlight(gPukupukuVelocityXByFacing[mFacing], 0x1800, -0x100, 0);
    }
}

void Pukupuku::ReactToProjectile() {
    mCollider.RemoveFromColliderList();
    mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
    StartDropTrailCoins();
    if (mVariant == 2) {
        CreateCoinAtCenter();
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        mTargetVelocity.y = -0x4000;
        StartDefeatedFlight(gPukupukuVelocityXByFacing[mFacing], 0x3000, -0x300, 0);
    } else {
        CreateCoinAtCenter();
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        mTargetVelocity.y = -0x1000;
        StartDefeatedFlight(gPukupukuVelocityXByFacing[mFacing], 0x1800, -0x100, 0);
    }
}

BOOL Pukupuku::AdvanceDefeatedFlightState() {
    StartDropTrailCoins();
    if (mVariant == 2) {
        if (mPos.y <= gSurfaceHeights[gCurrentSlot] - gPukupukuSurfaceHeightOffsets[mSurfaceOffsetIndex]) {
            if (mHasResetDefeatFlight == 0) {
                mTargetVelocity.y = -0x1000;
                mVelocity.y = 0x1800;
                mVerticalAcceleration = -0x100;
                mHasResetDefeatFlight = 1;
            }
        }
    }
    ReactiveObject::AdvanceDefeatedFlightState();
    return TRUE;
}

void Pukupuku::SetFrameSpeedByUzuContact() {
    if (mChaseStep != PUKUPUKU_CHASE_STEP_HOME_IN) {
        if (mHasUzuContact != 0) {
            mModel.mFrameIndexCounter.mSpeedPerCall = 0x2000;
        } else {
            mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
        }
    }
}

BOOL Pukupuku::AdvanceRotateToFacing() {
    if (mIsRotatingToFacing != 0) {
        if (AdvanceRotationToLimit(gPukupukuAngleYByFacing, gPukupukuRotateYawPerCallByFacing) != 0) {
            mIsRotatingToFacing = 0;
        }
    }
    return FALSE;
}

void Pukupuku::SetupSpin() {
    if (gSeqVariables[2] > 0) {
        mIsSpinning = 1;
        mSpinAngle = 0;
    }
}

BOOL Pukupuku::AdvanceBobAndRotateToVelocity() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((gCourseFrames & 7) == 0) {
            u8 tableIndex = mBobTableIndex & 1;
            if (mHasCoinTrail != 0) {
                mVelocity.y = mVelocity.y + gPukupukuBobStepY[tableIndex];
                if (tableIndex == 0) {
                    if (mVelocity.y <= gPukupukuBobLimitY[tableIndex]) {
                        mVelocity.y = gPukupukuBobLimitY[tableIndex];
                        mBobTableIndex = mBobTableIndex + 1;
                    }
                } else {
                    if (mVelocity.y >= gPukupukuBobLimitY[tableIndex]) {
                        mVelocity.y = gPukupukuBobLimitY[tableIndex];
                        mBobTableIndex = mBobTableIndex + 1;
                    }
                }
            } else if (mBobKind != 0) {
                mVelocity.y = mVelocity.y + gPukupukuBobKindNonzeroStepY[tableIndex];
                if (mVelocity.y == gPukupukuBobKindNonzeroEndY[tableIndex]) {
                    mBobTableIndex = mBobTableIndex + 1;
                }
            } else {
                mVelocity.y = mVelocity.y + gPukupukuBobKindZeroStepY[tableIndex];
                if (mVelocity.y == gPukupukuBobKindZeroEndY[tableIndex]) {
                    mBobTableIndex = mBobTableIndex + 1;
                }
            }
        }
        if (mTexPlttIndex == 0) {
            if (mHasCoinTrail == 0) {
                mVelocity.y = 0;
            }
        }
        if (mChaseStep == PUKUPUKU_CHASE_STEP_CRUISE) {
            Vector velocityDirection(mVelocity);
            velocityDirection.z = 0;
            {
                Vector normalizedDirection = NormalizeUnlessZero(velocityDirection);
                velocityDirection.x = normalizedDirection.x;
                velocityDirection.y = normalizedDirection.y;
                velocityDirection.z = normalizedDirection.z;
            }
            s16 targetAngle;
            if (mFacing != FACING_RIGHT) {
                targetAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
            } else {
                targetAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
            }
            if (mSurfaceOffsetIndex == 0) {
                ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x100);
            } else {
                ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x40);
            }
            SetupSpin();
        }
        AdvancePosByVelocity();
        SetFrameSpeedByUzuContact();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Pukupuku::AdvanceChaseSlotObject() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mChaseDelayTimer = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        SlotPlayer *slotObject = FindNearestSlotObject(NULL, NULL);
        if (mChaseStep == PUKUPUKU_CHASE_STEP_CRUISE || mChaseStep == PUKUPUKU_CHASE_STEP_TURN_BACK) {
            if (mChaseDelayTimer != 0) {
                mChaseDelayTimer = mChaseDelayTimer - 1;
            }
            if (mChaseStep == PUKUPUKU_CHASE_STEP_TURN_BACK) {
                Vector velocityDirection(mVelocity);
                velocityDirection.z = 0;
                velocityDirection = NormalizeUnlessZero(velocityDirection);
                s16 velocityAngle;
                if (mFacing != FACING_RIGHT) {
                    velocityAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
                } else {
                    velocityAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
                }
                if (ApproachTargetAngle(&mRotation.mAngleX, velocityAngle, 0x100) != 0) {
                    mChaseStep = PUKUPUKU_CHASE_STEP_CRUISE;
                }
            }
            Vector boxCornerMaxXMinY(0, mPos.y - 0x60000, 0);
            Vector boxCornerMinXMaxY(0, mPos.y + 0x60000, 0);
            Vector *slotObjectPosPtr = &slotObject->mPos;
            if (mFacing == FACING_RIGHT) {
                boxCornerMaxXMinY.x = mPos.x + gPukupukuChaseRangeXByFacing[mFacing];
                boxCornerMinXMaxY.x = mPos.x + 0xd000;
            } else {
                boxCornerMinXMaxY.x = mPos.x + gPukupukuChaseRangeXByFacing[mFacing];
                boxCornerMaxXMinY.x = mPos.x - 0xd000;
            }
            if (boxCornerMaxXMinY.x >= slotObjectPosPtr->x && boxCornerMinXMaxY.x <= slotObjectPosPtr->x &&
                boxCornerMaxXMinY.y <= slotObjectPosPtr->y && boxCornerMinXMaxY.y >= slotObjectPosPtr->y &&
                mChaseDelayTimer == 0) {
                mChaseStep = PUKUPUKU_CHASE_STEP_HOME_IN;
                mModel.StartAnimation(0, 0, 0x2000, 0);
            }
            AdvanceBobAndRotateToVelocity();
            TryClampPosY();
        } else {
            Vector slotObjectPos;
            Vector *slotObjectPosSource = &slotObject->mPos;
            slotObjectPos.x = slotObjectPosSource->x;
            slotObjectPos.y = slotObjectPosSource->y;
            slotObjectPos.z = slotObjectPosSource->z;
            Vector vectorToSlotObject = ComputeVectorDifference(slotObjectPos, mPos);
            s16 angleToSlotObject;
            if (mFacing != FACING_RIGHT) {
                angleToSlotObject = ComputeAngleFromComponents(vectorToSlotObject.x, -vectorToSlotObject.y) + 0x4000;
            } else {
                angleToSlotObject = ComputeAngleFromComponents(vectorToSlotObject.x, vectorToSlotObject.y) - 0x4000;
            }
            ApproachTargetAngle(&mRotation.mAngleX, angleToSlotObject, 0x100);
            vectorToSlotObject.z = 0;
            vectorToSlotObject = NormalizeUnlessZero(vectorToSlotObject);
            vectorToSlotObject.MultiplyInPlace(0xc00);
            mVelocity.SetComponents(vectorToSlotObject.x, vectorToSlotObject.y, 0);
            AdvancePosByVelocity();
            PlaneVector absDistance;
            s32 horizontalDistance = slotObjectPos.x - mPos.x;
            if (horizontalDistance < 0) {
                horizontalDistance = -horizontalDistance;
            }
            absDistance.mX = horizontalDistance;
            s32 verticalDistance = slotObjectPos.y - mPos.y;
            if (verticalDistance < 0) {
                verticalDistance = -verticalDistance;
            }
            absDistance.mY = verticalDistance;
            if (absDistance.mX < 0x2000 && absDistance.mY < 0x2000) {
                mChaseDelayTimer = PUKUPUKU_CHASE_DELAY_FRAMES;
                mChaseStep = PUKUPUKU_CHASE_STEP_TURN_BACK;
            }
            TryClampPosY();
            if (mFacing == FACING_RIGHT) {
                if (mPos.x + 0xd000 >= slotObjectPos.x) {
                    mChaseStep = PUKUPUKU_CHASE_STEP_TURN_BACK;
                }
            } else {
                if (mPos.x - 0xd000 < slotObjectPos.x) {
                    mChaseStep = PUKUPUKU_CHASE_STEP_TURN_BACK;
                }
            }
            if (mChaseStep == PUKUPUKU_CHASE_STEP_TURN_BACK) {
                mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
                mVelocity.y = 0;
                mVelocity.z = 0;
                mBobTableIndex = 0;
                mModel.StartAnimation(0, 0, 0x800, 0);
            }
            SetFrameSpeedByUzuContact();
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Pukupuku::AdvanceCrawl() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCrawlSpeed = gSignByDirection[mFacing] << 11;
        mUnk_d3a = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mUnk_d3a == 0) {
            u16 slopeAngle = mMainTileContact.mSlopeAngle;
            mVelocity.x = MUL_FIXED12_ROUNDED(mCrawlSpeed, FX_CosIdx(slopeAngle));
            mVelocity.y = MUL_FIXED12_ROUNDED(mCrawlSpeed, FX_SinIdx(slopeAngle));
            mVelocity.z = 0;
            AdvancePosByVelocity();
            mRotationQuadrant = (((u16) mRotation.mAngleX + 0x2000) & 0xc000) >> 14;
            if (mMainTileContact.AdvanceCrawl() == 0) {
                mUnk_d3a = 1;
            }
            ApproachTargetAngleByDivisor(&mRotation.mAngleX, (s16) slopeAngle, 8, 0x2000, 0x100);
            mCollider.SetRotatedOffset(mRotation.mAngleX, 0, 0x8000);
        } else {
            if (mMainTileContact.AdvanceCrawl() != 0) {
                mUnk_d3a = 0;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Pukupuku::AdvanceHop() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVerticalAcceleration = -0x300;
        mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0x3000;
        mVelocity.z = 0;
        mTargetVelocity.y = -0x4000;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 nearestOffsetX;
        s32 nearestOffsetY;
        Vector velocityDirection(mVelocity);
        velocityDirection.z = 0;
        {
            Vector normalizedDirection = NormalizeUnlessZero(velocityDirection);
            velocityDirection.x = normalizedDirection.x;
            velocityDirection.y = normalizedDirection.y;
            velocityDirection.z = normalizedDirection.z;
        }
        s16 targetAngle;
        if (mFacing != FACING_RIGHT) {
            targetAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
        } else {
            targetAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
        }
        if (mSurfaceOffsetIndex == 0) {
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x100);
        } else {
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x40);
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y <= surfaceHeight) {
            mPos.y = surfaceHeight;
            FindNearestSlotObject(&nearestOffsetX, &nearestOffsetY);
            s32 absNearestOffsetX = nearestOffsetX;
            if (absNearestOffsetX < 0) {
                absNearestOffsetX = -absNearestOffsetX;
            }
            if (absNearestOffsetX + 0x40 < 0x80) {
                mVelocity.y = 0x6000;
            } else {
                mVelocity.y = 0x3000;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Pukupuku::AdvanceUntilSlotObjectNear() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mRotation.mAngleY = 0;
        mIsRotatingToFacing = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 nearestOffsetX;
        s32 nearestOffsetY;
        FindNearestSlotObject(&nearestOffsetX, &nearestOffsetY);
        s32 absNearestOffsetX = nearestOffsetX < 0 ? -nearestOffsetX : nearestOffsetX;
        if (absNearestOffsetX <= 0x58) {
            s32 absNearestOffsetY = nearestOffsetY;
            if (absNearestOffsetY < 0) {
                absNearestOffsetY = -absNearestOffsetY;
            }
            if (absNearestOffsetY <= 0x60) {
                if (nearestOffsetX < 0) {
                    mFacing = FACING_RIGHT;
                } else {
                    mFacing = FACING_LEFT;
                }
                SetCurrentFunc(&gPukupukuAccelerateFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Pukupuku::AdvanceAccelerateAndBob() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mIsRotatingToFacing = 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = gPukupukuTargetVelocityXByFacing[mFacing];
        mSpeedPerCall = 0x80;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((gCourseFrames & 7) == 0) {
            u8 tableIndex = mBobTableIndex & 1;
            mVelocity.y = mVelocity.y + gPukupukuBobStepY[tableIndex];
            if (tableIndex == 0) {
                if (mVelocity.y <= gPukupukuBobLimitY[tableIndex]) {
                    mVelocity.y = gPukupukuBobLimitY[tableIndex];
                    mBobTableIndex = mBobTableIndex + 1;
                }
            } else {
                if (mVelocity.y >= gPukupukuBobLimitY[tableIndex]) {
                    mVelocity.y = gPukupukuBobLimitY[tableIndex];
                    mBobTableIndex = mBobTableIndex + 1;
                }
            }
        }
        Vector velocityDirection(mVelocity);
        velocityDirection.z = 0;
        {
            Vector normalizedDirection = NormalizeUnlessZero(velocityDirection);
            velocityDirection.x = normalizedDirection.x;
            velocityDirection.y = normalizedDirection.y;
            velocityDirection.z = normalizedDirection.z;
        }
        s16 targetAngle;
        if (mFacing != FACING_RIGHT) {
            targetAngle = ComputeAngleFromComponents(velocityDirection.x, -velocityDirection.y) + 0x4000;
        } else {
            targetAngle = ComputeAngleFromComponents(velocityDirection.x, velocityDirection.y) - 0x4000;
        }
        if (mSurfaceOffsetIndex == 0) {
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x100);
        } else {
            ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x40);
        }
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        AdvanceRotateToFacing();
        TryClampPosY();
        SetupSpin();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Pukupuku::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_PUKUPUKU_NSBMD);
    NNSG3dResFileHeader *animFileData = FindSlotFileData(FILE_ENEMY_PUKUPUKU_NSBCA);
    return mModel.TryInitModelAndAnm(modelFileData, animFileData, 0, 0, 0) != 0;
}

s32 Pukupuku::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mVariant = creationValue & 0xf;
    mCrawlSideIndex = (creationValue >> 8) & 0xf;
    mBobKind = (creationValue >> 12) & 0xf;
    if (mKindNumber == PROCESS_KIND_PUKUPUKU) {
        mSurfaceOffsetIndex = 0;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x2000;
        mCenterOffset.z = 0;
    } else {
        mSurfaceOffsetIndex = 0;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x2000;
        mCenterOffset.z = 0;
        if (mVariant != 0) {
            mVariant = 5;
        } else {
            mVariant = 4;
        }
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCollider.SetupCollider(this, gPukupukuColliderParams, 0);
    mCollider.AddToColliderList();
    u8 alternatingBit = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mInitialY = mPos.y;
    mCoinsRemaining = 0;
    mHistoryIndex = 0;
    mUnk_d24 = 0;
    mIsSpinning = 0;
    mSpinAngle = 0;
    for (s32 i = 0; i < 0x100; i++) {
        mPosXHistory[i] = mPos.x;
        mPosYHistory[i] = mPos.y;
    }
    for (s32 i = 0; i < 5; i++) {
        mTrailCoinIds[i] = 0;
        mCoinHistoryOffsets[i] = gPukupukuCoinHistoryOffsets[i];
        mUnk_cec[i] = 0;
        mUnk_d44[i] = alternatingBit;
        if (alternatingBit != 0) {
            mUnk_d00[i] = -0x400;
        } else {
            mUnk_d00[i] = 0x400;
        }
        alternatingBit = alternatingBit ^ 1;
    }
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x20;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x10;
    mViewBoundsSize.mX = 0x20;
    mViewBoundsSize.mY = 0x20;
    mModel.StartAnimation(0, 0, 0x800, 0);
    if (mVariant == 6 || mVariant == 7 || mVariant - 3 <= 1) {
        mFacing = mCreationParam >> 31;
    } else {
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
    }
    mRotation.mAngleY = gPukupukuAngleYByFacing[mFacing];
    if (mBobKind != 0) {
        mVelocity.x = gPukupukuBobNonzeroVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else {
        mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
    }
    mBobTableIndex = 0;
    mHasResetDefeatFlight = 0;
    mHasCoinTrail = 0;
    mChaseStep = PUKUPUKU_CHASE_STEP_CRUISE;
    mTexPlttIndex = 0;
    mHasUzuContact = 0;
    if (mVariant == 0) {
        SetCurrentFunc(&gPukupukuBobFuncEntry);
    } else if (mVariant == 3) {
        mEndBoundsSize.mX = 0x20;
        mEndBoundsSize.mY = 0x40;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0;
        mViewBoundsSize.mX = 0x20;
        mViewBoundsSize.mY = 0x40;
        mPos.x = mPos.x + gPukupukuCrawlStartOffsetX[mCrawlSideIndex];
        mPos.y = mPos.y + gPukupukuCrawlStartOffsetY[mCrawlSideIndex];
        mRotationOffset.mX = 0;
        mRotationOffset.mY = -ANGLE_HALF_TURN;
        mDrawOffset.mX = 0;
        mDrawOffset.mY = 0;
        mMainTileContact.SetBoundsFromObject(this, &gPukupukuCrawlTileBounds, &gPukupukuCrawlTileBounds,
                                             &gPukupukuCrawlTileBounds, NULL);
        mMainTileContact.SetCrawlSideAndDirection(gPukupukuCrawlSides[mCrawlSideIndex], mFacing);
        mRotation.mAngleX = mMainTileContact.mSlopeAngle;
        SetCurrentFunc(&gPukupukuCrawlFuncEntry);
    } else if (mVariant == 1) {
        mTexPlttIndex = 1;
        mBobKind = 0;
        mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetCurrentFunc(&gPukupukuChaseFuncEntry);
    } else if (mVariant == 4) {
        mCoinsRemaining = 5;
        mHasCoinTrail = 1;
        mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetCurrentFunc(&gPukupukuBobFuncEntry);
    } else if (mVariant == 5) {
        mHasCoinTrail = 1;
        mCoinsRemaining = 5;
        SetCurrentFunc(&gPukupukuUntilNearFuncEntry);
    } else if (mVariant == 2) {
        mVelocity.x = gPukupukuHopCreateVelocityXByFacing[mFacing];
        SetCurrentFunc(&gPukupukuHopFuncEntry);
    } else if (mVariant == 7) {
        mTexPlttIndex = 1;
        mBobKind = 0;
        mVelocity.x = gPukupukuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetCurrentFunc(&gPukupukuChaseFuncEntry);
    } else {
        SetCurrentFunc(&gPukupukuBobFuncEntry);
    }
    return TRUE;
}

void Pukupuku::AdvanceTrailCoinsAndMarkDefeated() {
    Vector coinPosition;
    if (mCoinsRemaining != 0) {
        coinPosition.x = mPos.x;
        coinPosition.y = mPos.y;
        coinPosition.z = mPos.z;
        Process *createdCoin = CreateWithStartValues(PROCESS_KIND_COIN, 8, &coinPosition, NULL, NULL, NULL);
        if (createdCoin != NULL) {
            mTrailCoinIds[mCoinsRemaining - 1] = createdCoin->mId;
        }
        mCoinsRemaining = mCoinsRemaining - 1;
    }
    if (mVariant - 4 <= 1) {
        mPosXHistory[mHistoryIndex] = mPos.x;
        mPosYHistory[mHistoryIndex] = mPos.y;
        mHistoryIndex = mHistoryIndex + 1;
        if (mHistoryIndex >= 0x100) {
            mHistoryIndex = 0;
        }
        for (s32 i = 0; i < 5; i++) {
            if (mTrailCoinIds[i] != 0) {
                ReactiveObject *trailCoin = (ReactiveObject *) FindObjectById(mTrailCoinIds[i]);
                if (trailCoin == NULL) {
                    mTrailCoinIds[i] = 0;
                } else {
                    u16 historySlot = mHistoryIndex - mCoinHistoryOffsets[i];
                    if ((s16) historySlot < 0) {
                        historySlot = historySlot + 0x100;
                    }
                    coinPosition.x = mPosXHistory[historySlot];
                    coinPosition.y = mPosYHistory[historySlot] - 0x8000;
                    coinPosition.z = mPos.z;
                    trailCoin->mPos.x = coinPosition.x;
                    trailCoin->mPos.y = coinPosition.y;
                    trailCoin->mPos.z = coinPosition.z;
                }
            }
        }
        if (IsOutsideView() == 0) {
            mDefeated = 1;
        }
    }
}

void Pukupuku::RequestEndTrailCoins() {
    for (s32 i = 0; i < 5; i++) {
        if (mTrailCoinIds[i] != 0) {
            Process *createdObject = FindObjectById(mTrailCoinIds[i]);
            if (createdObject != NULL) {
                createdObject->RequestEnd();
            }
        }
    }
}

BOOL Pukupuku::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    if (mVariant == 0 || mVariant - 4 <= 2) {
        if (mIsSpinning != 0) {
            mRotation.mAngleZ = mRotation.mAngleZ + 0x555;
            mSpinAngle = mSpinAngle + 0x555;
            if (mSpinAngle >= 0x10000) {
                mRotation.mAngleZ = 0;
                mSpinAngle = 0;
                mIsSpinning = 0;
            }
        }
    }
    AdvanceTrailCoinsAndMarkDefeated();
    if (RequestEndIfOutOfBounds(0) != 0) {
        if (mVariant - 4 <= 1) {
            RequestEndTrailCoins();
        }
    }
    mHasUzuContact = 0;
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

s32 Pukupuku::DrawObject() {
    if (mVariant != 3) {
        AnimatedModelObject::DrawObject();
    } else {
        Vector drawPosition(mPos);
        Rotation drawRotation(mRotation);
        if (mReflectTimer != 0) {
            drawRotation.mAngleY = mDrawAngleY;
        }
        drawPosition.y = drawPosition.y + 0x8000;
        RefreshDrawScale();
        CallWrapPositionFunc(&drawPosition, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatTranslationMatrix(&gScratchMatrix, 0, mRotationOffset.mY, 0);
        if (mFacing != FACING_RIGHT) {
            ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        } else {
            ConcatRotationMatrixX(&gScratchMatrix, -drawRotation.mAngleX);
        }
        ConcatTranslationMatrix(&gScratchMatrix, 0, -mRotationOffset.mY, 0);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
        mModel.mDrawMatrix = gScratchMatrix;
        mModel.DrawWithScale(&mDrawScale);
    }
    return TRUE;
}

void Pukupuku::NotifyBeforeDraw() {
    NNSG3dResMatData *matData = mModel.GetMatData(0);
    u16 texPlttOffset = gPukupukuTexPlttOffsets[mTexPlttIndex];
    matData->mTexPlttBase = texPlttOffset + gPukupukuTexPlttBase;
}

void Pukupuku::NotifyEndRequested() {}

s32 Pukupuku::Release() {
    return TRUE;
}

