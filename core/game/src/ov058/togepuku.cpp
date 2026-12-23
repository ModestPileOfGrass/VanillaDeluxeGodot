#include "ov058/togepuku.h"
#include "main/sound_requests.h"
#include "ov058/common.h"
#include "ov000/reactive_object.h"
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
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact_find.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateTogepuku(void) {
    return new Togepuku;
}

BOOL Togepuku::SetCurrentFunc(TogepukuFn newFunc) {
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

void Togepuku::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

BOOL Togepuku::AdvanceFollowSurfaceThenDive() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        if (mIsReturningFromJump != 0) {
            mSpeedPerCall = 0x140;
        } else {
            mSpeedPerCall = 0x100;
        }
        mTogepukuNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s8 ownerSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
        AdvancePosByVelocity();
        ApproachTargetVelocityX();
        Vector *slotViewVelocity = &gSlotViewVelocity[ownerSlot];
        mPos.x += slotViewVelocity->x;
        if (mPos.y + 0x10000 < gSurfaceHeights[gCurrentSlot]) {
            mVelocity.y += 0x200;
            if (mVelocity.y > 0x400) {
                mVelocity.y = 0x400;
            }
        } else {
            mPos.y = gSurfaceHeights[gCurrentSlot] - 0x10000;
            mVelocity.y = 0;
            mIsReturningFromJump = 0;
            mSpeedPerCall = 0x100;
        }
        if (mUnk_2ca == 0) {
            s32 velocityX = mVelocity.x;
            if (mTargetVelocity.x == velocityX) {
                if ((velocityX > 0 && gViewLeft[ownerSlot] + gViewWidth[ownerSlot] - 0x40000 < mPos.x) ||
                    (velocityX < 0 && gViewLeft[ownerSlot] + 0x40000 > mPos.x)) {
                    mTargetVelocity.x = -mTargetVelocity.x;
                    mTurnCount = mTurnCount + 1;
                    if ((mTurnCount & 1) == 0) {
                        mTimer = 0x42;
                    }
                }
            }
        }
        mFacing = (mVelocity.x & 0x80000000) >> 31;
        s32 targetVelocityX = mTargetVelocity.x;
        if (targetVelocityX > 0 && mVelocity.x > -0x200) {
            mRotation.mAngleY += 0x400;
            s16 maxAngleY = gFacingAngleY[0];
            if (mRotation.mAngleY > maxAngleY) {
                mRotation.mAngleY = maxAngleY;
            }
        } else if (targetVelocityX < 0 && mVelocity.x < 0x200) {
            mRotation.mAngleY -= 0x400;
            s16 minAngleY = gFacingAngleY[1];
            if (mRotation.mAngleY < minAngleY) {
                mRotation.mAngleY = minAngleY;
            }
        }
        ApproachTargetAngle(&mRotation.mAngleX,
                            ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]), 0x180);
        mTogepukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mTimer != 0) {
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                SetCurrentFunc(&Togepuku::AdvanceDiveThenRise);
                return TRUE;
            }
        }
    }
    return TRUE;
}

BOOL Togepuku::AdvanceDiveThenRise() {
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVerticalAcceleration = -0x400;
        mVerticalTarget = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s8 ownerSlot = nearestSlotObject->mOwnerSlot;
        AdvancePosByVelocity();
        ApproachTargetVelocityY();
        Vector *slotViewVelocity = &gSlotViewVelocity[ownerSlot];
        mPos.x += slotViewVelocity->x;
        if (mPos.y + 0x10000 > gSurfaceHeights[gCurrentSlot]) {
            SetCurrentFunc(&Togepuku::AdvanceJumpUntilBelowSurface);
            return TRUE;
        }
        if (mVelocity.y == mVerticalTarget) {
            mVerticalTarget = 0x4e00;
        }
        ApproachTargetAngle(&mRotation.mAngleX,
                            ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]), 0x400);
        mTogepukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Togepuku::AdvanceJumpUntilBelowSurface() {
    FindNearestSlotObject(NULL, NULL);
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0x4e00;
        mVerticalTarget = -0x4e00;
        mSavedVelocityX = mVelocity.x;
        mVelocity.x = gSignByDirection[mFacing] << 13;
        mVerticalAcceleration = -0x300;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mVelocity.x = mSavedVelocityX;
        mVerticalTarget = 0;
        mVerticalAcceleration = 0;
    } else {
        AdvancePosByVelocity();
        ApproachTargetVelocityY();
        ApproachTargetAngle(&mRotation.mAngleX,
                            ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]), 0x200);
        if (mVelocity.y < 0 && mPos.y + 0x10000 < gSurfaceHeights[gCurrentSlot]) {
            mVelocity.y = -0x1800;
            mIsReturningFromJump = 1;
            SetCurrentFunc(&Togepuku::AdvanceFollowSurfaceThenDive);
            return TRUE;
        }
        mTogepukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

ProcessKindRecord gTogepukuRecord = {{CreateTogepuku, 0x96, 0xae}, LoadTogepukuFiles};
BOOL LoadTogepukuFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TOGEPUKU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TOGEPUKU_NSBCA, 0);
    return TRUE;
}

BOOL Togepuku::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_TOGEPUKU_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_TOGEPUKU_NSBCA);
    return mTogepukuNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

s32 Togepuku::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x2000;
    mScale.y = 0x2000;
    mScale.z = 0x2000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mCollider.SetupCollider(this, &gTogepukuColliderParams, 0);
    mCollider.AddToColliderList();
    mTurnCount = 0;
    mIsReturningFromJump = 0;
    mVelocity.x = gTogepukuVelocityXByFacing[mFacing];
    mTargetVelocity.x = mVelocity.x;
    SetCurrentFunc(&Togepuku::AdvanceFollowSurfaceThenDive);
    return TRUE;
}

void Togepuku::AddRippleEmittersSoundOnCrossing() {
    s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
    s32 prevSurfaceHeight = gPrevSurfaceHeights[gCurrentSlot];
    if ((mPrevPos.y <= prevSurfaceHeight && surfaceHeight < mPos.y) ||
        (mPos.y < surfaceHeight && prevSurfaceHeight <= mPrevPos.y)) {
        AddSurfaceRipple(mPos.x, 2);
        Vector emitterPos;
        emitterPos.SetComponents(mPos.x, surfaceHeight, mPos.z);
        CreateEmitterAt(0x10e, &emitterPos);
        CreateEmitterAt(0x10f, &emitterPos);
        CreateEmitterAt(0x113, &emitterPos);
        StartSoundId(SE_OBJ_SPRAY, &mPos);
    }
}

const s32 gTogepukuVelocityXByFacing[2] = {0x2800, -0x2800};
const ColliderParams gTogepukuColliderParams = {0, 0,    0x10000, 0x10000, 5,
                                                0, 0x93, 0xfffe,  0,       ResolveEnemyOrPlayerContact};

BOOL Togepuku::AdvanceNormalState() {
    AdvanceCurrentFunc();
    AddRippleEmittersSoundOnCrossing();
    if (mUnk_2ca != 0) {
        RequestEndIfOutOfBounds(0);
    } else {
        RequestEndIfOutOfBounds(2);
    }
    return TRUE;
}

s32 Togepuku::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    RefreshDrawScale();
    mTogepukuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mTogepukuNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}

void Togepuku::NotifyEndRequested() {}

s32 Togepuku::Release() {
    if ((mCreationParam & 0x10) != 0) {
        ReactiveObject *reactiveObject = FindObjectById<ReactiveObject>(mCreatorId);
        if (reactiveObject != NULL) {
            reactiveObject->mFirstTimer = 0xff;
        }
    }
    return TRUE;
}
