#include "ov086/sand_tornado.h"
#include "fixed12.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "model_material_set.h"
#include "ov086/wheel_lift.h"
#include "ov000/reactive_object.h"
#include "ov010/common.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/three_part_quad.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/sound_requests.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL AreIntegersEqual(s32 first, s32 second) {
    return first == second;
}

Process *CreateSandTornado(void) {
    return new SandTornado;
}

BOOL LoadSandTornadoFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_TORNADO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_TORNADO_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_TORNADO_NSBTA, 0);
    return TRUE;
}

void ResolveSandTornadoContact(Collider *ownerCollider, Collider *otherCollider) {
    SlotPlayer *slotPlayer = (SlotPlayer *) otherCollider->mOwner;
    ReactiveObject *ownObject = (ReactiveObject *) ownerCollider->mOwner;
    if (!AreIntegersEqual(slotPlayer->mGroup, 1)) {
        return;
    }
    if (AreIntegersEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        return;
    }
    if (slotPlayer->AreActionsOpenForKind() == 0) {
        if (!AreIntegersEqual(slotPlayer->mKind, 6)) {
            return;
        }
    }
    GuidedByObjectState *guidedState = &slotPlayer->mGuidedByObjectState;
    guidedState->mContactThisCall = 1;
    Vector *objectPos = &ownObject->mPos;
    Vector *slotPlayerPos = &slotPlayer->mPos;
    if (AreIntegersEqual(guidedState->mGuided, 0)) {
        s32 startOffsetX = slotPlayerPos->x - objectPos->x;
        guidedState->mGuided = 1;
        guidedState->mHorizontalOffset = startOffsetX;
        guidedState->mAngle = 0;
        guidedState->mLiftRemaining = 10;
        guidedState->mAnchorPos.x = objectPos->x;
        guidedState->mAnchorPos.y = objectPos->y;
        guidedState->mAnchorPos.z = objectPos->z;
        if (startOffsetX < 0) {
            guidedState->mUnk_22 = 1;
        } else {
            guidedState->mUnk_22 = 0;
        }
        slotPlayer->TryEnterGuidedByObjectState();
    } else {
        guidedState->mAngle = guidedState->mAngle + 0x800;
        ApproachTargetValueByFraction(&guidedState->mHorizontalOffset, 0, 0x800, 0x100, 0x2000);
    }
    s32 horizontalOffset = guidedState->mHorizontalOffset;
    s32 angleTableEntry = FX_CosIdx((u16) guidedState->mAngle);
    s32 objectX = objectPos->x;
    s32 previousX = slotPlayerPos->x;
    slotPlayerPos->x = objectX + MUL_FIXED12_ROUNDED(horizontalOffset, angleTableEntry);
    if (slotPlayerPos->x - previousX < 0) {
        guidedState->mExitSpeed = -0x800;
    } else {
        guidedState->mExitSpeed = 0x800;
    }
    if (DecrementHalfwordUnlessZero(&guidedState->mLiftRemaining) == 0) {
        slotPlayer->mVelocity.y = 0x1000;
    }
}

SandTornado::SandTornado() {}

SandTornado::~SandTornado() {}

BOOL SandTornado::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_SAND_TORNADO_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_SAND_TORNADO_NSBCA);
    if (mSandTornadoNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_SAND_TORNADO_NSBTA);
    return mSandTornadoNsbta.InitAnimationObjectAndCounter(&mSandTornadoNsbmdAndNsbca.mRenderObject, patternFileData, 0,
                                                           mSandTornadoNsbmdAndNsbca.mTextureResource) != 0;
}

s32 SandTornado::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mPos.z = 0x100000;
    mUnk_4d8 = 0;
    mUnk_4dc = 0;
    NNS_G3dMdlSetMdlPolygonID(mSandTornadoNsbmdAndNsbca.mModelResource, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(mSandTornadoNsbmdAndNsbca.mModelResource, 1, 6);
    mSandTornadoNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
    mSandTornadoNsbta.StartAnimation(0, 0, 0x800, 0);
    mCollider.SetupCollider(this, &gSandTornadoColliderParams, 0);
    mCollider.AddToColliderList();
    return TRUE;
}

s32 SandTornado::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX + 0x800);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mSandTornadoNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mSandTornadoNsbmdAndNsbca.DrawWithScale(&mScale);
    return TRUE;
}

BOOL SandTornado::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    mSandTornadoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    mSandTornadoNsbta.AdvanceAnimationFrame();
    RequestEndIfOutOfBounds(0);
    Vector soundPos;
    s32 soundZ = mPos.z;
    s32 soundY = mPos.y + 0x60000;
    s32 soundX = mPos.x;
    soundPos.x = soundX;
    soundPos.y = soundY;
    soundPos.z = soundZ;
    StartSoundIdUnlessRunning(SE_AMB_TORNADO, &soundPos);
    return TRUE;
}

BOOL SandTornado::SetCurrentFunc(SandTornadoFn newFunc, s32 funcArgument) {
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

void SandTornado::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&SandTornado::AdvanceStepOnly, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL SandTornado::AdvanceStepOnly(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    }
    return TRUE;
}

ProcessKindRecord gSandTornadoRecord = {{CreateSandTornado, 0xe1, 0xbc}, LoadSandTornadoFiles};
const ColliderParams gSandTornadoColliderParams = {0, 0x38000, 0x40000, 0x38000, 4,
                                                   0, 1,       0,       0,       ResolveSandTornadoContact};
