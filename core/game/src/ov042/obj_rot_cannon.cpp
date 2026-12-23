#include "ov042/obj_rot_cannon.h"
#include "ov042/killer.h"
#include "types.h"
#include "ov042/killer_cannon.h"
#include "ov011/slot_player_state.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "itcm/tile_contact_itcm.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/sound_requests.h"
#include "ov000/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "ov042/bombhei.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "heap_block_free_and_resize.h"
#include "ov000/world_object.h"
#include "ov000/course_scene.h"
#include "main/sound_ids.h"

const s32 gFallPitchPerCall[8] = {-0x680, 0x600, -0x580, 0x780, 0x700, -0x800, 0x500, -0x880};
const s32 gFallStartVelocityY[8] = {0x2000, 0x2400, 0x2800, 0x2c00, 0x3000, 0x3400, 0x3800, 0x3c00};

Process *CreateObjRotCannon() {
    return new ObjRotCannon();
}

BOOL ObjRotCannon::LoadObjRotCannonFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_ROT_CANNON_A_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_ROT_CANNON_B_NSBMD, 0);
    LoadKillerNsbmd();
    return TRUE;
}

BOOL ObjRotCannon::TryCreateModelsOrLocateTexture() {
    if (mModels[0].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_OBJ_ROT_CANNON_A_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mModels[1].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_OBJ_ROT_CANNON_B_NSBMD), 0, 0) != 0;
}

BOOL ObjRotCannon::SetCurrentFunc(ObjRotCannonFn newFunc, s32 segmentIndex) {
    ObjRotCannonFn *currentSlot = &mCurrentFuncs[segmentIndex];
    if (*currentSlot != newFunc) {
        if (mCurrentFuncs[segmentIndex] != 0) {
            mCurrentFuncSteps[segmentIndex] = -1;
            (this->*(*currentSlot))(segmentIndex);
        }
        mCurrentFuncs[segmentIndex] = newFunc;
        mCurrentFuncSteps[segmentIndex] = 0;
        (this->*(*currentSlot))(segmentIndex);
    }
    return TRUE;
}

void ObjRotCannon::AdvanceCurrentFunc(s32 segmentIndex) {
    (this->*mCurrentFuncs[segmentIndex])(segmentIndex);
}

BOOL ObjRotCannon::AdvanceCreateShotThenRotate(s32 segmentIndex) {
    s8 *stepPtr = &mCurrentFuncSteps[segmentIndex];
    if (*stepPtr == 0) {
        u8 facingBit = (mFacing & (1 << segmentIndex)) >> segmentIndex;
        mYawAngles[segmentIndex] = gObjRotCannonYawByFacing[facingBit];
        u8 followerBit = (mFollowerMask & (1 << segmentIndex)) >> segmentIndex;
        if (followerBit == 0) {
            if ((mCreationParam & 0x10000000) == 0) {
                mShotTimers[segmentIndex] = 0x20;
            } else {
                mShotTimers[segmentIndex] = ((((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15) << 5) + 16;
            }
        }
        mRotateTimers[segmentIndex] = 0x40;
        *stepPtr = *stepPtr + 1;
    } else if (*stepPtr != -1) {
        u8 followerMaskCopy = mFollowerMask;
        s32 segmentBit = 1 << segmentIndex;
        u8 segmentFollowerBit = (followerMaskCopy & (1 << segmentIndex)) >> segmentIndex;
        if (segmentFollowerBit != 0) {
            s32 neighbourIndex;
            for (neighbourIndex = segmentIndex + 1; neighbourIndex < mSegmentCount; neighbourIndex++) {
                u8 neighbourBit = (followerMaskCopy & (1 << neighbourIndex)) >> neighbourIndex;
                if (neighbourBit == 0) {
                    ObjRotCannonFn rotateFunc = &ObjRotCannon::AdvanceFlipFacingAndRotate;
                    BOOL isRotating = mCurrentFuncs[neighbourIndex] == rotateFunc;
                    if (isRotating) {
                        SetCurrentFunc(&ObjRotCannon::AdvanceFlipFacingAndRotate, segmentIndex);
                    }
                    return TRUE;
                }
            }
            for (neighbourIndex = segmentIndex - 1; neighbourIndex >= 0; neighbourIndex--) {
                u8 neighbourBitBelow = (followerMaskCopy & (1 << neighbourIndex)) >> neighbourIndex;
                if (neighbourBitBelow == 0) {
                    ObjRotCannonFn rotateFuncBelow = &ObjRotCannon::AdvanceFlipFacingAndRotate;
                    BOOL isRotatingBelow = mCurrentFuncs[neighbourIndex] == rotateFuncBelow;
                    if (isRotatingBelow) {
                        SetCurrentFunc(&ObjRotCannon::AdvanceFlipFacingAndRotate, segmentIndex);
                    }
                    return TRUE;
                }
            }
        } else if (mShotTimers[segmentIndex] != 0) {
            mShotTimers[segmentIndex]--;
            if (mShotTimers[segmentIndex] == 0) {
                Vector shotPosition;
                shotPosition.x = mPos.x;
                s32 verticalOffset = (segmentIndex << 16) + 0x8000;
                shotPosition.y = mPos.y + verticalOffset;
                shotPosition.z = 0;
                if (shotPosition.y < -(gViewTop[0] - 0x8000) &&
                    -(gViewTop[0] + gViewHeight[0] + 0x8000) < shotPosition.y) {
                    u8 shotFacingBit = (mFacing & segmentBit) >> segmentIndex;
                    TryCreateSmallShotBelowCount(&shotPosition, (shotFacingBit << 4) | 1, 10);
                }
            }
        } else if (mRotateTimers[segmentIndex] != 0) {
            mRotateTimers[segmentIndex]--;
            if (mRotateTimers[segmentIndex] == 0) {
                SetCurrentFunc(&ObjRotCannon::AdvanceFlipFacingAndRotate, segmentIndex);
                return TRUE;
            }
        }
    }
    return TRUE;
}

ProcessKindRecord gObjRotCannonRecord = {{CreateObjRotCannon, 0x106, 0x23}, ObjRotCannon::LoadObjRotCannonFiles};

BOOL ObjRotCannon::AdvanceFlipFacingAndRotate(s32 segmentIndex) {
    s8 *stepPtr = &mCurrentFuncSteps[segmentIndex];
    if (*stepPtr == 0) {
        u8 facingBit = (mFacing & (1 << segmentIndex)) >> segmentIndex;
        mFacing = (mFacing & ~(1 << segmentIndex)) | ((u8) (facingBit ^ 1) << segmentIndex);
        *stepPtr = *stepPtr + 1;
    } else if (*stepPtr != -1) {
        u8 facingBitNow = (mFacing & (1 << segmentIndex)) >> segmentIndex;
        s32 segmentBit = 1 << segmentIndex;
        if (mYawAngles[segmentIndex] == gObjRotCannonYawByFacing[facingBitNow]) {
            if (mHasPlayerContact == 0) {
                SetCurrentFunc(&ObjRotCannon::AdvanceCreateShotThenRotate, segmentIndex);
            }
            return TRUE;
        }
        u8 directionBit = (mRotationDirectionMask & segmentBit) >> segmentIndex;
        mYawAngles[segmentIndex] += gRotateYawPerCallByFacing[directionBit];
    }
    return TRUE;
}

BOOL ObjRotCannon::AdvanceFallWithSpin(s32 segmentIndex) {
    u32 velocityIndex;
    u32 randomMultiple;
    s8 *stepPtr = &mCurrentFuncSteps[segmentIndex];
    if (*stepPtr == 0) {
        if (segmentIndex == 0) {
            mBounds.RemoveFromList();
            AddGaugeValueClamped(0, 100);
        }
        mDefeated = mDefeated | (u8) (1 << segmentIndex);
        s32 startHeight = mPos.y + (segmentIndex << 16);
        mFallPositions[segmentIndex].x = mPos.x;
        mFallPositions[segmentIndex].y = startHeight;
        mFallPositions[segmentIndex].z = 0x180000;
        velocityIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) << 3) >> 15;
        randomMultiple = (AdvanceRandomAndSetCaller() & 0x7fff) * 9;
        mFallVelocities[segmentIndex].x = gFallStartVelocityX[segmentIndex] + ((randomMultiple >> 15) << 8);
        mFallVelocities[segmentIndex].y = gFallStartVelocityY[velocityIndex];
        mFallVelocities[segmentIndex].z = 0;
        StartSoundId(SE_OBJ_DOKAN_BREAK, &mPos);
        *stepPtr = *stepPtr + 1;
    } else if (*stepPtr != -1) {
        mFallVelocities[segmentIndex].y -= 0x380;
        if (mFallVelocities[segmentIndex].y < -0x6000) {
            mFallVelocities[segmentIndex].y = -0x6000;
        }
        Vector *positionPtr = &mFallPositions[segmentIndex];
        VEC_Add(positionPtr, &mFallVelocities[segmentIndex], positionPtr);
        mPitchAngles[segmentIndex] += gFallPitchPerCall[segmentIndex];
        mYawAngles[segmentIndex] += gFallYawPerCall[segmentIndex];
        s32 segmentBit = 1 << segmentIndex;
        u8 *maskPtr = &mBelowScreenMask;
        mBelowScreenMask = mBelowScreenMask & (u8) ~segmentBit;
        if (mFallPositions[segmentIndex].y < -(gViewTop[0] + gViewHeight[0] + 0x40000)) {
            *maskPtr = *maskPtr | (u8) segmentBit;
        }
    }
    return TRUE;
}

const s16 gObjRotCannonYawByFacing[2] = {0x4000, -0x4000};
const s32 gFallYawPerCall[8] = {0x80, 0x90, 0xd0, -0xe0, 0x70, 0xa0, -0xb0, 0xc0};

s32 ObjRotCannon::TryInitOnCreate() {
    mSegmentCount = ((mCreationParam & 0x70000) >> 16) + 1;
    mFollowerMask = (mCreationParam & 0xff00) >> 8;
    mFacing = mCreationParam;
    s32 segmentIndex;
    if (mCreationParam & 0x10000000) {
        u8 randomBit = (AdvanceRandomAndSetCaller() & 0x7fff) << 1 >> 15;
        u8 *directionMaskPtr = &mRotationDirectionMask;
        for (segmentIndex = mSegmentCount - 1; segmentIndex >= 0; segmentIndex--) {
            s32 segmentBit = 1 << segmentIndex;
            u8 followerBit = (mFollowerMask & 1 << segmentIndex) >> segmentIndex;
            if (followerBit == 0) {
                randomBit = (AdvanceRandomAndSetCaller() & 0x7fff) << 1 >> 15;
            }
            if (randomBit != 0) {
                mRotationDirectionMask |= (u8) segmentBit;
            }
        }

    } else {
        mRotationDirectionMask = (mCreationParam & 0xff00000) >> 20;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x40;
    mViewBoundsSize.mX = 0x18;
    mViewBoundsSize.mY = 0x80;
    mBoundsRecord.mLeft = -0x8000;
    mBoundsRecord.mTop = mSegmentCount << 16;
    mBoundsRecord.mRight = 0x8000;
    mBoundsRecord.mBottom = 0;
    mBoundsRecord.mTopContactFunc = FlagContactAndFallOnGiant;
    mBoundsRecord.mUndersideContactFunc = NULL;
    mBoundsRecord.mSideContactFunc = (BoundsContactFn) FlagSideContactAndFallOnGiant;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_USES_BREAK_TABLE;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
    mSegmentMask = 0;
    for (segmentIndex = 0; segmentIndex < mSegmentCount; segmentIndex++) {
        SetCurrentFunc(&ObjRotCannon::AdvanceCreateShotThenRotate, segmentIndex);
        mSegmentMask |= (u8) (1 << segmentIndex);
    }
    mPendingReactions = 1;
    return 1;
}

const s32 gFallStartVelocityX[8] = {0x1200, 0x1400, 0x1600, 0x1800, 0x1a00, 0x1c00, 0x1e00, 0x2000};

void FlagContactAndFallOnGiant(ObjRotCannon *column, SlotPlayer *touchingObject) {
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        return;
    }
    if ((gCourseSceneFlags & 1) != 0) {
        return;
    }
    BOOL isPlayer = touchingObject->mGroup == 1;
    if (isPlayer == 0) {
        return;
    }
    column->mHasPlayerContact = 1;
    BOOL isGiant = touchingObject->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant == 0) {
        return;
    }
    s32 segmentIndex;
    for (segmentIndex = 0; segmentIndex < column->mSegmentCount; segmentIndex++) {
        column->SetCurrentFunc(&ObjRotCannon::AdvanceFallWithSpin, segmentIndex);
    }
}

void FlagSideContactAndFallOnGiant(ObjRotCannon *column, SlotPlayer *touchingObject) {
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        return;
    }
    if ((gCourseSceneFlags & 1) != 0) {
        return;
    }
    BOOL isPlayer = touchingObject->mGroup == 1;
    if (isPlayer == 0) {
        return;
    }
    column->mHasPlayerContact = 1;
    BOOL isGiant = touchingObject->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant == 0) {
        return;
    }
    s32 segmentIndex;
    for (segmentIndex = 0; segmentIndex < column->mSegmentCount; segmentIndex++) {
        column->SetCurrentFunc(&ObjRotCannon::AdvanceFallWithSpin, segmentIndex);
    }
}

BOOL ObjRotCannon::AdvanceNormalState() {
    s32 segmentIndex;
    for (segmentIndex = 0; segmentIndex < mSegmentCount; segmentIndex++) {
        AdvanceCurrentFunc(segmentIndex);
    }
    mHasPlayerContact = 0;
    mBounds.RefreshBounds();
    if (mDefeated != 0) {
        if (mBelowScreenMask == mSegmentMask) {
            RequestEndAndAdjustEntry(1);
        }
    } else {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 ObjRotCannon::DrawObject() {
    Vector drawPosition;
    Rotation drawAngles;
    s32 segmentIndex;
    if (mDefeated != 0) {
        for (segmentIndex = 0; segmentIndex < mSegmentCount; segmentIndex++) {
            s32 segmentBit = 1 << segmentIndex;
            if ((mBelowScreenMask & (u8) segmentBit) == 0) {
                drawPosition.x = mFallPositions[segmentIndex].x;
                drawPosition.y = mFallPositions[segmentIndex].y;
                drawPosition.z = mFallPositions[segmentIndex].z;
                s16 yawAngle = mYawAngles[segmentIndex];
                s16 pitchAngle = mPitchAngles[segmentIndex];
                drawAngles.mAngleX = pitchAngle;
                drawAngles.mAngleY = yawAngle;
                drawAngles.mAngleZ = 0;
                CallWrapPositionFunc(&drawPosition, &drawAngles, 1);
                WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
                ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
                ConcatTranslationMatrix(&gScratchMatrix, 0, 0x8000, 0);
                ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
                ConcatTranslationMatrix(&gScratchMatrix, 0, -0x8000, 0);
                ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
                u8 modelIndex = (mFollowerMask & segmentBit) >> segmentIndex;
                mModels[modelIndex].mDrawMatrix = gScratchMatrix;
                mModels[modelIndex].DrawWithScale(&mScale);
            }
        }
    } else {
        drawPosition.x = mPos.x;
        drawPosition.z = mPos.z;
        for (segmentIndex = 0; segmentIndex < mSegmentCount; segmentIndex++) {
            drawPosition.y = mPos.y + (segmentIndex << 16);
            drawAngles.mAngleY = mYawAngles[segmentIndex];
            drawAngles.mAngleX = 0;
            drawAngles.mAngleZ = 0;
            CallWrapPositionFunc(&drawPosition, &drawAngles, 1);
            WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
            ConcatRotationsYXZ(&gScratchMatrix, drawAngles.mAngleX, drawAngles.mAngleY, drawAngles.mAngleZ);
            u8 modelIndexIntact = (mFollowerMask & (1 << segmentIndex)) >> segmentIndex;
            mModels[modelIndexIntact].mDrawMatrix = gScratchMatrix;
            mModels[modelIndexIntact].DrawWithScale(&mScale);
        }
    }
    return 1;
}

void ObjRotCannon::NotifyEndRequested() {}

s32 ObjRotCannon::Release() {
    mBounds.RemoveFromList();
    return 1;
}

BOOL ObjRotCannon::IsOutsideView() {
    if (mDefeated != 0) {
        return FALSE;
    }
    return ReactiveObject::IsOutsideView();
}

