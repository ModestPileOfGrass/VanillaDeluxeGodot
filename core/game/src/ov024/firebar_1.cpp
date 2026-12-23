#include "ov024/karon.h"
#include "main/sound_requests.h"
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
#include "ov024/dossun.h"
#include "ov024/firebar_1.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

Process *CreateFirebar1(void) {
    return new Firebar1;
}

BOOL LoadFirebar1Files(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FIREBAR1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FIREBAR1_NSBTP, 0);
    return TRUE;
}

BOOL Firebar1::SetCurrentFunc(Firebar1Fn *newFuncEntry) {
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

void Firebar1::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFirebar1Handler);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Firebar1::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
}

void Firebar1::ReactToBlueShellSlide() {}

BOOL Firebar1::AdvanceBarRotation() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mFirebar1Nsbtp.StartAnimation(0, 0, 0x1000, 0);
    } else if (step != FUNC_STEP_EXIT) {
        s32 angleStep;
        if (mBarAngleStepMode == 0) {
            angleStep = 0xc0;
        } else {
            angleStep = 0x100;
        }
        if (mIsAngleDecreasing == 0) {
            mBarAngle = (s16) mBarAngle + angleStep;
        } else {
            mBarAngle = (s16) mBarAngle - angleStep;
        }
        u8 i = 0;
        s32 multiplier = 12;
        for (; i < mBarSegmentCount; i++) {
            mSegmentColliders[i].mContactCategoryBits = 0;
            s32 tableIndex = (mBarAngle >> 4) * 2;
            mSegmentOffsets[i].x = multiplier * FX_SinCosTable_[tableIndex + 1];
            mSegmentOffsets[i].y = multiplier * FX_SinCosTable_[tableIndex];
            s32 x = mSegmentOffsets[i].x;
            s32 y = mSegmentOffsets[i].y + 0x8000;
            mSegmentColliders[i].mParams.mOffsetX = x;
            mSegmentColliders[i].mParams.mOffsetY = y;
            if (mHasOppositeBar == 1) {
                mSegmentColliders[i + mBarSegmentCount].mContactCategoryBits = 0;
                s32 halfTurnTableIndex = (u16) (s16) ((s16) mBarAngle + 0x8000) >> 4;
                halfTurnTableIndex = halfTurnTableIndex * 2;
                mSegmentOffsets[i + mBarSegmentCount].x = multiplier * FX_SinCosTable_[halfTurnTableIndex + 1];
                mSegmentOffsets[i + mBarSegmentCount].y = multiplier * FX_SinCosTable_[halfTurnTableIndex];
                s32 k = i + mBarSegmentCount;
                s32 oppositeX = mSegmentOffsets[k].x;
                s32 oppositeY = mSegmentOffsets[k].y + 0x8000;
                Collider *oppositeCollider = &mSegmentColliders[k];
                oppositeCollider->mParams.mOffsetX = oppositeX;
                oppositeCollider->mParams.mOffsetY = oppositeY;
            }
            multiplier += 12;
        }
        mFirebar1Nsbtp.AdvanceAnimationFrame();
        mRotation.mAngleZ = mRotation.mAngleZ + 0xa3d;
    }
    return TRUE;
}

BOOL Firebar1::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_FIREBAR1_NSBMD);
    if (mFirebar1Nsbmd.InitModelRenderObject(modelFileData, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_FIREBAR1_NSBTP);
    if (mFirebar1Nsbtp.InitAnimationObjectAndCounter(&mFirebar1Nsbmd.mRenderObject, patternFileData, 0,
                                                     mFirebar1Nsbmd.mTextureResource) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Firebar1::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return 0;
    }
    mPos.z = 0x80000;
    u32 creationParam = mCreationParam;
    mBarAngle = 0;
    mHasOppositeBar = creationParam >> 4 & 0xf;
    mBarAngleStepMode = creationParam >> 8 & 0xf;
    mIsAngleDecreasing = creationParam >> 12 & 1;
    mBarSegmentCount = creationParam & 0xf;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    u16 colliderCount = mBarSegmentCount;
    if (mHasOppositeBar == 1) {
        colliderCount = colliderCount << 1;
        colliderCount = (u16) colliderCount;
    }
    mCollider.SetupCollider(this, &gFirebar1ColliderParams, 0);
    mCollider.mParams.mOffsetX = 0;
    mCollider.mParams.mOffsetY = 0x8000;
    mCollider.mParams.mHalfWidth = 0x8000;
    mCollider.mParams.mHalfHeight = 0x8000;
    mCollider.AddToColliderList();
    for (u8 i = 0; i < colliderCount; i++) {
        ((&mSegmentColliders[i]))->SetupCollider(this, &gFirebar1ColliderParams, 0);
        ((&mSegmentColliders[i]))->AddToColliderList();
    }

    s32 multiplier = 12;
    for (u8 i = 0; i < mBarSegmentCount; i++) {
        s32 tableIndex = (mBarAngle >> 4) * 2;
        mSegmentOffsets[i].x = multiplier * FX_SinCosTable_[tableIndex + 1];
        mSegmentOffsets[i].y = multiplier * FX_SinCosTable_[tableIndex];
        if (mHasOppositeBar == 1) {
            s32 halfTurnTableIndex = (u16) ((s16) ((s16) mBarAngle + 0x8000)) >> 4;
            halfTurnTableIndex = halfTurnTableIndex * 2;
            mSegmentOffsets[i + mBarSegmentCount].x = multiplier * FX_SinCosTable_[halfTurnTableIndex + 1];
            mSegmentOffsets[i + mBarSegmentCount].y = multiplier * FX_SinCosTable_[halfTurnTableIndex];
        }
        multiplier += 12;
    }

    SetCurrentFunc(&gFirebar1Handler);
    return 1;
}

s32 Firebar1::AdvanceOnExecute() {
    if (gRegionPartNumber[0] != 0 && mPos.x == 0x878000 && gRegionEntryPassCount[0] >= 2) {
        RequestEndAndAdjustEntry(0);
        return TRUE;
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Firebar1::DrawObject() {
    Vector drawScale;
    drawScale.x = mScale.x;
    drawScale.y = mScale.y;
    drawScale.z = mScale.z;
    drawScale.x = 0x900;
    drawScale.y = 0x900;
    drawScale.z = 0x900;
    Vector drawPosition;
    drawPosition.x = 0;
    drawPosition.y = 0;
    drawPosition.z = 0;
    drawPosition.x = mPos.x;
    drawPosition.y = mPos.y;
    drawPosition.z = mPos.z;
    drawPosition.y = drawPosition.y + 0x8000;
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mFirebar1Nsbmd.mDrawMatrix = gScratchMatrix;
    mFirebar1Nsbmd.DrawWithScale(&drawScale);
    for (u8 i = 0; i < mBarSegmentCount; i++) {
        drawPosition.x = mPos.x;
        drawPosition.y = mPos.y;
        drawPosition.z = mPos.z;
        drawPosition.x = drawPosition.x + mSegmentOffsets[i].x;
        drawPosition.y = drawPosition.y + 0x8000 + mSegmentOffsets[i].y;
        WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        mFirebar1Nsbmd.mDrawMatrix = gScratchMatrix;
        mFirebar1Nsbmd.DrawWithScale(&mScale);
        if (mHasOppositeBar == 1) {
            drawPosition.x = mPos.x;
            drawPosition.y = mPos.y;
            drawPosition.z = mPos.z;
            drawPosition.x = drawPosition.x + mSegmentOffsets[i + mBarSegmentCount].x;
            drawPosition.y = drawPosition.y + 0x8000 + mSegmentOffsets[i + mBarSegmentCount].y;
            WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
            ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
            mFirebar1Nsbmd.mDrawMatrix = gScratchMatrix;
            mFirebar1Nsbmd.DrawWithScale(&mScale);
        }
    }
    return TRUE;
}

void Firebar1::NotifyEndRequested() {}

s32 Firebar1::Release() {
    for (u8 i = 0; i < 32; i++) {
        mSegmentColliders[i].RemoveFromColliderList();
    }
    return TRUE;
}

Firebar1Fn gFirebar1Handler = &Firebar1::AdvanceBarRotation;

const ColliderParams gFirebar1ColliderParams = {0, 0x8000, 0x4000, 0x4000, 4,
                                                0, 0x83,   4,      0,      ResolveEnemyOrPlayerContact};
ProcessKindRecord gFirebar1Record = {{CreateFirebar1, 0x41, 0x4f}, LoadFirebar1Files};
