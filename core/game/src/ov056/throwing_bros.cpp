#include "ov056/throwing_bros.h"
#include "autoload_2/process_kinds.h"
#include "main/sound_requests.h"
#include "autoload_2/process_create_delete.h"
#include "ov056/common.h"
#include "ov000/reactive_object.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/slot_players.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"
#include "ov010/slot_player.h"

// Values of mBroKind, set from the process kind.
#define THROWING_BROS_KIND_HAMMER 0
#define THROWING_BROS_KIND_FIRE 1
#define THROWING_BROS_KIND_BOOMERANG 2

// Values of mThrowStep in AdvanceJumpAndThrowHammers.
#define THROWING_BROS_THROW_STEP_WAIT_VOLLEY 0
#define THROWING_BROS_THROW_STEP_WAIT_THROW 1
#define THROWING_BROS_THROW_STEP_THROW_PENDING 2
#define THROWING_BROS_THROW_STEP_AFTER_THROW 3

// Frames mThrowHoldTimer holds in the throw steps.
#define THROWING_BROS_HOLD_AFTER_THROW_FRAMES 0xc
#define THROWING_BROS_HOLD_BEFORE_THROW_FRAMES 0x10
#define THROWING_BROS_HOLD_BEFORE_VOLLEY_FRAMES 0x50

Process *CreateThrowingBros(void) {
    return new ThrowingBros;
}

Process *CreateFireBros(void) {
    return new FireBros;
}

Process *CreateBoomerangBros(void) {
    return new BoomerangBros;
}

BOOL AllKindsLoadFilesAndTexPlttBase(void) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialDict;
    NNSG3dResMatData *materialData;

    LoadedFile *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBMD, 0);
    if (modelFile != NULL) {
        modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
        model = PTR_AT(NNSG3dResMdl, modelSet, modelEntry->mUnk_04);
        materialDict = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
        NNSG3dResDictEntryHeader *materialEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &materialDict->mDict, materialDict->mDict.mOfsEntry);
        materialData = PTR_AT(NNSG3dResMatData, materialDict, materialEntry->mUnk_04);
        gAllKindsPaletteBase = materialData->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOOMERANG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HANMMER_NSBMD, 0);
    return TRUE;
}

BOOL ThrowingBros::SetCurrentFunc(ThrowingBrosFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void ThrowingBros::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gJumpAndThrowHammersFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void ThrowingBros::ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject) {}

void ThrowingBros::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    if (mBehaviorState == BEHAVIOR_STATE_DEFEATED_FLIGHT) {
        return;
    }
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        StartDefeatedFlight(0, 0, -0x300, 1);
        RequestStomp(otherObject);
        return;
    }
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    if (otherObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    mFacing = IsRightOfOther(otherObject);
    mRotation.mAngleY = gFacingAngleY[mFacing];
}

void ThrowingBros::ReactToStomp() {
    mCollider.RemoveFromColliderList();
}

void ThrowingBros::AddPendingThrow(s32 delay) {
    if (FindPendingThrow() == -1) {
        mIsNodeAngleOverridden = 1;
        mNodeAngle = ANGLE_EIGHTH_TURN;
        mNodeAngleAccumulated = ANGLE_EIGHTH_TURN;
    }
    for (u8 throwIndex = 0; throwIndex < 3; throwIndex++) {
        if (mThrowTimers[throwIndex] == 0) {
            mThrowTimers[throwIndex] = delay;
            mUnk_59a[throwIndex] = mBroKind;
            return;
        }
    }
}

void ThrowingBros::UpdateThrowTimers() {
    for (u8 throwIndex = 0; throwIndex < 3; throwIndex++) {
        if (mThrowTimers[throwIndex] != 0) {
            mThrowTimers[throwIndex] = mThrowTimers[throwIndex] - 1;
        }
    }
}

s32 ThrowingBros::TakeDueThrow() {
    for (s32 throwIndex = 0; throwIndex < 3; throwIndex++) {
        if (mThrowTimers[throwIndex] == 1) {
            if (mIsRotatingToFacing != 0) {
                mThrowTimers[throwIndex]++;
                return -1;
            }
            mThrowTimers[throwIndex] = 0;
            if (FindPendingThrow() == -1) {
                mNodeAngleStep = 1;
            }
            return throwIndex;
        }
    }
    return -1;
}

s32 ThrowingBros::FindPendingThrow() {
    for (s32 throwIndex = 0; throwIndex < 3; throwIndex++) {
        if (mThrowTimers[throwIndex] != 0) {
            return throwIndex;
        }
    }
    return -1;
}

void ThrowingBros::AdvanceNodeAngle() {
    if (mNodeAngleStep == 1) {
        mNodeAngleAccumulated -= 0x1000;
        if (mNodeAngleAccumulated <= -0x8000) {
            mNodeAngleAccumulated = -ANGLE_HALF_TURN;
            mNodeAngleStep = 2;
        }
        mNodeAngle = mNodeAngleAccumulated;
    } else if (mNodeAngleStep == 2) {
        mNodeAngleAccumulated += 0x1000;
        if (mNodeAngleAccumulated >= -0x5000) {
            mNodeAngleAccumulated = -0x5000;
            mNodeAngleStep = 0;
        }
        mNodeAngle = mNodeAngleAccumulated;
    }
}

void ThrowingBros::AdvanceRotationToFacing() {
    if (mIsRotatingToFacing == 0) {
        return;
    }
    if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
        mIsRotatingToFacing = 0;
    }
}

BOOL ThrowingBros::AdvanceJumpAndThrowHammers() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mHandlerFrames = 0;
        mThrowStep = THROWING_BROS_THROW_STEP_WAIT_VOLLEY;
        mThrowHoldTimer = 0;
    } else if (step != FUNC_STEP_EXIT) {
        u8 previousFacing = mFacing;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        if (previousFacing != mFacing) {
            mIsRotatingToFacing = 1;
        }
        mBackAndForthFrames = mBackAndForthFrames + 1;
        if ((mBackAndForthFrames & 0x40) != 0) {
            mVelocity.x = 0x300;
        } else {
            mVelocity.x = -0x300;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mRiseTimer == 0) {
            if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.y = 0;
                if (mJumpTimer == 0) {
                    mJumpTimer = (AdvanceRandomAndSetCallerWrapper() >> 16 & 0x3e) + 0xc0;
                    s32 heightInBand = -mPos.y & 0xfffff;
                    u8 jumpIndex;
                    if (heightInBand < 0x80000) {
                        jumpIndex = 0;
                    } else if (heightInBand >= 0xe0000) {
                        jumpIndex = 1;
                    } else {
                        jumpIndex = AdvanceRandomAndSetCallerWrapper() >> 16 & 1;
                    }
                    mVelocity.y = gJumpVelocityByIndex[jumpIndex];
                    mRiseTimer = gRiseTimerByIndex[jumpIndex];
                }
            }
            mMainTileContact.RefreshSideContactFlags(NULL, 0);
        }
        if (mThrowStep == THROWING_BROS_THROW_STEP_WAIT_VOLLEY) {
            if (mThrowHoldTimer == 0) {
                mThrowsRemaining = 1;
                if (((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15 != 0) {
                    mThrowsRemaining = 3;
                }
                mThrowStep = THROWING_BROS_THROW_STEP_WAIT_THROW;
            }
        } else if (mThrowStep == THROWING_BROS_THROW_STEP_WAIT_THROW) {
            if (mThrowHoldTimer == 0) {
                if (mIsRotatingToFacing == 0) {
                    AddPendingThrow(0x10);
                    mThrowStep = THROWING_BROS_THROW_STEP_THROW_PENDING;
                }
            }
        } else if (mThrowStep == THROWING_BROS_THROW_STEP_THROW_PENDING) {
            mThrowHoldTimer = THROWING_BROS_HOLD_AFTER_THROW_FRAMES;
        } else if (mThrowStep == THROWING_BROS_THROW_STEP_AFTER_THROW) {
            if (mThrowHoldTimer == 0) {
                mThrowsRemaining = mThrowsRemaining - 1;
                if (mThrowsRemaining == 0) {
                    mThrowStep = THROWING_BROS_THROW_STEP_WAIT_VOLLEY;
                    mThrowHoldTimer = THROWING_BROS_HOLD_BEFORE_VOLLEY_FRAMES;
                } else {
                    mThrowStep = THROWING_BROS_THROW_STEP_WAIT_THROW;
                    mThrowHoldTimer = THROWING_BROS_HOLD_BEFORE_THROW_FRAMES;
                }
            }
        }
        mProjectileRotation.mAngleY = gProjectileAngleYByFacing[mFacing];
        if (TakeDueThrow() != -1) {
            Vector startPos = mProjectilePos;
            Vector scale(0x1000, 0x1000, 0x1000);
            AddModelProjectileWithRotation(1, &startPos, 0, mFacing, &scale, 0);
            StartSoundId(SE_EMY_HAMMER, &mPos);
            mThrowStep = THROWING_BROS_THROW_STEP_AFTER_THROW;
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThrowingBros::AdvanceJumpAndThrowKindThree() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCycleIndex = 0;
        mIsPeriodicJumping = 0;
        mHandlerFrames = 0x90;
        mActionFrames = AdvanceRandomAndSetCallerWrapper() >> 16;
    } else if (step != FUNC_STEP_EXIT) {
        u8 previousFacing = mFacing;
        u8 onGround = 0;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        if (previousFacing != mFacing) {
            mIsRotatingToFacing = 1;
        }
        mBackAndForthFrames = mBackAndForthFrames + 1;
        if ((mBackAndForthFrames & 0x40) != 0) {
            mVelocity.x = 0x300;
        } else {
            mVelocity.x = -0x300;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            onGround++;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        mHandlerFrames = mHandlerFrames + 1;
        if (mHandlerFrames >= 0xa0) {
            mHandlerFrames = 0;
            if ((AdvanceRandomAndSetCallerWrapper() >> 16 & 0x80) != 0) {
                mFirstTimer = 0x50;
            } else {
                mFirstTimer = 0x30;
            }
            mVelocity.x = 0;
        }
        if (mFirstTimer != 0 && mFirstTimer == 0x20) {
            if ((AdvanceRandomAndSetCallerWrapper() >> 16 & 0x80) == 0) {
                if (onGround != 0) {
                    mVelocity.y = 0x3800;
                }
            }
        }
        if (mFirstTimer < 0x40 && (mFirstTimer & 0x3f) == 0x1f) {
            if (mIsRotatingToFacing == 0) {
                AddPendingThrow(8);
            }
        }
        if (mFirstTimer != 0 || mIsPeriodicJumping != 0) {
            if (onGround != 0) {
                mIsPeriodicJumping = 0;
            }
        } else {
            mActionFrames = mActionFrames + 1;
            if ((mActionFrames & 0x1f) == 0) {
                if ((AdvanceRandomAndSetCallerWrapper() >> 16 & 1) != 0) {
                    if (onGround != 0) {
                        mIsPeriodicJumping = mIsPeriodicJumping + 1;
                        mVelocity.y = 0x2800;
                        mVelocity.x = 0;
                    }
                }
            }
        }
        if (TakeDueThrow() != -1) {
            Vector startPos = mProjectilePos;
            AddKindThreeProjectile(startPos, mFacing);
            StartSoundId(SE_PLY_THROW_FIRE, &mPos);
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThrowingBros::UpdateHaltSideways() {
    if (mSecondTimer == 0) {
        mCycleIndex = mCycleIndex + 1;
        mSecondTimer = 0x40;
    }
    mVelocity.x = 0;
}

void ThrowingBros::UpdateMoveAndAddPendingThrow(s32 horizontalVelocity) {
    mVelocity.x = horizontalVelocity;
    if (mHandlerFrames == 0) {
        if ((AdvanceRandomAndSetCallerWrapper() >> 16 & 0x80) != 0) {
            mVelocity.y = 0x3000;
        }
    }
    if (mSecondTimer == 0) {
        mCycleIndex = mCycleIndex + 1;
        mSecondTimer = 0x10;
    }
    u16 maskedFrames = mActionFrames & 0xbf;
    mActionFrames++;
    if (maskedFrames == 0x1f) {
        if (mIsRotatingToFacing == 0) {
            AddPendingThrow(0x10);
        }
    }
}

BOOL ThrowingBros::AdvanceMoveAndThrowBoomerangs() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mCycleIndex = (AdvanceRandomAndSetCallerWrapper() >> 16) & 3;
        mActionFrames = 0;
        mHandlerFrames = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mHandlerFrames = mHandlerFrames + 1;
        if ((mHandlerFrames & 0xf) == 0) {
            u8 previousFacing = mFacing;
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
            if (previousFacing != mFacing) {
                mIsRotatingToFacing = 1;
            }
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mCycleIndex == 1) {
            UpdateMoveAndAddPendingThrow(0x800);
        } else if (mCycleIndex == 3) {
            UpdateMoveAndAddPendingThrow(-0x800);
        } else {
            UpdateHaltSideways();
        }
        mCycleIndex = mCycleIndex & 3;
        if (TakeDueThrow() != -1) {
            Vector startPos = mProjectilePos;
            Vector scale(0x1000, 0x1000, 0x1000);
            AddModelProjectileWithDirection(0, &startPos, 0, mFacing, &scale);
        }
        mProjectileRotation.mAngleZ = gProjectileAngleZByFacing[mFacing];
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThrowingBros::SetRenderObjectUser(void *user) {
    mModel.mRenderObject.mPtrUser = user;
}

void AllKindsWriteNodeRotationY(NNSG3dRS *renderState) {
    if (renderState->mC[1] != THROWING_BROS_ANGLE_OVERRIDE_NODE) {
        return;
    }
    ThrowingBros *owner = (ThrowingBros *) renderState->mRenderObj->mPtrUser;
    if (owner == NULL) {
        return;
    }
    if (owner->mIsNodeAngleOverridden == 0) {
        return;
    }
    renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~2;
    WriteRotationMatrixY(&gScratchMatrix, owner->mNodeAngle);
    CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
}

void ThrowingBros::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderHandler) {
    mModel.SetRenderObjectCallback(renderHandler, NULL, 6, 2);
}

BOOL ThrowingBros::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_HAMMER_BROS_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_HAMMER_BROS_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mBroKind == THROWING_BROS_KIND_BOOMERANG) {
        if (mProjectileModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BOOMERANG_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    if (mBroKind == THROWING_BROS_KIND_HAMMER) {
        if (mProjectileModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HANMMER_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 ThrowingBros::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_THROWING_BROS) {
        mBroKind = THROWING_BROS_KIND_HAMMER;
    } else if (mKindNumber == PROCESS_KIND_FIRE_BROS) {
        mBroKind = THROWING_BROS_KIND_FIRE;
    } else {
        mBroKind = THROWING_BROS_KIND_BOOMERANG;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    SetRenderObjectCallback(AllKindsWriteNodeRotationY);
    SetRenderObjectUser(this);
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mProjectileRotation.mAngleX = 0;
    mProjectileRotation.mAngleY = 0;
    mProjectileRotation.mAngleZ = 0;
    mIsRotatingToFacing = 0;
    mNodeAngle = 0;
    mNodeAngleAccumulated = 0;
    mIsNodeAngleOverridden = 0;
    mNodeAngleStep = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mMainTileContact.SetBoundsFromObject(this, &gAllKindsTopBounds, NULL, &gAllKindsSideBounds, NULL);
    mCollider.SetupCollider(this, &gAllKindsColliderParams, 0);
    mCollider.AddToColliderList();
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0xe000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x28;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0xe;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x28;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mPaletteIndex = mBroKind;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mScoreKind = 1;
    if (mBroKind == THROWING_BROS_KIND_HAMMER) {
        SetCurrentFunc(&gJumpAndThrowHammersFuncEntry);
    } else if (mBroKind == THROWING_BROS_KIND_FIRE) {
        SetCurrentFunc(&gJumpAndThrowKindThreeFuncEntry);
    } else {
        s16 tiltAngle = gProjectileAngleZByFacing[mFacing];
        mProjectileRotation.mAngleX = 0;
        mProjectileRotation.mAngleY = ANGLE_QUARTER_TURN;
        mProjectileRotation.mAngleZ = tiltAngle;
        SetCurrentFunc(&gMoveAndThrowBoomerangsFuncEntry);
    }
    return TRUE;
}

BOOL ThrowingBros::AdvanceNormalState() {
    if (mRiseTimer != 0) {
        mRiseTimer--;
    }
    if (mJumpTimer != 0) {
        mJumpTimer--;
    }
    if (mThrowHoldTimer != 0) {
        mThrowHoldTimer--;
    }
    UpdateThrowTimers();
    AdvanceCurrentFuncOrDefault();
    AdvanceNodeAngle();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void ThrowingBros::NotifyBeforeDraw() {
    NNSG3dResMatData *materialData = mModel.GetMatData(0);
    u16 paletteOffset = gPaletteOffsetByIndex[mPaletteIndex];
    materialData->mTexPlttBase = paletteOffset + gAllKindsPaletteBase;
}

void ThrowingBros::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(2, &mThrowNodePos);
    mProjectilePos.x = mThrowNodePos.x;
    mProjectilePos.y = mThrowNodePos.y;
    mProjectilePos.z = mThrowNodePos.z;
    if (mBroKind == THROWING_BROS_KIND_HAMMER) {
        if (FindPendingThrow() == -1) {
            return;
        }
        mProjectilePos.x += gProjectileOffsetXByFacing[mFacing];
        mProjectilePos.y += 0x10000;
        mProjectilePos.z += gProjectileOffsetZByFacing[mFacing];
        Rotation hammerRotation = mProjectileRotation;
        WriteTranslationMatrix(&gScratchMatrix, mProjectilePos.x, mProjectilePos.y, mProjectilePos.z);
        ConcatRotationMatrixY(&gScratchMatrix, hammerRotation.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, hammerRotation.mAngleX);
        ConcatRotationMatrixZ(&gScratchMatrix, hammerRotation.mAngleZ);
        mProjectileModel.mDrawMatrix = gScratchMatrix;
        mProjectileModel.DrawWithScale(&mScale);
    } else if (mBroKind == THROWING_BROS_KIND_BOOMERANG) {
        if (FindPendingThrow() == -1) {
            return;
        }
        Rotation boomerangRotation = mProjectileRotation;
        WriteTranslationMatrix(&gScratchMatrix, mProjectilePos.x, mProjectilePos.y, mProjectilePos.z);
        ConcatRotationMatrixY(&gScratchMatrix, boomerangRotation.mAngleY);
        ConcatRotationMatrixX(&gScratchMatrix, boomerangRotation.mAngleX);
        ConcatTranslationMatrix(&gScratchMatrix, 0, 0x8000, 0);
        ConcatRotationMatrixZ(&gScratchMatrix, boomerangRotation.mAngleZ);
        ConcatTranslationMatrix(&gScratchMatrix, 0, -0x8000, 0);
        mProjectileModel.mDrawMatrix = gScratchMatrix;
        mProjectileModel.DrawWithScale(&mScale);
    }
}

const s32 gProjectileOffsetZByFacing[2] = {0x10000, 0};
u16 gAllKindsPaletteBase;
ThrowingBrosFn gJumpAndThrowHammersFuncEntry = &ThrowingBros::AdvanceJumpAndThrowHammers;
ThrowingBrosFn gJumpAndThrowKindThreeFuncEntry = &ThrowingBros::AdvanceJumpAndThrowKindThree;
const s32 gJumpVelocityByIndex[2] = {0x3000, 0x6000};
const s32 gProjectileOffsetXByFacing[2] = {-0x4000, -0x4000};
const u16 gPaletteOffsetByIndex[4] = {0, 2, 4, 0};
ThrowingBrosFn gMoveAndThrowBoomerangsFuncEntry = &ThrowingBros::AdvanceMoveAndThrowBoomerangs;
ProcessKindRecord gFireBrosRecord = {{CreateFireBros, 0x58, 0x6f}, AllKindsLoadFilesAndTexPlttBase};
const s16 gProjectileAngleZByFacing[2] = {0x2000, -0x2000};
const ColliderParams gAllKindsColliderParams = {0, 0xe000, 0x8000, 0xe000, 4,
                                                0, 0xd3,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
const TileBoundsRecord gAllKindsTopBounds = {0, 0, 0};
ProcessKindRecord gThrowingBrosRecord = {{CreateThrowingBros, 0x44, 0x50}, AllKindsLoadFilesAndTexPlttBase};
ProcessKindRecord gBoomerangBrosRecord = {{CreateBoomerangBros, 0x59, 0x70}, AllKindsLoadFilesAndTexPlttBase};
const s16 gProjectileAngleYByFacing[2] = {0, -0x8000};
const u16 gRiseTimerByIndex[2] = {0x28, 0x20};
const TileBoundsRecord gAllKindsSideBounds = {0, 0x8000, 0x8000};
