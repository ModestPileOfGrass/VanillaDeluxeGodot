#include "ov101/burner1x3.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov101/burner_1_x_6.h"
#include "ov101/i_tekkyu.h"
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
#include "main/slot_players.h"
#include "ov000/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/sound_requests.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "ov010/slot_player.h"
#include "func_step.h"

const s16 gBurner1x3FireCannonAngleZ[4] = {0, 0, 0x4000, 0x4000};
const s16 gBurner1x3AngleZByDirection[4] = {0, -0x8000, 0x4000, -0x4000};
const BoundsRecord gBurner1x3BoundsRecord = {-0x8000, 0x8000, 0x8000, -0x8000, 0, 0, 0};
const BurnerOffset gBurner1x3OffsetByDirection[4] = {{0x8000, 0, 0}, {-0x8000, 0, 0}, {0, 0x8000, 0}, {0, -0x8000, 0}};
const ColliderParams gBurner1x3ColliderParams[4] = {
    {0x1c000, 0, 0x14000, 0x5000, 4, 0, 1, 0, 0, Burner1x3ContactCallback},
    {-0x1c000, 0, 0x14000, 0x5000, 4, 0, 1, 0, 0, Burner1x3ContactCallback},
    {0, 0x1c000, 0x5000, 0x14000, 4, 0, 1, 0, 0, Burner1x3ContactCallback},
    {0, -0x20000, 0x5000, 0x18000, 4, 0, 1, 0, 0, Burner1x3ContactCallback}};
ProcessKindRecord gBurner1x3Record = {{CreateBurner1x3, 0xea, 0xc5}, LoadBurner1x3Files};

Process *CreateBurner1x3(void) {
    return new Burner1x3;
}

BOOL LoadBurner1x3Files(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BURNER1X3_RIGHT_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FIRE_CANNON_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BURNER_ALL_NSBTA, 0);
    return TRUE;
}

void Burner1x3ContactCallback(Collider *firstCollider, Collider *secondCollider) {
    ReactiveObject *firstOwner = (ReactiveObject *) firstCollider->mOwner;
    SlotPlayer *secondOwner = (SlotPlayer *) secondCollider->mOwner;
    BOOL isGroupOne = secondOwner->mGroup == 1;
    if (isGroupOne != 0) {
        secondOwner->TryTakeDamage(firstOwner, 0, 0x4000, 0);
    }
}

s8 GetDirectionFromCreationParam(u32 directionBits) {
    return directionBits & 3;
}

Burner1x3::Burner1x3() {
    Burner1x3Fn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
    mDirection = GetDirectionFromCreationParam(mCreationParam);
}

Burner1x3::~Burner1x3() {}

BOOL Burner1x3::TryCreateModelsOrLocateTexture() {
    if (mBurner1x3RightNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BURNER1X3_RIGHT_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (mBurnerAllNsbta.InitAnimationObjectAndCounter(&mBurner1x3RightNsbmd.mRenderObject,
                                                      FindSlotFileData(FILE_ENEMY_BURNER_ALL_NSBTA), 0, NULL) == 0) {
        return FALSE;
    }
    return mFireCannonNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_FIRE_CANNON_NSBMD), 0, 0) != 0;
}

s32 Burner1x3::TryInitOnCreate() {
    s8 direction = mDirection;
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0x50;
    mEndBoundsSize.mY = 0x50;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x50;
    mViewBoundsSize.mY = 0x50;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0x100000;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = gBurner1x3AngleZByDirection[direction];
    mFireCannonScale.x = 0x1000;
    mFireCannonScale.y = 0x1000;
    mFireCannonScale.z = 0x1000;
    mFireCannonRotation.mAngleX = 0;
    mFireCannonRotation.mAngleY = 0;
    mFireCannonRotation.mAngleZ = gBurner1x3FireCannonAngleZ[direction];
    mCollider.SetupCollider(this, &gBurner1x3ColliderParams[direction], 0);
    mCollider.AddToColliderList();
    mBounds.InitFromRecord(this, (BoundsRecord *) &gBurner1x3BoundsRecord, 0, 0, NULL);
    mBounds.AddToList();
    return TRUE;
}

s32 Burner1x3::DrawObject() {
    const BurnerOffset *offsetRow = &gBurner1x3OffsetByDirection[mDirection];
    Vector drawPos(mPos.x + offsetRow->mOffsetX, mPos.y + offsetRow->mOffsetY, mPos.z + offsetRow->mOffsetZ);
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 0);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mBurner1x3RightNsbmd.mDrawMatrix = gScratchMatrix;
    mBurner1x3RightNsbmd.DrawWithScale(&mScale);
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawRotation.mAngleX = mFireCannonRotation.mAngleX;
    drawRotation.mAngleY = mFireCannonRotation.mAngleY;
    drawRotation.mAngleZ = mFireCannonRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 0);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mFireCannonNsbmd.mDrawMatrix = gScratchMatrix;
    mFireCannonNsbmd.DrawWithScale(&mFireCannonScale);
    return TRUE;
}

BOOL Burner1x3::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    mBounds.RefreshBounds();
    return TRUE;
}

BOOL Burner1x3::SetCurrentFunc(Burner1x3Fn newFunc, s32 funcArgument) {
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

void Burner1x3::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Burner1x3::AdvanceAnimationAndSound, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Burner1x3::AdvanceAnimationAndSound(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mBurnerAllNsbta.AdvanceAnimationFrame();
        StartSoundIdUnlessRunning(SE_OBJ_BURNER_LEVEL, &mPos);
    }
    return TRUE;
}
