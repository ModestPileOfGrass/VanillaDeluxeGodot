#include "ov023/sanbo.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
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
#include "ov023/f_snake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "heap_block_free_and_resize.h"
#include "fixed_arctangent.h"
#include "timing.h"
#include "func_step.h"

Process *CreateSecondFSnake() {
    return new FSnake;
}

Process *CreateFSnake() {
    return new FSnake;
}

BOOL LoadFSnakeFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_F_SNAKE_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_F_SNAKE_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_F_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_F_BODY_NSBTP, 0);
    return TRUE;
}

BOOL FSnake::TryCreateModelsOrLocateTexture() {
    if (mFSnakeNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_F_SNAKE_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (((AnimationHolder *) &mFSnakeNsbtp)
            ->InitAnimationObject(&mFSnakeNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_F_SNAKE_NSBTP), 0,
                                  mFSnakeNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    mFSnakeNsbtp.mAnimationObject->mFrame = 0;
    if (mFBodyNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_F_BODY_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (((AnimationHolder *) &mFBodyNsbtp)
            ->InitAnimationObject(&mFBodyNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_F_BODY_NSBTP), 0,
                                  mFBodyNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    mFBodyNsbtp.mAnimationObject->mFrame = 0;
    return TRUE;
}

BOOL FSnake::SetCurrentFunc(FSnakeFn newFunc, s32 funcArgument) {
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

void FSnake::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void FSnake::ResetPointHistory() {
    Vector pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    PlaneVector *entry = mPointHistory;
    PlaneVector *entriesEnd = entry + 64;
    do {
        entry->mX = pos.x;
        entry->mY = pos.y;
        entry++;
    } while (entry < entriesEnd);
}

void FSnake::InitTrail() {
    ResetPointHistory();
    mHistoryIndex = 0;
    PlaneVector *point = mTrailPoints;
    PlaneVector *pointsEnd = point + 4;
    do {
        s32 objectY = mPos.y;
        s32 objectX = mPos.x;
        point->mX = objectX;
        point->mY = objectY;
        point++;
    } while (point < pointsEnd);
    Collider *collider = mTrailColliders;
    Collider *collidersEnd = collider + 4;
    do {
        collider->SetupCollider(this, &gFSnakeTrailColliderParams, 0);
        collider->AddToColliderList();
        collider++;
    } while (collider < collidersEnd);
}

void FSnake::RemoveTrailColliders() {
    Collider *collider = mTrailColliders;
    Collider *collidersEnd = collider + 4;
    do {
        (collider)->RemoveFromColliderList();
        collider++;
    } while (collider < collidersEnd);
}

void FSnake::UpdateTrail() {
    Vector currentPos;
    PlaneVector *history = mPointHistory;
    s32 index = mHistoryIndex;
    PlaneVector *entry;
    mHistoryIndex = index + 1;
    entry = &history[index & 63];
    currentPos = mPos;
    entry->mX = currentPos.x;
    entry->mY = currentPos.y;
    PlaneVector *point = mTrailPoints;
    PlaneVector *pointsEnd = point + 4;
    do {
        index -= 8;
        entry = &mPointHistory[index & 63];
        point->mX = entry->mX;
        point->mY = entry->mY;
        point++;
    } while (point < pointsEnd);
    PlaneVector *trailPoint = mTrailPoints;
    Collider *collider = mTrailColliders;
    Collider *collidersEnd = collider + 4;
    do {
        s32 horizontalOffset = trailPoint->mX;
        s32 verticalOffset = trailPoint->mY;
        s32 objectX = mPos.x;
        s32 objectY = mPos.y;
        horizontalOffset -= objectX;
        verticalOffset -= objectY;
        collider->mParams.mOffsetX = horizontalOffset;
        collider->mParams.mOffsetY = verticalOffset + 0x4000;
        collider++;
        trailPoint++;
    } while (collider < collidersEnd);
}

void FSnake::ResetTrailColliderContacts() {
    Collider *trailCollider = mTrailColliders;
    Collider *trailCollidersEnd = trailCollider + 4;
    do {
        trailCollider->ResetContactsKeepPrevBits();
        trailCollider++;
    } while (trailCollider < trailCollidersEnd);
}

void FSnake::RemoveTrailCollidersWrapper() {
    RemoveTrailColliders();
}

ProcessKindRecord gSecondFSnakeRecord = {{CreateSecondFSnake, 0x6a, 0x7a}, LoadFSnakeFiles};
const TileBoundsRecord gFSnakeZeroBoundsRecord = {0, 0, 0};
const s32 gHopVelocityYByRandomBit[2] = {0x2000, 0x2800};

void FSnake::DrawTrail() {
    PlaneVector *point = mTrailPoints;
    PlaneVector *pointsEnd = point + 4;
    s32 drawZ = mPos.z - 0x20000;
    do {
        Vector drawPos(point->mX, point->mY, drawZ);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        mFBodyNsbmd.mDrawMatrix = gScratchMatrix;
        static Vector trailScale(0x1000, 0x1000, 0x1000);
        mFBodyNsbmd.DrawWithScale(&trailScale);
        drawZ -= 0x1000;
        point++;
    } while (point < pointsEnd);
}

void FSnake::UpdateRotationToNearest() {
    s32 horizontalOffset;
    s32 verticalOffset;
    PlaneVector direction;
    if (FindNearestSlotObject(&horizontalOffset, &verticalOffset) == NULL) {
        direction.mX = 0;
        direction.mY = 0;
    } else {
        direction.mX = horizontalOffset << 12;
        direction.mY = verticalOffset << 12;
    }
    s32 angleIndex = FX_Atan2Idx(direction.mY, direction.mX) >> 4;
    mRotation.mAngleX = -FX_SinCosTable_[angleIndex * 2];
    mRotation.mAngleY = FX_SinCosTable_[angleIndex * 2 + 1];
}

BOOL FSnake::AdvanceHop(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        s16 horizontalVelocity = gHopVelocityXByFacing[mFacing];
        u32 randomValue = AdvanceRandomAndSetCaller() & 0x7fff;
        mVelocity.x = horizontalVelocity;
        mVelocity.y = gHopVelocityYByRandomBit[(randomValue << 1) >> 15];
        mVelocity.z = 0;
        mTargetVelocity.x = horizontalVelocity;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x100;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mVelocity.y < 0) {
            if (mMainTileContact.RefreshTopContactFlags(0) != 0) {
                SetCurrentFunc(&FSnake::AdvanceHoldThenHop, 0);
            }
        }
    }
    return TRUE;
}

BOOL FSnake::AdvanceHoldThenHop(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mHoldTimer = 16;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mHoldTimer = mHoldTimer - 1;
        if (mHoldTimer == 0) {
            SetCurrentFunc(&FSnake::AdvanceHop, 0);
        }
    }
    return TRUE;
}

BOOL FSnake::AdvanceDefeatedFall(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCollider.RemoveFromColliderList();
        RemoveTrailCollidersWrapper();
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x100;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
    }
    return TRUE;
}

const ColliderParams gFSnakeColliderParams = {0, 0x4000, 0x4000, 0x4000, 5,
                                              0, 0x91,   0x400,  0,      ResolveEnemyOrPlayerContact};
ProcessKindRecord gFirstFSnakeRecord = {{CreateFSnake, 0x2e, 0x3c}, LoadFSnakeFiles};

s32 FSnake::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mMainTileContact.SetBoundsFromObject(this, &gFSnakeZeroBoundsRecord, NULL, NULL, NULL);
    mCollider.SetupCollider(this, &gFSnakeColliderParams, 0);
    mCollider.AddToColliderList();
    UpdateRotationToNearest();
    mCurrentFunc = 0;
    SetCurrentFunc(&FSnake::AdvanceHop, 0);
    InitTrail();
    return TRUE;
}

const ColliderParams gFSnakeTrailColliderParams = {0, 0x4000, 0x4000, 0x4000, 5,
                                                   0, 0x11,   0x400,  0,      ResolveEnemyOrPlayerContact};
const s16 gHopVelocityXByFacing[2] = {0x800, -0x800};

BOOL FSnake::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    UpdateRotationToNearest();
    mPatternFrames = mPatternFrames + 1;
    s32 patternFrame = (mPatternFrames & 7) << 12;
    mFSnakeNsbtp.mAnimationObject->mFrame = patternFrame;
    mFBodyNsbtp.mAnimationObject->mFrame = patternFrame;
    UpdateTrail();
    ResetTrailColliderContacts();
    return TRUE;
}

s32 FSnake::DrawObject() {
    RefreshDrawScale();
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mFSnakeNsbmd.mDrawMatrix = gScratchMatrix;
    mFSnakeNsbmd.DrawWithScale(&mDrawScale);
    DrawTrail();
    return TRUE;
}

s32 FSnake::Release() {
    RemoveTrailColliders();
    return TRUE;
}

void FSnake::NudgeUpLight() {}

void FSnake::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                 u8 unreadStoredByte) {
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadStoredByte);
    mBehaviorState = 0;
    SetCurrentFunc(&FSnake::AdvanceDefeatedFall, 0);
}

void FSnake::StartDefeatedFlightWithSound(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration) {
    ReactiveObject::StartDefeatedFlightWithSound(horizontalVelocity, verticalVelocity, verticalAcceleration);
    mBehaviorState = 0;
    SetCurrentFunc(&FSnake::AdvanceDefeatedFall, 0);
}
