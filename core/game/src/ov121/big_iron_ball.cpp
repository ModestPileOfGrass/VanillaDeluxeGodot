#include "ov121/iron_ball.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "main/file_slot.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "signed_word_pair.h"
#include "neighbor_slope_rules.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "ov121/common.h"
#include "ov121/big_iron_ball.h"
#include "autoload_3/scratch_matrix.h"
#include "main/smoothed_value.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "ov010/slot_player.h"
#include "func_step.h"

Process *CreateBigIronBall(void) {
    return new BigIronBall;
}

BOOL LoadBigIronBallNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BIG_IRON_BALL_NSBMD, 0);
    return TRUE;
}

BOOL BigIronBall::TryCreateModelsOrLocateTexture() {
    if (!mBigIronBallNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BIG_IRON_BALL_NSBMD), 0, 0)) {
        return FALSE;
    }
    return TRUE;
}

BOOL BigIronBall::SetCurrentFunc(BigIronBallFn newFunc) {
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

void BigIronBall::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

ProcessKindRecord gBigIronBallRecord = {{CreateBigIronBall, 0xb9, 0xe2}, LoadBigIronBallNsbmd};
const TileBoundsRecord gBigIronBallSideBounds = {0x16002001, 0x4000, 0x2c000, {0x18000}};
const s32 gBigIronBallSpeedPerCallTable[5] = {0x10, 0x20, 0x40, 0x60, 0x80};

void BigIronBall::RefreshSpeedFromSlope() {
    s32 slopeClass = mMainTileContact.GetSlopeClass();
    u8 slopeSide = mMainTileContact.GetSlopeSide();
    mSpeedPerCall = gBigIronBallSpeedPerCallTable[slopeClass];
    s32 tableRow = mCreationParam & 3;
    if (tableRow != 0) {
        mTargetVelocity.x = gBigIronBallVelocityXByRow[tableRow][mFacing];
        return;
    }
    if (slopeClass != 0) {
        mTargetVelocity.x = gBigIronBallVelocityXByRow[3][slopeSide];
    }
}

BOOL BigIronBall::AdvanceMoveAlongSlope() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mVelocity.x > 0) {
            mFacing = FACING_RIGHT;
        } else {
            mFacing = FACING_LEFT;
        }
        mPrevBits = mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK;
        mMainTileContact.RefreshTopContactWithLine();
        if (mIsDecayingVelocity != 0) {
            DecayVelocityOnGround(0x300, 0x1000, 0x800);
            if (mVelocity.y == 0) {
                mIsDecayingVelocity = 0;
            }
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mVelocity.x != 0) {
                Vector emitterPos(mPos);
                emitterPos.z = 0x200000;
                mEmitter131Handle = KeepOrAddEmitterEntry(mEmitter131Handle, 0x83, emitterPos, NULL, NULL, NULL, NULL);
            }
            if (mVelocity.y < -0x2000) {
                mVelocity.y = -0x2000;
            }
            RefreshSpeedFromSlope();
            if (mPrevBits == 0) {
                StartSoundId(SE_OBJ_TEKKYU_CRASH, &mPos);
                mIsDecayingVelocity = 1;
            }
        } else {
            mSpeedPerCall = 0;
        }
        if (mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags) != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                mIsDecayingVelocity = 1;
            }
            {
                Vector shiftedPos(mPos);
                s16 callbackHalfword = 30;
                shiftedPos.y = shiftedPos.y + 0x1c000;
                if (mFacing != FACING_RIGHT) {
                    shiftedPos.x = shiftedPos.x - 0x18000;
                    CreateEmitterAtWithHalfword(0x109, shiftedPos, &callbackHalfword);
                } else {
                    shiftedPos.x = shiftedPos.x + 0x18000;
                    CreateEmitterAtWithHalfword(0x106, shiftedPos, &callbackHalfword);
                }
            }
            mFacing = mFacing ^ 1;
            if ((mCreationParam & 0x1000) != 0) {
                mVelocity.x = -mVelocity.x;
            } else {
                mVelocity.x = -mVelocity.x >> 1;
            }
            mTargetVelocity.x = -mTargetVelocity.x;
            StartSoundId(SE_OBJ_BIG_ROCK_CRASH, &mPos);
        }
        mRotation.mAngleZ = mRotation.mAngleZ - (mVelocity.x >> 4);
        if (mVelocity.x != 0) {
            StartSoundIdUnlessRunning(SE_OBJ_BIG_ROCK_ROLL, &mPos);
        }
    }
    return TRUE;
}

BOOL ResolveBigIronBallContact(Collider *selfCollider, Collider *otherCollider) {
    BigIronBall *ball;
    WorldObject *other = otherCollider->mOwner;
    ball = (BigIronBall *) selfCollider->mOwner;
    if (other->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) other;
        if (IsColliderOffViewTop(ball->mPos.y, selfCollider, player->mOwnerSlot) != 0) {
            return TRUE;
        }
        if (ball->TryClaimContactFromPlayer(selfCollider, otherCollider) != 0) {
            selfCollider->mDisabledBits = selfCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return TRUE;
        }
        player->TryTakeDamage(ball, 0, 0x4000, 0);
        return TRUE;
    }
    if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *otherObject = (ReactiveObject *) other;
        u8 rightOfOther = ball->IsRightOfOther(otherObject);
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) != 0 ||
            otherObject->mKindNumber == PROCESS_KIND_BIG_IRON_BALL ||
            otherObject->mKindNumber == PROCESS_KIND_IRON_BALL) {
            if (otherObject->mKindNumber == PROCESS_KIND_BIG_IRON_BALL) {
                ball->mFacing = rightOfOther ^ 1;
                ball->mVelocity.x = -ball->mVelocity.x;
                StartSoundId(SE_OBJ_BIG_ROCK_CRASH, &ball->mPos);
            } else {
                otherObject->mContactSide = rightOfOther;
                otherObject->mPendingReactions =
                    otherObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
                if (otherObject->mKindNumber == PROCESS_KIND_IRON_BALL) {
                    StartSoundId(SE_OBJ_BIG_ROCK_CRASH, &ball->mPos);
                } else {
                    StartSoundId(SE_EMY_KAME_KERU, &ball->mPos);
                }
            }
        }
    }
    return TRUE;
}

s32 BigIronBall::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
        if ((gCreationFlagMask & gFlags) != 0) {
            return 0;
        }
    }
    u8 facingBits = (mCreationParam & 0x30) >> 4;
    if (facingBits < 2) {
        mFacing = facingBits ^ 1;
    } else {
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
    }
    if ((mCreationParam & 0x100) != 0) {
        s32 horizontalOffset;
        FindNearestSlotObject(&horizontalOffset, NULL);
        if (((horizontalOffset & 0x80000000) >> 31) ^ mFacing) {
            return 0;
        }
    }
    mVelocity.x = gBigIronBallVelocityXByRow[mCreationParam & 3][mFacing];
    mTargetVelocity.x = mVelocity.x;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = ANGLE_EIGHTH_TURN;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mEndBoundsSize.mX = 0x120;
    mEndBoundsSize.mY = 0x50;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x24;
    mViewBoundsSize.mX = 0x50;
    mViewBoundsSize.mY = 0x50;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x20000;
    mCenterOffset.z = 0;
    mColliderX = 0;
    mColliderY = 0x1a000;
    mColliderExtentX = 0x1a000;
    mColliderExtentY = 0x1a000;
    mCollider.SetupCollider(this, &gBigIronBallColliderParams, 0);
    mCollider.mParams.mOffsetX = mColliderX;
    mCollider.mParams.mOffsetY = mColliderY;
    mCollider.mParams.mHalfWidth = mColliderExtentX;
    mCollider.mParams.mHalfHeight = mColliderExtentY;
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gBigIronBallTopBounds, &gBigIronBallUndersideBounds,
                                         &gBigIronBallSideBounds, NULL);
    mMainTileContact.RefreshTopContactWithLine();
    mPrevBits = mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK;
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        mIsDecayingVelocity = 0;
    } else {
        mIsDecayingVelocity = 1;
    }
    SetCurrentFunc(&BigIronBall::AdvanceMoveAlongSlope);
    mPendingReactions = 1;
    return TRUE;
}

BOOL BigIronBall::AdvanceNormalState() {
    AdvanceCurrentFunc();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 BigIronBall::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation = mRotation;
    drawPos.y = drawPos.y + 0x1a000;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mBigIronBallNsbmd.mDrawMatrix = gScratchMatrix;
    ModelRender *bigIronBallNsbmd = &mBigIronBallNsbmd;
    bigIronBallNsbmd->DrawWithScale(&mScale);
    return TRUE;
}

void BigIronBall::NotifyEndRequested() {}

s32 BigIronBall::Release() {
    return TRUE;
}

s32 BigIronBall::ReactToHazard() {}

const TileBoundsRecord gBigIronBallTopBounds = {0x6002001, -0x14000, 0x13000, {0}};
const s16 gBigIronBallVelocityXByRow[4][2] = {{0, 0}, {0x1000, -0x1000}, {0x1800, -0x1800}, {0x2000, -0x2000}};
const TileBoundsRecord gBigIronBallUndersideBounds = {0x16002001, -0x14000, 0x13000, {0x30000}};
const ColliderParams gBigIronBallColliderParams = {
    0, 0x1f000, 0x18000, 0x18000, 4, 0xa, 0x93, 0, 0, (ColliderContactFn) ResolveBigIronBallContact};
