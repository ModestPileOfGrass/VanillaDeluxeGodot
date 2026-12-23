#include "ov017/thunder_jugem_lightning.h"
#include "autoload_2/process_kinds.h"
#include "main/sound_requests.h"
#include "ov017/common.h"
#include "ov000/reactive_object.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/emitter_managers.h"
#include "ov015/boss_packun.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "ov010/slot_player.h"
#include "func_step.h"

#define THUNDER_LIGHTNING_ACTIVE_FRAMES 16
#define THUNDER_LIGHTNING_END_FRAMES 11
#define THUNDER_LIGHTNING_COLLIDER_OFF_TIMER 4
#define THUNDER_LIGHTNING_IMPACT_EMITTER_DELAY 7
#define THUNDER_LIGHTNING_STRIKE_DELAY_FRAMES 9
#define THUNDER_LIGHTNING_GROW_DELAY_FRAMES 3

Process *CreateThunderJugemLightning(void) {
    return new ThunderJugemLightning();
}

BOOL ThunderJugemLightning::SetCurrentFunc(ThunderJugemLightningFn newFunc, s32 funcArgument) {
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

void ThunderJugemLightning::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL ThunderJugemLightning::AdvanceStrike(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mAlwaysInView = 1;
        mCollider.SetupCollider(this, &gThunderJugemLightningColliderParams, 0);
        mColliderOffsetX = 0;
        mColliderOffsetY = -0x8000;
        mColliderHalfWidth = 0x4000;
        mColliderHalfHeight = 0x8000;
        mBarHalfHeight = 0x8000;
        mBarOffsetBelow = 0x8000;
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        mCollider.AddToColliderList();
        mActiveTimer = THUNDER_LIGHTNING_ACTIVE_FRAMES;
        mEnding = 0;
        mImpactEmitterTimer = THUNDER_LIGHTNING_IMPACT_EMITTER_DELAY;
        mStrikeTimer = THUNDER_LIGHTNING_STRIKE_DELAY_FRAMES;
        mGrowTimer = THUNDER_LIGHTNING_GROW_DELAY_FRAMES;
        mShrinking = 0;
        StartSoundId(SE_AMB_THUNDER, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mAlwaysInView = 0;
    } else {
        u8 previousStrikeTimeout = mStrikeTimeout;
        mStrikeTimeout = 0;
        mPos.x = mOwner->mPos.x;
        if (mEnding == 0) {
            mActiveTimer--;
            if (mActiveTimer == 0) {
                mOwner->mLightningContact = 0;
                TryStopEmitInSecondManager(mFirstLightningEmitterEntry);
                TryStopEmitInSecondManager(mSecondLightningEmitterEntry);
                TryStopEmitInSecondManager(mThirdLightningEmitterEntry);
                mEnding = 1;
                mEndTimer = THUNDER_LIGHTNING_END_FRAMES;
            }
        } else {
            if (mEndTimer != 0) {
                mEndTimer--;
            }
            if (mEndTimer == THUNDER_LIGHTNING_COLLIDER_OFF_TIMER) {
                mCollider.RemoveFromColliderList();
            }
            if (mEndTimer == 0) {
                RequestEnd();
                return TRUE;
            }
        }
        if (mStrikeTimer != 0) {
            mStrikeTimer--;
        }
        if (mStrikeTimer == 0) {
            mStrikeTimeout = 1;
        }
        if (mImpactEmitterTimer != 0) {
            mImpactEmitterTimer--;
        }
        if (mImpactEmitterTimer == 0 && mEnding == 0) {
            s32 emitterWord;
            Vector impactPosition(mPos);
            emitterWord = -0xe0000;
            impactPosition.y = -0xe0000;
            mFirstImpactEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstImpactEmitterEntry, 0x14, impactPosition,
                                                                      NULL, &emitterWord, NULL, NULL);
            mSecondImpactEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondImpactEmitterEntry, 0x15, impactPosition,
                                                                       NULL, &emitterWord, NULL, NULL);
            mThirdImpactEmitterEntry = KeepOrCreateSecondEmitterEntry(mThirdImpactEmitterEntry, 0x16, impactPosition,
                                                                      NULL, &emitterWord, NULL, NULL);
        }
        mFirstLightningEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mFirstLightningEmitterEntry, 0x11, mPos, NULL, NULL, NULL, NULL);
        mSecondLightningEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mSecondLightningEmitterEntry, 0x12, mPos, NULL, NULL, NULL, NULL);
        mThirdLightningEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mThirdLightningEmitterEntry, 0x13, mPos, NULL, NULL, NULL, NULL);
        if (previousStrikeTimeout != mStrikeTimeout && mStrikeTimeout != 0) {
            StartShakeOnMatchingSlots(6, mContainingRectId);
        }
        if (mGrowTimer != 0) {
            mGrowTimer--;
        }
        if (mShrinking == 0) {
            if (mGrowTimer == 0) {
                mBarHalfHeight += 0x8000;
                if (mBarHalfHeight >= 0x30000) {
                    mBarHalfHeight = 0x40000;
                }
            }
            mBarOffsetBelow = mBarHalfHeight;
            if (mEnding != 0) {
                mShrinking = 1;
            }
        } else {
            mBarHalfHeight -= 0x8000;
            if (mBarHalfHeight <= 0x8000) {
                mBarHalfHeight = 0x8000;
            }
            mBarOffsetBelow += 0x8000;
            if (mBarOffsetBelow >= 0x70000) {
                mBarOffsetBelow = 0x70000;
            }
        }
        mColliderOffsetY = -mBarOffsetBelow;
        mColliderHalfHeight = mBarHalfHeight;
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    }
    return TRUE;
}

s32 gLightningContactSoundIdBySlot[2] = {0x80, 0x81};

s32 ThunderJugemLightning::TryInitOnCreate() {
    mContactedSlots[0] = mContactedSlots[1] = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mPos.z = 0x200000;
    mFirstLightningEmitterEntry = 0;
    mSecondLightningEmitterEntry = 0;
    mThirdLightningEmitterEntry = 0;
    mFirstImpactEmitterEntry = 0;
    mSecondImpactEmitterEntry = 0;
    mThirdImpactEmitterEntry = 0;
    mEndTimer = 0;
    mImpactEmitterTimer = 0;
    mStrikeTimeout = 0;
    mStrikeTimer = 0;
    SetCurrentFunc(&ThunderJugemLightning::AdvanceStrike, 0);
    mPendingReactions = 0;
    return 1;
}

BOOL ThunderJugemLightning::AdvanceNormalState() {
    if ((gGlobalReactionFlags & 0x100) != 0) {
        RequestEnd();
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    return TRUE;
}

s32 ThunderJugemLightning::DrawObject() {
    return 1;
}

void ThunderJugemLightning::NotifyEndRequested() {}

s32 ThunderJugemLightning::Release() {
    return 1;
}

ThunderJugemLightning *CreateThunderJugemLightningObject(Vector *position) {
    return CreateWithStartValuesAs<ThunderJugemLightning>(PROCESS_KIND_THUNDER_JUGEM_LIGHTNING, 0, position, NULL, NULL,
                                                        NULL);
}

void ThunderJugemLightning::SetOwner(ThunderJugem *owner) {
    mOwner = owner;
}

void ThunderJugemLightning::RecordContactByIndex(Collider *ownCollider, Collider *otherCollider) {
    ThunderJugemLightning *lightning = (ThunderJugemLightning *) ownCollider->mOwner;
    SlotPlayer *slotPlayer = (SlotPlayer *) otherCollider->mOwner;
    if (slotPlayer->mGroup != 1) {
        return;
    }
    s8 ownerSlot = slotPlayer->mOwnerSlot;
    if (slotPlayer->TryTakeDamage(lightning, 0, 0x4000, 0) == 0) {
        return;
    }
    if (lightning->mContactedSlots[ownerSlot] != 0) {
        return;
    }
    lightning->mContactedSlots[ownerSlot] = 1;
    Vector *playerPosition = &slotPlayer->mPos;
    lightning->mContactPositions[ownerSlot].x = playerPosition->x;
    lightning->mContactPositions[ownerSlot].y = playerPosition->y;
    lightning->mContactPositions[ownerSlot].z = 0x200000;
    lightning->mOwner->mLightningContact = 1;
    StartSoundId(gLightningContactSoundIdBySlot[ownerSlot], &lightning->mContactPositions[ownerSlot]);
}

ProcessKindRecord gThunderJugemLightningRecord = {{CreateThunderJugemLightning, 0x61, 0xfd}, 0};
const ColliderParams gThunderJugemLightningColliderParams = {
    0, -0x60000, 0x4000, 0x60000, 6, 0, 3, 0, 0, ThunderJugemLightning::RecordContactByIndex};
