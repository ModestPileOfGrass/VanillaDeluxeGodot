#include "ov089/w_cannon.h"
#include "main/save_blocks.h"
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
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sound_requests.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov089/falling_quad_platform.h"
#include "ov089/seesaw.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "ov010/tile_follower_platform_scale.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "autoload_3/scratch_matrix.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"

// mClaimStep during AdvanceUntilPlayerCarried.
#define W_CANNON_CLAIM_STEP_TRY_CLAIM 0
#define W_CANNON_CLAIM_STEP_WAIT_FOR_APPROACH 1

enum {
    HANDLER_ADVANCE_NODE_ANGLE_TO_LIMIT_STATE,
    HANDLER_ADVANCE_LAUNCH_PLAYER_STATE,
    HANDLER_ADVANCE_AFTER_LAUNCH_STATE,
};

WCannonFn gWCannonDefaultFuncEntry = &WCannon::AdvanceUntilPlayerCarried;
ProcessKindRecord gWCannonRecord = {{CreateWCannon, 0x10d, 0x67}, LoadWCannonFiles};
WCannonFn gWCannonNodeTranslateFuncEntry = WCannon::AdvanceNodeTranslateStateFunc();
WCannonFn gWCannonRotateNodesFuncEntry = &WCannon::AdvanceRotateNodesState;
inline WCannonFn WCannon::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_AFTER_LAUNCH_STATE ? &WCannon::AdvanceAfterLaunchState
           : use == HANDLER_ADVANCE_NODE_ANGLE_TO_LIMIT_STATE ? &WCannon::AdvanceNodeAngleToLimitState
           : &WCannon::AdvanceLaunchPlayerState;
}
const s16 gWCannonFinalNodeAngleXTable[2] = {-0x1c00, 0x1c00};
WCannonFn gWCannonNodeAngleToLimitFuncEntry = WCannon::HandlerFor(HANDLER_ADVANCE_NODE_ANGLE_TO_LIMIT_STATE);
inline WCannonFn WCannon::AdvanceNodeTranslateStateFunc() {
    return &WCannon::AdvanceNodeTranslateState;
}
WCannonFn gWCannonLaunchPlayerFuncEntry = WCannon::HandlerFor(HANDLER_ADVANCE_LAUNCH_PLAYER_STATE);
const ColliderParams gWCannonColliderParams = {0, -0x18000, 0x18000, 0x16000, 4, 0, 3, 0xfffe, 0, 0};
BoundsRecord gWCannonBoundsRecord = {-0xc000, 0x18000, 0xc000, -0x10000, RecordWCannonNearbyPlayer, 0, 0};
WCannonFn gWCannonAfterLaunchFuncEntry = WCannon::HandlerFor(HANDLER_ADVANCE_AFTER_LAUNCH_STATE);
Process *CreateWCannon(void) {
    return new WCannon;
}

BOOL LoadWCannonFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_CANNON_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_CANNON_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_CANNON_NSBTP, 0);
    return TRUE;
}

BOOL WCannon::SetCurrentFunc(WCannonFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = -1;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = 0;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void WCannon::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gWCannonDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void RecordWCannonNearbyPlayer(WCannon *cannon, SlotPlayer *player) {
    if (!player->IsGroupOne()) {
        return;
    }
    s8 power = player->mPower;
    s8 slot = player->mOwnerSlot;
    if (power == 3) {
        return;
    }
    s32 offset = player->mPos.x - cannon->mPos.x;
    if (offset < 0) {
        offset = -offset;
    }
    if (offset <= 0x8000) {
        cannon->mNearbySlot = slot;
        cannon->mHasNearbyPlayer = 1;
    }
}

BOOL WCannon::AdvanceUntilPlayerCarried() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mClaimStep = W_CANNON_CLAIM_STEP_TRY_CLAIM;
    } else if (mCurrentFuncStep != -1) {
        if (mClaimStep == W_CANNON_CLAIM_STEP_TRY_CLAIM) {
            if (mHasNearbyPlayer != 0) {
                SlotPlayer *player = GetObjectBySlot(mNearbySlot);
                if (player->TryClaimForApproach() != 0) {
                    mClaimStep = W_CANNON_CLAIM_STEP_WAIT_FOR_APPROACH;
                    Vector *playerPos = &player->mPos;
                    Vector playerPosAtClaim = *playerPos;
                    Vector approachTarget = playerPosAtClaim;
                    approachTarget.x = mPos.x;
                    approachTarget.y = mPos.y + 0x18000;
                    player->StartApproachTargetPosAndFlag(&approachTarget);
                    gTimeRemainingGateFlags = gTimeRemainingGateFlags | 0x10;
                    gCourseGateFlags = gCourseGateFlags | 0x10;
                }
            }
        } else if (mClaimStep == W_CANNON_CLAIM_STEP_WAIT_FOR_APPROACH) {
            SlotPlayer *nearbyPlayer = GetObjectBySlot(mNearbySlot);
            if ((nearbyPlayer->mActionFlags & PLAYER_FLAG_APPROACH_DONE) != 0) {
                mCarriedSlot = mNearbySlot;
                mIsPlayerCarried = 1;
                mBounds.RemoveFromList();
                mMiddleLine.RemoveFromList();
                mLeftLine.RemoveFromList();
                mRightLine.RemoveFromList();
                SetCurrentFunc(&gWCannonNodeTranslateFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL WCannon::AdvanceNodeTranslateState() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = 0x10;
    } else if (mCurrentFuncStep != -1) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 1) {
            StartSoundId(SE_OBJ_WDOKAN_APP, &mPos);
        }
        if (mTimer == 0) {
            mNodeTranslation.x = mNodeTranslation.x + 0x1000;
            if (mNodeTranslation.x >= 0x30000) {
                mNodeTranslation.x = 0x30000;
                SetCurrentFunc(&gWCannonRotateNodesFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL WCannon::AdvanceRotateNodesState() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mFinalNodeAngleX = gWCannonFinalNodeAngleXTable[1];
        mTimer = 0x10;
        mRotatedAngle = 0;
        mIsTiltEndSoundStarted = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 1) {
            StartSoundId(SE_OBJ_WDOKAN_TILT_START, &mPos);
        }
        if (mTimer == 0) {
            mNodeAngleZ = mNodeAngleZ - 0x100;
            if (mNodeAngleZ <= -0x4000) {
                mNodeAngleZ = -ANGLE_QUARTER_TURN;
                if (mIsTiltEndSoundStarted == 0) {
                    StartSoundId(SE_OBJ_WDOKAN_TILT_END, &mPos);
                    mIsTiltEndSoundStarted = 1;
                }
            }
            mNodeAngleX = mNodeAngleX + 0x200;
            mRotatedAngle = mRotatedAngle + 0x200;
            if (mRotatedAngle >= 0xdc00) {
                mNodeAngleX = mFinalNodeAngleX;
                SetCurrentFunc(&gWCannonNodeAngleToLimitFuncEntry);
            }
            StartSoundIdUnlessRunning(SE_OBJ_WDOKAN_TURN, &mPos);
        }
    }
    return TRUE;
}

BOOL WCannon::AdvanceNodeAngleToLimitState() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = 0x10;
    } else if (mCurrentFuncStep != -1) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 1) {
            StartSoundId(SE_OBJ_WDOKAN_TILT_START, &mPos);
        }
        if (mTimer == 0) {
            s32 currentAngleZ = mNodeAngleZ;
            s32 angleLimit = -0x2000;
            mNodeAngleZ = currentAngleZ + 0x100;
            if (mNodeAngleZ >= angleLimit) {
                mNodeAngleZ = angleLimit;
                StartSoundId(SE_OBJ_WDOKAN_TILT_END, &mPos);
                SetCurrentFunc(&gWCannonLaunchPlayerFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL WCannon::AdvanceLaunchPlayerState() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x1000;
        mVelocity.z = 0;
        mTimer = 0x10;
    } else if (mCurrentFuncStep != -1) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 0) {
            SlotPlayer *player = GetObjectBySlot(mCarriedSlot);
            if (player->TryLaunchFromCarriedState(this, 0x4000, (s16) -mNodeAngleZ, 0x6000, 1, 1, 0x3c) != 0) {
                SetCurrentFunc(&gWCannonAfterLaunchFuncEntry);
                SetFlatItemIndexAndEntryIdFromId(1);
                if (GetSlotCharacter(mCarriedSlot) == 0) {
                    StartSoundId(SE_PLY_WDOKAN_SHOT, &mPos);
                } else {
                    StartSoundId(SE_PLY_WDOKAN_SHOT_L, &mPos);
                }
                Vector nodeDirection = ComputeVectorDifference(mLaunchNodePos, mCarryPos);
                nodeDirection.Normalize();
                s16 directionComponents[3];
                directionComponents[0] = nodeDirection.x;
                directionComponents[1] = nodeDirection.y;
                directionComponents[2] = nodeDirection.z;
                CreateEmitterAtWithThreeHalfwords(0x7b, &mLaunchNodePos, directionComponents);
                CreateEmitterAtWithThreeHalfwords(0x7c, &mLaunchNodePos, directionComponents);
                CreateEmitterAtWithThreeHalfwords(0x7d, &mLaunchNodePos, directionComponents);
            }
            mWCannonNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL WCannon::AdvanceAfterLaunchState() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mIsPlayerCarried = 0;
    } else if (mCurrentFuncStep != -1) {
        mWCannonNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void WCannon::SetRenderObjectUser(WCannon *cannon) {
    mWCannonNsbmdAndNsbca.mRenderObject.mPtrUser = cannon;
}

void WriteNodeTransform(NNSG3dRS *renderState) {
    NNSG3dJntAnmResult *jointResult = renderState->mJntAnmResult;
    s32 currentNode;
    if ((renderState->mFlag & 0x10) != 0) {
        currentNode = renderState->mCurrentNodeDesc;
    } else {
        currentNode = -1;
    }
    WCannon *cannon = (WCannon *) renderState->mRenderObj->mPtrUser;
    if (cannon == NULL) {
        return;
    }
    if (currentNode == 2) {
        jointResult->mFlag = jointResult->mFlag & ~2;
        Vec3 *nodeTranslation = &cannon->mNodeTranslation;
        jointResult->mTrans = *nodeTranslation;
        WriteRotationMatrixX(&gScratchMatrix, cannon->mNodeAngleX);
        CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
    }
    if (currentNode == 4) {
        renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~2;
        WriteRotationMatrixZ(&gScratchMatrix, cannon->mNodeAngleZ);
        CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
    }
}

void WCannon::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mWCannonNsbmdAndNsbca.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}

BOOL WCannon::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdData = FindSlotFileData(FILE_ENEMY_W_CANNON_NSBMD);
    NNSG3dResFileHeader *nsbcaData = FindSlotFileData(FILE_ENEMY_W_CANNON_NSBCA);
    if (mWCannonNsbmdAndNsbca.TryInitModelAndAnm(nsbmdData, nsbcaData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbtpData = FindSlotFileData(FILE_ENEMY_W_CANNON_NSBTP);
    return mWCannonNsbtp.InitAnimationObjectAndCounter(&mWCannonNsbmdAndNsbca.mRenderObject, nsbtpData, 0,
                                                       mWCannonNsbmdAndNsbca.mTextureResource) != 0;
}

void WCannon::SetupLinesAndAddToList() {
    mMiddleLine.SetupFromArgs(this, 0x18000, 0x9000, -0x18000, 0x9000);
    mMiddleLine.AddToList();
    mLeftLine.SetupFromArgs(this, -0x18000, 0x9000, -0x20000, -0x4000);
    mLeftLine.AddToList();
    mRightLine.SetupFromArgs(this, 0x20000, -0x4000, 0x18000, 0x9000);
    mRightLine.AddToList();
}

s32 WCannon::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    SetRenderObjectCallback(WriteNodeTransform);
    SetRenderObjectUser(this);
    s32 originalX = mPos.x;
    s32 originalY = mPos.y;
    mPos.x = originalX + 0x10000;
    mPos.y = originalY + 0x10000;
    mPos.z = 0x180000;
    mNodeTranslation.x = 0xa000;
    mNodeTranslation.y = 0;
    mNodeTranslation.z = 0;
    mAlwaysInView = 1;
    mNodeAngleX = ANGLE_QUARTER_TURN;
    mUnk_6c8 = mPos.y + 0x20000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mNodeAngleZ = 0;
    mIsPlayerCarried = 0;
    mHasNearbyPlayer = 0;
    mTexturePatternIndex = (mCreationParam >> 28) & 0xf;
    if (mTexturePatternIndex >= 9) {
        mTexturePatternIndex = 0;
    }
    if (mTexturePatternIndex >= 5) {
        mTexturePatternIndex = mTexturePatternIndex - 5;
    } else {
        mTexturePatternIndex = 0;
    }
    mWCannonNsbtp.SetFrameIndex(mTexturePatternIndex);
    mCollider.SetupCollider(this, &gWCannonColliderParams, 0);
    mBoundsScale.x = 0x1200;
    mBoundsScale.y = 0x1200;
    mBoundsScale.z = 0x1200;
    mBounds.InitFromRecord(this, &gWCannonBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
    SetupLinesAndAddToList();
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x100;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x20;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0x100;
    mWCannonNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
    SetCurrentFunc(&gWCannonDefaultFuncEntry);
    mCollider.AddToColliderList();
    return TRUE;
}

BOOL WCannon::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mMiddleLine.RefreshPointsFromOwner();
    mLeftLine.RefreshPointsFromOwner();
    mRightLine.RefreshPointsFromOwner();
    if (mIsPlayerCarried != 0) {
        SlotPlayer *carriedPlayer = GetObjectBySlot(mCarriedSlot);
        carriedPlayer->TryEnterCarriedStateAtPoint(this, &mCarryPos, (s16) -mNodeAngleZ, (mNodeAngleX + 0x4400));
        WCannonCreationView creationBits;
        creationBits.mWord = mCreationParam;
        u32 worldPlusOne = creationBits.mFields.mUnk_28;
        s32 worldIndex;
        if (worldPlusOne != 0) {
            worldIndex = worldPlusOne - 1;
        } else {
            worldIndex = gSaveCache.mWorldIndex;
        }
        gWorldMapCreationValue = worldIndex | 0x2000;
    }
    mHasNearbyPlayer = 0;
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 WCannon::DrawObject() {
    Vector position = mPos;
    WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mWCannonNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mWCannonNsbmdAndNsbca.DrawWithScale(&mScale);
    mWCannonNsbmdAndNsbca.TryGetNodePosition(4, &mCarryPos);
    mWCannonNsbmdAndNsbca.TryGetNodePosition(8, &mLaunchNodePos);
    return TRUE;
}

void WCannon::AdvanceVisualsAfterMove() {}

void WCannon::NotifyEndRequested() {}

s32 WCannon::Release() {
    mBounds.RemoveFromList();
    mMiddleLine.RemoveFromList();
    mLeftLine.RemoveFromList();
    mRightLine.RemoveFromList();
    return TRUE;
}
