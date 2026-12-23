#include "ov059/obj_cork.h"
#include "main/sound_requests.h"
#include "ov059/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateObjCork(void) {
    return new ObjCork;
}

BOOL LoadObjCorkNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_CORK_NSBMD, 0);
    return TRUE;
}

BOOL ObjCork::TryCreateModelsOrLocateTexture() {
    return mObjCorkNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_OBJ_CORK_NSBMD), 0, 0) != 0;
}

BOOL ObjCork::SetCurrentFunc(ObjCorkFn newFunc, s32 funcArgument) {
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

void ObjCork::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL ObjCork::AdvanceFirstStepOnly(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    }
    return TRUE;
}

BOOL ObjCork::AdvanceMoveSpinAndEmit(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x8000;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = 0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = 0;
        StartSoundId(SE_OBJ_CORK_PON, &mPos);
    } else if (step != FUNC_STEP_EXIT) {
        if (RequestEndIfOutOfBounds(0) != 0) {
            return TRUE;
        }
        AdvancePosByVelocity();
        mRotation.mAngleX = mRotation.mAngleX + 0x1000;
        Vector emitterPos = mPos;
        emitterPos.y -= 0x18000;
        mEmitter154Handle = KeepOrAddEmitterEntry(mEmitter154Handle, 0x9a, emitterPos, NULL, NULL, NULL, NULL);
    }
    return TRUE;
}

s32 ObjCork::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = 0x18;
    mEndBoundsSize.mY = 0x30;
    mViewBoundsSize.mX = 0x18;
    mViewBoundsSize.mY = 0x30;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleX = 0;
    mBounds.InitWithBounds(this, -0xc000, 0x18000, 0xc000, -0x18000, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    mEmitter154Handle = 0;
    mCurrentFunc = 0;
    SetCurrentFunc(&ObjCork::AdvanceFirstStepOnly, 0);
    return TRUE;
}

BOOL ObjCork::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mBounds.RefreshBounds();
    return TRUE;
}

s32 ObjCork::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    mObjCorkNsbmd.mDrawMatrix = gScratchMatrix;
    mObjCorkNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 ObjCork::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}

ProcessKindRecord gObjCorkRecord = {{CreateObjCork, 0xcd, 0xfc}, LoadObjCorkNsbmd};
