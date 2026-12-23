#include "ov054/hammer_bros.h"
#include "main/save_blocks.h"
#include "main/sound_requests.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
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
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov054/course_intro_screen.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mThrowStep in AdvanceJumpAndThrowHammers.
#define HAMMER_BROS_THROW_STEP_WAIT_VOLLEY 0
#define HAMMER_BROS_THROW_STEP_WAIT_THROW 1
#define HAMMER_BROS_THROW_STEP_THROW_PENDING 2
#define HAMMER_BROS_THROW_STEP_AFTER_THROW 3

// Frames mThrowHoldTimer holds in the throw steps.
#define HAMMER_BROS_HOLD_AFTER_THROW_FRAMES 0xc
#define HAMMER_BROS_HOLD_BEFORE_THROW_FRAMES 0x10
#define HAMMER_BROS_HOLD_BEFORE_VOLLEY_FRAMES 0x80

ProcessKindRecord gHammerBrosRecord = {{CreateHammerBros, 0x45, 0x51}, LoadHammerBrosFilesAndTexPlttBase};

const TileBoundsRecord gHammerBrosSideBounds = {0, 0x8000, 0x8000};
const s32 gHammerBrosThrowOffsetXByFacing[2] = {-16384, -16384};
const TileBoundsRecord gHammerBrosTopBounds = {0, 0, 0};
const u16 gHammerBrosRiseTimerByIndex[4] = {0x28, 0x20, 0, 0};
const s16 gHammerBrosProjectileAngleYByFacing[2] = {0, -32768};
const s32 gHammerBrosThrowOffsetZByFacing[2] = {0x10000, 0};
const TileBoundsRecord gHammerBrosUndersideBounds = {0, 0, 0x1c000};
const s32 gHammerBrosJumpVelocityByIndex[3] = {0x3000, 0x6000, 0x6000};
const ColliderParams gHammerBrosColliderParams = {0, 0xe000, 0x8000, 0xe000, 4,
                                                  0, 0xd3,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
const u16 gHammerBrosPaletteOffsetByIndex[2] = {0, 0};

u16 gHammerBrosTexPlttBase;
HammerBrosFn gHammerBrosFuncEntry = &HammerBros::AdvanceJumpAndThrowHammers;

void ReleaseOverlaysAndSlotFilesBothSets(void) {
    LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 0);
    ReleaseAllSlotFilesInBothSets();
}

void ReleaseFilesAndCombineCourseBits(void) {
    NopCourseScene();
    LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 0);
    ReleaseAllSlotFiles(gAlternateFileSlots, 0x80);
    if ((u8) (gObjectRequestBits & 2) != 0) {
        ReleaseAllSlotFiles(gFileSlots, 0x80);
    }
    SetIrqWakeThreadsHandler();
    if ((gSceneStateFlags & 4) == 0) {
        return;
    }
    CombineCourseLowBits(gSaveCache.mWorldIndex, (u8) gSaveCache.mCourseIndex, gPendingCourseLowBits);
}

Process *CreateHammerBros(void) {
    return new HammerBros;
}

BOOL LoadHammerBrosFilesAndTexPlttBase(void) {
    NNSG3dResMdlSet *modelSet;
    NNSG3dResMdl *model;
    NNSG3dResMat *materialSet;
    NNSG3dResMatData *materialData;

    LoadedFile *modelFile = AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBMD, 0);
    if (modelFile != NULL) {
        modelSet = NNS_G3dGetMdlSet((NNSG3dResFileHeader *) modelFile);
        NNSG3dResDictEntryHeader *modelDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &modelSet->mDict, modelSet->mDict.mOfsEntry);
        model = PTR_AT(NNSG3dResMdl, modelSet, *(u32 *) modelDictEntry->mData);
        materialSet = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
        NNSG3dResDictEntryHeader *materialDictEntry =
            PTR_AT(NNSG3dResDictEntryHeader, &materialSet->mDict, materialSet->mDict.mOfsEntry);
        materialData = PTR_AT(NNSG3dResMatData, materialSet, *(u32 *) materialDictEntry->mData);
        gHammerBrosTexPlttBase = materialData->mTexPlttBase;
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HAMMER_BROS_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HANMMER_NSBMD, 0);
    return TRUE;
}

BOOL HammerBros::SetCurrentFunc(HammerBrosFn *newFuncEntry) {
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

void HammerBros::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gHammerBrosFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void HammerBros::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {}

void HammerBros::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (mBehaviorState == BEHAVIOR_STATE_DEFEATED_FLIGHT) {
        return;
    }
    s32 stompResult = this->ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        StartDefeatedFlight(0, 0, -0x300, 1);
        RequestStomp(reactiveObject);
        mOwnerSlot = reactiveObject->mOwnerSlot;
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    mFacing = IsRightOfOther(reactiveObject);
    mRotation.mAngleY = gFacingAngleY[mFacing];
}

void HammerBros::ReactToStomp() {
    CreateRandomContent();
    mCollider.RemoveFromColliderList();
}

void HammerBros::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    CreateRandomContent();
}

void HammerBros::ReactToGroundPoundDive() {
    ReactiveObject::ReactToGroundPoundDive();
    CreateRandomContent();
}

void HammerBros::ReactToProjectile() {
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
    CreateRandomContent();
}

void HammerBros::ReactToMovingPlayer() {
    ReactiveObject::ReactToMovingPlayer();
    CreateRandomContent();
}

void HammerBros::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    CreateRandomContent();
}

void HammerBros::ReactToEnemyContact() {
    ReactiveObject::ReactToEnemyContact();
    CreateRandomContent();
}

void HammerBros::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    CreateRandomContent();
}

s32 HammerBros::ReactToHazard() {
    ReactiveObject::ReactToHazard();
    CreateRandomContent();
}

void HammerBros::StartKnockedUpward() {
    mCollider.RemoveFromColliderList();
    StartDefeatedFlight(0, 0x2000, -0x300, 0);
    CreateRandomContent();
}

void HammerBros::CreateRandomContent() {
    u32 randomRoll = (u16) (((AdvanceRandomAndSetCaller() & 0x7fff) * 10) >> 15);
    s32 contentKind;
    if (mDropKind == 0) {
        if (randomRoll <= 2) {
            contentKind = 4;
        } else if (randomRoll <= 5) {
            contentKind = 5;
        } else if (randomRoll <= 8) {
            contentKind = 6;
        } else {
            contentKind = 3;
        }
    } else {
        if (randomRoll <= 1) {
            contentKind = 4;
        } else if (randomRoll <= 3) {
            contentKind = 5;
        } else if (randomRoll <= 5) {
            contentKind = 6;
        } else {
            contentKind = 7;
        }
    }
    Vector contentPos(mPos.x, mPos.y + 0x10000, 0);
    CreateContentObjectBySlotSide(&contentPos, contentKind, GetCurrentSlotObject()->mOwnerSlot, 0x1000000, 1, 0);
    RemoveMatchingRoamingEntry(0);
}

void HammerBros::AddPendingThrow(s32 initialTimer) {
    if (FindPendingThrow() == -1) {
        mIsNodeAngleOverridden = 1;
        mNodeAngle = ANGLE_EIGHTH_TURN;
        mNodeAngleAccumulated = ANGLE_EIGHTH_TURN;
    }
    for (u8 timerIndex = 0; timerIndex < 3; timerIndex++) {
        if (mThrowTimers[timerIndex] == 0) {
            mThrowTimers[timerIndex] = initialTimer;
            return;
        }
    }
}

void HammerBros::UpdateThrowTimers() {
    for (u8 timerIndex = 0; timerIndex < 3; timerIndex++) {
        if (mThrowTimers[timerIndex] != 0) {
            mThrowTimers[timerIndex] = mThrowTimers[timerIndex] - 1;
        }
    }
}

s32 HammerBros::TakeDueThrow() {
    for (s32 timerIndex = 0; timerIndex < 3; timerIndex++) {
        if (mThrowTimers[timerIndex] == 1) {
            if (mIsRotatingToFacing != 0) {
                mThrowTimers[timerIndex]++;
                return -1;
            }
            mThrowTimers[timerIndex] = 0;
            if (FindPendingThrow() == -1) {
                mNodeAngleStep = 1;
            }
            return timerIndex;
        }
    }
    return -1;
}

s32 HammerBros::FindPendingThrow() {
    for (s32 timerIndex = 0; timerIndex < 3; timerIndex++) {
        if (mThrowTimers[timerIndex] != 0) {
            return timerIndex;
        }
    }
    return -1;
}

void HammerBros::AdvanceNodeAngle() {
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

void HammerBros::RefreshFacing() {
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        return;
    }
    if (gWrapMask != 0xfffff) {
        return;
    }
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    mFacing = FACING_RIGHT;
    if (mPos.x >= (nearestSlotObject->mPos.x & 0xfffff)) {
        mFacing = FACING_LEFT;
    }
}

void HammerBros::AdvanceRotationToFacing() {
    if (mIsRotatingToFacing == 0) {
        return;
    }
    if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
        mIsRotatingToFacing = 0;
    }
}

BOOL HammerBros::AdvanceJumpAndThrowHammers() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_5bc = 0;
        mThrowStep = HAMMER_BROS_THROW_STEP_WAIT_VOLLEY;
        mThrowHoldTimer = 0;
    } else if (step != FUNC_STEP_EXIT) {
        u8 previousFacing = mFacing;
        RefreshFacing();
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
                    mJumpTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x3e) + 0xc0;
                    s32 jumpIndex = 0;
                    if (mIsHighJump != 0) {
                        jumpIndex = 2;
                    } else {
                        s32 posY = mPos.y;
                        if (mLowerLimit > posY) {
                            jumpIndex = 1;
                        }
                        if (mLowerLimit <= posY && mUpperLimit >= posY) {
                            jumpIndex = 1;
                        }
                    }
                    mVelocity.y = gHammerBrosJumpVelocityByIndex[jumpIndex];
                    mRiseTimer = gHammerBrosRiseTimerByIndex[jumpIndex];
                }
            }
            mMainTileContact.RefreshSideContactFlags(NULL, 0);
            if (TryCreateEmittersAtEndPos(&mPos) != 0) {
                BurstAndRequestEnd();
            }
        }
        if (mThrowStep == HAMMER_BROS_THROW_STEP_WAIT_VOLLEY) {
            if (mThrowHoldTimer == 0) {
                mThrowsRemaining = 1;
                if (((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15 != 0) {
                    mThrowsRemaining = 3;
                }
                mThrowStep = HAMMER_BROS_THROW_STEP_WAIT_THROW;
            }
        } else if (mThrowStep == HAMMER_BROS_THROW_STEP_WAIT_THROW) {
            if (mThrowHoldTimer == 0) {
                if (mIsRotatingToFacing == 0) {
                    AddPendingThrow(0x10);
                    mThrowStep = HAMMER_BROS_THROW_STEP_THROW_PENDING;
                }
            }
        } else if (mThrowStep == HAMMER_BROS_THROW_STEP_THROW_PENDING) {
            mThrowHoldTimer = HAMMER_BROS_HOLD_AFTER_THROW_FRAMES;
        } else if (mThrowStep == HAMMER_BROS_THROW_STEP_AFTER_THROW) {
            if (mThrowHoldTimer == 0) {
                mThrowsRemaining = mThrowsRemaining - 1;
                if (mThrowsRemaining == 0) {
                    mThrowStep = HAMMER_BROS_THROW_STEP_WAIT_VOLLEY;
                    mThrowHoldTimer = HAMMER_BROS_HOLD_BEFORE_VOLLEY_FRAMES;
                } else {
                    mThrowStep = HAMMER_BROS_THROW_STEP_WAIT_THROW;
                    mThrowHoldTimer = HAMMER_BROS_HOLD_BEFORE_THROW_FRAMES;
                }
            }
        }
        mProjectileRotation.mAngleY = gHammerBrosProjectileAngleYByFacing[mFacing];
        if (TakeDueThrow() != -1) {
            Vector projectilePos = mProjectilePos;
            Vector projectileScale(0x1000, 0x1000, 0x1000);
            AddModelProjectileWithRotation(1, &projectilePos, 0, mFacing | 0x10, &projectileScale, 0);
            mThrowStep = HAMMER_BROS_THROW_STEP_AFTER_THROW;
            StartSoundId(SE_EMY_HAMMER, &mPos);
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void HammerBros::SetRenderObjectUser(void *user) {
    mModel.mRenderObject.mPtrUser = user;
}

void HammerBrosWriteNodeRotationY(NNSG3dRS *renderState) {
    if (renderState->mC[1] != 2) {
        return;
    }
    HammerBros *hammerBros = (HammerBros *) renderState->mRenderObj->mPtrUser;
    if (hammerBros == NULL) {
        return;
    }
    if (hammerBros->mIsNodeAngleOverridden == 0) {
        return;
    }
    renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~2;
    WriteRotationMatrixY(&gScratchMatrix, hammerBros->mNodeAngle);
    CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
}

void HammerBros::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mModel.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}

BOOL HammerBros::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdData = FindSlotFileData(FILE_ENEMY_HAMMER_BROS_NSBMD);
    NNSG3dResFileHeader *nsbcaData = FindSlotFileData(FILE_ENEMY_HAMMER_BROS_NSBCA);
    if (mModel.TryInitModelAndAnm(nsbmdData, nsbcaData, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mProjectileModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HANMMER_NSBMD), 0, 0) != 0;
}

s32 HammerBros::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mDropKind = creationValue & 0xf;
    mIsHighJump = (creationValue >> 8) & 0xf;
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    SetRenderObjectCallback(HammerBrosWriteNodeRotationY);
    SetRenderObjectUser(this);
    mUpperLimit = mPos.y + 0x10000;
    mLowerLimit = mPos.y - 0x10000;
    RefreshFacing();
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
    mMainTileContact.SetBoundsFromObject(this, &gHammerBrosTopBounds, &gHammerBrosUndersideBounds,
                                         &gHammerBrosSideBounds, NULL);
    mCollider.SetupCollider(this, &gHammerBrosColliderParams, 0);
    mCollider.AddToColliderList();
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x28;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0xe;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x28;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0xe000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mPaletteIndex = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mScoreKind = 1;
    mJumpTimer = 0x78;
    SetCurrentFunc(&gHammerBrosFuncEntry);
    return TRUE;
}

BOOL HammerBros::AdvanceNormalState() {
    if (mJumpTimer != 0) {
        mJumpTimer--;
    }
    if (mRiseTimer != 0) {
        mRiseTimer--;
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

void HammerBros::NotifyBeforeDraw() {
    NNSG3dResMatData *matData = mModel.GetMatData(0);
    u16 paletteOffset = gHammerBrosPaletteOffsetByIndex[mPaletteIndex];
    matData->mTexPlttBase = paletteOffset + gHammerBrosTexPlttBase;
}

void HammerBros::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(2, &mThrowNodePos);
    mProjectilePos.x = mThrowNodePos.x;
    mProjectilePos.y = mThrowNodePos.y;
    mProjectilePos.z = mThrowNodePos.z;
    if (FindPendingThrow() == -1) {
        return;
    }
    mProjectilePos.x += gHammerBrosThrowOffsetXByFacing[mFacing];
    mProjectilePos.y += 0x10000;
    mProjectilePos.z += gHammerBrosThrowOffsetZByFacing[mFacing];
    Rotation projectileRotation = mProjectileRotation;
    WriteTranslationMatrix(&gScratchMatrix, mProjectilePos.x, mProjectilePos.y, mProjectilePos.z);
    ConcatRotationMatrixY(&gScratchMatrix, projectileRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, projectileRotation.mAngleX);
    ConcatRotationMatrixZ(&gScratchMatrix, projectileRotation.mAngleZ);
    mProjectileModel.mDrawMatrix = gScratchMatrix;
    mProjectileModel.DrawWithScale(&mScale);
}
