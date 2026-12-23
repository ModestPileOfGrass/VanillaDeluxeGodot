#include "ov087/waterland_uzu.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/view_bounds_checks.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/approach_target_values.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov087/water_current.h"
#include "ov087/w_maruta.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "model_material_set.h"
#include "autoload_3/scratch_matrix.h"
#include "main/sound_requests.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline SlotPlayer *GetColliderOwnerAsPlayer(Collider *collider) {
    return (SlotPlayer *) collider->mOwner;
}

static inline BOOL IsValueEqualToComparisonValue(s32 value, s32 comparisonValue) {
    return value == comparisonValue;
}

Process *CreateWaterlandUzu(void) {
    return new WaterlandUzu;
}

BOOL LoadWaterlandUzuFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WATERLAND_UZU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WATERLAND_UZU_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WATERLAND_UZU_NSBTA, 0);
    return TRUE;
}

void ResolveWaterlandUzuContact(Collider *collider, Collider *otherCollider) {
    SlotPlayer *ownerObject = (SlotPlayer *) collider->mOwner;
    SlotPlayer *slotPlayer = GetColliderOwnerAsPlayer(otherCollider);
    if (!IsValueEqualToComparisonValue(slotPlayer->mGroup, 1)) {
        return;
    }
    if (IsValueEqualToComparisonValue(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        collider->mContactCategoryBits = collider->mContactCategoryBits & ~1;
        return;
    }
    Vector *ownerPos = &ownerObject->mPos;
    Vector *slotPlayerPos = &slotPlayer->mPos;
    s32 absDeltaX = slotPlayerPos->x - ownerPos->x;
    s32 deltaY = slotPlayerPos->y - ownerPos->y;
    if (absDeltaX < 0) {
        absDeltaX = -absDeltaX;
    }
    s32 limitX;
    if (deltaY <= 0) {
        limitX = 0x18000;
    } else {
        limitX = MUL_FIXED12_ROUNDED(deltaY, 0x500) + 0x18000;
    }
    if (absDeltaX > limitX) {
        collider->mContactCategoryBits = collider->mContactCategoryBits & ~1;
        return;
    }
    s32 extraVelocityX;
    s32 extraVelocityY;
    if (slotPlayerPos->x < ownerPos->x) {
        extraVelocityX = 0xe00;
    } else {
        extraVelocityX = -0xe00;
    }
    if (deltaY < 0x10000) {
        extraVelocityY = -0x3000;
    } else {
        extraVelocityY = -0x1b00;
    }
    slotPlayer->mExtraVelocity.x = extraVelocityX;
    slotPlayer->mExtraVelocity.y = extraVelocityY;
    slotPlayer->mExtraVelocity.z = 0;
}

WaterlandUzu::WaterlandUzu() {
    WaterlandUzuFn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
}

WaterlandUzu::~WaterlandUzu() {}

BOOL WaterlandUzu::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdFileData = FindSlotFileData(FILE_ENEMY_WATERLAND_UZU_NSBMD);
    NNSG3dResFileHeader *nsbcaFileData = FindSlotFileData(FILE_ENEMY_WATERLAND_UZU_NSBCA);
    if (mWaterlandUzuNsbmdAndNsbca.TryInitModelAndAnm(nsbmdFileData, nsbcaFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mWaterlandUzuNsbta.InitAnimationObjectAndCounter(&mWaterlandUzuNsbmdAndNsbca.mRenderObject,
                                                            FindSlotFileData(FILE_ENEMY_WATERLAND_UZU_NSBTA), 0,
                                                            mWaterlandUzuNsbmdAndNsbca.mTextureResource) != 0;
}

s32 WaterlandUzu::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mPos.z = 0x100000;
    NNS_G3dMdlSetMdlPolygonID(mWaterlandUzuNsbmdAndNsbca.mModelResource, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(mWaterlandUzuNsbmdAndNsbca.mModelResource, 1, 6);
    mWaterlandUzuNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
    mWaterlandUzuNsbta.StartAnimation(0, 0, 0x800, 0);
    mHidesWhenShrunk = mCreationParam & 1;
    mCollider.SetupCollider(this, &gWaterlandUzuColliderParams, 0);
    mCollider.AddToColliderList();
    return TRUE;
}

s32 WaterlandUzu::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX + 0x800);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mWaterlandUzuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mWaterlandUzuNsbmdAndNsbca.DrawWithScale(&mScale);
    return TRUE;
}

BOOL WaterlandUzu::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    mWaterlandUzuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    mWaterlandUzuNsbta.AdvanceAnimationFrame();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL WaterlandUzu::SetCurrentFunc(WaterlandUzuFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

BOOL WaterlandUzu::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&WaterlandUzu::AdvanceTimerThenShrinkState, 0);
    }
    return (this->*mCurrentFunc)(funcArgument);
}

void WaterlandUzu::StartSoundAboveUnlessRunning() {
    Vector soundPos;
    s32 soundX = mPos.x;
    s32 soundZ = mPos.z;
    s32 soundY = mPos.y + 0x60000;
    soundPos.x = soundX;
    soundPos.y = soundY;
    soundPos.z = soundZ;
    StartSoundIdUnlessRunning(SE_AMB_WATER_TORNADO, &soundPos);
}

BOOL WaterlandUzu::AdvanceTimerThenShrinkState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        if (step == FUNC_STEP_ENTER) {
            mCurrentFuncStep = step + 1;
            mTimer = 0xd2;
            mCollider.AddToColliderList();
        } else {
            if (step == 1) {
                s32 isOutsideFirstSlotView = IsBoundsOutsideView(&mPos, &gWaterlandUzuBoundsRect, 0);
                s32 isOutsideSecondSlotView = IsBoundsOutsideView(&mPos, &gWaterlandUzuBoundsRect, 1);
                if (isOutsideFirstSlotView == 0 || isOutsideSecondSlotView == 0) {
                    mCurrentFuncStep = mCurrentFuncStep + 1;
                }
            } else if (DecrementSignedHalfwordUnlessZero(&mTimer) == 0) {
                SetCurrentFunc(&WaterlandUzu::AdvanceShrinkState, 0);
                return TRUE;
            }
            StartSoundAboveUnlessRunning();
        }
    }
    return TRUE;
}

BOOL WaterlandUzu::AdvanceShrinkState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        if (step == FUNC_STEP_ENTER) {
            mCurrentFuncStep = step + 1;
            mCollider.RemoveFromColliderList();
            mTimer = 0xf0;
        } else if (step == 1) {
            s32 approachResult =
                ApproachTargetValueByFraction(&mScale.x, mHidesWhenShrunk != 0 ? 0 : 0x200, 0x200, 0x1000, 0x10);
            mScale.z = mScale.x;
            mScale.y = mScale.z;
            if (approachResult == 0) {
                mCurrentFuncStep = mCurrentFuncStep + 1;
                if (mHidesWhenShrunk != 0) {
                    mVisible = 0;
                }
            }
        } else if (DecrementSignedHalfwordUnlessZero(&mTimer) == 0) {
            SetCurrentFunc(&WaterlandUzu::AdvanceGrowState, 0);
            return TRUE;
        }
    }
    return TRUE;
}

const BoundsRect gWaterlandUzuBoundsRect = {0, 0x30000, 0x10000, 0x30000};

BOOL WaterlandUzu::AdvanceGrowState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        switch (step) {
            case FUNC_STEP_ENTER:
                mCurrentFuncStep = step + 1;
                mVisible = 1;
                break;
            default:
                StartSoundAboveUnlessRunning();
                s32 approachResult = ApproachTargetValueByFraction(&mScale.x, 0x1200, 0x200, 0x1000, 0x10);
                mScale.z = mScale.x;
                mScale.y = mScale.z;
                if (approachResult == 0) {
                    SetCurrentFunc(&WaterlandUzu::AdvanceTimerThenShrinkState, 0);
                    return TRUE;
                }
                break;
        }
    }
    return TRUE;
}

ProcessKindRecord gWaterlandUzuRecord = {{CreateWaterlandUzu, 0xe2, 0xbd}, LoadWaterlandUzuFiles};
const ColliderParams gWaterlandUzuColliderParams = {0, 0x50000, 0x50000, 0x90000, 4,
                                                    0, 0x21,    0,       0,       ResolveWaterlandUzuContact};
