#include "ov101/burner_1_x_6.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/course_scene.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/collider.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "ov101/burner1x3.h"
#include "ov101/i_tekkyu.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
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
#include "autoload_3/course_tables_rect_entries.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "ov010/slot_player.h"
#include "func_step.h"

const s16 gBurner1x6AngleZByDirection[4] = {0, -0x8000, 0x4000, -0x4000};
const ColliderParams gBurner1x6ColliderParams[4] = {
    {0x38000, 0, 0x30000, 0x5000, 4, 0, 1, 0, 0, Burner1x6ContactCallback},
    {-0x38000, 0, 0x30000, 0x5000, 4, 0, 1, 0, 0, Burner1x6ContactCallback},
    {0, 0x38000, 0x5000, 0x30000, 4, 0, 1, 0, 0, Burner1x6ContactCallback},
    {0, -0x38000, 0x5000, 0x30000, 4, 0, 1, 0, 0, Burner1x6ContactCallback}};
const Burner1x6Offset gBurner1x6OffsetByDirection[4] = {
    {0x8000, 0, 0}, {-0x8000, 0, 0}, {0, 0x8000, 0}, {0, -0x8000, 0}};
const s16 gBurner1x6EmitterDirections[4][3] = {{0x1000, 0, 0}, {-0x1000, 0, 0}, {0, 0x1000, 0}, {0, -0x1000, 0}};
const BoundsRecord gBurner1x6BoundsRecord = {-0x8000, 0x8000, 0x8000, -0x8000, 0, 0, 0};
const s16 gFireCannonAngleZByDirection[4] = {0, 0, 0x4000, 0x4000};
ProcessKindRecord gBurner1x6Record = {{CreateBurner1x6, 0xeb, 0xc6}, LoadBurner1x6Files};

Process *CreateBurner1x6(void) {
    return new Burner1x6;
}

BOOL LoadBurner1x6Files(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BURNER1X6_RIGHT_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FIRE_CANNON_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BURNER_ALL_NSBTA, 0);
    return TRUE;
}

void Burner1x6ContactCallback(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *ownOwner = (ReactiveObject *) ownCollider->mOwner;
    SlotPlayer *otherOwner = (SlotPlayer *) otherCollider->mOwner;
    BOOL isGroupOne = otherOwner->mGroup == 1;
    if (isGroupOne != 0) {
        otherOwner->TryTakeDamage(ownOwner, 0, 0x4000, 0);
    }
}

s8 GetBurner1x6DirectionFromCreationParam(u32 initWord) {
    return initWord & 3;
}

Burner1x6::Burner1x6() {
    Burner1x6Fn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
    mDirection = GetBurner1x6DirectionFromCreationParam(mCreationParam);
}

Burner1x6::~Burner1x6() {}

BOOL Burner1x6::TryCreateModelsOrLocateTexture() {
    if (mBurner1x6RightNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BURNER1X6_RIGHT_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (mBurnerAllNsbta.InitAnimationObjectAndCounter(&mBurner1x6RightNsbmd.mRenderObject,
                                                      FindSlotFileData(FILE_ENEMY_BURNER_ALL_NSBTA), 0, NULL) == 0) {
        return FALSE;
    }
    return mFireCannonNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_FIRE_CANNON_NSBMD), 0, 0) != 0;
}

s32 Burner1x6::TryInitOnCreate() {
    s8 direction = mDirection;
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0xb0;
    mEndBoundsSize.mY = 0xb0;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0xb0;
    mViewBoundsSize.mY = 0xb0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0x100000;
    mUnk_5e0 = 1;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = gBurner1x6AngleZByDirection[direction];
    mFireCannonScale.x = 0x1000;
    mFireCannonScale.y = 0x1000;
    mFireCannonScale.z = 0x1000;
    mFireCannonRotation.mAngleX = 0;
    mFireCannonRotation.mAngleY = 0;
    mFireCannonRotation.mAngleZ = gFireCannonAngleZByDirection[direction];
    mEmitterHandle = 0;
    mEmitterDirection[0] = gBurner1x6EmitterDirections[direction][0];
    mEmitterDirection[1] = gBurner1x6EmitterDirections[direction][1];
    mEmitterDirection[2] = gBurner1x6EmitterDirections[direction][2];
    mCollider.SetupCollider(this, &gBurner1x6ColliderParams[direction], 0);
    mBounds.InitFromRecord(this, (BoundsRecord *) &gBurner1x6BoundsRecord, 0, 0, NULL);
    mBounds.AddToList();
    SetCurrentFunc(&Burner1x6::AdvanceBurnerShown, 0);
    if (gCourseTables[0].mRecord->mFileAndHandlerTableIndex == 0x2f) {
        mIsExecuteHoldSkipped = 1;
    }
    return TRUE;
}

s32 Burner1x6::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mFireCannonRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 0);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mFireCannonNsbmd.mDrawMatrix = gScratchMatrix;
    mFireCannonNsbmd.DrawWithScale(&mFireCannonScale);
    Burner1x6Fn shownFunc = &Burner1x6::AdvanceBurnerShown;
    BOOL isBurnerShown = mCurrentFunc == shownFunc;
    if (isBurnerShown != 0) {
        const Burner1x6Offset *offsetRow = &gBurner1x6OffsetByDirection[mDirection];
        s32 drawX = mPos.x + offsetRow->mOffsetX;
        s32 drawZ = mPos.z + offsetRow->mOffsetZ;
        s32 drawY = mPos.y + offsetRow->mOffsetY;
        drawPos.x = drawX;
        drawPos.z = drawZ;
        drawPos.y = drawY;
        drawRotation.mAngleX = mRotation.mAngleX;
        drawRotation.mAngleY = mRotation.mAngleY;
        drawRotation.mAngleZ = mRotation.mAngleZ;
        CallWrapPositionFunc(&drawPos, &drawRotation, 0);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
        mBurner1x6RightNsbmd.mDrawMatrix = gScratchMatrix;
        mBurner1x6RightNsbmd.DrawWithScale(&mScale);
    }
    return TRUE;
}

BOOL Burner1x6::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    mBurnerAllNsbta.AdvanceAnimationFrame();
    mBounds.RefreshBounds();
    return TRUE;
}

BOOL Burner1x6::SetCurrentFunc(Burner1x6Fn newFunc, s32 funcArgument) {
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

void Burner1x6::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Burner1x6::AdvanceBurnerHidden, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Burner1x6::AdvanceBurnerHidden(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 0x78;
    } else if (step != FUNC_STEP_EXIT) {
        if ((gCourseEndFlags & COURSE_END_SLOT_BITS) == 0) {
            if (mTimer < 0x2d) {
                const Burner1x6Offset *offsetRow = &gBurner1x6OffsetByDirection[mDirection];
                Vector emitterPos(mPos.x + offsetRow->mOffsetX, mPos.y + offsetRow->mOffsetY, mPos.z);
                mEmitterHandle =
                    KeepOrAddEmitterEntry(mEmitterHandle, 0x6a, emitterPos, mEmitterDirection, NULL, NULL, NULL);
            }
            if (DecrementSignedHalfwordUnlessZero(&mTimer) == 0) {
                SetCurrentFunc(&Burner1x6::AdvanceBurnerShown, 0);
            }
        }
    }
    return TRUE;
}

BOOL Burner1x6::AdvanceBurnerShown(s32 funcArgument) {
    if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        switch (mCurrentFuncStep) {
            case FUNC_STEP_ENTER:
                mCurrentFuncStep++;
                mTimer = 0x5a;
                break;

            default:
                if (mCurrentFuncStep == 1) {
                    mCurrentFuncStep++;
                    StartSoundId(SE_OBJ_BURNER, &mPos);
                }
                if (DecrementSignedHalfwordUnlessZero(&mTimer) == 0 || (gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
                    mScale.x -= 0x1e0;
                    if (mScale.x < 0x100) {
                        mScale.x = 0x100;
                        SetCurrentFunc(&Burner1x6::AdvanceBurnerHidden, 0);
                    }
                    mScale.y = mScale.x;
                } else {
                    mScale.x += 0x1e0;
                    if (mScale.x > 0x1000) {
                        mScale.x = 0x1000;
                    }
                    mScale.y = mScale.x;
                }
                switch (mDirection) {
                    case BURNER_1X6_DIRECTION_UP:
                        UpdateColliderUp();
                        break;

                    case BURNER_1X6_DIRECTION_DOWN:
                        UpdateColliderDown();
                        break;

                    case BURNER_1X6_DIRECTION_LEFT:
                        UpdateColliderLeft();
                        break;

                    case BURNER_1X6_DIRECTION_RIGHT:

                    default:
                        UpdateColliderRight();
                        break;
                }

                mCollider.RecordListContacts(0);
                break;
        }
    }
    return TRUE;
}

void Burner1x6::UpdateColliderRight() {
    mCollider.mParams.mOffsetX = MUL_FIXED12_ROUNDED(gBurner1x6ColliderParams[0].mOffsetX, mScale.x);
    mCollider.mParams.mHalfWidth = MUL_FIXED12_ROUNDED(gBurner1x6ColliderParams[0].mHalfWidth, mScale.x);
    mCollider.mParams.mHalfHeight = MUL_FIXED12_ROUNDED(gBurner1x6ColliderParams[0].mHalfHeight, mScale.x);
}

void Burner1x6::UpdateColliderLeft() {
    const ColliderParams *tableRow;
    tableRow = &gBurner1x6ColliderParams[1];
    mCollider.mParams.mOffsetX = ((s64) tableRow->mOffsetX * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfWidth = ((s64) tableRow->mHalfWidth * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfHeight = ((s64) tableRow->mHalfHeight * mScale.x + 0x800 >> 12);
}

void Burner1x6::UpdateColliderUp() {
    const ColliderParams *tableRow;
    tableRow = &gBurner1x6ColliderParams[2];
    mCollider.mParams.mOffsetY = ((s64) tableRow->mOffsetY * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfWidth = ((s64) tableRow->mHalfWidth * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfHeight = ((s64) tableRow->mHalfHeight * mScale.x + 0x800 >> 12);
}

void Burner1x6::UpdateColliderDown() {
    const ColliderParams *const tableRow = &gBurner1x6ColliderParams[3];
    mCollider.mParams.mOffsetY = ((s64) tableRow->mOffsetY * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfWidth = ((s64) tableRow->mHalfWidth * mScale.x + 0x800 >> 12);
    mCollider.mParams.mHalfHeight = ((s64) tableRow->mHalfHeight * mScale.x + 0x800 >> 12);
}
