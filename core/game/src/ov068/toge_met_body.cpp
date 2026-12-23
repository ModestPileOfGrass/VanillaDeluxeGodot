#include "ov068/toge_met_body.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed_arctangent.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "neighbor_slope_rules.h"
#include "ov000/tile_contact.h"
#include "main/halt_screen_and_irq_wait.h"
#include "ov068/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateTogeMetBody(void) {
    return new TogeMetBody;
}

s32 TogeMetBody::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mCrawlSideIndex = (mCreationParam & 0x30) >> 4;
    mCrawlDirection = mCreationParam & 1;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleY = gFacingAngleY[mCrawlDirection];
    mPos.x = mPos.x + gTogeMetBodyCrawlSideOffsetsX[mCrawlSideIndex];
    mPos.y = mPos.y + gTogeMetBodyCrawlSideOffsetsY[mCrawlSideIndex];
    if (IsSolidAtWrappedPosition(mPos.x, mPos.y) == 0) {
        return FALSE;
    }
    mCollider.SetupCollider(this, &gTogeMetBodyColliderParams, 0);
    mCollider.AddToColliderList();
    u8 boundsTableIndex = mCrawlSideIndex;
    mEndBoundsSize.mX = 0x30;
    mEndBoundsSize.mY = 0x30;
    mBoundsOffset.mX = gTogeMetBodyBoundsOffsetsX[boundsTableIndex];
    mBoundsOffset.mY = gTogeMetBodyBoundsOffsetsY[boundsTableIndex];
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x10;
    mMainTileContact.SetBoundsFromObject(this, &gTogeMetBodyZeroBoundsRecord, &gTogeMetBodyZeroBoundsRecord,
                                         &gTogeMetBodyZeroBoundsRecord, NULL);
    u8 positionTableIndex = mCrawlSideIndex;
    mCrawlPos.SetComponents(mPos.x + gTogeMetBodyCrawlPosOffsetsX[positionTableIndex],
                            mPos.y + gTogeMetBodyCrawlPosOffsetsY[positionTableIndex], mPos.z);
    mMainTileContact.mPosition = &mCrawlPos;
    mMainTileContact.SetCrawlSideAndDirection(gTogeMetBodyCrawlSideBySideIndex[mCrawlSideIndex], mCrawlDirection);
    mRotation.mAngleX = mMainTileContact.mSlopeAngle;
    if (mCrawlDirection == 0) {
        mRotation.mAngleX = -mRotation.mAngleX;
    }
    mDirectionSign = gSignByDirection[mCrawlDirection];
    mCrawlPathIndex = gTogeMetBodyCrawlPathIndexByDirection[mCrawlDirection];
    mPosPathIndex = 0x20;
    mAnglePathIndex = gTogeMetBodyAnglePathIndexByDirection[mCrawlDirection];
    s32 i;
    s32 originX = mPos.x;
    s32 originY = mPos.y;
    s32 pathX = originX - (gTogeMetBodyPathOffsetsX[mCrawlSideIndex] << 3);
    s32 pathY = originY - (gTogeMetBodyPathOffsetsY[mCrawlSideIndex] << 3);
    for (i = 0; i < 64; i++) {
        mPathPoints[i].mX = pathX;
        mPathPoints[i].mY = pathY;
        pathX = pathX + MUL_FIXED12_ROUNDED(gTogeMetBodyPathOffsetsX[mCrawlSideIndex], 0x400);
        pathY = pathY + MUL_FIXED12_ROUNDED(gTogeMetBodyPathOffsetsY[mCrawlSideIndex], 0x400);
    }
    mCrawlPos.x = mPathPoints[mCrawlPathIndex].mX;
    mCrawlPos.y = mPathPoints[mCrawlPathIndex].mY;
    mPos.x = mPathPoints[mPosPathIndex].mX;
    mPos.y = mPathPoints[mPosPathIndex].mY;
    SetCurrentFunc(&TogeMetBody::AdvanceCrawl, 0);
    return TRUE;
}

const s16 gTogeMetBodyDefeatedAngleXByFacing[2] = {0x300, -0x300};
const s32 gTogeMetBodyCrawlPosOffsetsX[4] = {0x7000, 0x0, -0x7000, 0x0};
const ColliderParams gTogeMetBodyColliderParams = {0x0, 0x8000, 0x6000, 0x6000, 0x4,
                                                   0x0, 0x93,   0xfffc, 0x0,    ResolveEnemyOrPlayerContact};
const s32 gMoveSpeedByCrawlDirection[2] = {0x400, -0x400};

BOOL TogeMetBody::TryCreateModelsOrLocateTexture() {
    if (mTogeMetBodyNsbmdAndMetNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_TOGE_MET_BODY_NSBMD),
                                                        FindSlotFileData(FILE_ENEMY_MET_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    mTogeMetBodyNsbmdAndMetNsbca.StartAnimation(0, 0, 0x1000, 0);
    return TRUE;
}

BOOL TogeMetBody::SetCurrentFunc(TogeMetBodyFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void TogeMetBody::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL TogeMetBody::AdvanceCrawl(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mMoveSpeed = gMoveSpeedByCrawlDirection[mCrawlDirection];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT && mMoveSpeed != 0) {
        Vector unusedVector;
        s32 slopeTableIndex = (u16) mMainTileContact.mSlopeAngle >> 4;
        mVelocity.x = (((s64) mMoveSpeed * FX_SinCosTable_[slopeTableIndex * 2 + 1] + 0x800) >> 12);
        mVelocity.y = (((s64) mMoveSpeed * FX_SinCosTable_[slopeTableIndex * 2] + 0x800) >> 12);
        mVelocity.z = 0;
        mCrawlPos += *&mVelocity;
        if (mMainTileContact.AdvanceCrawl() == 0) {
            mMoveSpeed = 0;
            mCollider.RemoveFromColliderList();
            mTargetVelocity.y = -0x4000;
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
            mFacing = ((mPos.x & 0x8000) >> 15) ^ 1;
            AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, 0);
            StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
            return TRUE;
        }
        mCrawlPathIndex = mCrawlPathIndex + mDirectionSign;
        mPosPathIndex = mPosPathIndex + mDirectionSign;
        mAnglePathIndex = mAnglePathIndex + mDirectionSign;
        mCrawlPathIndex = mCrawlPathIndex & 0x3f;
        mPosPathIndex = mPosPathIndex & 0x3f;
        mAnglePathIndex = mAnglePathIndex & 0x3f;
        mPathPoints[mCrawlPathIndex].mX = mCrawlPos.x;
        mPathPoints[mCrawlPathIndex].mY = mCrawlPos.y;
        mPos.x = mPathPoints[mPosPathIndex].mX;
        mPos.y = mPathPoints[mPosPathIndex].mY;
        if (mCrawlDirection != 0) {
            mCrawlSideIndex = ((u16) mRotation.mAngleX + 0x2000 & 0xc000) >> 14;
        } else {
            mCrawlSideIndex = (u16) ((0x2000 - mRotation.mAngleX) & 0xc000) >> 14;
        }
        mTogeMetBodyNsbmdAndMetNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mCrawlDirection != 0) {
            mRotation.mAngleX = FX_Atan2Idx(mPathPoints[mAnglePathIndex].mY - mCrawlPos.y,
                                            mPathPoints[mAnglePathIndex].mX - mCrawlPos.x);
            mCollider.SetRotatedOffset(mRotation.mAngleX, 0, 0x8000);
        } else {
            mRotation.mAngleX = FX_Atan2Idx(mPathPoints[mAnglePathIndex].mY - mCrawlPos.y,
                                            mCrawlPos.x - mPathPoints[mAnglePathIndex].mX);
            mCollider.SetRotatedOffset(-mRotation.mAngleX, 0, 0x8000);
        }
        mBoundsOffset.mX = mCollider.mParams.mOffsetX >> 12;
        mBoundsOffset.mY = mCollider.mParams.mOffsetY >> 12;
    }
    return TRUE;
}

BOOL TogeMetBody::ReverseCrawlAndTurn(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mMainTileContact.ReverseCrawlAt(&mPathPoints[mAnglePathIndex]);
        mCrawlSideIndex = mMainTileContact.mCrawlSide;
        mCrawlDirection = mMainTileContact.mCrawlDirection;
        mDirectionSign = gSignByDirection[mCrawlDirection];
        u8 swappedValue = mCrawlPathIndex;
        mCrawlPathIndex = mAnglePathIndex;
        mAnglePathIndex = swappedValue;
        mRotation.mAngleX = -mRotation.mAngleX;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mRotation.mAngleY = mRotation.mAngleY + gRotateYawPerCallByFacing[mCrawlDirection];
        if (mRotation.mAngleY == gFacingAngleY[mCrawlDirection]) {
            SetCurrentFunc(&TogeMetBody::AdvanceCrawl, 0);
            return TRUE;
        }
    }
    return TRUE;
}

ProcessKindRecord gTogeMetBodyRecord = {{CreateTogeMetBody, 0x93, 0xaa}, LoadTogeMetBodyNsbmdAndMetNsbca};
s32 gTogeMetBodyPathOffsetsX[4] = {0x1000, 0x0, -0x1000, 0x0};
const s16 gTogeMetBodySoundStartedAngleXByFacing[2] = {0xc00, -0xc00};
const u8 gTogeMetBodyCrawlSideBySideIndex[4] = {0x0, 0x1, 0x2, 0x3};
const s32 gTogeMetBodyBoundsOffsetsX[4] = {0x0, -0x8, 0x0, 0x8};
const s32 gTogeMetBodyBoundsOffsetsY[4] = {0x8, 0x0, -0x8, 0x0};
const s32 gTogeMetBodyCrawlSideOffsetsY[4] = {0x0, 0x8000, 0x11000, 0x8000};

s32 TogeMetBody::Release() {
    return TRUE;
}

void TogeMetBody::NotifyEndRequested() {}

s32 TogeMetBody::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    RefreshDrawScale();
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixY(&gScratchMatrix,
                          gTogeMetBodyDrawAngleYByCrawlDirection[mCrawlDirection] - drawRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix,
                          drawRotation.mAngleY - gTogeMetBodyDrawAngleYByCrawlDirection[mCrawlDirection]);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mTogeMetBodyNsbmdAndMetNsbca.mDrawMatrix = gScratchMatrix;
    mTogeMetBodyNsbmdAndMetNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}

BOOL TogeMetBody::AdvanceNormalState() {
    u32 globalBits = gGlobalReactionFlags;
    if (((globalBits & 0xa) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[0]) != 0) ||
        ((globalBits & 0x14) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[1]) != 0)) {
        StartKnockedUpward();
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void TogeMetBody::ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject) {
    if (otherObject->mKindNumber == PROCESS_KIND_CONTENT_BLOCK) {
        mContactSide = (collider->mHalfOverlapColumns[4] & 0x80000000) >> 31;
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, 0);
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        mPendingReactions = mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        return;
    }
    if ((mCrawlSideIndex & 1) != 0) {
        s32 halfOverlapRow = collider->mHalfOverlapRows[4];
        s32 velocityY = mVelocity.y;
        if ((velocityY < 0 && halfOverlapRow > 0) || (velocityY > 0 && halfOverlapRow < 0)) {
            SetCurrentFunc(&TogeMetBody::ReverseCrawlAndTurn, 0);
        }
    } else {
        s32 halfOverlapColumn = collider->mHalfOverlapColumns[4];
        s32 velocityX = mVelocity.x;
        if ((velocityX < 0 && halfOverlapColumn > 0) || (velocityX > 0 && halfOverlapColumn < 0)) {
            SetCurrentFunc(&TogeMetBody::ReverseCrawlAndTurn, 0);
        }
    }
}

const u8 gTogeMetBodyAnglePathIndexByDirection[4] = {0x4, 0x3c, 0x0, 0x0};
const s16 gTogeMetBodyDrawAngleYByCrawlDirection[2] = {0x4000, -0x4000};
const s32 gTogeMetBodyPathOffsetsY[4] = {0x0, 0x1000, 0x0, -0x1000};
const s32 gTogeMetBodyCrawlPosOffsetsY[4] = {0x0, -0x7000, 0x0, 0x7000};
const u8 gTogeMetBodyCrawlPathIndexByDirection[4] = {0x3c, 0x4, 0x0, 0x0};
const s32 gTogeMetBodyCrawlSideOffsetsX[4] = {0x0, 0x8000, 0x0, -0x9000};
const TileBoundsRecord gTogeMetBodyZeroBoundsRecord = {0, 0, 0};

BOOL LoadTogeMetBodyNsbmdAndMetNsbca(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TOGE_MET_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MET_NSBCA, 0);
    return TRUE;
}

BOOL TogeMetBody::AdvanceDefeatedFlightState() {
    if (mCrawlDirection != 0) {
        mRotation.mAngleX = mRotation.mAngleX - gTogeMetBodyDefeatedAngleXByFacing[mFacing];
    } else {
        mRotation.mAngleX = mRotation.mAngleX + gTogeMetBodyDefeatedAngleXByFacing[mFacing];
    }
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshFallSlowdownAndAddRipple(-0x300);
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL TogeMetBody::AdvanceSoundStartedFlightState() {
    if (mCrawlDirection != 0) {
        mRotation.mAngleX = mRotation.mAngleX - gTogeMetBodySoundStartedAngleXByFacing[mFacing];
    } else {
        mRotation.mAngleX = mRotation.mAngleX + gTogeMetBodySoundStartedAngleXByFacing[mFacing];
    }
    AdvancePosByVelocity();
    AdvanceVelocityY();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

void TogeMetBody::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                      u8 unreadValue) {
    s16 savedAngleY = mRotation.mAngleY;
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
    mRotation.mAngleY = savedAngleY;
}

s32 TogeMetBody::ReactToHazard() {}
