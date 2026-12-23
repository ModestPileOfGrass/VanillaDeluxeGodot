#include "ov101/i_tekkyu.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "ov000/course_scene.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/collider.h"
#include "main/line_attachment.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov101/burner1x3.h"
#include "ov101/burner_1_x_6.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "ov000/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

const s16 gITekkyuAngleZPerFrameByOptionBit[2] = {0x80, -0x80};
const s32 gITekkyuPointDistances[2] = {0x48000, 0x20000};
const s16 gITekkyuAngleZTable[4] = {0, 0x4000, -0x8000, -0x4000};
const ColliderParams gITekkyuColliderParams = {0, 0, 0x10000, 0x10000, 4, 0, 0x83, 0, 0, ResolveEnemyOrPlayerContact};
ProcessKindRecord gITekkyuRecord = {{CreateITekkyu, 0x82, 0x94}, LoadITekkyuFiles};

Process *CreateITekkyu(void) {
    return new ITekkyu;
}

BOOL LoadITekkyuFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_TEKKYU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_TEKKYU_NSBCA, 0);
    return TRUE;
}

ITekkyu::ITekkyu() {
    ITekkyuFn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
}

ITekkyu::~ITekkyu() {}

BOOL ITekkyu::TryCreateModelsOrLocateTexture() {
    return mITekkyuNsbmdAndNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_I_TEKKYU_NSBMD),
                                                    FindSlotFileData(FILE_ENEMY_I_TEKKYU_NSBCA), 0, 0, 0) != 0;
}

s32 ITekkyu::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0xb0;
    mEndBoundsSize.mY = 0xb0;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0xb0;
    mViewBoundsSize.mY = 0xb0;
    u32 optionBits = mCreationParam;
    mAngleZPerFrame = gITekkyuAngleZPerFrameByOptionBit[(optionBits >> 4) & 1];
    mRotation.mAngleZ = gITekkyuAngleZTable[optionBits & 3];
    for (s32 i = 0; i < 2; i++) {
        mUnk_4ac[i].z = mPos.z;
    }
    mCollider.SetupCollider(this, &gITekkyuColliderParams, 0);
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    UpdateColliderAndPointsFromAngle();
    return TRUE;
}

s32 ITekkyu::DrawObject() {
    Vector drawPos;
    Rotation drawRotation;
    Vector drawScale(0x1000, 0x1000, 0x1000);
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawRotation.mAngleX = mRotation.mAngleX;
    drawRotation.mAngleY = mRotation.mAngleY;
    drawRotation.mAngleZ = mRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 0);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mITekkyuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mITekkyuNsbmdAndNsbca.DrawWithScale(&drawScale);
    return TRUE;
}

BOOL ITekkyu::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    mITekkyuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL ITekkyu::SetCurrentFunc(ITekkyuFn newFunc, s32 funcArgument) {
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

void ITekkyu::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&ITekkyu::AdvanceRotationState, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL ITekkyu::AdvanceRotationState(s32 funcArgument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep != FUNC_STEP_EXIT) {
        switch (currentStep) {
            case FUNC_STEP_ENTER:
                mCurrentFuncStep = currentStep + 1;
                break;

            default:
                mRotation.mAngleZ = mRotation.mAngleZ + mAngleZPerFrame;
                UpdateColliderAndPointsFromAngle();
                break;
        }
    }
    return TRUE;
}

void ITekkyu::UpdateColliderAndPointsFromAngle() {
    u16 angle = mRotation.mAngleZ;
    s16 tableSecond = FX_CosIdx(angle);
    s16 tableFirst = FX_SinIdx(angle);
    s32 offsetX = MUL_FIXED12_ROUNDED(gITekkyuPointDistances[0], tableSecond);
    s32 offsetY = MUL_FIXED12_ROUNDED(gITekkyuPointDistances[0], tableFirst);
    mCollider.mParams.mOffsetX = offsetX;
    mCollider.mParams.mOffsetY = offsetY - 0x3000;
    mUnk_4ac[0].x = mPos.x + offsetX;
    mUnk_4ac[0].y = mPos.y + offsetY;
    mUnk_4ac[1].x = mPos.x + MUL_FIXED12_ROUNDED(gITekkyuPointDistances[1], tableSecond);
    mUnk_4ac[1].y = mPos.y + MUL_FIXED12_ROUNDED(gITekkyuPointDistances[1], tableFirst);
}
