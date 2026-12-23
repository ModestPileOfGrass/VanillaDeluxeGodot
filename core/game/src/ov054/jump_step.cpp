#include "ov054/jump_step.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov054/star_coin.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "ov000/common.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov054/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/file_slot_loading.h"
#include "ov054/entrance_collider.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

const s32 gJumpStepPlayerOffsets[2] = {0x4000, 0x8000};
const s32 gJumpStepLaunchSpeeds[2] = {0x4400, 0x6800};
const ColliderParams gJumpStepColliderParams = {0, 0xc000, 0x8000, 0xc000, 4, 0, 3, 0, 0, ResolveJumpStepPlayerContact};
const TileBoundsRecord gJumpStepLargeUndersideBounds = {1, -49152, 0xc000, {0x1f000}};
const TileBoundsRecord gJumpStepLargeSideBounds = {1, 0x8000, 0x18000, {0xc000}};
const TileBoundsRecord gJumpStepSideBounds = {1, 0x3000, 0x13000, {0x8000}};
const TileBoundsRecord gJumpStepLargeTopBounds = {1, -49152, 0xc000, {0}};
const TileBoundsRecord gJumpStepUndersideBounds = {0, 0, 0xf000};
const u8 gJumpStepCompressFrameCounts[4] = {0x11, 0x21, 0, 0};
const TileBoundsRecord gJumpStepTopBounds = {0, 0, 0};

ProcessKindRecord gJumpStepRecord = {{CreateJumpStep, 0xed, 0x32}, JumpStep::LoadJumpStepNsbmd};

JumpStepFn gJumpStepDefaultFuncEntry = &JumpStep::AdvanceCompressAndLaunch;
JumpStepFn gJumpStepNopFuncEntry = &JumpStep::NopHandler;

inline ModelObject::~ModelObject() {}

Process *CreateJumpStep(void) {
    return new JumpStep;
}

BOOL JumpStep::LoadJumpStepNsbmd() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUMP_STEP_NSBMD, 0);
    return TRUE;
}

BOOL JumpStep::TryCatchPlayerOnTop(Collider *collider, SlotPlayer *slotPlayer) {
    Vector unusedVector;
    Vector *playerPos = &slotPlayer->mPos;
    s32 playerX = playerPos->x;
    s32 playerY = playerPos->y;
    s32 playerZ = playerPos->z;
    BOOL isCaught = FALSE;
    if (slotPlayer->mVelocity.y < 0) {
        s32 height = collider->mParams.mHalfHeight << 1;
        s32 objectVertical = mPos.y;
        if (height - (playerY - objectVertical) < 0xa000) {
            slotPlayer->mMotionFlags = slotPlayer->mMotionFlags | PLAYER_FLAG_CAUGHT_ON_TOP;
            slotPlayer->mPos.x = playerX;
            slotPlayer->mPos.y = objectVertical + height;
            slotPlayer->mPos.z = playerZ;
            isCaught = TRUE;
        }
    }
    return isCaught;
}

void ResolveJumpStepPlayerContact(Collider *jumpStepCollider, Collider *playerCollider) {
    SlotPlayer *player = (SlotPlayer *) playerCollider->mOwner;
    JumpStep *jumpStep = (JumpStep *) jumpStepCollider->mOwner;
    s8 slot = player->mOwnerSlot;
    if (jumpStep->mIsPlayerOn[slot] != 0) {
        return;
    }
    if (jumpStep->mReentryTimers[slot] != 0) {
        return;
    }
    if (jumpStep->TryCatchPlayerOnTop(jumpStepCollider, player) == 0) {
        return;
    }
    jumpStep->mIsPlayerOn[slot] = 1;
    jumpStep->mPlayerPosXs[slot] = player->mPos.x;
    jumpStep->mIsCompressing = 1;
    player->mMoveSpeed = 0;
    if (player->IsJumpMaskDown() != 0) {
        jumpStep->mWasJumpHeld[slot] = 1;
    }
}

BOOL JumpStep::SetCurrentFunc(JumpStepFn *funcEntry) {
    if (mCurrentFuncEntry != funcEntry) {
        if (mCurrentFuncEntry != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = funcEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void JumpStep::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == 0) {
        SetCurrentFunc(&gJumpStepDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

s32 JumpStep::ReactToHazard() {
    mVelocity.y = 0x2000;
}

void JumpStep::NudgeUpLight() {}

void JumpStep::NudgeUpHeavy() {}

BOOL JumpStep::UpdateCompressAndCarry() {
    if (mIsCompressing != 0) {
        if (mCompressTimer == 0) {
            mCompressTimer = gJumpStepCompressFrameCounts[mSizeIndex];
        }
    }
    if (mIsCompressing == 0 && mCompressTimer == 0 && mCatchTimer == 0 &&
        (u16) (mCollider.mContactCategoryBits & 1) != 0) {
        if (TryStartBeingCarriedBy(GetContactSlotPlayer(&mCollider)) != 0) {
            mCollider.mParams.mContactCallback = NULL;
            SetCurrentFunc(&gJumpStepNopFuncEntry);
        }
    }
    return TRUE;
}

BOOL JumpStep::IsLaunchInputGiven(SlotPlayer *player, s32 slot) {
    if (mWasJumpHeld[slot] != 0) {
        if (player->IsJumpKeyDown() == 0) {
            mWasJumpHeld[slot] = 0;
            return TRUE;
        }
    } else if (player->IsJumpKeyPressed() != 0) {
        return TRUE;
    }
    return FALSE;
}

void JumpStep::AdvancePlayerLaunch(s32 slot) {
    SlotPlayer *player = GetObjectBySlot(slot);
    if ((player->mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
        mLaunchKinds[slot] = 0;
        mIsPlayerOn[slot] = 0;
        mWasJumpHeld[slot] = 0;
        mReentryTimers[slot] = 8;
        return;
    }
    player->mMoveSpeed = 0;
    if (mSizeIndex == 0) {
        if (IsLaunchInputGiven(player, slot) != 0) {
            mLaunchSpeeds[slot] = gJumpStepLaunchSpeeds[mSizeIndex];
            mLaunchKinds[slot] = 1;
        } else if (mCompressTimer == 1) {
            if (mLaunchKinds[slot] == 0) {
                mLaunchSpeeds[slot] = 0x2d00;
                mLaunchKinds[slot] = 2;
            }
        }
    } else {
        if (IsLaunchInputGiven(player, slot) != 0) {
            mLaunchSpeeds[slot] = gJumpStepLaunchSpeeds[mSizeIndex];
            mLaunchKinds[slot] = 1;
        } else if (mCompressTimer < 3) {
            if (mLaunchKinds[slot] == 0) {
                mLaunchSpeeds[slot] = 0x2d00;
                mLaunchKinds[slot] = 2;
            }
        }
    }
    player->mPos.y = mTopNodePos.y + gJumpStepPlayerOffsets[mSizeIndex];
    player->mPos.x = mPlayerPosXs[slot];
    if (mCompressTimer == 1) {
        StartSoundId(SE_PLY_JUMPDAI, &mPos);
        if (mLaunchKinds[slot] == 0) {
            return;
        }
        if (mLaunchKinds[slot] == 2) {
            player->TryJumpWithSpeedAlwaysRiseBands(mLaunchSpeeds[slot], 0, 0, 1, 0);
        } else {
            player->TryJumpWithSpeedAlwaysRiseBands(mLaunchSpeeds[slot], 0, 1, 1, 0);
        }
        player->mMoveSpeed = 0;
        mLaunchKinds[slot] = 0;
        mIsPlayerOn[slot] = 0;
        mWasJumpHeld[slot] = 0;
    } else {
        player->mActionFlags = player->mActionFlags | PLAYER_FLAG_INPUT_CLEARED;
    }
}

BOOL JumpStep::AdvanceCompressAndLaunch() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mVerticalAcceleration = -0x200;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mCompressTimer != 0) {
            mCompressTimer = mCompressTimer - 1;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
            mWasOnGround = 1;
            mHasSavedSurfaceVelocityX = 0;
            mVelocity.x = 0;
            if (mSurfaceVelocity.x != 0) {
                mHasSavedSurfaceVelocityX = 1;
                mSavedSurfaceVelocityX = mSurfaceVelocity.x;
            }
        } else if (mWasOnGround != 0) {
            mWasOnGround = 0;
            if (mHasSavedSurfaceVelocityX != 0) {
                mVelocity.x = mSavedSurfaceVelocityX;
            } else {
                mVelocity.x = 0;
            }
            mHasSavedSurfaceVelocityX = 0;
        }
        UpdateCompressAndCarry();
        if (mCompressTimer != 0) {
            if (mIsPlayerOn[0] != 0) {
                AdvancePlayerLaunch(0);
            }
            if (mIsPlayerOn[1] != 0) {
                AdvancePlayerLaunch(1);
            }
        }
        if (mCompressTimer == 1) {
            mIsCompressing = 0;
            mCatchTimer = 4;
        }
        if (mSizeIndex == 0) {
            u8 compressTimerValue = mCompressTimer;
            if (compressTimerValue >= 12) {
                mSquashScale = 0x1000 - (17 - compressTimerValue) * 0x2cc;
            } else if (compressTimerValue >= 7) {
                mSquashScale = 0x200;
            } else if (compressTimerValue < 3) {
                mSquashScale = 0x1000;
            } else {
                mSquashScale = (6 - compressTimerValue) * 0x380 + 0x200;
            }
        } else {
            u8 compressTimerValue = mCompressTimer;
            if (compressTimerValue >= 25) {
                mSquashScale = 0x1000 - (33 - compressTimerValue) * 0x1c0;
            } else if (compressTimerValue >= 15) {
                mSquashScale = 0x200;
            } else if (compressTimerValue >= 3) {
                mSquashScale = 0x200 + (14 - compressTimerValue) * 0x12a;
            } else {
                mSquashScale = 0x1000;
            }
        }
        mInverseSquashScale = FX_Div(0x1000, mSquashScale);
        u8 compressTimer = mCompressTimer;
        if (compressTimer != 0) {
            if (compressTimer == 1) {
                mColliderOffsetY = mUnsquashedColliderOffsetY;
                mColliderHalfHeight = mUnsquashedColliderHalfHeight;
            } else {
                s32 quotient = FX_Div(mUnsquashedColliderOffsetY, 0x2000 - mSquashScale);
                mColliderOffsetY = quotient;
                mColliderHalfHeight = quotient;
            }
            mCollider.mParams.mOffsetX = mColliderOffsetX;
            mCollider.mParams.mOffsetY = mColliderOffsetY;
            mCollider.mParams.mHalfWidth = mColliderHalfWidth;
            mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        }
    }
    return TRUE;
}

BOOL JumpStep::AdvanceThrownReverseKeepSpeedState() {
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshSurfaceVelocity();
    mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
    RefreshSideContactsByMove();
    if (IsPushedIntoSurface() != 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        BurstAndRequestEnd();
    }
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        mGroundedFrames = mGroundedFrames + 1;
        if (mGroundedFrames <= 3) {
            DecayVelocityOnGround(0x300, 0x800, 0x800);
        } else {
            mGroundedFrames = 3;
            mVelocity.x = 0;
            mVelocity.y = 0;
        }
        if (mVelocity.y == 0) {
            mBehaviorState = 0;
            mVelocity.x = 0;
            JumpStep::StopBeingThrown();
            mOwnerSlot = -1;
            return TRUE;
        }
    } else if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
        mVelocity.y = -0xd00;
    }
    u8 facing = mFacing;
    if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << facing)) != 0) {
        mFacing = facing ^ 1;
        mVelocity.x = -mVelocity.x;
        mTargetVelocity.x = -mTargetVelocity.x;
        StartSoundId(SE_OBJ_KOURA, &mPos);
    }
    RefreshFallSlowdownAndAddRipple(-0x300);
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL JumpStep::NopHandler() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    }
    return TRUE;
}

void JumpStep::StartBeingCarried() {}

void JumpStep::StopBeingCarried() {
    if (mOwnerSlot == -1) {
        return;
    }
    TryUnlinkObject(GetObjectBySlot(mOwnerSlot), this);
    mOwnerSlot = -1;
    mMainLineAttachment.SetLine(NULL);
    mMainTileContact.mContactFlags = 0;
    mFlags = mFlags & 0xfffe;
    mGroundedFrames = 0;
}

void JumpStep::StartBeingThrown() {
    RefreshSurfaceVelocity();
    mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
    RefreshSideContactsByMove();
}

void JumpStep::StopBeingThrown() {
    mPos.z = 0x80000;
    SetCurrentFunc(&gJumpStepDefaultFuncEntry);
    mCollider.mParams.mContactCallback = ResolveJumpStepPlayerContact;
}

void JumpStep::SetRenderObjectUser(void *userData) {
    mModel.mRenderObject.mPtrUser = userData;
}

void WriteJumpStepNodeScale(NNSG3dRS *renderState) {
    if (renderState->mC[1] == 1) {
        JumpStep *jumpStep = (JumpStep *) renderState->mRenderObj->mPtrUser;
        if (jumpStep != NULL) {
            renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~1;
            renderState->mJntAnmResult->mScale.x = jumpStep->mSquashScale;
            renderState->mJntAnmResult->mScale.y = 0x1000;
            renderState->mJntAnmResult->mScale.z = 0x1000;
        }
    }
    if (renderState->mC[1] == 2) {
        JumpStep *jumpStep = (JumpStep *) renderState->mRenderObj->mPtrUser;
        if (jumpStep != NULL) {
            renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~1;
            renderState->mJntAnmResult->mScale.x = jumpStep->mInverseSquashScale;
            renderState->mJntAnmResult->mScale.y = 0x1000;
            renderState->mJntAnmResult->mScale.z = 0x1000;
        }
    }
}

void JumpStep::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mModel.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}

BOOL JumpStep::TryCreateModelsOrLocateTexture() {
    return mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_JUMP_STEP_NSBMD), 0, 0) != 0;
}

s32 JumpStep::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    SetRenderObjectCallback(WriteJumpStepNodeScale);
    SetRenderObjectUser(this);
    mAlwaysInView = 1;
    u32 sizeAndOffsetBits = mCreationParam;
    mSizeIndex = sizeAndOffsetBits & 0xf;
    if (((sizeAndOffsetBits >> 4) & 0xf) != 0) {
        mPos.x = mPos.x + 0x8000;
    }
    mSquashScale = 0x1000;
    mInverseSquashScale = mSquashScale;
    if (mSizeIndex == 0) {
        mMainTileContact.SetBoundsFromObject(this, &gJumpStepTopBounds, &gJumpStepUndersideBounds, &gJumpStepSideBounds,
                                             NULL);
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mCarryKind = 1;
        mThrowKind = 1;
    } else {
        mMainTileContact.SetBoundsFromObject(this, &gJumpStepLargeTopBounds, &gJumpStepLargeUndersideBounds,
                                             &gJumpStepLargeSideBounds, NULL);
        mScale.x = 0x2000;
        mScale.y = 0x2000;
        mScale.z = 0x2000;
        mCarryKind = 2;
        mThrowKind = 2;
    }
    mMainTileContact.mPrevPos.mX = mPos.x;
    mCollider.SetupCollider(this, &gJumpStepColliderParams, 0);
    mUnsquashedColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0xc000);
    mUnsquashedColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0xc000);
    mColliderOffsetX = 0;
    mColliderOffsetY = mUnsquashedColliderOffsetY;
    mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.x, 0x8000);
    mColliderHalfHeight = mUnsquashedColliderHalfHeight;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mCollider.AddToColliderList();
    mCenterOffset.SetComponents(mColliderOffsetX, mColliderOffsetY, 0);
    mCompressTimer = 0;
    mCatchTimer = 0;
    mWasJumpHeld[0] = 0;
    mWasJumpHeld[1] = 0;
    mReentryTimers[0] = 0;
    mReentryTimers[1] = 0;
    mVerticalAcceleration = -0x200;
    mAlpha = 0xff;
    mUnk_49c = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mPendingReactions = mPendingReactions & ~6;
    SetCurrentFunc(&gJumpStepDefaultFuncEntry);
    return 1;
}

BOOL JumpStep::AdvanceNormalState() {
    if (mCatchTimer != 0) {
        mCatchTimer = mCatchTimer - 1;
    }
    if (mReentryTimers[0] != 0) {
        mReentryTimers[0] = mReentryTimers[0] - 1;
    }
    if (mReentryTimers[1] != 0) {
        mReentryTimers[1] = mReentryTimers[1] - 1;
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void JumpStep::NotifyBeforeDraw() {}

void JumpStep::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(2, &mTopNodePos);
}

BOOL JumpStep::AdvanceBeingCarriedState() {
    ReactiveObject::AdvanceBeingCarriedState();
    mRotation.mAngleY = 0;
    return TRUE;
}
