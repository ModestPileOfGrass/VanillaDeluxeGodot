#include "ov066/jugem.h"
#include "main/sound_requests.h"
#include "ov066/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/reactive_object.h"
#include "ov042/common.h"
#include "ov042/togezo.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov066/jugem_creator.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mDefeatFlags: bit 1 makes mPos follow mBodyPos, bit 2 is set while the body falls.
#define JUGEM_DEFEAT_FLAG_POS_FOLLOWS_BODY 1
#define JUGEM_DEFEAT_FLAG_BODY_FALLING 2

// mHiddenPartFlags: parts that are no longer drawn.
#define JUGEM_HIDDEN_PART_FLAG_CLOUD 1
#define JUGEM_HIDDEN_PART_FLAG_BODY 2

// mOutsideViewFlags: parts that are outside the view.
#define JUGEM_OUTSIDE_VIEW_FLAG_CLOUD 1
#define JUGEM_OUTSIDE_VIEW_FLAG_BODY 2

ProcessKindRecord gJugemRecord = {{CreateJugem, 0x27, 0x35}, LoadJugemAndTogezoFiles};
const ColliderParams gJugemColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                             0, 0x93,   0xffde, 0,      ResolveEnemyOrPlayerContact};
const BoundsRect gJugemPartBounds[2] = {{0, 0, 0x10000, 0x10000}, {0, 0x8000, 0x10000, 0x10000}};
const TileBoundsRecord gJugemFollowTileBounds = {0x80000000, 0, 0};
const s16 gJugemFacingAngleY[2] = {0x4000, -0x4000};

static inline BOOL IsPowerEqualToComparand(s32 value, s32 comparand) {
    if (value == comparand) {
        return TRUE;
    }
    return FALSE;
}

// Not read. The data order of this file needs this object here; what it held is not known.
static const s16 sUnreadPair[2] = {1, 2};
const s32 gJugemTargetVelocityX[2] = {0x2000, -0x2000};
// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair2[2] = {1, 2};

Process *CreateJugem(void) {
    return new Jugem;
}

BOOL LoadJugemAndTogezoFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUGEM_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUGEM_CLOUD_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUGEM_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUGEM_CLOUD_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_JUGEM_WAIT_NSBTP, 0);
    LoadTogezoPaipoAndShellFiles();
    return TRUE;
}

BOOL Jugem::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *cloudModelFile = FindSlotFileData(FILE_ENEMY_JUGEM_CLOUD_NSBMD);
    NNSG3dResFileHeader *cloudAnimationFile = FindSlotFileData(FILE_ENEMY_JUGEM_CLOUD_NSBCA);
    if (mJugemCloudAndBodyNsbmdAndNsbca[0].TryInitModelAndAnm(cloudModelFile, cloudAnimationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    mJugemCloudAndBodyNsbmdAndNsbca[0].StartAnimation(0, 0, 0x800, 0);
    NNSG3dResFileHeader *bodyModelFile = FindSlotFileData(FILE_ENEMY_JUGEM_BODY_NSBMD);
    NNSG3dResFileHeader *bodyAnimationFile = FindSlotFileData(FILE_ENEMY_JUGEM_NSBCA);
    if (mJugemCloudAndBodyNsbmdAndNsbca[1].TryInitModelAndAnm(bodyModelFile, bodyAnimationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *texturePatternFile = FindSlotFileData(FILE_ENEMY_JUGEM_WAIT_NSBTP);
    return mJugemWaitNsbtp.InitAnimationObjectAndCounter(&mJugemCloudAndBodyNsbmdAndNsbca[1].mRenderObject,
                                                         texturePatternFile, 0,
                                                         mJugemCloudAndBodyNsbmdAndNsbca[1].mTextureResource) != 0;
}

BOOL Jugem::SetCurrentFunc(JugemFn newFunc, s32 funcArgument) {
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

void Jugem::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Jugem::AdvanceFlyOff(s32 funcArgument) {
    s32 offsetToPlayer[2];
    if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
        return TRUE;
    }
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mJugemCloudAndBodyNsbmdAndNsbca[1].StartAnimation(0, 0, 0x800, 0);
        mSpeedPerCall = 0x60;
        mTargetVelocity.x = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer[0], &offsetToPlayer[1]);
        s8 playerSlot = player->mOwnerSlot;
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        Vector *slotDelta = &gSlotViewVelocity[playerSlot];
        mPos.x = mPos.x + slotDelta->x;
        mMainTileContact.RefreshTopContactFlags(0);
        ApproachTargetAngleByDivisorNoMin(
            &mRotation.mAngleY, ComputeAngleFromComponents(offsetToPlayer[0], -offsetToPlayer[1]), 0x10, 0x200);
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
        mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.AdvanceFrame();
        mJugemWaitNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Jugem::AdvanceGrowIn(s32 funcArgument) {
    s32 offsetToPlayer[2];
    SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer[0], &offsetToPlayer[1]);
    s8 step = mCurrentFuncStep;
    s8 playerSlot = player->mOwnerSlot;
    if (step == FUNC_STEP_ENTER) {
        mJugemCloudAndBodyNsbmdAndNsbca[1].StartAnimation(0, 0, 0x800, 0);
        mTargetReachedCount = 0;
        if (mPos.x > gViewLeft[playerSlot] + (gViewWidth[playerSlot] >> 1)) {
            mTargetVelocity.x = gJugemTargetVelocityX[1];
        } else {
            mTargetVelocity.x = gJugemTargetVelocityX[0];
        }
        mVelocity.x = -mTargetVelocity.x;
        mSpeedPerCall = 0x120;
        s32 startHorizontalScale = mScale.x;
        s32 startVerticalScale = mScale.y;
        mCollider.mParams.mOffsetX = ((s64) gJugemColliderParams.mOffsetX * startHorizontalScale + 0x800 >> 12);
        mCollider.mParams.mOffsetY = ((s64) gJugemColliderParams.mOffsetY * startVerticalScale + 0x800 >> 12);
        mCollider.mParams.mHalfWidth = ((s64) gJugemColliderParams.mHalfWidth * startHorizontalScale + 0x800 >> 12);
        mCollider.mParams.mHalfHeight = ((s64) gJugemColliderParams.mHalfHeight * startVerticalScale + 0x800 >> 12);
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~0x93;
        StartSoundId(SE_EMY_JUGEM_APP, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        Vector *slotDelta = &gSlotViewVelocity[playerSlot];
        mPos.x = mPos.x + slotDelta->x;
        if (mVelocity.x == mTargetVelocity.x) {
            if (mTargetReachedCount < 3) {
                mTargetReachedCount = mTargetReachedCount + 1;
            }
            if (mPos.x > gViewLeft[playerSlot] + (gViewWidth[playerSlot] >> 1)) {
                mTargetVelocity.x = gJugemTargetVelocityX[1];
            } else {
                mTargetVelocity.x = gJugemTargetVelocityX[0];
            }
            mSpeedPerCall = mSpeedPerCall - 0x60;
            if (mSpeedPerCall < 0x60) {
                mSpeedPerCall = 0x60;
            }
        }
        ApproachTargetAngleByDivisorNoMin(
            (&mRotation.mAngleY), ComputeAngleFromComponents(offsetToPlayer[0], -offsetToPlayer[1]), 0x10, 0x200);
        s32 nextScale = mScale.x + 0x20;
        if (nextScale > 0x1000) {
            nextScale = 0x1000;
            if (mTargetReachedCount == 3) {
                mScale.x = nextScale;
                mScale.y = nextScale;
                mScale.z = nextScale;
                s32 fullHorizontalScale = mScale.x;
                s32 fullVerticalScale = mScale.y;
                mCollider.mParams.mOffsetX = ((s64) gJugemColliderParams.mOffsetX * fullHorizontalScale + 0x800 >> 12);
                mCollider.mParams.mOffsetY = ((s64) gJugemColliderParams.mOffsetY * fullVerticalScale + 0x800 >> 12);
                mCollider.mParams.mHalfWidth =
                    (gJugemColliderParams.mHalfWidth * (s64) fullHorizontalScale + 0x800 >> 12);
                mCollider.mParams.mHalfHeight =
                    ((s64) gJugemColliderParams.mHalfHeight * fullVerticalScale + 0x800 >> 12);
                SetCurrentFunc(&Jugem::AdvanceFollowPlayer, 0);
                return TRUE;
            }
        } else if (nextScale > 0x800) {
            mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x93;
        }
        mScale.x = nextScale;
        mScale.y = nextScale;
        mScale.z = nextScale;
        s32 horizontalScale = mScale.x;
        s32 verticalScale = mScale.y;
        mCollider.mParams.mOffsetX = ((s64) gJugemColliderParams.mOffsetX * horizontalScale + 0x800 >> 12);
        mCollider.mParams.mOffsetY = ((s64) gJugemColliderParams.mOffsetY * verticalScale + 0x800 >> 12);
        mCollider.mParams.mHalfWidth = (gJugemColliderParams.mHalfWidth * (s64) horizontalScale + 0x800 >> 12);
        mCollider.mParams.mHalfHeight = ((s64) gJugemColliderParams.mHalfHeight * verticalScale + 0x800 >> 12);
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
        mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.AdvanceFrame();
        mJugemWaitNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

void Jugem::RefreshTargetVelocity(s32 slot) {
    SlotPlayer *player = GetObjectBySlot(slot);
    s32 viewCenter = ComputeViewCenterX(slot);
    s32 playerHorizontal = player->mPos.x;
    if (playerHorizontal <= viewCenter - 0x18000) {
        if (mPos.x > viewCenter + 0x18000) {
            mTargetVelocity.x = gJugemTargetVelocityX[1];
        } else {
            mTargetVelocity.x = gJugemTargetVelocityX[0];
        }
    } else if (playerHorizontal >= viewCenter + 0x18000) {
        if (mPos.x > viewCenter - 0x18000) {
            mTargetVelocity.x = gJugemTargetVelocityX[1];
        } else {
            mTargetVelocity.x = gJugemTargetVelocityX[0];
        }
    } else {
        if (mPos.x > viewCenter) {
            mTargetVelocity.x = gJugemTargetVelocityX[1];
        } else {
            mTargetVelocity.x = gJugemTargetVelocityX[0];
        }
    }
}

BOOL Jugem::AdvanceFollowPlayer(s32 funcArgument) {
    s32 offsetToPlayer[2];
    if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
        return TRUE;
    }
    SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer[0], &offsetToPlayer[1]);
    s8 step = mCurrentFuncStep;
    s8 playerSlot = player->mOwnerSlot;
    if (step == FUNC_STEP_ENTER) {
        mMainTileContact.SetBoundsFromObject(this, &gJugemFollowTileBounds, NULL, NULL, NULL);
        mJugemCloudAndBodyNsbmdAndNsbca[1].StartAnimation(0, 0, 0x800, 0);
        RefreshTargetVelocity(playerSlot);
        mSpeedPerCall = 0x60;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        Vector *slotDelta = &gSlotViewVelocity[playerSlot];
        mPos.x = mPos.x + slotDelta->x;
        mMainTileContact.RefreshTopContactFlags(0);
        if (mVelocity.x == mTargetVelocity.x) {
            RefreshTargetVelocity(playerSlot);
        }
        ApproachTargetAngleByDivisorNoMin(
            &mRotation.mAngleY, ComputeAngleFromComponents(offsetToPlayer[0], -offsetToPlayer[1]), 0x10, 0x200);
        if ((mCreationParam & 0x10) && mUnk_2ca != 0) {
            SetCurrentFunc(&Jugem::AdvanceFlyOff, 0);
            return TRUE;
        }
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        } else {
            if (CountByRegisteredId(this, PROCESS_KIND_TOGEZO) < 4) {
                SetCurrentFunc(&Jugem::AdvanceCreateAndThrow, 0);
                return TRUE;
            }
            mTimer = 0x8c;
        }
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
        mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.AdvanceFrame();
        mJugemWaitNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

void Jugem::SetThrownVelocity(ReactiveObject *togezo) {
    s32 offsetToPlayer;
    SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer, NULL);
    s32 velocityX = player->mVelocity.x >> 1;
    u8 isPlayerLeft = (offsetToPlayer & 0x80000000) >> 31;
    s32 distance = offsetToPlayer;
    if (distance < 0) {
        distance = -distance;
    }
    if (distance < 0x20) {
        if (isPlayerLeft != 0) {
            velocityX = velocityX - 0x200;
            if (velocityX < -0x2000) {
                velocityX = -0x2000;
            }
        } else {
            velocityX = velocityX + 0x200;
            if (velocityX > 0x2000) {
                velocityX = 0x2000;
            }
        }
    } else {
        if (isPlayerLeft != 0) {
            velocityX = velocityX - 0x800;
            if (velocityX < -0x2000) {
                velocityX = -0x2000;
            }
        } else {
            velocityX = velocityX + 0x800;
            if (velocityX > 0x2000) {
                velocityX = 0x2000;
            }
        }
    }
    togezo->mFacing = (velocityX & 0x80000000) >> 31;
    togezo->mVelocity.x = velocityX;
    togezo->mVelocity.y = 0x3000;
    togezo->mVelocity.z = 0;
}

BOOL Jugem::AdvanceCreateAndThrow(s32 funcArgument) {
    s32 offsetToPlayer[2];
    if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
        return TRUE;
    }
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        Togezo *createdTogezo = CreateWithMaskedParam(&mPos, ((mCreationParam & 1) << 4) | 1);
        if (createdTogezo != NULL) {
            createdTogezo->mFirstCarrierObjectId = mId;
            createdTogezo->mIsCarried = 1;
            mCarriedObjectId = createdTogezo->mId;
        }
        mJugemCloudAndBodyNsbmdAndNsbca[1].StartAnimation(1, 0x40000000, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer[0], &offsetToPlayer[1]);
        s32 playerSlot = player->mOwnerSlot;
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        Vector *slotDelta = &gSlotViewVelocity[playerSlot];
        mPos.x = mPos.x + slotDelta->x;
        mMainTileContact.RefreshTopContactFlags(0);
        if (mVelocity.x == mTargetVelocity.x) {
            RefreshTargetVelocity(playerSlot);
        }
        ApproachTargetAngleByDivisorNoMin(
            &mRotation.mAngleY, ComputeAngleFromComponents(offsetToPlayer[0], -offsetToPlayer[1]), 0x10, 0x200);
        if ((mCreationParam & 0x10) && mUnk_2ca != 0) {
            SetCurrentFunc(&Jugem::AdvanceFlyOff, 0);
            return TRUE;
        }
        if ((((u32) mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.mFramePosition << 4) >> 16) == 0x3b &&
            mCarriedObjectId != 0) {
            Togezo *thrownTogezo = FindObjectById<Togezo>(mCarriedObjectId);
            if (thrownTogezo != NULL) {
                thrownTogezo->mIsCarried = 0;
                SetThrownVelocity(thrownTogezo);
            }
            mCarriedObjectId = 0;
        }
        if (mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&Jugem::AdvanceFollowPlayer, 0);
            return TRUE;
        }
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
        mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.AdvanceFrame();
        mJugemWaitNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

void Jugem::StartBodyFall() {
    mJugemCloudAndBodyNsbmdAndNsbca[1].StartAnimation(2, 0x40000000, 0x800, 0);
    mDefeatFlags = mDefeatFlags | JUGEM_DEFEAT_FLAG_BODY_FALLING;
    mBodyPos.x = mPos.x;
    mBodyPos.y = mPos.y;
    mBodyPos.z = mPos.z;
    mRotationAtBodyFall.mAngleX = mRotation.mAngleX;
    mRotationAtBodyFall.mAngleY = mRotation.mAngleY;
    mRotationAtBodyFall.mAngleZ = mRotation.mAngleZ;
    mBodyVelocityY = 0x1000;
    mCollider.RemoveFromColliderList();
}

static inline BOOL IsValueEqualToComparand(s32 value, s32 comparand) {
    if (value == comparand) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsJugemFuncEqual(JugemFn *valuePtr, JugemFn comparand) {
    return *valuePtr == comparand;
}

BOOL Jugem::UpdateCloudLifetime() {
    mLifetimeRemaining = mLifetimeRemaining - 0x5c;
    if (mLifetimeRemaining < 0x2280) {
        if (mBlinkFrames & 2) {
            mVisible = 1;
        } else {
            mVisible = 0;
        }
        mBlinkFrames = mBlinkFrames + 1;
        if (mLifetimeRemaining <= 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Jugem::AdvanceEmptyCloud(s32 funcArgument) {
    s32 horizontalScale;
    s32 verticalScale;
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mFlags = mFlags | 0x120;
        mRiderSlot = -1;
        mTimer = 0x60;
        mFlags = mFlags | 0x80;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mFlags = mFlags & ~0x80;
    } else {
        if (mLifetimeRemaining < 0x2280 && UpdateCloudLifetime() != 0) {
            RequestEndAndAdjustEntry(mDefeated);
            return TRUE;
        }
        if (mScale.x < 0x1000) {
            s32 nextScale = mScale.x + 0x40;
            if (nextScale > 0x1000) {
                nextScale = 0x1000;
            }
            mScale.x = nextScale;
            mScale.y = nextScale;
            mScale.z = nextScale;
            horizontalScale = mScale.x;
            verticalScale = mScale.y;
            horizontalScale = (s32) horizontalScale;
            mCollider.mParams.mOffsetX = ((s64) gJugemColliderParams.mOffsetX * horizontalScale + 0x800 >> 12);
            mCollider.mParams.mOffsetY = ((s64) gJugemColliderParams.mOffsetY * verticalScale + 0x800 >> 12);
            mCollider.mParams.mHalfWidth = ((s64) gJugemColliderParams.mHalfWidth * horizontalScale + 0x800 >> 12);
            mCollider.mParams.mHalfHeight = ((s64) gJugemColliderParams.mHalfHeight * verticalScale + 0x800 >> 12);
        }
        AdvancePosByVelocity();
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        } else {
            ApproachTargetAngle((&mRotation.mAngleY), 0, 0xc0);
        }
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

inline void Jugem::SteerFromRiderKeys(SlotPlayer *rider) {
    if (rider->mDownBits != 0) {
        if (IsPowerEqualToComparand(rider->mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0) {
            mVerticalAcceleration = -0x100;
            mVerticalTarget = -0x1300;
        } else if (rider->IsUpKeyDown() != 0) {
            mVerticalAcceleration = -0x100;
            mVerticalTarget = 0xd00;
        } else if (rider->IsDownKeyDown() != 0) {
            mVerticalAcceleration = -0x100;
            mVerticalTarget = -0x1300;
        } else {
            mVerticalAcceleration = -0x80;
            mVerticalTarget = -0x300;
        }
        if (rider->IsLeftKeyDown() != 0) {
            mFacing = FACING_LEFT;
            mSpeedPerCall = 0x100;
            mTargetVelocity.x = -0x1000;
        } else if (rider->IsRightKeyDown() == 0) {
            mSpeedPerCall = 0x80;
            mTargetVelocity.x = 0;
        } else {
            mFacing = FACING_RIGHT;
            mSpeedPerCall = 0x100;
            mTargetVelocity.x = 0x1000;
        }
    } else {
        mSpeedPerCall = 0x80;
        mVerticalAcceleration = -0x80;
        mTargetVelocity.x = 0;
        mVerticalTarget = -0x300;
    }
}

inline void Jugem::ClampToViewAndLimits() {
    s32 viewLeft = gViewLeft[mRiderSlot];
    if (viewLeft > mPos.x) {
        mPos.x = viewLeft;
        if (mVelocity.x < 0) {
            mVelocity.x = 0;
        }
    } else {
        s32 viewRight = viewLeft + gViewWidth[mRiderSlot];
        if (viewRight < mPos.x) {
            mPos.x = viewRight;
            if (mVelocity.x > 0) {
                mVelocity.x = 0;
            }
        }
    }
    s32 horizontalLimit = gHorizontalLimit;
    if (horizontalLimit != 0 && mPos.x > horizontalLimit) {
        mPos.x = horizontalLimit;
        if (mVelocity.x > 0) {
            mVelocity.x = 0;
        }
    }
    s32 slot = mRiderSlot;
    if (-gViewTop[slot] < mPos.y + 0x10000) {
        mPos.y = -0x10000 - gSlotTopBounds[slot];
        if (mVelocity.y > 0) {
            mVelocity.y = 0;
        }
    }
}

BOOL Jugem::AdvanceCarryRider(s32 funcArgument) {
    s32 horizontalScale;
    s32 verticalScale;
    SlotPlayer *rider = GetObjectBySlot(mRiderSlot);
    TileContact *riderContact = &rider->mMainTileContact;
    rider->mStatusFlags = rider->mStatusFlags | PLAYER_FLAG_CARRIED_BY_JUGEM;
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        CreateEmitterAt(0xcb, &mPos);
        gIsAlternateFollowActive[rider->mOwnerSlot] = 1;
        Vector *riderPosStart = &rider->mPos;
        mPos.x = riderPosStart->x;
        mPos.y = riderPosStart->y;
        mPos.z = riderPosStart->z;
        Rotation *riderRotationStart = &rider->mRotation;
        mRotation.mAngleX = riderRotationStart->mAngleX;
        mRotation.mAngleY = riderRotationStart->mAngleY;
        mRotation.mAngleZ = riderRotationStart->mAngleZ;
        rider->mMoveSpeed = 0;
        mFacing = rider->mFacing;
        mVelocity.y = -0x1800;
        mFlags = mFlags | 0x80;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mRiderSlot = -1;
        rider->mStatusFlags = rider->mStatusFlags & ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
        rider->mRideId = 0;
        gIsAlternateFollowActive[rider->mOwnerSlot] = 0;
        mPos.z = 0x80000;
        mFlags = mFlags & ~0x80;
    } else {
        if (UpdateCloudLifetime() != 0) {
            mRiderSlot = -1;
            rider->mStatusFlags = rider->mStatusFlags & ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
            rider->mRideId = 0;
            RequestEndAndAdjustEntry(mDefeated);
            return TRUE;
        }
        if (rider->mRideId != mId) {
            SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
            return TRUE;
        }
        if (mScale.x < 0x1000) {
            s32 nextScale = mScale.x + 0x40;
            if (nextScale > 0x1000) {
                nextScale = 0x1000;
            }
            mScale.x = nextScale;
            mScale.y = nextScale;
            mScale.z = nextScale;
            horizontalScale = mScale.x;
            verticalScale = mScale.y;
            horizontalScale = (s32) horizontalScale;
            mCollider.mParams.mOffsetX = ((s64) gJugemColliderParams.mOffsetX * horizontalScale + 0x800 >> 12);
            mCollider.mParams.mOffsetY = ((s64) gJugemColliderParams.mOffsetY * verticalScale + 0x800 >> 12);
            mCollider.mParams.mHalfWidth = ((s64) gJugemColliderParams.mHalfWidth * horizontalScale + 0x800 >> 12);
            mCollider.mParams.mHalfHeight = ((s64) gJugemColliderParams.mHalfHeight * verticalScale + 0x800 >> 12);
        }
        if (riderContact->mContactFlags & TILE_CONTACT_TOP_MASK) {
            if (IsPowerEqualToComparand(rider->mPower, SLOT_PLAYER_STATE_POWER_GIANT) != 0) {
                SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
                return TRUE;
            }
            if (mVelocity.y < 0) {
                mVelocity.y = 0;
                if (riderContact->GetBestTileType() != 0x3000) {
                    mPos.y = rider->mPos.y;
                } else {
                    mPos.y = -((-rider->mPos.y) & -0x10000);
                }
            }
        }
        if (rider->mContactFlags & SLOT_PLAYER_CONTACT_X_BLOCKED_MASK) {
            mVelocity.x = 0;
            mPos.x = rider->mPos.x;
        }
        if (rider->mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) {
            mVelocity.y = 0;
            mPos.y = rider->mPos.y;
        }
        SteerFromRiderKeys(rider);
        if (mFacing == FACING_LEFT) {
            mRotation.mAngleY = mRotation.mAngleY - 0x200;
            if (mRotation.mAngleY < -0x2000) {
                mRotation.mAngleY = -ANGLE_EIGHTH_TURN;
            }
        } else {
            mRotation.mAngleY = mRotation.mAngleY + 0x200;
            if (mRotation.mAngleY > 0x2000) {
                mRotation.mAngleY = ANGLE_EIGHTH_TURN;
            }
        }
        ApproachTargetVelocityX();
        ApproachTargetVelocityY();
        AdvancePosByVelocity();
        ClampToViewAndLimits();
        Vector *riderPosEnd = &rider->mPos;
        riderPosEnd->x = mPos.x;
        riderPosEnd->y = mPos.y;
        riderPosEnd->z = mPos.z;
        Rotation *riderRotationEnd = &rider->mRotation;
        riderRotationEnd->mAngleX = mRotation.mAngleX;
        riderRotationEnd->mAngleY = mRotation.mAngleY;
        riderRotationEnd->mAngleZ = mRotation.mAngleZ;
        rider->mFacing = mFacing;
        mJugemCloudAndBodyNsbmdAndNsbca[0].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

s32 Jugem::TryInitOnCreate() {
    s32 offsetToPlayer[2];
    if (TryCreateFittedHeap(0xc0, gProcessHeap) == 0) {
        return FALSE;
    }
    mFollowMode = (mCreationParam & 0x3000) >> 12;
    SlotPlayer *player = FindFollowedPlayer(mFollowMode, &offsetToPlayer[0], NULL);
    mPos.z = 0x80000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mScoreKind = 1;
    mLifetimeRemaining = 0x1e000;
    mBlinkFrames = 0;
    mColliderParams = *&gJugemColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    if (mCreationParam & 0x100) {
        s32 slot = player->mOwnerSlot;
        mPos.x = gViewLeft[slot] + MUL_FIXED12_ROUNDED(gZoom[slot], 0x80000);
        mFacing = FACING_RIGHT;
        mScale.x = 1;
        mScale.y = 1;
        mScale.z = 1;
        mRotation.mAngleY = 0;
        SetCurrentFunc(&Jugem::AdvanceGrowIn, 0);
    } else {
        mFacing = (offsetToPlayer[0] & 0x80000000) >> 31;
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mRotation.mAngleY = gJugemFacingAngleY[mFacing];
        SetCurrentFunc(&Jugem::AdvanceFollowPlayer, 0);
    }
    return TRUE;
}

BOOL Jugem::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
        mBodyVelocityY = mBodyVelocityY - 0x300;
        if (mBodyVelocityY < -0x4000) {
            mBodyVelocityY = -0x4000;
        }
        mBodyPos.y = mBodyPos.y + mBodyVelocityY;
        mJugemCloudAndBodyNsbmdAndNsbca[1].mFrameIndexCounter.AdvanceFrame();
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_POS_FOLLOWS_BODY) {
            mPos.x = mBodyPos.x;
            mPos.y = mBodyPos.y;
            mPos.z = mBodyPos.z;
        }
    }
    if (HideBodyAndIsEveryPartOutside() != 0) {
        RequestEndAndAdjustEntry(mDefeated);
    }
    return TRUE;
}

void Jugem::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    SlotPlayer *player = otherObject;
    if (IsValueEqualToComparand(player->mKind, 6)) {
        mSlotContactBlockRemaining[player->mOwnerSlot] = 0x20;
        return;
    }
    if (IsValueEqualToComparand(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        if (mScale.x < 0x1000) {
            return;
        }
        mOwnerSlot = player->mOwnerSlot;
        mContactSide = IsLeftOfOther(otherObject);
        ReactiveObject::ReactToGiantContact();
        return;
    }
    if (IsJugemFuncEqual(&mCurrentFunc, &Jugem::AdvanceEmptyCloud)) {
        mSlotContactBlockRemaining[player->mOwnerSlot] = 0;
        if (mPos.y + 0x2000 < player->mPos.y) {
            return;
        }
        if (player->mVelocity.y >= 0) {
            return;
        }
        if (player->mContactFlags & 1) {
            return;
        }
        if (player->IsFreeOfPinnedStates() == 0) {
            return;
        }
        if (player->mRideId != 0) {
            return;
        }
        player->mRideId = mId;
        player->mStatusFlags = player->mStatusFlags | PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
        mRiderSlot = player->mOwnerSlot;
        SetCurrentFunc(&Jugem::AdvanceCarryRider, 0);
        return;
    }
    if (IsJugemFuncEqual(&mCurrentFunc, &Jugem::AdvanceGrowIn)) {
        if (player->mContactFlags & 1) {
            return;
        }
        if (mScale.x <= 0x800) {
            return;
        }
        s32 contactKind = ResolveStompContact(collider, 0x480, 1, 0);
        if (contactKind == 0) {
            return;
        }
        if (contactKind != 1) {
            return;
        }
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
            return;
        }
        mOwnerSlot = player->mOwnerSlot;
        mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        return;
    }
    if (IsJugemFuncEqual(&mCurrentFunc, &Jugem::AdvanceCarryRider)) {
        return;
    }
    s32 contactKind = ResolveStompContact(collider, 0x480, 1, 0);
    if (contactKind != 0) {
        if (contactKind != 1) {
            return;
        }
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
            return;
        }
        mOwnerSlot = player->mOwnerSlot;
        mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
    } else {
        if (GetBlueShellSlideKind(otherObject) == 1) {
            return;
        }
        player->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

s32 Jugem::DrawObject() {
    Vector drawPos;
    Rotation drawAngles;
    RefreshDrawScale();
    if ((mHiddenPartFlags & JUGEM_HIDDEN_PART_FLAG_CLOUD) == 0) {
        drawPos.x = mPos.x;
        drawPos.y = mPos.y;
        drawPos.z = mPos.z;
        drawAngles.mAngleX = mRotation.mAngleX;
        drawAngles.mAngleY = mRotation.mAngleY;
        drawAngles.mAngleZ = mRotation.mAngleZ;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
        ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
        mJugemCloudAndBodyNsbmdAndNsbca[0].mDrawMatrix = gScratchMatrix;
        if (mOutsideViewFlags & JUGEM_OUTSIDE_VIEW_FLAG_CLOUD) {
            mJugemCloudAndBodyNsbmdAndNsbca[0].mRenderObject.mFlag =
                mJugemCloudAndBodyNsbmdAndNsbca[0].mRenderObject.mFlag | 4;
        } else {
            mJugemCloudAndBodyNsbmdAndNsbca[0].mRenderObject.mFlag =
                mJugemCloudAndBodyNsbmdAndNsbca[0].mRenderObject.mFlag & ~4;
        }
        mJugemCloudAndBodyNsbmdAndNsbca[0].DrawWithScale(&mDrawScale);
    }
    if ((mHiddenPartFlags & JUGEM_HIDDEN_PART_FLAG_BODY) == 0) {
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
            drawPos.x = mBodyPos.x;
            drawPos.y = mBodyPos.y;
            drawPos.z = mBodyPos.z;
        } else {
            drawPos.x = mPos.x;
            drawPos.y = mPos.y;
            drawPos.z = mPos.z;
        }
        drawAngles.mAngleX = mRotation.mAngleX;
        drawAngles.mAngleY = mRotation.mAngleY;
        drawAngles.mAngleZ = mRotation.mAngleZ;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
        ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
        mJugemCloudAndBodyNsbmdAndNsbca[1].mDrawMatrix = gScratchMatrix;
        if (mOutsideViewFlags & JUGEM_OUTSIDE_VIEW_FLAG_BODY) {
            mJugemCloudAndBodyNsbmdAndNsbca[1].mRenderObject.mFlag =
                mJugemCloudAndBodyNsbmdAndNsbca[1].mRenderObject.mFlag | 4;
        } else {
            mJugemCloudAndBodyNsbmdAndNsbca[1].mRenderObject.mFlag =
                mJugemCloudAndBodyNsbmdAndNsbca[1].mRenderObject.mFlag & ~4;
        }
        mJugemCloudAndBodyNsbmdAndNsbca[1].DrawWithScale(&mDrawScale);
        mJugemCloudAndBodyNsbmdAndNsbca[1].TryGetNodePosition(4, &mThrowNodePos);
    }
    return TRUE;
}

SlotPlayer *Jugem::FindFollowedPlayer(s32 followMode, s32 *horizontalOffset, s32 *verticalOffset) {
    switch (followMode) {
        case 0:
        case 1: {
            SlotPlayer *player = GetObjectBySlot(followMode);
            Vector *playerPos = &player->mPos;
            Vector *playerCenterOffset = &player->mCenterOffset;
            if (horizontalOffset != NULL) {
                *horizontalOffset = playerPos->x + playerCenterOffset->x - (mPos.x + mCenterOffset.x);
                *horizontalOffset = *horizontalOffset >> 12;
            }
            if (verticalOffset != NULL) {
                *verticalOffset = playerPos->y + playerCenterOffset->y - (mPos.y + mCenterOffset.y);
                *verticalOffset = *verticalOffset >> 12;
            }
            return player;
        }
        case JUGEM_FOLLOW_MODE_NEAREST_SLOT:
            break;
    }
    return FindNearestSlotObject(horizontalOffset, verticalOffset);
}

void Jugem::NotifyEndRequested() {}

s32 Jugem::Release() {
    if (mCreationParam & 0x10) {
        ReactiveObject *creator = FindObjectById<ReactiveObject>(mCreatorObjectId);
        if (creator != NULL) {
            creator->mFirstTimer = 0xff;
        }
    }
    if (mCarriedObjectId != 0) {
        ReactiveObject *carriedTogezo = FindObjectById<ReactiveObject>(mCarriedObjectId);
        if (carriedTogezo != NULL) {
            carriedTogezo->RequestEndAndAdjustEntry(0);
        }
    }
    if (mRiderSlot != -1) {
        SlotPlayer *rider = GetObjectBySlot(mRiderSlot);
        mRiderSlot = -1;
        rider->mStatusFlags = rider->mStatusFlags & ~PLAYER_FLAG_HORIZONTAL_INPUT_CLEARED;
        rider->mRideId = 0;
        gIsAlternateFollowActive[rider->mOwnerSlot] = 0;
    }
    return TRUE;
}

s32 Jugem::ReactToHazard() {
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mFacing = mHazardSide;
    StartBodyFall();
    mDefeated = 1;
    mHiddenPartFlags = mHiddenPartFlags | JUGEM_HIDDEN_PART_FLAG_CLOUD;
    mDefeatFlags = mDefeatFlags | JUGEM_DEFEAT_FLAG_POS_FOLLOWS_BODY;
    CreateEmitterAt(0xca, &mPos);
}

void Jugem::ReactToStomp() {
    StartBodyFall();
    mDefeated = 1;
    mHiddenPartFlags = mHiddenPartFlags | JUGEM_HIDDEN_PART_FLAG_CLOUD;
    mDefeatFlags = mDefeatFlags | JUGEM_DEFEAT_FLAG_POS_FOLLOWS_BODY;
    CreateEmitterAt(0xca, &mPos);
}

void Jugem::ReactToEnemyContact() {
    StartBodyFall();
    mColliderParams = gJugemDefeatedColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
}

void Jugem::ReactToProjectile() {
    CreateCoinAtCenter();
    AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    StartBodyFall();
    mColliderParams = gJugemDefeatedColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
}

void Jugem::ReactToPlayerAttack() {
    SlotPlayer *player = GetObjectBySlot(mOwnerSlot);
    if (player->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        player->mAttackChainCount = player->mAttackChainCount + 1;
    }
    if (player->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        player->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    u32 chainCount = player->mAttackChainCount;
    AddScoreAtOffset(chainCount, 0, 0x18000, mOwnerSlot);
    if (chainCount < 8) {
        StartSoundId(chainCount + 0x70, &mPos);
    } else {
        StartSoundId(SE_EMY_KAME_HIT_7, &mPos);
    }
    StartBodyFall();
    mColliderParams = gJugemDefeatedColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
}

const ColliderParams gJugemDefeatedColliderParams = {0, 0, 0xc000, 0xc000, 5, 0, 3, 0, 0, ResolveEnemyOrPlayerContact};

void Jugem::ReactToBlueShellSlide() {
    GetObjectBySlot(mOwnerSlot);
    AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    StartBodyFall();
    mColliderParams = gJugemDefeatedColliderParams;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Jugem::AdvanceEmptyCloud, 0);
}

BOOL Jugem::IsOutsideView() {
    BoundsRect partBounds;
    Vector bodyPos;
    mOutsideViewFlags = 0;
    if ((mHiddenPartFlags & JUGEM_HIDDEN_PART_FLAG_CLOUD) == 0) {
        partBounds.mOffsetX = gJugemPartBounds[0].mOffsetX;
        partBounds.mOffsetY = gJugemPartBounds[0].mOffsetY;
        partBounds.mHalfWidth = gJugemPartBounds[0].mHalfWidth;
        partBounds.mHalfHeight = gJugemPartBounds[0].mHalfHeight;
        if (IsBoundsOutsideView(&mPos, &partBounds, gCurrentSlot) != 0) {
            mOutsideViewFlags = mOutsideViewFlags | JUGEM_OUTSIDE_VIEW_FLAG_CLOUD;
        }
    }
    if ((mHiddenPartFlags & JUGEM_HIDDEN_PART_FLAG_BODY) == 0) {
        partBounds.mOffsetX = gJugemPartBounds[1].mOffsetX;
        partBounds.mOffsetY = gJugemPartBounds[1].mOffsetY;
        partBounds.mHalfWidth = gJugemPartBounds[1].mHalfWidth;
        partBounds.mHalfHeight = gJugemPartBounds[1].mHalfHeight;
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
            bodyPos.x = mBodyPos.x;
            bodyPos.y = mBodyPos.y;
            bodyPos.z = mBodyPos.z;
        } else {
            bodyPos.x = mPos.x;
            bodyPos.y = mPos.y;
            bodyPos.z = mPos.z;
        }
        if (IsBoundsOutsideView(&bodyPos, &partBounds, gCurrentSlot) != 0) {
            mOutsideViewFlags = mOutsideViewFlags | JUGEM_OUTSIDE_VIEW_FLAG_BODY;
        }
    }
    return FALSE;
}

BOOL Jugem::HideBodyAndIsEveryPartOutside() {
    if (gCourseSetupFlags & 2) {
        return FALSE;
    }
    BoundsRect partBounds;
    Vector bodyPos;
    partBounds.mOffsetX = gJugemPartBounds[0].mOffsetX;
    partBounds.mOffsetY = gJugemPartBounds[0].mOffsetY;
    partBounds.mHalfWidth = gJugemPartBounds[0].mHalfWidth;
    partBounds.mHalfHeight = gJugemPartBounds[0].mHalfHeight;
    u8 outsideCount = 0;
    if (IsBoundsOutsideEverySlotView(&mPos, &partBounds, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&mPos, &partBounds, mContainingRectId) != 0) {
        outsideCount++;
    }
    partBounds.mOffsetX = gJugemPartBounds[1].mOffsetX;
    partBounds.mOffsetY = gJugemPartBounds[1].mOffsetY;
    partBounds.mHalfWidth = gJugemPartBounds[1].mHalfWidth;
    partBounds.mHalfHeight = gJugemPartBounds[1].mHalfHeight;
    if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
        bodyPos.x = mBodyPos.x;
        bodyPos.y = mBodyPos.y;
        bodyPos.z = mBodyPos.z;
    } else {
        bodyPos.x = mPos.x;
        bodyPos.y = mPos.y;
        bodyPos.z = mPos.z;
    }
    if (IsBoundsOutsideEverySlotView(&bodyPos, &partBounds, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&bodyPos, &partBounds, mContainingRectId) != 0) {
        if (mDefeatFlags & JUGEM_DEFEAT_FLAG_BODY_FALLING) {
            mHiddenPartFlags = mHiddenPartFlags | JUGEM_HIDDEN_PART_FLAG_BODY;
        }
        outsideCount = outsideCount + 1;
    }
    if (outsideCount == 2) {
        return TRUE;
    }
    return FALSE;
}
