#include "ov010/growing_part_quad_bar.h"
#include "main/sound_requests.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov010/segment_chain.h"
#include "types.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gKindRecord267 = {{CreateGrowingPartQuadBar, 0x10b, 0x110}, LoadPartQuadBarFilesWrapper};

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

Process *CreateGrowingPartQuadBar(void) {
    return new GrowingPartQuadBar();
}

void GrowingPartQuadBar::FlagSameSlotContact(GrowingPartQuadBar *owner, ReactiveObject *other) {
    if (other == NULL) {
        return;
    }
    if (IsSlotPlayerGroupObject(other) == 0) {
        return;
    }
    if (other->mOwnerSlot == owner->mOwnerSlot) {
        owner->mHasSlotContact = 1;
    }
}

BOOL LoadPartQuadBarFilesWrapper(void) {
    LoadPartQuadBarFiles();
    return TRUE;
}

GrowingPartQuadBar::GrowingPartQuadBar() {
    mCurrentFunc = 0;
    mPrevFunc = 0;
}

GrowingPartQuadBar::~GrowingPartQuadBar() {}

BOOL GrowingPartQuadBar::TryCreateModelsOrLocateTexture() {
    return TryFillPartQuadBarTextureParams(mPartQuadBar.mTextureParams);
}

s32 GrowingPartQuadBar::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mPartQuadBarLength = 0;
    mHasSlotContact = 0;
    mBounds.InitWithBounds(this, -0x10000, mPartQuadBarLength, 0xf000, 0, GrowingPartQuadBar::FlagSameSlotContact, 0, 0,
                           0, 0, 0);
    mBounds.AddToList();
    mPartQuadBar.SetupLengthAndParts(mPartQuadBarLength, 0, 0, 0, 1, 0);
    SetCurrentFunc(&GrowingPartQuadBar::AdvanceGrowPartQuadBarLength, 0);
    return 1;
}

s32 GrowingPartQuadBar::DrawObject() {
    if (mPartQuadBarLength != 0) {
        Vector drawPos(mPos.x, mPos.y + (mPartQuadBarLength >> 1), mPos.z);
        Rotation drawRotation(mRotation);
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        NNS_G3dGeFlushBuffer();
        G3_LoadMtx43(&gViewMatrix);
        DrawAtSnappedPos(&mPartQuadBar, &drawPos, 0);
    }
    return 1;
}

s32 GrowingPartQuadBar::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault(0);
    mBounds.RefreshBounds();
    mHasSlotContact = 0;
    return 1;
}

BOOL GrowingPartQuadBar::SetCurrentFunc(GrowingPartQuadBarFn newFunc, s32 argument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(argument);
    }
    return TRUE;
}

BOOL GrowingPartQuadBar::AdvanceCurrentFuncOrDefault(s32 argument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&GrowingPartQuadBar::AdvanceToBlinkOnSlotSignal, 0);
    }
    return (this->*mCurrentFunc)(argument);
}

BOOL GrowingPartQuadBar::AdvanceToBlinkOnSlotSignal(s32 argument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (GetSlotSignal(mOwnerSlot) == 3) {
            SetCurrentFunc(&GrowingPartQuadBar::AdvanceTimerBlinkAndRequestEnd, 0);
        }
    }
    return TRUE;
}

BOOL GrowingPartQuadBar::AdvanceGrowPartQuadBarLength(s32 argument) {
    s8 step = mCurrentFuncStep;
    switch (step) {
        case FUNC_STEP_EXIT:
            break;
        case FUNC_STEP_ENTER:
            mCurrentFuncStep = step + 1;
            break;
        default:
            if (step == 1) {
                mCurrentFuncStep = step + 1;
                StartSoundId(SE_OBJ_DOKAN_APP, &mPos);
            }
            mPartQuadBarLength = mPartQuadBarLength + 0x1000;
            if (mPartQuadBarLength > 0x30000) {
                mPartQuadBarLength = 0x30000;
                SetCurrentFunc(&GrowingPartQuadBar::AdvanceToBlinkOnSlotSignal, 0);
                SetSlotSignal(mOwnerSlot, 2);
            }
            mBounds.mLocalTopLeft.mY = mPartQuadBarLength;
            mPartQuadBar.mLength = mPartQuadBarLength;
            break;
    }
    return TRUE;
}
