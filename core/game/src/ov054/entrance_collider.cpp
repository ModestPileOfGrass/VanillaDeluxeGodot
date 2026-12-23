#include "ov054/entrance_collider_pch.h"
#include "ov000/course_scene.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mStep, mTimerKind and mConditionKind, and frames mTimer counts for each timer kind.
#define ENTRANCE_COLLIDER_STEP_WAIT_CONTACT 0
#define ENTRANCE_COLLIDER_STEP_COUNT_DOWN 1
#define ENTRANCE_COLLIDER_STEP_STARTED 2

#define ENTRANCE_COLLIDER_TIMER_KIND_NONE 0
#define ENTRANCE_COLLIDER_TIMER_KIND_SHOOT 2
#define ENTRANCE_COLLIDER_TIMER_KIND_NOT_SHOOT 3

#define ENTRANCE_COLLIDER_ON_NET_OR_PEA_PLANT 1
#define ENTRANCE_COLLIDER_NO_IMMEDIATE_START 3

#define ENTRANCE_COLLIDER_SHOOT_FRAMES 0x58
#define ENTRANCE_COLLIDER_NOT_SHOOT_FRAMES 10

ProcessKindRecord gEntranceColliderRecord = {{CreateEntranceCollider, 0x57, 0x6e}, NULL};

const ColliderParams gEntranceColliderParams = {0, 0, 0x10000, 0x10000, 4, 0, 3, 0xfffe, 0, NULL};

EntranceColliderFn gEntranceColliderFuncEntry = &EntranceCollider::AdvanceContactThenStartEntrance;

Process *CreateEntranceCollider(void) {
    return new EntranceCollider;
}

BOOL EntranceCollider::SetCurrentFunc(EntranceColliderFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void EntranceCollider::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == 0) {
        SetCurrentFunc(&gEntranceColliderFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void EntranceCollider::StartEntrance(SlotPlayer *slotPlayer) {
    SetFlatItemIndexAndEntryId(mEntryId, mItemHandle);
    if (mOverridesTransitionShape != 0) {
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[slotPlayer->mOwnerSlot] = 8;
        gSlotFlags[slotPlayer->mOwnerSlot] = gSlotFlags[slotPlayer->mOwnerSlot] | 2;
    }
    if (mItemHandle != 0) {
        StopSeqAndRequestEntryFadeOut();
        return;
    }
    SetSlotEntryById(gEntryId, slotPlayer->mOwnerSlot);
    slotPlayer->StartStopInPlaceAction();
}

BOOL EntranceCollider::TryStartOnPlayerContact() {
    if ((u16) (mCollider.mContactCategoryBits & 1) != 0) {
        SlotPlayer *contactSlotPlayer = GetContactSlotPlayer(&mCollider);
        if (mAllowsGiant == 0) {
            if (contactSlotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
                return FALSE;
            }
        }
        if (mConditionKind == ENTRANCE_COLLIDER_ON_NET_OR_PEA_PLANT) {
            if ((contactSlotPlayer->mMotionFlags & PLAYER_FLAG_ON_NET_OR_PEA_PLANT) == 0) {
                return FALSE;
            }
        }
        if (contactSlotPlayer->mActionsBlocked != 0) {
            return FALSE;
        }
        if (mConditionKind != ENTRANCE_COLLIDER_NO_IMMEDIATE_START && mIsImmediateStart != 0) {
            mStep = ENTRANCE_COLLIDER_STEP_STARTED;
            contactSlotPlayer->StartBlockedWithAnimation(1);
            mGroupMask = mGroupMask & ~4;
            gCourseSceneFlags = gCourseSceneFlags | 1;
            StartEntrance(mContactPlayer);
            return TRUE;
        }
        BOOL contactResult = IsShootFlightCurrent(contactSlotPlayer);
        if (contactResult) {
            if (mTimerKind == ENTRANCE_COLLIDER_TIMER_KIND_NONE) {
                mTimer = ENTRANCE_COLLIDER_SHOOT_FRAMES;
                mTimerKind = ENTRANCE_COLLIDER_TIMER_KIND_SHOOT;
                mStep = ENTRANCE_COLLIDER_STEP_COUNT_DOWN;
                mContactPlayer = contactSlotPlayer;
                contactSlotPlayer->StartBlockedWithAnimation(1);
                mGroupMask = mGroupMask & ~4;
                gCourseSceneFlags = gCourseSceneFlags | 1;
            }
        } else {
            if (mTimerKind == ENTRANCE_COLLIDER_TIMER_KIND_NONE) {
                mTimer = ENTRANCE_COLLIDER_NOT_SHOOT_FRAMES;
                mTimerKind = ENTRANCE_COLLIDER_TIMER_KIND_NOT_SHOOT;
                mStep = ENTRANCE_COLLIDER_STEP_COUNT_DOWN;
                mContactPlayer = contactSlotPlayer;
                contactSlotPlayer->StartBlockedWithAnimation(1);
                mGroupMask = mGroupMask & ~4;
                gCourseSceneFlags = gCourseSceneFlags | 1;
                Vector *contactPlayerPos = &contactSlotPlayer->mPos;
                Vector soundPos = *contactPlayerPos;
                StartSoundIdStacked(SE_PLY_CHANGE_SMALL, &soundPos);
            }
        }
        return TRUE;
    }
    return FALSE;
}

BOOL EntranceCollider::AdvanceContactThenStartEntrance() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        u8 isConditionMet = 0;
        if (mFlagHandles != 0) {
            if ((gFlags & mFlagMask) != 0) {
                isConditionMet++;
            }
        } else {
            isConditionMet++;
        }
        if (isConditionMet != 0) {
            if (mStep == ENTRANCE_COLLIDER_STEP_WAIT_CONTACT) {
                TryStartOnPlayerContact();
            } else if (mStep == ENTRANCE_COLLIDER_STEP_COUNT_DOWN) {
                if (mTimer != 0) {
                    mTimer = mTimer - 1;
                }
                if (mTimerKind == ENTRANCE_COLLIDER_TIMER_KIND_SHOOT && mTimer == 10) {
                    Vector soundPos = mContactPlayer->mPos;
                    if (mIsImmediateStart == 0) {
                        StartSoundIdStacked(SE_PLY_CHANGE_SMALL, &soundPos);
                    }
                }
                if (mTimer == 1) {
                    StartEntrance(mContactPlayer);
                }
            }
        }
    }
    return TRUE;
}

s32 EntranceCollider::TryInitOnCreate() {
    mEntryId = mCreationParam & 0xf;
    mItemHandle = (mCreationParam >> 20) & 0xf;
    mHeightTiles = (mCreationParam >> 4) & 0xf;
    mWidthTiles = (mCreationParam >> 8) & 0xf;
    mConditionKind = (mCreationParam >> 16) & 3;
    mOverridesTransitionShape = (mCreationParam >> 19) & 1;
    mAllowsGiant = (mCreationParam >> 28) & 0xf;
    mIsImmediateStart = (mCreationParam >> 24) & 0xf;
    mTimer = 0;
    mTimerKind = ENTRANCE_COLLIDER_TIMER_KIND_NONE;
    mStep = ENTRANCE_COLLIDER_STEP_WAIT_CONTACT;
    mWidthTiles = mWidthTiles + 1;
    mHeightTiles = mHeightTiles + 1;
    s32 halfWidth = (mWidthTiles << 16) >> 1;
    s32 halfHeight = (mHeightTiles << 16) >> 1;
    mColliderRect[0] = halfWidth;
    mColliderRect[1] = -halfHeight;
    mColliderRect[2] = halfWidth;
    mColliderRect[3] = halfHeight;
    mCollider.SetupCollider(this, &gEntranceColliderParams, 0);
    mCollider.mParams.mOffsetX = mColliderRect[0];
    mCollider.mParams.mOffsetY = mColliderRect[1];
    mCollider.mParams.mHalfWidth = mColliderRect[2];
    mCollider.mParams.mHalfHeight = mColliderRect[3];
    mCollider.AddToColliderList();
    SetCurrentFunc(&gEntranceColliderFuncEntry);
    return 1;
}

BOOL EntranceCollider::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 EntranceCollider::DrawObject() {
    return 1;
}
