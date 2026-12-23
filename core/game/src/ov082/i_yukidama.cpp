#include "ov082/i_yukidama.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "signed_word_pair.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "model_material_set.h"
#include "ov082/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL AreIntegersEqual(s32 first, s32 second) {
    return first == second;
}

static inline BOOL IsInvincibleTimerSet(s32 value) {
    return value != 0;
}

Process *CreateIYukidama(void) {
    return new IYukidama;
}

BOOL IYukidama::SetCurrentFunc(IYukidamaFn newFunc, s32 funcArgument) {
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

void IYukidama::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL IYukidama::AdvanceRollAndGrow(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mRolledDistance = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mVelocity.x > 0) {
            mFacing = FACING_RIGHT;
        } else {
            mFacing = FACING_LEFT;
        }
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 topContactResult = mMainTileContact.RefreshTopContactWithLine();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            s32 absVelocityX = mVelocity.x;
            if (absVelocityX < 0) {
                absVelocityX = -absVelocityX;
            }
            mRolledDistance = mRolledDistance + absVelocityX;
            if (mRolledDistance >= 0x1000) {
                mRolledDistance = 0;
                if (mSizeFactor < 0x4000) {
                    mSizeFactor = mSizeFactor + 0x24;
                    if (mSizeFactor > 0x4000) {
                        mSizeFactor = 0x4000;
                    }
                    s32 scaleValue = MUL_FIXED12_ROUNDED(mSizeFactor, 0x400);
                    mScale.x = scaleValue;
                    mScale.y = scaleValue;
                    mScale.z = scaleValue;
                    s32 scaledFirst = MUL_FIXED12_ROUNDED(mSizeFactor, -0x4000);
                    mUndersideBounds.mFirst = scaledFirst;
                    mTopBounds.mFirst = scaledFirst;
                    s32 scaledSecond = MUL_FIXED12_ROUNDED(mSizeFactor, 0x3000);
                    mUndersideBounds.mSecond = scaledSecond;
                    mTopBounds.mSecond = scaledSecond;
                    mUndersideBounds.mThird = MUL_FIXED12_ROUNDED(mSizeFactor, 0x8000);
                    mSideBounds.mFirst = MUL_FIXED12_ROUNDED(mSizeFactor, 0x6000);
                    mSideBounds.mSecond = MUL_FIXED12_ROUNDED(mSizeFactor, 0x7000);
                    mSideBounds.mThird = MUL_FIXED12_ROUNDED(mSizeFactor, 0x7000);
                    mMainTileContact.SetBoundsFromObject(this, (TileBoundsRecord *) &mTopBounds,
                                                         (TileBoundsRecord *) &mUndersideBounds,
                                                         (TileBoundsRecord *) &mSideBounds, NULL);
                    s32 scaledColliderValue = MUL_FIXED12_ROUNDED(mSizeFactor, 0x7000);
                    mCollider.mParams.mHalfWidth = scaledColliderValue;
                    mCollider.mParams.mHalfHeight = scaledColliderValue;
                    mCenterOffset.y = scaledColliderValue;
                    mCollider.mParams.mOffsetY = scaledColliderValue;
                    mBoundsOffset.mY = scaledColliderValue >> 12;
                }
            }
            mVelocity.y = 0;
            mEmitter242Handle = KeepOrAddEmitterEntry(mEmitter242Handle, 0xf2, mPos, NULL, NULL, NULL, NULL);
            StartSoundIdUnlessRunning(SE_OBJ_YUKIDAMA_ROLL, &mPos);
        }
        if (mMainTileContact.RefreshContactFlags(topContactResult) != 0) {
            mPendingReactions = mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
            return TRUE;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            mPendingReactions = mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
            return TRUE;
        }
        if (mVelocity.x > 0) {
            mRotation.mAngleZ -= 0x406;
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + 0x406;
        }
    }
    return TRUE;
}

BOOL ResolveIYukidamaContact(Collider *ownerCollider, Collider *otherCollider) {
    ReactiveObject *ownerObject;
    u8 isRightOfOther;
    WorldObject *otherObject = otherCollider->mOwner;
    ownerObject = (ReactiveObject *) ownerCollider->mOwner;
    isRightOfOther = ownerObject->IsRightOfOther(otherObject);
    if (otherObject->mGroup == 1) {
        if (IsColliderOffViewTop(ownerObject->mPos.y, ownerCollider, otherObject->mOwnerSlot) != 0) {
            return TRUE;
        }
        SlotPlayer *slotPlayer = (SlotPlayer *) otherObject;
        if (AreIntegersEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0 ||
            IsInvincibleTimerSet(gInvincibleTimers[otherObject->mOwnerSlot]) != 0 ||
            (slotPlayer->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            ownerObject->mContactSide = isRightOfOther ^ 1;
            ownerObject->mPendingReactions = ownerObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        } else {
            slotPlayer->TryTakeDamage(ownerObject, 0, 0x4000, 0);
        }
    } else if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *reactiveObject = (ReactiveObject *) otherObject;
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) != 0 ||
            reactiveObject->mKindNumber == PROCESS_KIND_I_YUKIDAMA) {
            reactiveObject->mContactSide = isRightOfOther;
            reactiveObject->mPendingReactions = reactiveObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
            StartSoundId(SE_EMY_KAME_KERU, &ownerObject->mPos);
        }
    }
    return TRUE;
}

BOOL LoadIYukidamaNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_YUKIDAMA_NSBMD, 0);
    return TRUE;
}

BOOL IYukidama::TryCreateModelsOrLocateTexture() {
    return mIYukidamaNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_YUKIDAMA_NSBMD), 0, 0) != 0;
}

s32 IYukidama::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    CombineOrClearAllMaterialFlags(mIYukidamaNsbmd.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mIYukidamaNsbmd.mModelResource, 1, 0x400);
    mEndBoundsSize.mX = 0x40;
    mEndBoundsSize.mY = 0x40;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 0x40;
    mViewBoundsSize.mY = 0x40;
    mScale.x = 0x400;
    mScale.y = 0x400;
    mScale.z = 0x400;
    mSizeFactor = 0x1000;
    mColliderOffsetX = 0;
    mColliderOffsetY = 0x8000;
    mColliderHalfWidth = 0x7000;
    mColliderHalfHeight = 0x7000;
    mCollider.SetupCollider(this, &gIYukidamaColliderParams, 0);
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mUndersideBounds = gIYukidamaUndersideBoundsRecord;
    mTopBounds = gIYukidamaTopBoundsRecord;
    mSideBounds = gIYukidamaSideBoundsRecord;
    mMainTileContact.SetBoundsFromObject(this, (TileBoundsRecord *) &mTopBounds, (TileBoundsRecord *) &mUndersideBounds,
                                         (TileBoundsRecord *) &mSideBounds, NULL);
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    SetCurrentFunc(&IYukidama::AdvanceRollAndGrow, 0);
    return TRUE;
}

BOOL IYukidama::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

ProcessKindRecord gIYukidamaRecord = {{CreateIYukidama, 0x9c, 0xb5}, LoadIYukidamaNsbmd};
const FixedTileBoundsRecord gIYukidamaTopBoundsRecord = {1, -0x4000, 0x3000, 0};

s32 IYukidama::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    drawPos.y = drawPos.y + mCenterOffset.y;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mIYukidamaNsbmd.mDrawMatrix = gScratchMatrix;
    mIYukidamaNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

void IYukidama::NotifyEndRequested() {}

s32 IYukidama::Release() {
    return TRUE;
}

s32 IYukidama::ReactToHazard() {
    mFacing = mHazardSide;
    mVelocity.x = gSideVelocityX[mFacing];
    mVelocity.y = 0x3000;
    mVelocity.z = 0;
}

void IYukidama::ReactToEnemyContact() {
    Vector centerPos;
    centerPos = ComputeVectorSum(mPos, mCenterOffset);
    if (mScale.x < 0xc00) {
        CreateEmitters121And122At(centerPos);
    } else {
        CreateEmitters118To120At(centerPos);
    }
    RequestEndAndAdjustEntry(1);
    StartSoundId(SE_OBJ_YUKIDAMA_BREAK, &centerPos);
}

BOOL IYukidama::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshFallSlowdownAndAddRipple(-0x300);
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL IYukidama::AdvanceSoundStartedFlightState() {
    AdvancePosByVelocity();
    AdvanceVelocityY();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

void IYukidama::StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadValue) {
    s16 savedAngleY = mRotation.mAngleY;
    ReactiveObject::StartDefeatedFlight(velocityX, velocityY, verticalAcceleration, unreadValue);
    mRotation.mAngleY = savedAngleY;
}

const FixedTileBoundsRecord gIYukidamaSideBoundsRecord = {1, 0x6000, 0x7000, 0x7000};
const FixedTileBoundsRecord gIYukidamaUndersideBoundsRecord = {1, -0x4000, 0x3000, 0x8000};
const ColliderParams gIYukidamaColliderParams = {
    0, 0x8000, 0x7000, 0x7000, 4, 10, 0x93, 0, 0, (ColliderContactFn) ResolveIYukidamaContact};
