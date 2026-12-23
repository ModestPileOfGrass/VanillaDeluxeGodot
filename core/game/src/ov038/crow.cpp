#include "ov038/crow.h"
#include "fixed12.h"
#include "ov038/common.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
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
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "func_step.h"

Process *CreateCrow(void) {
    return new Crow;
}

BOOL Crow::SetCurrentFunc(CrowFn newFunc) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*mCurrentFunc)();
    }
    mPrevFunc = mCurrentFunc;
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*mCurrentFunc)();
    return TRUE;
}

void Crow::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

BOOL Crow::AdvanceMoveUntilPastViewCenter() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCrowNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
        mVelocity.x = gVelocityXOrMoveSpeedByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s8 nearestOwnerSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
        AdvancePosByVelocity();
        Vector *slotViewVelocity = &gSlotViewVelocity[nearestOwnerSlot];
        mPos.x = mPos.x + slotViewVelocity->x;
        s32 viewCenterX = ComputeViewCenterX(nearestOwnerSlot);
        if ((mFacing == FACING_RIGHT && mPos.x > viewCenterX + 0x20000) ||
            (mFacing != FACING_RIGHT && mPos.x < viewCenterX - 0x20000)) {
            mTargetSlot = nearestOwnerSlot;
            SetCurrentFunc(&Crow::AdvanceArcThenPickDiveOrArcCapped);
            return TRUE;
        }
        mCrowNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crow::AdvanceArcThenPickDiveOrArcCapped() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCrowNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mMoveSpeed = gVelocityXOrMoveSpeedByFacing[mFacing];
        mMoveAngle = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mMoveAngle = mMoveAngle + 0x100000;
        ApproachTargetValue(&mMoveSpeed, gMoveSpeedOrTargetByFacing[mFacing], 0x20);
        mVelocity.x = MUL_FIXED12_ROUNDED(mMoveSpeed, FX_CosIdx((s32) (mMoveAngle >> 12)));
        mVelocity.y = MUL_FIXED12_ROUNDED(0x600, FX_SinIdx((s32) (mMoveAngle >> 12)));
        AdvancePosByVelocity();
        Vector *slotViewVelocity = &gSlotViewVelocity[mTargetSlot];
        mPos.x = mPos.x + slotViewVelocity->x;
        if (mMoveAngle >= 0xc000000) {
            Vector *slotObjectPos = &GetObjectBySlot(mTargetSlot)->mPos;
            mTargetPos.x = slotObjectPos->x;
            mTargetPos.y = slotObjectPos->y;
            mTargetPos.z = slotObjectPos->z;
            if (mTargetPos.y + 0x28000 <= mPos.y) {
                SetCurrentFunc(&Crow::AdvanceDiveState);
            } else {
                SetCurrentFunc(&Crow::AdvanceArcCapped);
            }
            return TRUE;
        }
        mRotation.mAngleY = gCrowAngleYByFacing[mFacing] + (mMoveAngle >> 12);
        if (mRotation.mAngleZ != -ANGLE_QUARTER_TURN) {
            if (ApproachTargetAngleByDivisor(&mRotation.mAngleZ, -0x4000, 0x40, 0x200, 0x40) == 0) {
                mRotation.mAngleZ = -ANGLE_QUARTER_TURN;
            }
        }
        mCrowNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crow::AdvanceDiveState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCrowNsbmdAndNsbca.StartAnimation(3, 0x40000000, 0x800, 0);
        mDiveTableIndex = (mPos.y - mTargetPos.y - 0x30000) >> 16;
        if ((s16) mDiveTableIndex < 0) {
            mDiveTableIndex = 0;
        } else if (mDiveTableIndex > 7) {
            mDiveTableIndex = 7;
        }
        mDiveVelocityYAngle = 0;
        mAngleZTurnRemaining = 0x1c000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        SlotPlayer *slotPlayer = GetObjectBySlot(mTargetSlot);
        Vector *slotPlayerPos = &slotPlayer->mPos;
        if (mMoveAngle < 0x10000000) {
            mMoveAngle = mMoveAngle + (gCrowDiveAnglePerCall[mDiveTableIndex] << 12);
        }
        mDiveVelocityYAngle = mDiveVelocityYAngle + (gCrowDiveVelocityYAnglePerCall[mDiveTableIndex] << 12);
        if (mDiveVelocityYAngle > 0x8000000) {
            mDiveVelocityYAngle = 0x8000000;
        }
        if (mAngleZTurnRemaining != 0) {
            mAngleZTurnRemaining = mAngleZTurnRemaining - 0x800;
            mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
        }
        mVelocity.x =
            MUL_FIXED12_ROUNDED(mMoveSpeed, FX_CosIdx((s32) ((mMoveAngle & 0xffff000) >> 12)));
        mVelocity.y = MUL_FIXED12_ROUNDED(-gCrowDiveSpeedY[mDiveTableIndex],
                                          FX_SinIdx((s32) ((mDiveVelocityYAngle & 0xffff000) >> 12)));
        Vector *slotViewVelocity = &gSlotViewVelocity[mTargetSlot];
        mPos.x = mPos.x + slotViewVelocity->x;
        AdvancePosByVelocity();
        s16 targetAngleY = ComputeAngleFromComponents(mVelocity.x, -mVelocity.y);
        ApproachTargetAngle(&mRotation.mAngleY, targetAngleY, 0x200);
        s16 targetAngleX = ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]);
        ApproachTargetAngle(&mRotation.mAngleX, targetAngleX, 0x200);
        if ((mFacing == FACING_RIGHT && mPos.x > slotPlayerPos->x + 0x10000) ||
            (mFacing != FACING_RIGHT && mPos.x < slotPlayerPos->x - 0x10000)) {
            SetCurrentFunc(&Crow::AdvanceApproachVelocityTargets);
            return TRUE;
        }
        mCrowNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s16 gCrowAngleYByFacing[2] = {0x3000, -0x3000};
const s16 gCrowDiveAnglePerCall[8] = {0x100, 0xc0, 0xa0, 0x80, 0x60, 0x50, 0x48, 0x40};

BOOL Crow::AdvanceApproachVelocityTargets() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCrowNsbmdAndNsbca.StartAnimation(0, 0, 0x2000, 0);
        mTargetVelocity.x = gCrowTargetVelocityXByFacing[mFacing];
        mVerticalTarget = 0x4000;
        mVerticalAcceleration = -0x300;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        Vector *slotViewVelocity = &gSlotViewVelocity[mTargetSlot];
        mPos.x = mPos.x + slotViewVelocity->x;
        AdvancePosByVelocity();
        ApproachTargetVelocityX();
        ApproachTargetVelocityY();
        s16 targetAngleX = ComputeAngleFromComponents(-(mVelocity.y - 0x1000), mVelocity.x * gSignByDirection[mFacing]);
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, targetAngleX, 8, 0x400);
        if (mRotation.mAngleY != gCrowAngleYByFacing[mFacing]) {
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, gCrowAngleYByFacing[mFacing], 0x10, 0x400);
        }
        if (mRotation.mAngleZ != 0) {
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleZ, 0, 0x10, 0x400);
        }
        mCrowNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crow::AdvanceArcCapped() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCrowNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
        mMoveSpeed = gMoveSpeedOrTargetByFacing[mFacing];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mMoveAngle = mMoveAngle + 0x100000;
        if (mMoveAngle > 0x10000000) {
            mMoveAngle = 0x10000000;
        }
        mVelocity.x =
            MUL_FIXED12_ROUNDED(mMoveSpeed, FX_CosIdx((s32) ((mMoveAngle & 0xffff000) >> 12)));
        mVelocity.y = MUL_FIXED12_ROUNDED(0x600, FX_SinIdx((s32) ((mMoveAngle & 0xffff000) >> 12)));
        AdvancePosByVelocity();
        Vector *slotViewVelocity = &gSlotViewVelocity[mTargetSlot];
        mPos.x = mPos.x + slotViewVelocity->x;
        mRotation.mAngleY = gCrowAngleYByFacing[mFacing] + (mMoveAngle >> 12);
        if (mRotation.mAngleZ != 0) {
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleZ, 0, 0x10, 0x400);
        }
        mCrowNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL LoadCrowFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CROW_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CROW_NSBCA, 0);
    return TRUE;
}

BOOL Crow::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_CROW_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_CROW_NSBCA);
    if (mCrowNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Crow::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0xc00;
    mScale.y = 0xc00;
    mScale.z = 0xc00;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gCrowAngleYByFacing[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mStompSoundId = 0x6f;
    mColliderParams = gCrowColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    SetCurrentFunc(&Crow::AdvanceMoveUntilPastViewCenter);
    return TRUE;
}

BOOL Crow::AdvanceNormalState() {
    AdvanceCurrentFunc();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void Crow::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    u8 contactSide = (mCollider.mHalfOverlapColumns[0] & 0x80000000) >> 31;
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 1) {
            mOwnerSlot = otherObject->mOwnerSlot;
            mContactSide = contactSide;
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        }
        return;
    }
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    otherObject->TryTakeDamage(this, 0, 0x4000, 0);
}

const s32 gMoveSpeedOrTargetByFacing[2] = {0x3000, -0x3000};
const s16 gCrowDiveSpeedY[8] = {0x1800, 0x1b6d, 0x1eda, 0x2247, 0x25b4, 0x2921, 0x2c8e, 0x2ffb};

const s32 gCrowTargetVelocityXByFacing[2] = {0x2000, -0x2000};

void Crow::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration, u8 unreadValue) {
    Vector emitterPos;
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
    emitterPos = ComputeVectorSum(mPos, mCenterOffset);
    CreateEmitterAt(0x9d, &emitterPos);
    CreateEmitterAt(0x9e, &emitterPos);
}

const s16 gCrowDiveVelocityYAnglePerCall[8] = {0x280, 0x220, 0x1f0, 0x1c8, 0x1b0, 0x1a0, 0x190, 0x182};
const ColliderParams gCrowColliderParams = {0, 0, 0x8000, 0x4000, 4, 0, 0x93, -2, 0, ResolveEnemyOrPlayerContact};
ProcessKindRecord gCrowRecord = {{CreateCrow, 0x94, 0xac}, LoadCrowFiles};

void Crow::ReactToStomp() {
    mFacing = mContactSide;
    StartDefeatedFlight(gSignByDirection[mFacing] << 11, 0, -0x300, 0);
}

const s32 gVelocityXOrMoveSpeedByFacing[2] = {0x2000, -0x2000};

void Crow::ReactToGroundPoundDive() {
    Vector emitterPos;
    ReactiveObject::ReactToGroundPoundDive();
    emitterPos = ComputeVectorSum(mPos, mCenterOffset);
    CreateEmitterAt(0x9d, &emitterPos);
    CreateEmitterAt(0x9e, &emitterPos);
}

s32 Crow::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    RefreshDrawScale();
    mCrowNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mCrowNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}

void Crow::NotifyEndRequested() {}

s32 Crow::Release() {
    return TRUE;
}
