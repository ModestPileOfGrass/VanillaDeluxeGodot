#include "ov012/goal_flag.h"
#include "ov012/yajirusi.h"
#include "types.h"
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
#include "ov000/common.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/remembered_game_state.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "ov000/tile_map_view_ov000.h"
#include "itcm/tile_contact_itcm.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/course_scene.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

const ColliderParams gGoalFlagBlockerColliderParams = {
    0x8000, 0x210000, 0x6000, 0x180000, 4, 0, 3, 0, 0, GoalFlag::StopPlayerAtGoalFlag};
ProcessKindRecord gGoalFlagRecord = {{CreateGoalFlag, 0x24, 0x31}, LoadGoalFlagAndSFlagFiles};
const u16 gGoalFlagAwardHandles[8] = {8, 7, 6, 5, 4, 3, 2, 1};
const ColliderParams gGoalFlagColliderParams = {0, 0x48000, 0x3000, 0x48000, 4, 0, 3, 0, 0, 0};
GoalFlagFn gGoalFlagUntilGrabbedFuncEntry = &GoalFlag::AdvanceUntilGrabbed;
const s32 gGoalFlagScores[8] = {0x1f40, 0xfa0, 0x7d0, 0x3e8, 0x320, 0x190, 0xc8, 0x64};
BoundsRecord gGoalFlagBoundsRecord = {
    -0x10000, 0, 0x10000, -0x10000, NopGoalFlagTopContact, 0, (BoundsContactFn) NopGoalFlagSideContact};

static inline BOOL AreIntegersEqual(s32 first, s32 second) {
    return first == second;
}

const ColliderParams gGoalFlagTopColliderParams = {0, 0x93000, 0x3000, 0x3000, 4,
                                                   0, 3,       0,      0,      GoalFlag::FlagTopContactOnGoalFlag};

GoalFlagFn gGoalFlagKnockedAwayFuncEntry = &GoalFlag::AdvanceKnockedAway;

GoalFlagFn gGoalFlagLowerFlagFuncEntry = &GoalFlag::AdvanceLowerFlag;

const s32 gGoalFlagKnockedVelocityXByFacing[2] = {-0x4000, 0x4000};

Process *CreateGoalFlag(void) {
    return new GoalFlag();
}

BOOL LoadGoalFlagAndSFlagFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_GOAL_FLAG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ALL_GOAL_FLAG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_GOAL_FLAGR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_ALL_GOAL_FLAGR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_GOAL_FLAG_NSBCA, 0);
    LoadSFlagFiles();
    return TRUE;
}

void NopGoalFlagTopContact(void) {}

void NopGoalFlagSideContact(void) {}

void GoalFlag::FlagTopContactOnGoalFlag(Collider *ownerCollider, Collider *otherCollider) {
    SlotPlayer *player = (SlotPlayer *) otherCollider->mOwner;
    GoalFlag *goalFlag = (GoalFlag *) ownerCollider->mOwner;
    if (!AreIntegersEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        goalFlag->mIsTopContact = 1;
    }
}

void GoalFlag::StopPlayerAtGoalFlag(Collider *ownerCollider, Collider *otherCollider) {
    SlotPlayer *player = (SlotPlayer *) otherCollider->mOwner;
    if (AreIntegersEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        return;
    }
    if (player->mGroup != 1) {
        return;
    }
    Vector *playerPos = &player->mPos;
    s32 verticalPosition = playerPos->y;
    s32 depth = playerPos->z;
    player->mPos = Vector(gHorizontalLimit, verticalPosition, depth);
    player->mMoveSpeed = 0;
}

BOOL GoalFlag::SetCurrentFunc(GoalFlagFn *newFuncEntry) {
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

void GoalFlag::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gGoalFlagUntilGrabbedFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL GoalFlag::TryStartGrabAndAward() {
    if ((u16) (mCollider.mContactCategoryBits & 1) != 0 && ((gTimeRemaining + 0xfff) >> 12) != 0) {
        mGrabSlot = mCollider.mContactSlot;
        SlotPlayer *player = GetObjectBySlot(mGrabSlot);
        if (player->mActionsBlocked == 0) {
            BOOL isPowerThree = FALSE;
            if (AreIntegersEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                isPowerThree = 1;
                mCollider.RemoveFromColliderList();
            }
            mIsPowerThreeGrab = isPowerThree;
            s32 flagHeight = mFlagPos.y;
            s32 targetHorizontal = mPoleLeftPosX + 0x10000;
            Vector targetPos;
            targetPos.x = targetHorizontal;
            targetPos.y = flagHeight;
            targetPos.z = 0;
            player->SetTargetPosAndFlag(&targetPos);
            if (isPowerThree != 0) {
                AddGaugeValueClamped((s8) mGrabSlot, 200);
                mScale.x = 0x1000;
                mScale.y = 0x1000;
                mScale.z = 0x1000;
                mAwardHandle = 8;
                AddScore(mGrabSlot, 8000);
                StartSoundId(SE_PLY_STAR_ATTACK, &mFlagPos);
                SetCurrentFunc(&gGoalFlagKnockedAwayFuncEntry);
                mBounds.RemoveFromList();
                mBlockerCollider.RemoveFromColliderList();
            } else {
                SetCurrentFunc(&gGoalFlagLowerFlagFuncEntry);
            }
            gCourseEndFlags |= 1 << mGrabSlot;
            if (GetSlotCount() == 2) {
                GetObjectBySlot(mGrabSlot ^ 1)->TryEnterInertAction(1);
            }
            gSharedSlotIndex = mGrabSlot;
            mIsExecuteHoldSkipped = 1;
            player->mStompChainCount = 0;
            if (isPowerThree == 0) {
                u16 heightFromTop = (mPoleTopPosY - player->mPos.y) >> 12;
                u16 bandIndex = 0;
                if ((s16) heightFromTop < 0) {
                    heightFromTop = 0;
                }
                for (; heightFromTop - 18 >= 0; bandIndex++) {
                    heightFromTop -= 18;
                }
                if (bandIndex >= 7) {
                    bandIndex = 7;
                }
                mAwardHandle = gGoalFlagAwardHandles[bandIndex];
                if (bandIndex == 0 && mWasTopContact != 0) {
                    mAwardHandle = 9;
                }
                if (mAwardHandle == 9) {
                    StartSoundId(SE_SYS_ONE_UP, &mFlagPos);
                    AddLifeToSlot(mGrabSlot);
                } else {
                    AddScore(mGrabSlot, gGoalFlagScores[bandIndex]);
                }
            }
            SetRevealPathRowFromFlagWord(mCreationParam);
            return TRUE;
        }
    }
    return FALSE;
}

void GoalFlag::WritePoleTiles() {
    u16 leftColumn = 0xfff0 & (mPoleLeftPosX >> 12);
    u16 row = -(mPoleTopPosY >> 12) & 0xfff0;
    s32 rightColumn = leftColumn + 16;
    s32 i;
    for (i = 0; i < 9; i++) {
        gTileMapView->WriteTileValueFromTable(leftColumn, row, 0, 0);
        gTileMapView->WriteTileValueFromTable(rightColumn, row, 0, 0);
        row += 16;
    }
    gTileMapView->WriteTileValueFromTable(leftColumn, row, 0x86, 0);
    gTileMapView->WriteTileValueFromTable(rightColumn, row, 0x87, 0);
    s32 topVertical = 0x8000 - (row << 12);
    s32 topHorizontal = rightColumn << 12;
    AddBreakTransientAndScore(topHorizontal, topVertical, 2, 1, 0, -1, 2);
    AddBreakTransientAndScore(topHorizontal, topVertical, 0, 1, 0, -1, 2);
}

BOOL GoalFlag::AdvanceUntilGrabbed() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        TryStartGrabAndAward();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

GoalFlagFn gGoalFlagAtBottomFuncEntry = &GoalFlag::AdvanceAtBottom;

BOOL GoalFlag::AdvanceKnockedAway() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        WritePoleTiles();
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mPos.y += 0x48000;
        mVelocity.x = gGoalFlagKnockedVelocityXByFacing[mFacing];
        mVelocity.y = -0x2000;
        mAlwaysInView = 1;
        mDefeated = 1;
        gPosXClampLimit = mPos.x + 0x48000;
    } else if (step != FUNC_STEP_EXIT) {
        this->AdvancePositionByAngle();
        if (mFacing != FACING_RIGHT) {
            mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
        }
    }
    return TRUE;
}

BOOL GoalFlag::AdvanceLowerFlag() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mAlwaysInView = 1;
    } else if (step != FUNC_STEP_EXIT) {
        SlotPlayer *player = GetObjectBySlot(mGrabSlot);
        if ((player->mMotionFlags & PLAYER_FLAG_GOAL_POLE_TREE_POSE_STARTED) != 0) {
            mFlagPos.y -= 0x1800;
            mScoreIconPosY += 0x1800;
            StartSoundIdUnlessRunning(SE_SYS_GOAL_FLAG, &mFlagPos);
            if (mFlagPos.y <= mFlagBottomPosY) {
                mFlagPos.y = mFlagBottomPosY;
                SetCurrentFunc(&gGoalFlagAtBottomFuncEntry);
                player->mMotionFlags |= PLAYER_FLAG_GOAL_FLAG_AT_BOTTOM;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL GoalFlag::AdvanceAtBottom() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL GoalFlag::TryCreateModelsOrLocateTexture() {
    if (mModelKind == 0) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_OBJ_GOAL_FLAG_NSBMD);
        NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_OBJ_GOAL_FLAG_NSBCA);
        if (mModel.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
            return FALSE;
        }
        if (mAllGoalFlagNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_ALL_GOAL_FLAG_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else {
        NNSG3dResFileHeader *modelFileOther = FindSlotFileData(FILE_ENEMY_OBJ_GOAL_FLAGR_NSBMD);
        NNSG3dResFileHeader *animationFileOther = FindSlotFileData(FILE_ENEMY_OBJ_GOAL_FLAG_NSBCA);
        if (mModel.TryInitModelAndAnm(modelFileOther, animationFileOther, 0, 0, 0) == 0) {
            return FALSE;
        }
        if (mAllGoalFlagNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_ALL_GOAL_FLAGR_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 GoalFlag::TryInitOnCreate() {
    mModelKind = (mCreationParam >> 28) & 0xf;
    if (IsAnySlotObjectInSameRect() == 0) {
        return 0;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    mFlagPos.x = mPos.x - 0x2000;
    mFlagPos.y = mPos.y + 0x6a000;
    mFlagPos.z = 0;
    mPoleLeftPosX = mPos.x - 0x10000;
    mPoleTopPosY = mPos.y + 0x80000;
    mFlagBottomPosY = mPos.y;
    mScoreIconPosY = mPos.y;
    mPos.y = mPos.y - 0x10000;
    mAwardHandle = 0;
    mIsPowerThreeGrab = 0;
    mWasTopContact = 0;
    mIsTopContact = 0;
    mCollider.SetupCollider(this, &gGoalFlagColliderParams, 0);
    mCollider.AddToColliderList();
    mTopCollider.SetupCollider(this, &gGoalFlagTopColliderParams, 0);
    mTopCollider.AddToColliderList();
    mBlockerCollider.SetupCollider(this, &gGoalFlagBlockerColliderParams, 0);
    mBlockerCollider.AddToColliderList();
    mBoundsScale.x = 0x1000;
    mBoundsScale.y = 0x1000;
    mBoundsScale.z = 0x1000;
    mBounds.InitFromRecord(this, &gGoalFlagBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
    mScale.x = 0xb30;
    mScale.y = 0xb30;
    mScale.z = 0xb30;

    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    gHorizontalLimit = mPos.x + 0x2000;
    SetCurrentFunc(&gGoalFlagUntilGrabbedFuncEntry);
    mModel.StartAnimation(0, 0, 0x800, 0);
    mPendingReactions = 0;
    return 1;
}

s32 GoalFlag::AdvanceOnExecute() {
    SlotPlayer *currentPlayer = GetObjectBySlot(gCurrentSlot);
    mBounds.RemoveFromList();
    mBlockerCollider.RemoveFromColliderList();
    mTopCollider.RemoveFromColliderList();
    if (!AreIntegersEqual(currentPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        mBounds.AddToList();
        mBlockerCollider.AddToColliderList();
        mTopCollider.AddToColliderList();
    } else if (!AreIntegersEqual((s32) mCurrentFuncEntry, (s32) &gGoalFlagKnockedAwayFuncEntry)) {
        Vector *playerPos = &currentPlayer->mPos;
        s32 y = playerPos->y;
        s32 z = playerPos->z;
        if (playerPos->x >= mPos.x + 0x18000) {
            Vector zero(0, 0, 0);
            currentPlayer->mMoveSpeed = zero.x;
            currentPlayer->mPos.x = mPos.x + 0x18000;
            currentPlayer->mPos.y = y;
            currentPlayer->mPos.z = z;
        }
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    mWasTopContact = mIsTopContact;
    mIsTopContact = 0;
    return 1;
}

s32 GoalFlag::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation(mRotation);
    if (mIsPowerThreeGrab != 0) {
        drawRotation.mAngleY = 0;
        RefreshDrawScale();
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
        mAllGoalFlagNsbmd.mDrawMatrix = gScratchMatrix;
        mAllGoalFlagNsbmd.DrawWithScale(&mDrawScale);
        Vector grabbedScoreIconPos;
        grabbedScoreIconPos.x = mPoleLeftPosX + 0xc000;
        grabbedScoreIconPos.y = mScoreIconPosY;
        AddMainOamEntriesScrolled(gHandleOrKindEntries[mAwardHandle - 1], grabbedScoreIconPos.x, grabbedScoreIconPos.y,
                                  12, 0, 1, NULL, 0, NULL, 0);
    } else {
        drawPos.x = mFlagPos.x;
        drawPos.y = mFlagPos.y;
        drawPos.z = mFlagPos.z;
        RefreshDrawScale();
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
        mModel.mDrawMatrix = gScratchMatrix;
        mModel.DrawWithScale(&mDrawScale);
        if (mAwardHandle != 0) {
            Vector scoreIconPos(mPos);
            scoreIconPos.x = scoreIconPos.x - 0x10000;
            scoreIconPos.y = mScoreIconPosY;
            AddMainOamEntriesScrolled(gHandleOrKindEntries[mAwardHandle - 1], scoreIconPos.x, scoreIconPos.y, 12, 0, 1,
                                      NULL, 0, NULL, 0);
        }
    }
    return 1;
}

void GoalFlag::NotifyEndRequested() {}

s32 GoalFlag::Release() {
    mBounds.RemoveFromList();
    mBlockerCollider.RemoveFromColliderList();
    mTopCollider.RemoveFromColliderList();
    return 1;
}
