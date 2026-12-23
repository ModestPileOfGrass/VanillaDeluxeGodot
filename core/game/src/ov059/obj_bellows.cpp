#include "ov059/obj_bellows.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov059/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "ov011/slot_player_state.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gObjBellowsRecord = {{CreateObjBellows, 0xcb, 0xfa}, LoadObjBellowsNsbmd};

Process *CreateObjBellows(void) {
    return new ObjBellows;
}

BOOL LoadObjBellowsNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_BELLOWS_NSBMD, 0);
    return TRUE;
}

BOOL ObjBellows::TryCreateModelsOrLocateTexture() {
    return mObjBellowsNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_OBJ_BELLOWS_NSBMD), 0, 0) != 0;
}

BOOL ObjBellows::SetCurrentFunc(ObjBellowsFn newFunc, s32 funcArgument) {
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

void ObjBellows::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 ObjBellows::UpdateContactLevel() {
    s32 contactLevel = 0;
    TileContact *contact = mBounds.mAttachedContacts[0];
    while (contact != NULL) {
        ColliderObject *owner = contact->mOwner;
        if (owner != NULL && owner->mGroup == 1) {
            if (owner != NULL) {
                SlotPlayerState *player = (SlotPlayerState *) owner;
                if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                    mContactLevel = OBJ_BELLOWS_CONTACT_GROUND_POUND_DIVE;
                    return OBJ_BELLOWS_CONTACT_GROUND_POUND_DIVE;
                }
                if (contactLevel != OBJ_BELLOWS_CONTACT_GROUND_POUND_DIVE) {
                    contactLevel = 1;
                }
            }
        }
        contact = contact->mNextAttached[0];
    }
    mContactLevel = contactLevel;
    return contactLevel;
}

void ObjBellows::UpdateJointScales(s32 scaleInput) {
    scaleInput = scaleInput - 0x8000;
    if (scaleInput < 0x1000) {
        scaleInput = 0x1000;
    }
    s32 jointScale = MUL_FIXED12_ROUNDED(scaleInput, 0xaa);
    mJointScale = jointScale;
    mInverseJointScale = FX_Inv(jointScale);
}

void ObjBellows::UpdateBoundsTopAndJointScales(s32 topY) {
    {
        PlaneVector *localTopLeft = &mBounds.mLocalTopLeft;
        PlaneVector topLeft = *localTopLeft;
        PlaneVector *localBottomRight = &mBounds.mLocalBottomRight;
        PlaneVector bottomRight = *localBottomRight;
        topLeft.mY = topY;
        PlaneVector boundsTopLeft = topLeft;
        PlaneVector boundsBottomRight = bottomRight;
        mBounds.SetLocalBoundsFromVectors(&boundsTopLeft, &boundsBottomRight, NULL);
    }
    UpdateJointScales(topY);
}

BOOL ObjBellows::AdvanceStepThenSwitchToContactWait(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        SetCurrentFunc(&ObjBellows::AdvanceUntilContactThenLower, 0);
    }
    return TRUE;
}

BOOL ObjBellows::AdvanceUntilContactThenLower(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        UpdateBoundsTopAndJointScales(0x20000);
    } else if (step != FUNC_STEP_EXIT) {
        switch (mContactLevel) {
            case 1:
                mContactFlags = mContactFlags | 1;
                mLowerShift = 2;
                SetCurrentFunc(&ObjBellows::AdvanceLowerTopUntilNoContact, 0);
                break;
            case OBJ_BELLOWS_CONTACT_GROUND_POUND_DIVE:
                mContactFlags = mContactFlags | 2;
                mLowerShift = 0;
                SetCurrentFunc(&ObjBellows::AdvanceLowerTopUntilNoContact, 0);
                break;
        }
    }
    return TRUE;
}

BOOL ObjBellows::AdvanceLowerTopUntilNoContact(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartSoundId(SE_OBJ_CORK_PUSH, &mPos);
    } else if (step != FUNC_STEP_EXIT) {
        s32 topY = mBounds.mLocalTopLeft.mY;
        s32 topYPerCall = 0x10000;
        topYPerCall -= topY;
        topYPerCall = (topYPerCall >> mLowerShift) - 0x200;
        if (topYPerCall < -0x2000) {
            topYPerCall = -0x2000;
        }
        topY += topYPerCall;
        if (topY < 0x10000) {
            topY = 0x10000;
        }
        UpdateBoundsTopAndJointScales(topY);
        if (topY == 0x10000 && mContactLevel == 0) {
            SetCurrentFunc(&ObjBellows::AdvanceRiseTop, 0);
        }
    }
    return TRUE;
}

BOOL ObjBellows::AdvanceRiseTop(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartSoundId(SE_OBJ_CORK_PULL, &mPos);
    } else if (step != FUNC_STEP_EXIT) {
        s32 topY = mBounds.mLocalTopLeft.mY;
        s32 topYPerCall = 0x20000;
        topYPerCall -= topY;
        topYPerCall = (topYPerCall >> 2) + 0x200;
        if (topYPerCall > 0x2000) {
            topYPerCall = 0x2000;
        }
        topY += topYPerCall;
        if (topY > 0x20000) {
            topY = 0x20000;
        }
        UpdateBoundsTopAndJointScales(topY);
        if (topY == 0x20000) {
            SetCurrentFunc(&ObjBellows::AdvanceUntilContactThenLower, 0);
        }
    }
    return TRUE;
}

s32 ObjBellows::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x10;
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x20;
    mViewBoundsSize.mX = 0x20;
    mViewBoundsSize.mY = 0x20;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBounds.InitWithBounds(this, -0xf000, 0x20000, 0xf000, 0, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    mContactFlags = 0;
    mContactLevel = 0;
    mJointScale = 0x1000;
    mInverseJointScale = 0x1000;
    SetRenderObjectCallback(WriteObjBellowsJointScales);
    SetRenderObjectUser(this);
    mCurrentFunc = 0;
    SetCurrentFunc(&ObjBellows::AdvanceStepThenSwitchToContactWait, 0);
    return TRUE;
}

BOOL ObjBellows::AdvanceNormalState() {
    UpdateContactLevel();
    AdvanceCurrentFunc(0);
    mBounds.RefreshBounds();
    return TRUE;
}

s32 ObjBellows::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mObjBellowsNsbmd.mDrawMatrix = gScratchMatrix;
    mObjBellowsNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 ObjBellows::Release() {
    {
        Vector offsetPos = mPos;
        offsetPos.y += 0x8000;
        CreateEmitters118To120At(offsetPos);
    }
    mBounds.RemoveFromList();
    return TRUE;
}

void ObjBellows::SetRenderObjectUser(void *user) {
    mObjBellowsNsbmd.mRenderObject.mPtrUser = user;
}

void WriteObjBellowsJointScales(NNSG3dRS *renderState) {
    if (renderState->mC[1] == OBJ_BELLOWS_SCALED_NODE) {
        ObjBellows *bellows = (ObjBellows *) renderState->mRenderObj->mPtrUser;
        if (bellows != NULL) {
            renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~1;
            renderState->mJntAnmResult->mScale.x = bellows->mJointScale;
            renderState->mJntAnmResult->mScale.y = 0x1000;
            renderState->mJntAnmResult->mScale.z = 0x1000;
        }
    }
    if (renderState->mC[1] == OBJ_BELLOWS_INVERSE_SCALED_NODE) {
        ObjBellows *bellows = (ObjBellows *) renderState->mRenderObj->mPtrUser;
        if (bellows != NULL) {
            renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~1;
            renderState->mJntAnmResult->mScale.x = bellows->mInverseJointScale;
            renderState->mJntAnmResult->mScale.y = 0x1000;
            renderState->mJntAnmResult->mScale.z = 0x1000;
        }
    }
}

void ObjBellows::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mObjBellowsNsbmd.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}
