#include "ov025/gesso_child.h"
#include "main/save_blocks.h"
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
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

const s8 gGessoChildStartVelocityYNegated[] = {-8, 8, 8, -8};
const u8 gGessoChildReversalCountXByFacing[] = {0, 1, 1, 0};
const s8 gGessoChildStartVelocityXByFacing[] = {8, 8, -8, -8};
const s8 gGessoChildVelocitySigns[] = {1, -1, 0, 0};
const u8 gGessoChildReversalCountYByFacing[] = {0, 0, 1, 1};
const s32 gGessoChildVelocityTargets[] = {0x1000, -0x1000};
const u8 gGessoChildBobOffsetByFrame[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1};
const ColliderParams gGessoChildColliderParams = {0, 0,    0x4000, 0x4000, 4,
                                                  0, 0x81, 0xfffe, 0,      ResolveEnemyOrPlayerContact};

ProcessKindRecord gGessoChildRecord = {{CreateGessoChild, 0x92, 0xa9}, 0};

Process *CreateGessoChild(void) {
    return new GessoChild;
}

BOOL GessoChild::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_GESSO_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_GESSO_NSBCA);
    return mGessoNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

BOOL GessoChild::SetCurrentFunc(GessoChildFn newFunc) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)();
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)();
    }
    return TRUE;
}

void GessoChild::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

BOOL GessoChild::AdvanceLifetimeMoveAndAnimation() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mGessoNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mLifetimeRemaining = mLifetimeRemaining - 1;
        if (mLifetimeRemaining == 0) {
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
        if ((gCourseFrames & 7) == 0) {
            s32 verticalIndex = mReversalCountY & 1;
            mVelocity.y = mVelocity.y + (-gGessoChildVelocitySigns[verticalIndex] << 8);
            if (mVelocity.y == -gGessoChildVelocityTargets[verticalIndex]) {
                mReversalCountY = mReversalCountY + 1;
            }
            s32 horizontalIndex = mReversalCountX & 1;
            mVelocity.x = mVelocity.x + (gGessoChildVelocitySigns[horizontalIndex] << 8);
            if (mVelocity.x == gGessoChildVelocityTargets[horizontalIndex]) {
                mReversalCountX = mReversalCountX + 1;
            }
        }
        AdvancePosByVelocity();
        mGessoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mGessoNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mGessoNsbmdAndNsbca.mAnimationIndex == 0) {
                mGessoNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x800, 0);
            } else {
                mGessoNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
            }
        }
    }
    return TRUE;
}

s32 GessoChild::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mFlags = 0x230;
    mFacing = mCreationParam & 3;
    mLifetimeRemaining = (mCreationParam & 0xff0) >> 4;
    mReversalCountX = gGessoChildReversalCountXByFacing[mFacing];
    mReversalCountY = gGessoChildReversalCountYByFacing[mFacing];
    mVelocity.x = gGessoChildStartVelocityXByFacing[mFacing] << 8;
    mVelocity.y = -gGessoChildStartVelocityYNegated[mFacing] << 8;
    mCollider.SetupCollider(this, &gGessoChildColliderParams, 0);
    mCollider.AddToColliderList();
    SetCurrentFunc(&GessoChild::AdvanceLifetimeMoveAndAnimation);
    return TRUE;
}

BOOL GessoChild::AdvanceNormalState() {
    AdvanceCurrentFunc();
    if (mLifetimeRemaining < 0x30) {
        if ((mLifetimeRemaining & 2) != 0) {
            mVisible = 1;
        } else {
            mVisible = 0;
        }
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 GessoChild::DrawObject() {
    Vector drawPos;
    Vector unusedVector;
    Rotation drawRotation;
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawPos.y = drawPos.y - (gGessoChildBobOffsetByFrame[((u32) gCourseFrames >> 1) & 15] << 12);
    drawRotation.mAngleX = mRotation.mAngleX;
    drawRotation.mAngleY = mRotation.mAngleY;
    drawRotation.mAngleZ = mRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mGessoNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    RefreshDrawScale();
    mGessoNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}

void GessoChild::NotifyEndRequested() {}

s32 GessoChild::Release() {
    mCollider.RemoveFromColliderList();
    return TRUE;
}

void GessoChild::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadStoredByte) {
    mDefeated = 1;
    RequestEndAndAdjustEntry(mDefeated);
}

s32 GessoChild::ReactToHazard() {}

