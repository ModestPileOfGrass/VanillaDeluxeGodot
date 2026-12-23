#include "types.h"
#include "ov034/battan.h"
#include "fixed12.h"
#include "ov034/common.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

template <class T> static inline BOOL IsFuncEntryEqual(T *firstEntry, T *secondEntry) {
    return firstEntry == secondEntry;
}

BattanFn gPatrolFlipOrMoveFastFuncEntry = &Battan::AdvancePatrolFlipOrMoveFast;
BattanFn gFlipFacingAndRotateYawFuncEntry = &Battan::AdvanceFlipFacingAndRotateYaw;
BattanFn gMoveFastUntilPlayerNearFuncEntry = &Battan::AdvanceMoveFastUntilPlayerNear;
BattanFn gJumpThenTiltToLimitFuncEntry = &Battan::AdvanceJumpThenTiltToLimit;
const s32 gBattanPlayerDistanceByIndex[2] = {0x28000, 0x40000};
BattanFn gTiltToLimitAndCreateEmittersFuncEntry = &Battan::AdvanceTiltToLimitAndCreateEmitters;
BattanFn gTiltedTimerAlternateDrawYawFuncEntry = &Battan::AdvanceTiltedTimerAlternateDrawYaw;
BattanFn gTiltBackToZeroFuncEntry = &Battan::AdvanceTiltBackToZero;
BattanFn gBattanUntilPlayerNearFuncEntry = &Battan::AdvanceUntilPlayerNear;
BattanFn gJumpThenTiltAndShakeFuncEntry = Battan::AdvanceJumpThenTiltAndShakeFunc();
BattanFn gTiltToLimitAndShakeSlotsFuncEntry = &Battan::AdvanceTiltToLimitAndShakeSlots;
BattanFn gTiltedTimerAlternateYawFuncEntry = &Battan::AdvanceTiltedTimerAlternateYaw;
BattanFn gResetYawAndTiltBackToZeroFuncEntry = &Battan::AdvanceResetYawAndTiltBackToZero;
const ColliderParams gBattanColliderParams = {0, 0, 0, 0, 4, 0, 0x93, 0, 0, RecordPlayerContact};
inline BattanFn Battan::AdvanceJumpThenTiltAndShakeFunc() {
    return &Battan::AdvanceJumpThenTiltAndShake;
}
BattanFn gCreateCoinsThenRequestEndFuncEntry = &Battan::AdvanceCreateCoinsThenRequestEnd;
const s32 gBattanTileOffsetXByFacing[2] = {0x10000, -0x10000};
const s32 gBattanVelocityByFacing[2] = {0x400, -0x400};
ProcessKindRecord gBattanRecord = {{CreateBattan, 0x49, 0x55}, LoadBattanFiles};
const s16 gBattanAlternateYawStep[2] = {0x200, -0x200};
const s32 gBattanFastVelocityByFacing[2] = {0x1000, -0x1000};
const s32 gBattanCoinOffsetXByFacing[2] = {0x18000, -0x18000};
const TileBoundsRecord gBattanTopBounds = {0, 0, 0};
const TileBoundsRecord gBattanSideBounds = {0, 0x10000, 0x18000};
Process *CreateBattan(void) {
    return new Battan;
}

BOOL LoadBattanFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BATTAN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BATTAN_NSBCA, 0);
    return TRUE;
}

BOOL Battan::SetCurrentFunc(BattanFn *newFuncEntry) {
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

void Battan::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gPatrolFlipOrMoveFastFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Battan::CreateEmittersAtOffsetPosition() {
    Vector emitterPos(mPos);
    emitterPos.x = emitterPos.x + mCollider.mParams.mOffsetX;
    emitterPos.z = 0x200000;
    if (mKind == 0) {
        CreateEmitterAt(9, &emitterPos);
        CreateEmitterAt(10, &emitterPos);
        CreateEmitterAt(11, &emitterPos);
    } else {
        CreateEmitterAt(0x1e, &emitterPos);
        CreateEmitterAt(0x1f, &emitterPos);
        CreateEmitterAt(0x20, &emitterPos);
    }
}

void Battan::BurstAddScoreAndHideForSlot(s32 slot) {
    Vector emitterPos(mPos);
    emitterPos.x = emitterPos.x + mCollider.mParams.mOffsetX;
    emitterPos.y = emitterPos.y + mCollider.mParams.mOffsetY;
    if (mKind == 0) {
        CreateEmitterAt(5, &emitterPos);
        CreateEmitterAt(6, &emitterPos);
        CreateEmitterAt(7, &emitterPos);
        CreateEmitterAt(8, &emitterPos);
    } else {
        CreateEmitterAt(1, &emitterPos);
        CreateEmitterAt(2, &emitterPos);
        CreateEmitterAt(3, &emitterPos);
        CreateEmitterAt(4, &emitterPos);
    }
    s32 coinVerticalPos = mPos.y + 0x4000;
    s32 coinHorizontalPos = mPos.x + gBattanCoinOffsetXByFacing[mFacing];
    Vector coinPos;
    coinPos.x = coinHorizontalPos;
    coinPos.y = coinVerticalPos;
    coinPos.z = 0;
    CreateWithStartValues(PROCESS_KIND_COIN, 3, &coinPos, NULL, NULL, NULL);
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, slot);
    StartSoundId(SE_EMY_BATTAN_BREAK, &mPos);
    SetCurrentFunc(&gCreateCoinsThenRequestEndFuncEntry);
    mVisible = 0;
    mCollider.RemoveFromColliderList();
}

BOOL Battan::ResolveContactWithSlot(s32 slot) {
    SlotPlayer *slotPlayer = mPlayerContactRecords[slot].mObject;
    BOOL isInvincible = gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
    if (isInvincible != 0) {
        BurstAddScoreAndHideForSlot(slot);
    } else {
        BOOL isGiant = slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
        if (isGiant != 0) {
            BurstAddScoreAndHideForSlot(slot);
            AddGaugeValueClamped((s8) slot, 10);
        } else if (mCurrentFuncEntry != &gTiltBackToZeroFuncEntry) {
            if (slotPlayer->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
                BattanFn *currentEntry = mCurrentFuncEntry;
                if (IsFuncEntryEqual(currentEntry, &gPatrolFlipOrMoveFastFuncEntry) != 0 ||
                    IsFuncEntryEqual(currentEntry, &gFlipFacingAndRotateYawFuncEntry) != 0 ||
                    IsFuncEntryEqual(currentEntry, &gMoveFastUntilPlayerNearFuncEntry) != 0 ||
                    IsFuncEntryEqual(currentEntry, &gJumpThenTiltToLimitFuncEntry) != 0) {
                    mFacing = GetNearestHorizontalSignBit(this, &mPos);
                    if (IsFuncEntryEqual(mCurrentFuncEntry, &gFlipFacingAndRotateYawFuncEntry) != 0) {
                        SetCurrentFunc(&gPatrolFlipOrMoveFastFuncEntry);
                    }
                    mRotation.mAngleY = gFacingAngleY[mFacing];
                }
            }
        }
    }
    return FALSE;
}

BOOL Battan::ResolveSlotContactsAndFlipFacing() {
    if ((mSlotContactBlockRemaining[2] & 1) != 0) {
        ResolveContactWithSlot(0);
    }
    if ((mSlotContactBlockRemaining[2] & 2) != 0) {
        ResolveContactWithSlot(1);
    }
    if ((u16) (mCollider.mContactCategoryBits & 0x10) != 0) {
        s32 halfOverlap = mCollider.mHalfOverlapColumns[4];
        u8 facing = mFacing;
        if ((facing == 1 && halfOverlap > 0) || (facing == 0 && halfOverlap < 0)) {
            if (mCurrentFuncEntry != &gFlipFacingAndRotateYawFuncEntry) {
                SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL Battan::ResolveSlotContacts() {
    if ((mSlotContactBlockRemaining[2] & 1) != 0) {
        ResolveContactWithSlot(0);
    }
    if ((mSlotContactBlockRemaining[2] & 2) != 0) {
        ResolveContactWithSlot(1);
    }
    return FALSE;
}

void Battan::NudgeUpLight() {}

BOOL Battan::ResolveTiltedContactWithSlot(s32 slot) {
    u32 resultBits = ResolvePlayerContactRecordOverlap(0, 4, slot);
    SlotPlayer *slotPlayer = mPlayerContactRecords[slot].mObject;
    BOOL isInvincible = gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
    if (isInvincible != 0) {
        BurstAddScoreAndHideForSlot(slot);
    } else {
        BOOL isGiant = slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
        if (isGiant != 0) {
            BurstAddScoreAndHideForSlot(slot);
            AddGaugeValueClamped((s8) slot, 10);
        } else if ((resultBits & 8) != 0) {
            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) == 0) {
                slotPlayer->mMotionFlags = slotPlayer->mMotionFlags | PLAYER_FLAG_CAUGHT_ON_TOP;
                return FALSE;
            }
            BurstAddScoreAndHideForSlot(slot);
            return TRUE;
        } else {
            if (mCurrentFuncEntry != &gTiltedTimerAlternateYawFuncEntry &&
                mCurrentFuncEntry != &gTiltedTimerAlternateDrawYawFuncEntry && (resultBits & 4) != 0) {
                slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
            }
            if (mCurrentFuncEntry == &gTiltToLimitAndShakeSlotsFuncEntry ||
                mCurrentFuncEntry == &gTiltToLimitAndCreateEmittersFuncEntry) {
                slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
            }
        }
    }
    return FALSE;
}

BOOL Battan::ResolveTiltedSlotContacts() {
    if (mIsTiltedFarEnough != 0) {
        if ((mSlotContactBlockRemaining[2] & 1) != 0) {
            if (ResolveTiltedContactWithSlot(0) != 0) {
                return TRUE;
            }
        }
        if ((mSlotContactBlockRemaining[2] & 2) != 0) {
            if (ResolveTiltedContactWithSlot(1) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void Battan::StartWalkSoundAtAnimationFrames() {
    if (mCurrentFuncEntry == &gMoveFastUntilPlayerNearFuncEntry) {
        if (mFirstTimer != 0) {
            return;
        }
        s32 framePlusOne = ((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16) + 1;
        if (framePlusOne == 4 || framePlusOne == 5 || (s32) framePlusOne == 0x22 || framePlusOne == 0x23) {
            mFirstTimer = 3;
            StartSoundId(SE_EMY_BATTAN_WALK, &mPos);
        }
    } else {
        if (mFirstTimer != 0) {
            return;
        }
        u32 framePlusOne = ((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16) + 1;
        if (framePlusOne == 4 || framePlusOne == 0x22) {
            mFirstTimer = 2;
            StartSoundId(SE_EMY_BATTAN_WALK, &mPos);
        }
    }
}

BOOL Battan::IsTileEmptyAtFacingSide(const TileBoundsRecord *tileBoundsRecord) {
    return GetTileValueAtFixedPos(mPos.x + tileBoundsRecord->mFirst + gBattanTileOffsetXByFacing[mFacing],
                                  mPos.y + tileBoundsRecord->mSecond - 0x4000) == 0;
}

BOOL Battan::AdvancePatrolFlipOrMoveFast() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(3, 0, 0x800, 0);
        mVelocity.x = gBattanVelocityByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsFastAfterFlip = 0;
    } else if (mCurrentFuncStep != -1) {
        ResolveSlotContactsAndFlipFacing();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        } else {
            mPos.x = mPrevPos.x;
        }
        if (IsTileEmptyAtFacingSide(&gBattanTopBounds) != 0) {
            mPos.x = mPrevPos.x;
            SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
        }
        mPatrolFrames = mPatrolFrames + 1;
        if (mPatrolFrames >= 0xc0) {
            SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
            mPatrolFrames = 0;
        }
        if (IsPlayerWithinDistance(0x80000) != 0) {
            u8 nearestSide = GetNearestHorizontalSignBit(this, &mPos);
            if (mFacing == nearestSide) {
                if (mCurrentFuncEntry == &gPatrolFlipOrMoveFastFuncEntry) {
                    SetCurrentFunc(&gMoveFastUntilPlayerNearFuncEntry);
                }
            } else if (mCurrentFuncEntry == &gPatrolFlipOrMoveFastFuncEntry) {
                SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
                mIsFastAfterFlip = 1;
            }
        }
        StartWalkSoundAtAnimationFrames();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceFlipFacingAndRotateYaw() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mFacing = mFacing ^ 1;
        mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
    } else if (mCurrentFuncStep != -1) {
        ResolveSlotContactsAndFlipFacing();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            if (mIsFastAfterFlip != 0) {
                SetCurrentFunc(&gMoveFastUntilPlayerNearFuncEntry);
            } else {
                SetCurrentFunc(&gPatrolFlipOrMoveFastFuncEntry);
            }
        }
        StartWalkSoundAtAnimationFrames();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceMoveFastUntilPlayerNear() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.mFrameIndexCounter.mSpeedPerCall = 0x2000;
        mVelocity.x = gBattanFastVelocityByFacing[mFacing];
        mIsFastAfterFlip = 0;
    } else if (mCurrentFuncStep != -1) {
        ResolveSlotContactsAndFlipFacing();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        } else {
            mPos.x = mPrevPos.x;
        }
        if (IsTileEmptyAtFacingSide(&gBattanTopBounds) != 0) {
            mPos.x = mPrevPos.x;
            SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            SetCurrentFunc(&gFlipFacingAndRotateYawFuncEntry);
        }
        s32 distanceIndex = 0;
        if (mStartsStill == 0) {
            distanceIndex = mKind != 0;
        }
        if (IsPlayerWithinDistance(gBattanPlayerDistanceByIndex[distanceIndex]) != 0) {
            SetCurrentFunc(&gJumpThenTiltToLimitFuncEntry);
        }
        StartWalkSoundAtAnimationFrames();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceJumpThenTiltToLimit() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mVelocity.y < 0) {
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mVelocity.y == 0) {
            SetCurrentFunc(&gTiltToLimitAndCreateEmittersFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceTiltToLimitAndCreateEmitters() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVerticalAcceleration = -0x300;
        mVelocity.x = 0;
        mUnk_506 = 0;
        mIsTiltedFarEnough = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mUnk_506 != 0) {
            ResolveTiltedSlotContacts();
        } else {
            ResolveSlotContactsAndFlipFacing();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        mRotation.mAngleX = mRotation.mAngleX + 0x400;
        if (mUnk_506 == 0 && mRotation.mAngleX >= BATTAN_TILT_ANGLE_FAR_ENOUGH) {
            mIsTiltedFarEnough = 1;
            mUnk_506 = 1;
            if (mRotation.mAngleY > 0) {
                mCollider.mParams.mOffsetX = mTiltedCollider[0];
                mCollider.mParams.mOffsetY = mTiltedCollider[1];
                mCollider.mParams.mHalfWidth = mTiltedCollider[2];
                mCollider.mParams.mHalfHeight = mTiltedCollider[3];
            } else {
                mCollider.mParams.mOffsetX = mTiltedColliderMirror[0];
                mCollider.mParams.mOffsetY = mTiltedColliderMirror[1];
                mCollider.mParams.mHalfWidth = mTiltedColliderMirror[2];
                mCollider.mParams.mHalfHeight = mTiltedColliderMirror[3];
            }
        }
        if (mRotation.mAngleX >= BATTAN_TILT_ANGLE_LIMIT) {
            mRotation.mAngleX = BATTAN_TILT_ANGLE_LIMIT;
            SetCurrentFunc(&gTiltedTimerAlternateDrawYawFuncEntry);
            CreateEmittersAtOffsetPosition();
            StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos);
        }
        if (mKind == 0) {
            mDrawOffset.mY = -mRotation.mAngleX;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceTiltedTimerAlternateDrawYaw() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_506 = 0x100;
        mAlternateIndex = 0;
        mAlternateFrames = 0;
        mDrawYawOffset = 0;
    } else if (mCurrentFuncStep != -1) {
        ResolveTiltedSlotContacts();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mUnk_506 != 0) {
            mUnk_506 = mUnk_506 - 1;
            if (mUnk_506 < 0x22) {
                mAlternateFrames = mAlternateFrames + 1;
                if (mAlternateFrames >= 2) {
                    mAlternateFrames = 0;
                    mAlternateIndex = mAlternateIndex ^ 1;
                }
                mDrawYawOffset = mDrawYawOffset + gBattanAlternateYawStep[mAlternateIndex];
            }
        } else {
            mDrawYawOffset = 0;
            SetCurrentFunc(&gTiltBackToZeroFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceTiltBackToZero() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mUnk_506 = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mUnk_506 != 0) {
            ResolveSlotContactsAndFlipFacing();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        mRotation.mAngleX = mRotation.mAngleX - 0x100;
        if (mRotation.mAngleX <= 0) {
            mRotation.mAngleX = 0;
        }
        if (mUnk_506 == 0 && mRotation.mAngleX < 0x2000) {
            mUnk_506 = mUnk_506 + 1;
            mCollider.mParams.mOffsetX = mUprightCollider[0];
            mCollider.mParams.mOffsetY = mUprightCollider[1];
            mCollider.mParams.mHalfWidth = mUprightCollider[2];
            mCollider.mParams.mHalfHeight = mUprightCollider[3];
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mRotation.mAngleX == 0) {
            SetCurrentFunc(&gPatrolFlipOrMoveFastFuncEntry);
        }
        if (mKind == 0) {
            mDrawOffset.mY = mRotation.mAngleX;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceUntilPlayerNear() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0, 0x40000000, 0x800, 0);
        mCollider.mDisabledBits |= 1;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (IsPlayerWithinDistance(0x48000) != 0) {
            SetCurrentFunc(&gJumpThenTiltAndShakeFuncEntry);
        }
    }
    return TRUE;
}

BOOL Battan::AdvanceJumpThenTiltAndShake() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mVelocity.y < 0) {
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mVelocity.y == 0) {
            SetCurrentFunc(&gTiltToLimitAndShakeSlotsFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceTiltToLimitAndShakeSlots() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mIsTiltedFarEnough = 0;
        mVerticalAcceleration = -0x300;
        mCollider.mParams.mOffsetX = mUprightCollider[0];
        mCollider.mParams.mOffsetY = mUprightCollider[1];
        mCollider.mParams.mHalfWidth = mUprightCollider[2];
        mCollider.mParams.mHalfHeight = mUprightCollider[3];
    } else if (mCurrentFuncStep != -1) {
        if (mIsTiltedFarEnough == 0) {
            ResolveSlotContacts();
        } else {
            ResolveTiltedSlotContacts();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mRotation.mAngleX = mRotation.mAngleX + 0x400;
        if (mRotation.mAngleX >= BATTAN_TILT_ANGLE_FAR_ENOUGH) {
            mIsTiltedFarEnough = 1;
            mCollider.mDisabledBits &= ~1;
            mCollider.mParams.mOffsetX = mTiltedCollider[0];
            mCollider.mParams.mOffsetY = mTiltedCollider[1];
            mCollider.mParams.mHalfWidth = mTiltedCollider[2];
            mCollider.mParams.mHalfHeight = mTiltedCollider[3];
        }
        if (mRotation.mAngleX >= BATTAN_TILT_ANGLE_LIMIT) {
            mRotation.mAngleX = BATTAN_TILT_ANGLE_LIMIT;
            SetCurrentFunc(&gTiltedTimerAlternateYawFuncEntry);
            CreateEmittersAtOffsetPosition();
            StartShakeOnMatchingSlots(3, mContainingRectId);
            StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos);
        }
        mDrawOffset.mY = MUL_FIXED12_ROUNDED(mRotation.mAngleX, mScale.y);
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceTiltedTimerAlternateYaw() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_506 = 0x100;
        mAlternateIndex = 0;
        mAlternateFrames = 0;
        mCollider.mParams.mOffsetX = mTiltedCollider[0];
        mCollider.mParams.mOffsetY = mTiltedCollider[1];
        mCollider.mParams.mHalfWidth = mTiltedCollider[2];
        mCollider.mParams.mHalfHeight = mTiltedCollider[3];
    } else if (mCurrentFuncStep != -1) {
        ResolveTiltedSlotContacts();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mUnk_506 != 0) {
            mUnk_506 = mUnk_506 - 1;
            if (mUnk_506 < 0x22) {
                mAlternateFrames = mAlternateFrames + 1;
                if (mAlternateFrames >= 2) {
                    mAlternateFrames = 0;
                    mAlternateIndex = mAlternateIndex ^ 1;
                }
                mRotation.mAngleY = mRotation.mAngleY + gBattanAlternateYawStep[mAlternateIndex];
            }
        } else {
            SetCurrentFunc(&gResetYawAndTiltBackToZeroFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceResetYawAndTiltBackToZero() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mRotation.mAngleY = 0;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mCollider.mDisabledBits |= 1;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mRotation.mAngleX = mRotation.mAngleX - 0x100;
        if (mRotation.mAngleX <= 0) {
            mRotation.mAngleX = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mRotation.mAngleX == 0) {
            SetCurrentFunc(&gBattanUntilPlayerNearFuncEntry);
        }
        mDrawOffset.mY = mRotation.mAngleX << 1;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Battan::AdvanceCreateCoinsThenRequestEnd() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCoinCreateCount = 0;
    } else if (mCurrentFuncStep != -1) {
        mCoinCreateCount = mCoinCreateCount + 1;
        if (mCoinCreateCount < 4) {
            s32 coinVerticalPos = mPos.y + 0x4000;
            s32 coinHorizontalPos = mPos.x + gBattanCoinOffsetXByFacing[mFacing];
            Vector coinPos;
            coinPos.x = coinHorizontalPos;
            coinPos.y = coinVerticalPos;
            coinPos.z = 0;
            CreateWithStartValues(PROCESS_KIND_COIN, 3, &coinPos, NULL, NULL, NULL);
        } else {
            RequestEndAndAdjustEntry(1);
        }
    }
    return TRUE;
}

BOOL Battan::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_BATTAN_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_BATTAN_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Battan::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x80, gProcessHeap)) {
        return FALSE;
    }
    mCreateParams = mCreationParam;
    mKind = mCreateParams & 0xf;
    mStartsStill = (mCreateParams >> 4) & 0xf;
    mInitialY = mPos.y;
    mUnk_4f0 = mPos.y + 0x8000;
    mPendingReactions = mPendingReactions & ~6;
    if (mKind == 0) {
        mScale.x = 0x1a00;
        mScale.y = 0x1a00;
        mScale.z = 0x1a00;
    } else {
        mScale.x = 0x2000;
        mScale.y = 0x2000;
        mScale.z = 0x2000;
    }
    if (mStartsStill == 0) {
        if (mKind == 0) {
            mTiltedCollider[1] = (((s64) mScale.y * 0x4000 + 0x800) >> 12);
        } else {
            mTiltedCollider[1] = (((s64) mScale.y * 0x5000 + 0x800) >> 12);
        }
        mTiltedCollider[0] = (((s64) mScale.x * 0xe000 + 0x800) >> 12);
        mTiltedCollider[2] = (((s64) mScale.x * 0x18000 + 0x800) >> 12);
        mTiltedCollider[3] = (((s64) mScale.y * 0x5000 + 0x800) >> 12);
        mTiltedColliderMirror[0] = (((s64) mScale.x * -0xe000 + 0x800) >> 12);
        mTiltedColliderMirror[1] = mTiltedCollider[1];
        mTiltedColliderMirror[2] = mTiltedCollider[2];
        mTiltedColliderMirror[3] = mTiltedCollider[3];
        mUprightCollider[0] = 0;
        mUprightCollider[1] = (((s64) mScale.y * 0x17000 + 0x800) >> 12);
        mUprightCollider[2] = (((s64) mScale.x * 0x10000 + 0x800) >> 12);
        mUprightCollider[3] = (((s64) mScale.y * 0x17000 + 0x800) >> 12);
        mRotationOffset.mX = 0;
        mRotationOffset.mY = 0xa000;
        mDrawOffset.mX = 0;
        mDrawOffset.mY = 0;
    } else {
        mTiltedCollider[0] = 0;
        mTiltedCollider[1] = (((s64) mScale.y * 0x5000 + 0x800) >> 12);
        mTiltedCollider[2] = (((s64) mScale.x * 0xe000 + 0x800) >> 12);
        mTiltedCollider[3] = (((s64) mScale.y * 0x4000 + 0x800) >> 12);
        mUprightCollider[0] = (((s64) mScale.x * 0x1000 + 0x800) >> 12);
        mUprightCollider[1] = (((s64) mScale.y * 0x17000 + 0x800) >> 12);
        mUprightCollider[2] = (((s64) mScale.x * 0xe000 + 0x800) >> 12);
        mUprightCollider[3] = (((s64) mScale.y * 0x17000 + 0x800) >> 12);
        mRotationOffset.mX = 0;
        mRotationOffset.mY = 0;
        mDrawOffset.mX = 0;
        mDrawOffset.mY = 0;
    }
    mCollider.SetupCollider(this, &gBattanColliderParams, 0);
    mCollider.mParams.mOffsetX = mUprightCollider[0];
    mCollider.mParams.mOffsetY = mUprightCollider[1];
    mCollider.mParams.mHalfWidth = mUprightCollider[2];
    mCollider.mParams.mHalfHeight = mUprightCollider[3];
    mCollider.AddToColliderList();
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mEndBoundsSize.mX = 0xc0;
    mEndBoundsSize.mY = 0x20;
    mViewBoundsSize.mX = 0xc0;
    mViewBoundsSize.mY = 0x20;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mVelocity.x = gBattanVelocityByFacing[mFacing];
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0x4000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = -0x300;
    mPatrolFrames = 0;
    mIsFastAfterFlip = 0;
    if (mStartsStill == 0) {
        mMainTileContact.SetBoundsFromObject(this, &gBattanTopBounds, NULL, &gBattanSideBounds, NULL);
        mRotation.mAngleY = gFacingAngleY[mFacing];
        SetCurrentFunc(&gPatrolFlipOrMoveFastFuncEntry);
    } else {
        mMainTileContact.SetBoundsFromObject(this, &gBattanTopBounds, NULL, NULL, NULL);
        mRotation.mAngleY = 0;
        mVelocity.x = 0;
        SetCurrentFunc(&gBattanUntilPlayerNearFuncEntry);
    }
    return TRUE;
}

BOOL Battan::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    mSlotContactBlockRemaining[2] = 0;
    return TRUE;
}

s32 Battan::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    drawPos.x = drawPos.x + mDrawOffset.mX;
    drawPos.y = drawPos.y + mDrawOffset.mY;
    RefreshDrawScale();
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    if (mStartsStill != 0) {
        ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    } else {
        s32 rotationOffsetY = mRotationOffset.mY;
        ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
        ConcatTranslationMatrix(&gScratchMatrix, 0, rotationOffsetY, 0);
        ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
        ConcatTranslationMatrix(&gScratchMatrix, 0, -rotationOffsetY, 0);
        ConcatRotationMatrixY(&gScratchMatrix, mDrawYawOffset);
        ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    }
    mModel.mDrawMatrix = gScratchMatrix;
    mModel.DrawWithScale(&mDrawScale);
    return TRUE;
}
