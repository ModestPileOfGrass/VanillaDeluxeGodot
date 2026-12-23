#include "ov068/bilikyu.h"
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
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "neighbor_slope_rules.h"
#include "ov068/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"
#include "ov010/slot_player.h"

Process *CreateBilikyu(void) {
    return new Bilikyu;
}

BOOL LoadBilikyuAndElecFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BILIKYU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ELEC_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BILIKYU_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ELEC_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ELEC_NSBTA, 0);
    return TRUE;
}

ProcessKindRecord gBilikyuRecord = {{CreateBilikyu, 0x6e, 0x80}, LoadBilikyuAndElecFiles};
const ColliderParams gBilikyuColliderParams = {0x0, 0x0,  0xa000, 0xa000, 0x4,
                                               0x0, 0x91, 0x0,    0x0,    ResolveEnemyOrPlayerContact};

BOOL Bilikyu::SetCurrentFunc(BilikyuFn newFunc, s32 funcArgument) {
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

void Bilikyu::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Bilikyu::AdvanceElecShown, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

void Bilikyu::UpdateBobOffset() {
    mBobFrames = mBobFrames + 1;
    if ((mBobFrames & 0x20) != 0) {
        mBobOffset = mBobOffset - 0x200;
    } else {
        mBobOffset = mBobOffset + 0x200;
    }
}

BOOL Bilikyu::AdvanceElecShown(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBilikyuNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mElecNsbtp.StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        UpdateBobOffset();
        mBilikyuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        mElecNsbtp.AdvanceAnimationFrame();
        mElecNsbta.mAnimationObject->mFrame = mElecNsbtp.mFrameCounter.mFramePosition;
    }
    return TRUE;
}

BOOL Bilikyu::AdvanceElecHidden(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBilikyuNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x800, 0);
        mTimer = 0x78;
        StartSoundId(SE_PLY_TOUCH_BIRI, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        UpdateBobOffset();
        mBilikyuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mBilikyuNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                SetCurrentFunc(&Bilikyu::AdvanceElecShown, 0);
                return TRUE;
            }
        }
    }
    return TRUE;
}

BOOL Bilikyu::TryCreateModelsOrLocateTexture() {
    if (mBilikyuNsbmdAndNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_BILIKYU_NSBMD),
                                                 FindSlotFileData(FILE_ENEMY_BILIKYU_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mElecNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_ELEC_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (mElecNsbtp.InitAnimationObjectAndCounter(&mElecNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_ELEC_NSBTP), 0,
                                                 mElecNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    return ((AnimationHolder *) &mElecNsbta)
               ->InitAnimationObject(&mElecNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_ELEC_NSBTA), 0, NULL) != 0;
}

s32 Bilikyu::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    if ((mCreationParam & 0x10) != 0) {
        mPos.x = mPos.x + 0x8000;
    }
    if ((mCreationParam & 0x20) != 0) {
        mPos.y = mPos.y - 0x8000;
    }
    mEndBoundsSize.mX = 0x150;
    mEndBoundsSize.mY = 0x150;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x30;
    mViewBoundsSize.mY = 0x30;
    mDepthIndex = mCreationParam & 1;
    mPos.z = gDepthPosZByIndex[mDepthIndex];
    mColliderParams = gBilikyuColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mBobFrames = 0;
    mBobOffset = 0;
    mRotation.mAngleY = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Bilikyu::AdvanceElecShown, 0);
    return TRUE;
}

BOOL Bilikyu::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void Bilikyu::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    BilikyuFn elecShownFunc = &Bilikyu::AdvanceElecShown;
    BOOL isElecShown = mCurrentFunc == elecShownFunc;
    if (isElecShown != 0) {
        if (otherObject->TryTakeDamage(this, 0, 0x4000, 3) != 0) {
            SetCurrentFunc(&Bilikyu::AdvanceElecHidden, 0);
        }
    }
}

s32 Bilikyu::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    drawPos.y = drawPos.y + mBobOffset;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    RefreshDrawScale();
    mBilikyuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mBilikyuNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    BilikyuFn elecShownFunc = &Bilikyu::AdvanceElecShown;
    BOOL isElecShown = mCurrentFunc == elecShownFunc;
    if (isElecShown != 0) {
        mElecNsbmd.mDrawMatrix = gScratchMatrix;
        mElecNsbmd.DrawWithScale(&mDrawScale);
    }
    return TRUE;
}

void Bilikyu::NotifyEndRequested() {}

s32 Bilikyu::Release() {
    return TRUE;
}
