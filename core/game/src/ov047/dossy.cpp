#include "ov047/dossy.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/common.h"
#include "ov010/path_progress_tracker.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/file_slot.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sound_requests.h"
#include "main/line_attachment.h"
#include "main/emitter_managers.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "timing.h"
#include "main/sound_ids.h"

// Values of mState, indexed into gDossyStateAdvanceFuncs.
#define DOSSY_STATE_UNTIL_FLAG_MASK_SET 0
#define DOSSY_STATE_ROTATE_THEN_ADD_LINES 1
#define DOSSY_STATE_UNTIL_RIDER_ON 2
#define DOSSY_STATE_FOLLOW_PATH 3

s32 gDossyEmitterKindBySize[4] = {0x1b, 0x1a, 0x1a, 0x1a};
s32 gDossyScaleBySize[4] = {0xa00, 0x1000, 0x1200, 0x1800};

s16 gDossyAngleYByFacing[2] = {0x4000, -0x4000};

AngleLineRecord gDossyAngleLineByFacing[2] = {{0, 0, 0x24800, 0x2c000, -0x10000, 0, 0},
                                              {0, 0, 0x24800, 0x10000, -0x2c000, 0, 0}};

DossyFn gDossyStateAdvanceFuncs[4] = {&Dossy::AdvanceUntilFlagMaskSet, &Dossy::AdvanceRotateThenAddLines,
                                      &Dossy::AdvanceUntilRiderOn, &Dossy::AdvanceFollowPath};

ProcessKindRecord gDossyRecord = {{CreateDossy, 0x4f, 0x5e}, LoadDossyFiles};

Process *CreateDossy(void) {
    return new Dossy();
}

s32 Dossy::TryInitOnCreate() {
    DossyCreationView spawnParams;
    spawnParams.mWord = mCreationParam;
    s32 i;
    for (i = 0; i < 4; i++) {
        mAllLines[i] = NULL;
    }
    if (spawnParams.mFields.mStartIndex != DOSSY_START_INDEX_UNRESTRICTED) {
        if (gIsRememberedGameStateSet != 0) {
            if (spawnParams.mFields.mStartIndex == 0) {
                return FALSE;
            }
        } else {
            if (spawnParams.mFields.mStartIndex != 0) {
                return FALSE;
            }
        }
    }
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    mDossyNsbmdAndNsbca.StartAnimationBlend(0, 10, 0, 0x800, 0);
    mFacing = spawnParams.mFields.mFacingBits;
    mSizeIndex = spawnParams.mFields.mSizeIndexBits & DOSSY_SIZE_INDEX_MASK;
    s32 scale = gDossyScaleBySize[mSizeIndex];
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
    Vector *nodePos = &mAngleLineNodePos;
    mAngleLineNodePos.x = mPos.x;
    mAngleLineNodePos.y = mPos.y;
    mAngleLineNodePos.z = mPos.z;
    mPathPos.x = nodePos->x;
    mPathPos.y = nodePos->y;
    mPathPos.z = nodePos->z;
    mBobOffset.x = 0;
    mBobOffset.y = 0;
    mBobOffset.z = 0;
    mBobAngle = 0;
    mSwayAngle = 0;
    mAnimationState = 0;
    mUnk_729 = 0;
    mAnimationRequestBits = 0;
    mUnk_72b = 0;
    mSpeedScale = 0x1000;
    mSpeedScaleTimer = 0;
    mEmitterHandle = 0;
    mPathFollower.TryStartOnPath(spawnParams.mFields.mPathId, &mPathPos, &mVelocity, &mMoveSpeed,
                                 spawnParams.mFields.mStartIndex, 0);
    mPos.x = mPathPos.x;
    mPos.y = mPathPos.y;
    mPos.z = mPathPos.z;
    mEmitterMinY = mPos.y - 0x8000;
    mAngleLines[0].SetupFromRecord(this, &gDossyAngleLineByFacing[mFacing], &mScale);
    mAngleLines[1].SetupFromArgs(this, 0, 0, 0, 0, 0, 0, 0, NULL);
    for (i = 0; i < 2; i++) {
        mTwoPointLines[i].SetupFromArgs(this, 0, 0, 0, 0);
    }
    mTwoPointLines[0].mLineKind = 3;
    mTwoPointLines[0].mLineFlags = 8;
    mTwoPointLines[1].mCarryByMovement = 1;
    UpdateAngleLineFromNode();
    UpdatePointLinesFromAngleLines();
    mAllLines[0] = &mAngleLines[0];
    mAllLines[1] = &mAngleLines[1];
    mAllLines[2] = &mTwoPointLines[0];
    mAllLines[3] = &mTwoPointLines[1];
    mAllLines[0]->mLineFlags |= POINT_LINE_FLAG_NO_START_EXTENSION | POINT_LINE_FLAG_NO_END_EXTENSION;
    mAllLines[1]->mLineFlags |= POINT_LINE_FLAG_NO_START_EXTENSION;
    mAllLines[2]->mLineFlags |= POINT_LINE_FLAG_NO_START_EXTENSION | POINT_LINE_FLAG_NO_END_EXTENSION;
    mAllLines[3]->mLineFlags |= POINT_LINE_FLAG_NO_END_EXTENSION;
    for (i = 0; i < 4; i++) {
        mAllLines[i]->mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    }
    if (gCreationFlagMask == 0 || (gFlags & gCreationFlagMask) != 0) {
        mRotation.mAngleY = gDossyAngleYByFacing[mFacing];
        mState = DOSSY_STATE_UNTIL_RIDER_ON;
        for (i = 0; i < 4; i++) {
            mAllLines[i]->AddToList();
        }
    } else {
        mRotation.mAngleY = 0;
        mState = DOSSY_STATE_UNTIL_FLAG_MASK_SET;
    }
    return TRUE;
}

BOOL Dossy::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_DOSSY_NSBMD);
    return mDossyNsbmdAndNsbca.TryInitModelAndAnmEntries(modelFileData, FindSlotFileData(FILE_ENEMY_DOSSY_NSBCA), 0, 0,
                                                         0) != 0;
}

s32 Dossy::Release() {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (mAllLines[i] != NULL) {
            mAllLines[i]->RemoveFromList();
        }
    }
    return TRUE;
}

void Dossy::NotifyEndRequested() {}

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

s32 Dossy::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    drawPos.y = drawPos.y + 0x8000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    mDossyNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mDossyNsbmdAndNsbca.DrawWithScale(&mScale);
    mDossyNsbmdAndNsbca.TryGetNodePosition(4, &mAngleLineNodePos);
    mDossyNsbmdAndNsbca.TryGetNodePosition(3, &mUnk_6c8);
    mDossyNsbmdAndNsbca.TryGetNodePosition(8, &mUnk_6d8);
    return TRUE;
}

BOOL Dossy::AdvanceNormalState() {
    mBobOffset.y = MUL_FIXED12_ROUNDED(FX_SinIdx(mBobAngle), 0x2000);
    mBobAngle = mBobAngle + 0x200;
    if ((mSwayAngle & 0x7fff) != 0 ||
        (mState == DOSSY_STATE_FOLLOW_PATH && (u16) (mPathFollower.mFlags & PATH_FOLLOWER_FLAG_DELAYING) == 0)) {
        mRotation.mAngleY = gDossyAngleYByFacing[mFacing] + MUL_FIXED12_ROUNDED(FX_SinIdx(mSwayAngle), 0x800);
        mSwayAngle = mSwayAngle + 0x200;
    }
    (this->*gDossyStateAdvanceFuncs[mState])();
    {
        Vector newPos = ComputeVectorSum(mPathPos, mBobOffset);
        mPos.x = newPos.x;
        mPos.y = newPos.y;
        mPos.z = newPos.z;
    }
    UpdateAngleLineFromNode();
    s32 i;
    for (i = 0; i < 2; i++) {
        mAngleLines[i].RefreshPointsFromOwner();
    }
    UpdatePointLinesFromAngleLines();
    s32 j;
    for (j = 0; j < 2; j++) {
        mTwoPointLines[j].RefreshPointsFromOwner();
    }
    RequestEndIfOutOfBounds(2);
    return TRUE;
}

void Dossy::AdvanceUntilFlagMaskSet() {
    if ((gFlags & mFlagMask) != 0) {
        mState = DOSSY_STATE_ROTATE_THEN_ADD_LINES;
    }
}

void Dossy::AdvanceRotateThenAddLines() {
    if (ApproachTargetAngleByDivisor(&mRotation.mAngleY, gDossyAngleYByFacing[mFacing], 8, 0x100, 0x10) != 0) {
        return;
    }
    s32 i;
    for (i = 0; i < 2; i++) {
        SlotPlayer *slotPlayer = GetObjectBySlot(i);
        if (slotPlayer != NULL) {
            slotPlayer->EnterDefaultAction();
        }
    }
    mState = DOSSY_STATE_FOLLOW_PATH;
    for (i = 0; i < 4; i++) {
        mAllLines[i]->AddToList();
    }
}

void Dossy::AdvanceUntilRiderOn() {
    s32 i;
    for (i = 0; i < 4; i++) {
        LineAttachment *rider = mAllLines[i]->mFirstRider;
        while (rider != NULL) {
            if (IsSlotPlayerGroupObject(rider->mOwner)) {
                mState = DOSSY_STATE_FOLLOW_PATH;
            }
            rider = rider->mNextObject;
        }
    }
}

void Dossy::AdvanceFollowPath() {
    mPathFollower.AdvanceAlongPath(&mSpeedScale);
    if ((u16) (mPathFollower.mFlags & PATH_FOLLOWER_FLAG_DELAYING) == 0) {
        StartSoundIdUnlessRunning(SE_OBJ_DOSSY_SWIM, &mPos);
        Vector emitterPos(mPos);
        if (mEmitterMinY < mPathPos.y) {
            emitterPos.y = gSurfaceHeights[gCurrentSlot] + 0x8000;
            mEmitterHandle = KeepOrAddEmitterEntry(mEmitterHandle, gDossyEmitterKindBySize[mSizeIndex], emitterPos,
                                                   NULL, NULL, NULL, NULL);
        }
    }
    if (mSpeedScaleTimer != 0) {
        mSpeedScaleTimer = mSpeedScaleTimer - 1;
        if (mSpeedScaleTimer == 0) {
            mSpeedScale = 0x1000;
            mAnimationRequestBits |= 4;
        }
    } else {
        s32 i;
        for (i = 0; i < 4; i++) {
            if ((u8) (mAllLines[i]->mGroundPoundDiveFlags & 1) != 0) {
                mUnk_710 = 0x8000;
                mUnk_722 = 0x8000;
                mAnimationRequestBits |= 8;
                mSpeedScale = 0x2000;
                mSpeedScaleTimer = 5 * FRAMES_PER_SECOND;
                break;
            }
        }
    }
    if ((u16) (mPathFollower.mPointBits & 0x100) != 0) {
        mAnimationRequestBits |= 2;
        mUnk_72b = 1;
    } else if ((u16) (mPathFollower.mPointBits & 0x200) != 0) {
        mAnimationRequestBits |= 1;
        mUnk_72b = 0;
    }
    if ((mAnimationRequestBits & 10) != 0) {
        if (mUnk_729 != 1) {
            if (mAnimationState == 3) {
                mDossyNsbmdAndNsbca.StartAnimationBlend(
                    1, 10, 0x40000000, -0x800, ((mDossyNsbmdAndNsbca.mFrameIndexCounter.mFramePosition) >> 12));
            } else {
                mDossyNsbmdAndNsbca.StartAnimationBlend(2, 10, 0x40000000, 0x800, 0);
            }
            mAnimationState = 1;
            mUnk_729 = 1;
        }
        mAnimationRequestBits &= ~10;
    }
    if ((mAnimationRequestBits & 5) != 0) {
        if (mUnk_729 != 0) {
            s32 needsBlend = 0;
            if ((mAnimationRequestBits & 1) != 0) {
                if (mSpeedScaleTimer == 0) {
                    needsBlend = 1;
                }
            }
            if ((mAnimationRequestBits & 4) != 0) {
                if (mUnk_72b == 0) {
                    needsBlend = 1;
                }
            }
            if (needsBlend != 0) {
                if (mAnimationState == 1) {
                    mDossyNsbmdAndNsbca.StartAnimationBlend(
                        2, 10, 0x40000000, -0x800, ((mDossyNsbmdAndNsbca.mFrameIndexCounter.mFramePosition) >> 12));
                } else {
                    mDossyNsbmdAndNsbca.StartAnimationBlend(1, 10, 0x40000000, 0x800, 0);
                }
                mAnimationState = 3;
                mUnk_729 = 0;
            }
        }
        mAnimationRequestBits &= ~5;
    }
    mDossyNsbmdAndNsbca.AdvanceAnimationBlend();
    if (mDossyNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    if (mAnimationState == 1) {
        mAnimationState = 2;
        mDossyNsbmdAndNsbca.StartAnimationBlend(3, 10, 0, 0x800, 0);
    } else if (mAnimationState == 3) {
        mAnimationState = 0;
        mDossyNsbmdAndNsbca.StartAnimationBlend(0, 10, 0, 0x800, 0);
    }
}

BOOL LoadDossyFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DOSSY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DOSSY_NSBCA, 0);
    return TRUE;
}

void Dossy::UpdateAngleLineFromNode() {
    Vector nodeOffset;
    nodeOffset = ComputeVectorDifference(mAngleLineNodePos, mPos);
    s32 sideOffset = nodeOffset.y + MUL_FIXED12_ROUNDED(mScale.x, 0x8f3b);
    s32 endDistance;
    s32 startDistance;
    if (mFacing != FACING_RIGHT) {
        endDistance = nodeOffset.x + MUL_FIXED12_ROUNDED(mScale.x, 0x6000);
        startDistance = nodeOffset.x - MUL_FIXED12_ROUNDED(mScale.x, 0x22000);
    } else {
        endDistance = nodeOffset.x + MUL_FIXED12_ROUNDED(mScale.x, 0x22000);
        startDistance = nodeOffset.x - MUL_FIXED12_ROUNDED(mScale.x, 0x6000);
    }
    mAngleLines[1].mSideOffset = sideOffset;
    mAngleLines[1].SetEndDistanceAndLength(endDistance);
    mAngleLines[1].SetStartDistanceAndLength(startDistance);
}

void Dossy::UpdatePointLinesFromAngleLines() {
    PlaneVector firstPoint;
    PlaneVector secondPoint;
    PlaneVector delta;
    if (mFacing != FACING_RIGHT) {
        firstPoint.mX = mAngleLines[1].mEndPoint.mX - mPos.x - 0x1000;
        firstPoint.mY = mAngleLines[1].mEndPoint.mY - mPos.y;
        secondPoint.mX = mAngleLines[0].mStartPoint.mX - mPos.x;
        secondPoint.mY = mAngleLines[0].mStartPoint.mY - mPos.y;
        delta.mX = secondPoint.mX - firstPoint.mX;
        delta.mY = secondPoint.mY - firstPoint.mY;
        delta.mX = MUL_FIXED12_ROUNDED(delta.mX, 0x1200);
        delta.mY = MUL_FIXED12_ROUNDED(delta.mY, 0x1200);
        secondPoint.mX = firstPoint.mX + delta.mX;
        secondPoint.mY = firstPoint.mY + delta.mY;
    } else {
        firstPoint.mX = mAngleLines[0].mEndPoint.mX - mPos.x;
        firstPoint.mY = mAngleLines[0].mEndPoint.mY - mPos.y;
        secondPoint.mX = mAngleLines[1].mStartPoint.mX - mPos.x + 0x1000;
        secondPoint.mY = mAngleLines[1].mStartPoint.mY - mPos.y;
        delta.mX = firstPoint.mX - secondPoint.mX;
        delta.mY = firstPoint.mY - secondPoint.mY;
        delta.mX = MUL_FIXED12_ROUNDED(delta.mX, 0x1200);
        delta.mY = MUL_FIXED12_ROUNDED(delta.mY, 0x1200);
        firstPoint.mX = secondPoint.mX + delta.mX;
        firstPoint.mY = secondPoint.mY + delta.mY;
    }
    mTwoPointLines[0].SortPointsLeftToRight(firstPoint, secondPoint);
    if (mFacing != FACING_RIGHT) {
        firstPoint.mX = mAngleLines[0].mEndPoint.mX - mPos.x;
        firstPoint.mY = mAngleLines[0].mEndPoint.mY - mPos.y;
        secondPoint = ComputeRotatedPair(MUL_FIXED12_ROUNDED(mScale.x, 0x40000), 0, -0x1800);
        secondPoint.mX = secondPoint.mX + firstPoint.mX;
        secondPoint.mY = secondPoint.mY + firstPoint.mY;
    } else {
        secondPoint.mX = mAngleLines[0].mStartPoint.mX - mPos.x;
        secondPoint.mY = mAngleLines[0].mStartPoint.mY - mPos.y;
        firstPoint = ComputeRotatedPair(MUL_FIXED12_ROUNDED(mScale.x, -0x40000), 0, 0x1800);
        firstPoint.mX = firstPoint.mX + secondPoint.mX;
        firstPoint.mY = firstPoint.mY + secondPoint.mY;
    }
    mTwoPointLines[1].SortPointsLeftToRight(firstPoint, secondPoint);
}

void SpeedScaledPathFollower::UpdateSpeedAndVelocity(s32 *argument) {
    s32 speedScale = 0x1000;
    if (argument != NULL) {
        speedScale = *argument;
    }
    if (mPoints == NULL) {
        return;
    }
    PathPoint *point = &mPoints[mReachedIndex];
    s32 newSpeed = point->mTargetSpeed;
    s32 speedPerCall = point->mSpeedPerCall;
    if (speedScale == 0x1000) {
        if (speedPerCall == 0) {
            *mSpeed = newSpeed;
        } else if (*mSpeed < newSpeed) {
            s32 steppedSpeed = *mSpeed + speedPerCall;
            if (steppedSpeed <= newSpeed) {
                newSpeed = steppedSpeed;
            }
            *mSpeed = newSpeed;
        } else {
            s32 steppedSpeed = *mSpeed - speedPerCall;
            if (steppedSpeed >= newSpeed) {
                newSpeed = steppedSpeed;
            }
            *mSpeed = newSpeed;
        }
    } else {
        s32 scaledSpeed = MUL_FIXED12_ROUNDED(newSpeed, speedScale);
        if (*mSpeed < scaledSpeed) {
            s32 steppedSpeed = *mSpeed + 0x100;
            if (steppedSpeed <= scaledSpeed) {
                scaledSpeed = steppedSpeed;
            }
            *mSpeed = scaledSpeed;
        } else {
            s32 steppedSpeed = *mSpeed - 0x100;
            if (steppedSpeed >= scaledSpeed) {
                scaledSpeed = steppedSpeed;
            }
            *mSpeed = scaledSpeed;
        }
    }
    mVelocity->x = MUL_FIXED12_ROUNDED(*mSpeed, FX_CosIdx(mTargetAngle));
    mVelocity->y = MUL_FIXED12_ROUNDED(*mSpeed, FX_SinIdx(mTargetAngle));
    mVelocity->z = 0;
}
