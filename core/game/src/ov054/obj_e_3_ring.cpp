#include "ov054/course_intro_screen.h"
#include "ov010/bulge_curve_strip.h"
#include "main/sound_requests.h"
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
#include "ov054/course_intro_digit_oam_entries.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact_find.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gObjE3RingRecord = {{CreateObjE3Ring, 0x97, 0xaf}, LoadObjE3RingFiles};

Process *CreateObjE3Ring(void) {
    return new ObjE3Ring;
}

BOOL ObjE3Ring::SetCurrentFunc(ObjE3RingFn newFunc, s32 funcArgument) {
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

BOOL ObjE3Ring::AdvanceAngleThenCurrentFunc(s32 funcArgument) {
    if (mBehaviorState != 0) {
        return TRUE;
    }
    mRotation.mAngleZ += 0x400;
    return (this->*mCurrentFunc)(funcArgument);
}

BOOL ObjE3Ring::AdvanceUntilPlayerInside(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        for (s32 i = 0; i < GetSlotCount(); i++) {
            SlotPlayer *player = GetObjectBySlot(i);
            if (player == NULL) {
                continue;
            }
            BOOL isDeathKind = player->mKind == SLOT_PLAYER_KIND_DEATH;
            if (isDeathKind) {
                continue;
            }
            mPrevPlayerOffsets[i].mX = mPlayerOffsets[i].mX;
            mPrevPlayerOffsets[i].mY = mPlayerOffsets[i].mY;
            RefreshPlayerOffset(i);
            if (IsPlayerInside(i) == 0) {
                continue;
            }
            SetPointValue(mPos.x, mPos.y, 1);
            StartSoundId(SE_SYS_RED_RING, &mPos);
            AddScoreAtOffsetUnlessTwoSlots(4, 0, mCenterOffset.y + mPrevPlayerOffsets[i].mY + 0x18000, i);
            u8 bits20 = (mCreationParam & 0xf00000) >> 20;
            if (mFirstFlagHandle != 0) {
                s32 flagIndex;
                u8 bits12 = (mCreationParam & 0xf000) >> 12;
                flagIndex = mFirstFlagHandle - 1;
                s32 flippedBits12 = bits12 ^ 1;
                u8 valueByBits20 = bits20 != 0 ? UNK_020986e0_A_0 : UNK_020986e0_A_1;
                u8 flagIndexByte = flagIndex;
                WriteFlagAndFlagTimer(flagIndexByte, bits20 != 0 ? 0 : 0x36, (u8) flippedBits12, bits12, valueByBits20);
            }
            u8 bits16 = (mCreationParam & 0xf0000) >> 16;
            if (bits16 != 0) {
                gGlobalTimerId = bits16;
                if (bits20 != 0) {
                    gGlobalTimerRemaining = 0;
                    gGlobalTimerCycle = 0xffff;
                } else {
                    gGlobalTimerRemaining = 0x21c;
                    gGlobalTimerCycle = 0;
                }
            }
            SetCurrentFunc(&ObjE3Ring::AdvanceShrinkAndRemove, 0);
            return TRUE;
        }
    }
    return TRUE;
}

void ObjE3Ring::ApproachTargetValuePerCall(s16 *valuePtr, s16 target, s32 amount) {
    s32 value = *valuePtr;
    if (value < target) {
        value += amount;
        if (value > target) {
            value = target;
        }
    } else if (value > target) {
        value -= amount;
        if (value < target) {
            value = target;
        }
    }
    *valuePtr = value;
}

BOOL ObjE3Ring::AdvanceShrinkAndRemove(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mDefeated = 1;
        mSpinAnglePerCall = gSignByDirection[mFacing ^ 1] * 0xd00;
        mSpeedHoldTimer = 9;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mDefeated != 0) {
            s32 newScale = mScale.x - 0x120;
            if (newScale < 0) {
                RequestEndAndAdjustEntry(mDefeated);
                return TRUE;
            }
            mScale.x = newScale;
            mScale.y = newScale;
            mScale.z = newScale;
        }
        mRotation.mAngleY = mRotation.mAngleY + mSpinAnglePerCall;
        s8 holdTimer = mSpeedHoldTimer;
        if (holdTimer != 0) {
            mSpeedHoldTimer = holdTimer - 1;
        } else {
            ApproachTargetValuePerCall(&mSpinAnglePerCall, gSignByDirection[mFacing ^ 1] * 0x300, 0x20);
        }
    }
    return TRUE;
}

BOOL LoadObjE3RingFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_E3_RING_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_E3_RING_NSBTP, 0);
    return TRUE;
}

BOOL ObjE3Ring::TryCreateModelsOrLocateTexture() {
    if (mObjE3RingNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_OBJ_E3_RING_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (((AnimationHolder *) &mTexturePatternAnimation.mHolder)
            ->InitAnimationObject(&mObjE3RingNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_OBJ_E3_RING_NSBTP), 0,
                                  mObjE3RingNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    ((AnimationHolder *) &mTexturePatternAnimation.mHolder)->SetupAnimationAndFrame(0, 0);
    return TRUE;
}

BOOL ObjE3Ring::IsPlayerInside(s32 slot) {
    BOOL isGiant = GetObjectBySlot(slot)->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    s32 halfWidth = 0x10000;
    s32 halfHeight = 0x18000;
    if (isGiant) {
        halfWidth += 0x10000;
        halfHeight += 0x10000;
    }
    s32 horizontalOffset = mPlayerOffsets[slot].mX;
    if (horizontalOffset < 0) {
        horizontalOffset = -horizontalOffset;
    }
    if (horizontalOffset > halfWidth) {
        return FALSE;
    }
    s32 verticalOffset = mPlayerOffsets[slot].mY;
    if (verticalOffset < 0) {
        verticalOffset = -verticalOffset;
    }
    if (verticalOffset > halfHeight) {
        return FALSE;
    } else {
        return TRUE;
    }
}

void ObjE3Ring::RefreshPlayerOffset(s32 slot) {
    SlotPlayer *player = GetObjectBySlot(slot);
    if (player != NULL) {
        Vector *playerPos = &player->mPos;
        Vector *playerCenterOffset = &player->mCenterOffset;
        mPlayerOffsets[slot].mX = playerPos->x + playerCenterOffset->x;
        mPlayerOffsets[slot].mX &= gWrapMask;
        mPlayerOffsets[slot].mX -= mPos.x + mCenterOffset.x;
        mPlayerOffsets[slot].mY = (playerPos->y + playerCenterOffset->y) - (mPos.y + mCenterOffset.y);
        return;
    }
    mPlayerOffsets[slot].mX = 0x7fffffff;
    mPlayerOffsets[slot].mY = 0x7fffffff;
}

s32 ObjE3Ring::TryInitOnCreate() {
    Vector unusedVector;
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    if (GetPointValue(mPos.x, mPos.y) != 0) {
        return FALSE;
    }
    if (mCreationParam & 0x10) {
        mPos.x += 0x8000;
    }
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mScale.x = 0x2000;
    mScale.y = 0x2000;
    mScale.z = 0x2000;
    mCenterOffset.y = 0x18000;
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mPos.z = 0x100000;
    for (s32 i = 0; i < GetSlotCount(); i++) {
        RefreshPlayerOffset(i);
        mPrevPlayerOffsets[i].mX = mPlayerOffsets[i].mX;
        mPrevPlayerOffsets[i].mY = mPlayerOffsets[i].mY;
    }
    mTexturePatternAnimation.mHolder.mAnimationObject->mFrame = 0x1000;
    SetCurrentFunc(&ObjE3Ring::AdvanceUntilPlayerInside, 0);
    return TRUE;
}

BOOL ObjE3Ring::AdvanceNormalState() {
    AdvanceAngleThenCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 ObjE3Ring::DrawObject() {
    Vector drawPos;
    Rotation drawRotation;
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawPos.y += mCenterOffset.y;
    drawRotation.mAngleX = mRotation.mAngleX;
    drawRotation.mAngleY = mRotation.mAngleY;
    drawRotation.mAngleZ = mRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mObjE3RingNsbmd.mDrawMatrix = gScratchMatrix;
    mObjE3RingNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

void ObjE3Ring::NotifyEndRequested() {}

s32 ObjE3Ring::Release() {
    return TRUE;
}

