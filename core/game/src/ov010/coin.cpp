#include "coop.h"  // PORT: coop
#include "ov010/coin.h"
#include "fixed12.h"
#include "ov010/rotating_platform.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "render_object_resources_5.h"
#include "ov010/slot_player.h"
#include "main/common.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mKind: how the coin was created (low nibble of the creation parameter).
#define COIN_KIND_PLACED 0
#define COIN_KIND_ANGLED 1
#define COIN_KIND_ANGLED_TRAIL 2
#define COIN_KIND_SCATTER_SLIDE 4
#define COIN_KIND_RAISED_VERTICAL 5
#define COIN_KIND_STRAIGHT 6
#define COIN_KIND_FROM_CONTENT 7
#define COIN_KIND_PLACED_WIDE 8
#define COIN_KIND_COLLECTED 9
#define COIN_KIND_FALL_SIDE 10
#define COIN_KIND_SCATTER_UP 11

// mLifeTimer starts at the lifetime; below the blink start the coin blinks, mBlinkTimer reloading each interval.
#define COIN_LIFETIME_FRAMES 0x1c2
#define COIN_BLINK_START_FRAMES 0x78
#define COIN_BLINK_INTERVAL_FRAMES 4

struct Init {
    Init() {
        const CoinFn &advanceStraightMove = &Coin::AdvanceStraightMove;
        const CoinFn &advanceDropFall = &Coin::AdvanceDropFall;
        const CoinFn &advanceMoveThenFall = &Coin::AdvanceMoveThenFall;
        const CoinFn &advanceScatterThenSlide = &Coin::AdvanceScatterThenSlide;
        const CoinFn &advanceCollectedThenAddCoin = &Coin::AdvanceCollectedThenAddCoin;
        const CoinFn &advanceFallToFacingSide = &Coin::AdvanceFallToFacingSide;
        const CoinFn &advanceScatter = &Coin::AdvanceScatter;
        const CoinFn &advanceStationary = &Coin::AdvanceStationary;
        const CoinFn &advanceUntilCreatorGone = &Coin::AdvanceUntilCreatorGone;
        const CoinFn &advanceAngledMoveWithTrail = &Coin::AdvanceAngledMoveWithTrail;
        gStationaryFuncEntry = advanceStationary;
        gScatterFuncEntry = advanceScatter;
        gScatterThenSlideFuncEntry = advanceScatterThenSlide;
        gDropFallFuncEntry = advanceDropFall;
        gStraightMoveFuncEntry = advanceStraightMove;
        gAngledMoveWithTrailFuncEntry = advanceAngledMoveWithTrail;
        gUntilCreatorGoneFuncEntry = advanceUntilCreatorGone;
        gMoveThenFallFuncEntry = advanceMoveThenFall;
        gCollectedThenAddCoinFuncEntry = advanceCollectedThenAddCoin;
        gFallToFacingSideFuncEntry = advanceFallToFacingSide;
    }
};

const s32 gScatterThresholdByLevel[3] = {0x1000, 0x3000, 0x4000};
CoinFn gAngledMoveWithTrailFuncEntry;
const s32 gScatterSubtractByLevel[3] = {0, 0x1000, 0x4000};
CoinFn gUntilCreatorGoneFuncEntry;
const s32 gTrailOffsetXByCount[3] = {0, 0x30000, 0x18000};
CoinFn gFallToFacingSideFuncEntry;
const s32 gTrailOffsetYByCount[3] = {0, 0, 0x10000};
const s32 gScatterVelocityYByRandom[8] = {0x3800, 0x4000, 0x2800, 0x3000, 0x2000, 0x2c00, 0x3400, 0x3c00};
const TileBoundsRecord gCoinSideBounds = {0, 0x8000, 0x8000};
CoinFn gScatterFuncEntry;
const s32 gLandingVelocityY[4] = {0, 0x2000, 0x1000, 0};
CoinFn gScatterThenSlideFuncEntry;
const s32 gScatterMaskByLevel[3] = {0x1fff, 0x3fff, 0x7fff};
const s32 gSideVelocityXByFacing[2] = {0x1000, -4096};
CoinFn gStraightMoveFuncEntry;
const s16 gMoveAngleByIndex[4] = {0, 0x1000, 0x2000, 0};
BoundsRecord gCoinBoundsRecord = {-0x8000, 0x10000, 0x8000, 0, NULL, (BoundsContactFn) Coin::TakeOnUndersideContact,
                                  NULL};
const s32 gSlideSpeedBySlope[5] = {0x800, 0x600, 0x400, 0x200, 0};
CoinFn gMoveThenFallFuncEntry;
const TileBoundsRecord gCoinTopBounds = {0, 0, 0};
CoinFn gStationaryFuncEntry;
const s32 gContentVelocityX[5] = {-1365, -768, 0, 0x300, 0x555};
CoinFn gCollectedThenAddCoinFuncEntry;
const s32 gDropVelocityXByFacing[2] = {0x555, -1365};
const s32 gContentVelocityY[5] = {0x555, 0x6aa, 0x800, 0x6aa, 0x555};
const s32 gStraightVelocityXByFacing[2] = {0x1800, -6144};
ProcessKindRecord gCoinRecord = {{CreateCoin, 0x42, 0x9e}, 0};
CoinFn gDropFallFuncEntry;
const TileBoundsRecord gCoinUndersideBounds = {0, 0, 0x10000};

static Init sInit;

Process *CreateCoin(void) {
    return new Coin();
}

BOOL Coin::SetCurrentFunc(CoinFn *newFuncEntry) {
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

void Coin::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gStationaryFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Coin::TakeOnUndersideContact(Coin *self, ReactiveObject *other) {
    BOOL isGroupTwo = other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (isGroupTwo) {
        u16 otherKind = other->mKindNumber;
        if (otherKind == 0xf0 || otherKind == 0xf1 || otherKind == 0xbc) {
            if (self->mSkipBlockBump == 0) {
                s8 slot = other->mOwnerSlot;
                if (slot >= 2) {
                    slot = GetCurrentSlotObject()->mOwnerSlot;
                }
                self->mSlotIndex = slot;
                self->SetCurrentFunc(&gCollectedThenAddCoinFuncEntry);
                StartSoundId(SE_OBJ_GET_COIN, &self->mPos);
                self->mBounds.mScanFlags |= BOUNDS_SCAN_FLAG_COIN_COLLECTED;
            }
        }
    }
}

BOOL Coin::TryEndIfCollected() {
    if (mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_COIN_COLLECTED) {
        if (mKind == COIN_KIND_PLACED) {
            gTileMapView->MarkTileChanged(mTilePos.x >> 12, -(mTilePos.y >> 12));
        }
        this->RequestEnd();
        return TRUE;
    }
    mBounds.AddToList();
    return FALSE;
}

s32 Coin::ReactToHazard() {
    s32 slot = mOwnerSlot;
    if (slot >= 2) {
        slot = GetCurrentSlotObject()->mOwnerSlot;
    }
    TryAddCoin(slot);
    if (coop_rules_slots() == 1) {
        AddScore(slot, 100);
    } else {
        s32 coinIndex = GetCoinCount(slot) - 1;
        if (coinIndex < 0) {
            coinIndex = 7;
        }
        AddCoinTransient(&mPos, coinIndex, slot);
    }
    StartSoundId(SE_OBJ_GET_COIN, &mPos);
    this->RequestEnd();
}

void Coin::AdvanceLifeTimerAndBlink() {
    if (mLifeTimer != 0) {
        mLifeTimer -= 1;
    }
    if (mLifeTimer >= COIN_BLINK_START_FRAMES) {
        return;
    }
    if (mLifeTimer == 0) {
        this->RequestEnd();
        return;
    }
    if (mBlinkTimer != 0) {
        mBlinkTimer -= 1;
    } else {
        mBlinkTimer = COIN_BLINK_INTERVAL_FRAMES;
        mHidden ^= 1;
    }
}

void Coin::AdvanceDrawFrameAndFlicker() {
    if (mDrawFrameTimer != 0) {
        mDrawFrameTimer -= 1;
    }
    if (mDrawFrameTimer == 0) {
        mDrawFrameIndex = (mDrawFrameIndex + 1) & 3;
        mDrawFrameTimer = 8;
    }
    mFlickerIndex ^= 1;
}

void Coin::AdvancePulseScale() {
    if (mPulseGrowing == 0) {
        mPulseScale.mX -= 0x80;
        if (mPulseScale.mX <= COIN_PULSE_SCALE_MIN) {
            mPulseScale.mX = COIN_PULSE_SCALE_MIN;
            mPulseGrowing ^= 1;
        }
        mPulseScale.mY = mPulseScale.mX;
    } else {
        mPulseScale.mX += 0x80;
        if (mPulseScale.mX >= COIN_PULSE_SCALE_MAX) {
            mPulseScale.mX = COIN_PULSE_SCALE_MAX;
            mPulseGrowing ^= 1;
        }
        mPulseScale.mY = mPulseScale.mX;
    }
}

void Coin::AdvanceExtraScale() {
    if (mExtraScaleEnabled == 0) {
        return;
    }
    mExtraScalePerCall += 16;
    if (mExtraScalePerCall >= 64) {
        mExtraScalePerCall = 64;
    }
    if (mExtraScaleState == 0) {
        mExtraScale.mY += mExtraScalePerCall;
        if (mExtraScale.mY >= COIN_EXTRA_SCALE_MAX) {
            mExtraScaleState = (mExtraScaleState + 1) & 3;
            mExtraScalePerCall = 0;
        }
    } else if (mExtraScaleState == 1) {
        mExtraScale.mY -= mExtraScalePerCall;
        if (mExtraScale.mY <= COIN_EXTRA_SCALE_MIN) {
            mExtraScaleState = (mExtraScaleState + 1) & 3;
            mExtraScalePerCall = 0;
        }
    } else if (mExtraScaleState == 2) {
        mExtraScale.mX += mExtraScalePerCall;
        if (mExtraScale.mX >= COIN_EXTRA_SCALE_MAX) {
            mExtraScaleState = (mExtraScaleState + 1) & 3;
            mExtraScalePerCall = 0;
        }
    } else {
        mExtraScale.mX -= mExtraScalePerCall;
        if (mExtraScale.mX <= COIN_EXTRA_SCALE_MIN) {
            mExtraScaleState = (mExtraScaleState + 1) & 3;
            mExtraScalePerCall = 0;
        }
    }
}

BOOL Coin::AdvanceStationary() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        TryEndIfCollected();
        if (mFallSlowed != 0) {
            AdvancePulseScale();
        }
        if (coop_rules_slots() != 2) {
            s32 slot = gCurrentSlot;
            if (gSurfaceInitValueBySlot[slot] == 2) {
                if (gSurfaceHeights[slot] >= mPos.y) {
                    Vector centerPos(mPos);
                    Vector &centerOffset = mCenterOffset;
                    centerPos += centerOffset;
                    centerPos.y += 0x8000;
                    mDefeated = 1;
                    CreateEmitters121And122At(centerPos);
                    mBounds.RemoveFromList();
                    RequestEndAndAdjustEntry(1);
                }
            }
        }
    }
    return TRUE;
}

BOOL Coin::AdvanceScatter() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mTargetVelocity.x = 0x4000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x280;
        if (mKind == COIN_KIND_RAISED_VERTICAL) {
            mVelocity.x = 0;
            mVelocity.y = 0x3000;
            mVelocity.z = 0;
        } else {
            u32 randomBits = AdvanceRandomAndSetCallerWrapper();
            u32 horizontalSpeed = mScatterMask & (randomBits >> 16);
            if (horizontalSpeed >= mScatterThreshold) {
                horizontalSpeed -= mScatterSubtract;
            }
            u32 randomHigh = randomBits >> 16;
            if (randomHigh & 1) {
                horizontalSpeed = -horizontalSpeed;
            }
            if (mKind == COIN_KIND_SCATTER_UP) {
                mVelocity.x = horizontalSpeed;
                mVelocity.y = gScatterVelocityYByRandom[(randomHigh >> 4) & 7] + 0x2000;
                mVelocity.z = 0;
            } else {
                mVelocity.x = horizontalSpeed;
                mVelocity.y = gScatterVelocityYByRandom[(randomHigh >> 4) & 7] + 0x1000;
                mVelocity.z = 0;
            }
        }
        mMainTileContact.SetBoundsFromObject(this, &gCoinTopBounds, &gCoinUndersideBounds, &gCoinSideBounds, NULL);
        mLandingCount = 0;
        mFlags |= 4;
    } else if (funcStep != FUNC_STEP_EXIT) {
        BOOL isRising = FALSE;
        if (mLandingCount == 0) {
            isRising = mVelocity.y > 0;
        }
        if (isRising == 0) {
            if (TryEndIfCollected()) {
                return TRUE;
            }
        }
        this->AdvanceVelocityY();
        this->AdvancePositionByAngle();
        if (this->RefreshSurfaceVelocity()) {
            mVelocity.y = 0;
            if (mLandingCount < 3) {
                mLandingCount += 1;
                if (mLandingCount == 1) {
                    StartSoundId(SE_OBJ_COIN_BOUND, &mPos);
                }
                mVelocity.y = gLandingVelocityY[mLandingCount];
            } else {
                mVelocity.x = 0;
            }
        }
        if (mMainTileContact.RefreshContactFlags(0)) {
            mVelocity.y = -0x2000;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0)) {
            mVelocity.x = -mVelocity.x;
        }
        RefreshFallSlowdownAndAddRipple(-0x280);
        AdvanceLifeTimerAndBlink();
    }
    return TRUE;
}

BOOL Coin::AdvanceScatterThenSlide() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mTargetVelocity.x = 0x4000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x280;
        u32 randomBits = AdvanceRandomAndSetCallerWrapper();
        u32 horizontalSpeed = mScatterMask & (randomBits >> 16);
        if (horizontalSpeed >= mScatterThreshold) {
            horizontalSpeed -= mScatterSubtract;
        }
        if ((randomBits >> 16) & 1) {
            horizontalSpeed = -horizontalSpeed;
        }
        mVelocity.x = horizontalSpeed;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mSpeedPerCall = 0;
        mMainTileContact.SetBoundsFromObject(this, &gCoinTopBounds, NULL, &gCoinSideBounds, NULL);
        mLandingCount = 0;
        mFlags |= 4;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEndIfCollected()) {
            return TRUE;
        }
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        s32 surfaceFlags = RefreshSurfaceVelocity();
        if (surfaceFlags) {
            mVelocity.y = 0;
            u16 landingCountCopy = mLandingCount;
            if (landingCountCopy < 3) {
                mLandingCount = landingCountCopy + 1;
                if (mLandingCount == 1) {
                    StartSoundId(SE_OBJ_COIN_BOUND, &mPos);
                }
                mVelocity.y = gLandingVelocityY[mLandingCount];
                mVelocity.x = mVelocity.x >> 1;
            } else if (landingCountCopy == 3) {
                mLandingCount = landingCountCopy + 1;
                mVelocity.x = 0;
            } else {
                s16 slopeAngle;
                if (surfaceFlags & 0x400) {
                    slopeAngle = mMainLineAttachment.mAngle;
                } else {
                    slopeAngle = mMainTileContact.mSlopeAngle;
                }
                u16 slopeClass = slopeAngle < 0 ? (s16) -slopeAngle : slopeAngle;
                if (slopeClass >= 0x2d16) {
                    slopeClass = 0;
                } else if (slopeClass >= 0x2000) {
                    slopeClass = 1;
                } else if (slopeClass >= 0x12ea) {
                    slopeClass = 2;
                } else if (slopeClass >= 0x9fb) {
                    slopeClass = 3;
                } else {
                    slopeClass = 4;
                }
                if (slopeAngle < 0) {
                    mSpeedPerCall = 0x100;
                    mTargetVelocity.x = gSlideSpeedBySlope[slopeClass];
                } else {
                    mSpeedPerCall = 0x100;
                    mTargetVelocity.x = -gSlideSpeedBySlope[slopeClass];
                }
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0)) {
            mVelocity.x = -mVelocity.x;
        }
        RefreshFallSlowdownAndAddRipple(-0x280);
        AdvanceLifeTimerAndBlink();
    }
    return TRUE;
}

BOOL Coin::AdvanceDropFall() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mTargetVelocity.x = 0x4000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x280;
        mMainTileContact.SetBoundsFromObject(this, &gCoinTopBounds, NULL, &gCoinSideBounds, NULL);
        mFlags |= 4;
        mLandingCount = 0;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEndIfCollected()) {
            return TRUE;
        }
        this->AdvanceVelocityY();
        this->AdvancePositionByAngle();
        if (this->RefreshSurfaceVelocity()) {
            mVelocity.y = 0;
            if (mLandingCount < 3) {
                mLandingCount += 1;
                if (mLandingCount == 1) {
                    StartSoundId(SE_OBJ_COIN_BOUND, &mPos);
                }
                mVelocity.y = gLandingVelocityY[mLandingCount];
                mVelocity.x = mVelocity.x >> 1;
            } else {
                mVelocity.x = 0;
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0)) {
            mVelocity.x = -mVelocity.x;
        }
        RefreshFallSlowdownAndAddRipple(-0x280);
        AdvanceLifeTimerAndBlink();
    }
    return TRUE;
}

BOOL Coin::AdvanceStraightMove() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        TryEndIfCollected();
        this->AdvancePosByVelocity();
        AdvancePulseScale();
    }
    return TRUE;
}

BOOL Coin::AdvanceAngledMoveWithTrail() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mVelocity.x = MUL_FIXED12_ROUNDED(FX_SinCosTable_[((gMoveAngleByIndex[mAngleIndex] >> 4) * 2) + 1], 0x800);
        mVelocity.y = -MUL_FIXED12_ROUNDED(FX_SinIdx(gMoveAngleByIndex[mAngleIndex]), 0x800);
        if (mFacing != FACING_RIGHT) {
            mVelocity.x = -mVelocity.x;
        }
        mTrailPos.x = mPos.x;
        mTrailPos.y = mPos.y;
        mTrailPos.z = mPos.z;
        mTrailPos.x -= 0x8000;
        mTrailPos.y += 0x10000;
    } else if (funcStep != FUNC_STEP_EXIT) {
        TryEndIfCollected();
        this->AdvancePosByVelocity();
        AdvancePulseScale();
        if (mTrailRemaining != 0) {
            Vector trailPos;
            s32 trailHorizontal = mTrailPos.x;
            trailPos.x = trailHorizontal;
            trailPos.y = mTrailPos.y;
            trailPos.z = mTrailPos.z;
            if (mFacing != FACING_RIGHT) {
                trailPos.x = trailHorizontal + gTrailOffsetXByCount[mTrailRemaining];
            } else {
                trailPos.x = trailHorizontal - gTrailOffsetXByCount[mTrailRemaining];
            }
            trailPos.y += gTrailOffsetYByCount[mTrailRemaining];
            CreateWithStartValues(PROCESS_KIND_COIN, ((mTrailRemaining - 1) << 8) | 1, &trailPos, NULL, NULL, NULL);
            mTrailRemaining -= 1;
        }
    }
    return TRUE;
}

BOOL Coin::AdvanceUntilCreatorGone() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (FindObjectById(mCreatorId) == NULL) {
            SetCurrentFunc(&gMoveThenFallFuncEntry);
        }
    }
    return TRUE;
}

BOOL Coin::AdvanceMoveThenFall() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mVisible = 1;
        mMoveTimer = 32;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_COIN_COLLECTED) {
            this->RequestEnd();
            return TRUE;
        }
        this->AdvancePosByVelocity();
        if (mMoveTimer != 0) {
            mMoveTimer -= 1;
        } else {
            mBounds.AddToList();
            this->RefreshFallSlowdownAndAddRipple(-0x300);
        }
        if (mMoveTimer == 1) {
            mFallSlowed = 1;
            mUnk_3ea = 0;
        }
        AdvancePulseScale();
    }
    return TRUE;
}

BOOL Coin::AdvanceCollectedThenAddCoin() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mEndDelayTimer = 28;
        mTargetVelocity.x = 0x1000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
        mVelocity.y = 0x3000;
        mKind = COIN_KIND_COLLECTED;
    } else if (funcStep != FUNC_STEP_EXIT) {
        this->AdvanceVelocityY();
        this->AdvancePositionByAngle();
        if (mDrawFrameTimer != 0) {
            mDrawFrameTimer -= 1;
        }
        if (mDrawFrameTimer == 0) {
            mDrawFrameIndex = (mDrawFrameIndex + 1) & 3;
            mDrawFrameTimer = 3;
        }
        if (mEndDelayTimer != 0) {
            mEndDelayTimer -= 1;
        } else {
            TryAddCoin(mSlotIndex);
            if (coop_rules_slots() == 1) {
                this->AddScoreAtOffsetUnlessTwoSlots(0, 0, 0, mSlotIndex);
            } else {
                s32 coinIndex = GetCoinCount(mSlotIndex) - 1;
                if (coinIndex < 0) {
                    coinIndex = 7;
                }
                AddCoinTransient(&mPos, coinIndex, mSlotIndex);
            }
            this->AddTransientAtOffsetToPool(0, 0, 2);
            this->RequestEnd();
        }
    }
    return TRUE;
}

BOOL Coin::AdvanceFallToFacingSide() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mTargetVelocity.x = 0x4000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x280;
        mVelocity.x = gSideVelocityXByFacing[mFacing];
        mVelocity.y = 0x3400;
        mVelocity.z = 0;
        mMainTileContact.SetBoundsFromObject(this, &gCoinTopBounds, &gCoinUndersideBounds, &gCoinSideBounds, NULL);
        mLandingCount = 0;
        mCollisionActive = 0;
        mCollisionTimer = 6;
        mFlags |= 4;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEndIfCollected()) {
            return TRUE;
        }
        this->AdvanceVelocityY();
        this->AdvancePositionByAngle();
        if (mCollisionActive == 0) {
            if (mCollisionTimer != 0) {
                mCollisionTimer -= 1;
            }
            if (mCollisionTimer == 0) {
                mCollisionActive = 1;
            }
        }
        if (mCollisionActive != 0) {
            if (this->RefreshSurfaceVelocity()) {
                mVelocity.y = 0;
                if (mLandingCount < 3) {
                    mLandingCount += 1;
                    if (mLandingCount == 1) {
                        StartSoundId(SE_OBJ_COIN_BOUND, &mPos);
                    }
                    mVelocity.y = gLandingVelocityY[mLandingCount];
                } else {
                    mVelocity.x = 0;
                }
            }
            if (mMainTileContact.RefreshContactFlags(0)) {
                mVelocity.y = -0x2000;
            }
            if (mMainTileContact.RefreshSideContactFlags(NULL, 0)) {
                mVelocity.x = -mVelocity.x;
            }
            this->RefreshFallSlowdownAndAddRipple(-0x280);
        }
        AdvanceLifeTimerAndBlink();
    }
    return TRUE;
}

void Coin::InitPulseAndExtraScale() {
    mExtraScaleEnabled = 1;
    mDrawPulsed = 1;
    mSkipBlockBump = 1;
    mPulseGrowing = 0;
    mExtraScalePerCall = 0;
    mPulseScale.mX = COIN_PULSE_SCALE_MAX;
    mPulseScale.mY = COIN_PULSE_SCALE_MAX;
    mExtraScale.mX = COIN_EXTRA_SCALE_MIN;
    mExtraScale.mY = COIN_EXTRA_SCALE_MIN;
    mExtraScaleState = (((AdvanceRandomAndSetCaller() & 0x7fff) << 1) >> 15) << 1;
}

s32 Coin::TryInitOnCreate() {
    mTilePos.x = mPos.x;
    mTilePos.y = mPos.y;
    mTilePos.z = mPos.z;
    mPos.x = mPos.x + 0x8000;
    mPos.y = mPos.y - 0x10000;
    u32 initWord = mCreationParam;
    mKind = initWord & 0xf;
    mFacing = (initWord >> 28) & 0xf;
    mDepthIndex = 0;
    if (mKind == COIN_KIND_PLACED) {
        mDepthIndex = (initWord >> 8) & 0xf;
    }
    mAngleIndex = (initWord >> 8) & 0xf;
    mLifeTimer = COIN_LIFETIME_FRAMES;
    mBlinkTimer = COIN_BLINK_INTERVAL_FRAMES;
    mHidden = 0;
    mUnk_3ea = 0;
    mDrawPulsed = 0;
    mExtraScaleEnabled = 0;
    mTrailRemaining = 0;
    mSlotIndex = 0;
    mSkipBlockBump = 0;
    mFlickerIndex = 0;
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mPendingReactions = mPendingReactions & ~6;
    mBounds.InitFromRecord(this, &gCoinBoundsRecord, 0x20000, 0, NULL);
    if (mDepthIndex != 0) {
        mBounds.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
    } else {
        mBounds.mDepthFilter = 0;
    }
    RefreshFallSlowdownAndAddRipple(-0x280);
    if (mKind == COIN_KIND_PLACED) {
        if ((initWord >> 20) & 0xf) {
            mPos.y = mPos.y - 0x8000;
        }
        if ((initWord >> 24) & 0xf) {
            mPos.x = mPos.x + 0x8000;
        }
        if (mFallSlowed != 0) {
            mDrawPulsed = 1;
            mPulseGrowing = 0;
            mPulseScale.mX = COIN_PULSE_SCALE_MAX;
            mPulseScale.mY = COIN_PULSE_SCALE_MAX;
        }
        s32 tileRow = mTilePos.y;
        s32 tileColumn = mTilePos.x;
        if (gTileMapView->IsTileChanged(tileColumn >> 12, -(tileRow >> 12)) != 0) {
            *gLastEntryFlagsPointer = *gLastEntryFlagsPointer | 1;
            return 0;
        }
        SetCurrentFunc(&gStationaryFuncEntry);
        return 1;
    } else if (mKind == COIN_KIND_PLACED_WIDE) {
        SetCurrentFunc(&gStationaryFuncEntry);
        InitPulseAndExtraScale();
        mExtraScaleEnabled = 0;
    } else if (mKind == COIN_KIND_ANGLED) {
        InitPulseAndExtraScale();
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        SetCurrentFunc(&gAngledMoveWithTrailFuncEntry);
    } else if (mKind == COIN_KIND_ANGLED_TRAIL) {
        InitPulseAndExtraScale();
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mAngleIndex = 2;
        mTrailRemaining = 2;
        SetCurrentFunc(&gAngledMoveWithTrailFuncEntry);
    } else if (mKind == COIN_KIND_SCATTER_SLIDE) {
        u32 levelIndex = (initWord >> 4) & 0xf;
        mScatterMask = gScatterMaskByLevel[levelIndex];
        mScatterThreshold = gScatterThresholdByLevel[levelIndex];
        mScatterSubtract = gScatterSubtractByLevel[levelIndex];
        SetCurrentFunc(&gScatterThenSlideFuncEntry);
    } else if (mKind == COIN_KIND_STRAIGHT) {
        InitPulseAndExtraScale();
        mExtraScaleEnabled = 0;
        mVelocity.x = gStraightVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetCurrentFunc(&gStraightMoveFuncEntry);
    } else if (mKind == COIN_KIND_FROM_CONTENT) {
        InitPulseAndExtraScale();
        u32 contentIndex = (initWord >> 4) & 0xf;
        mExtraScaleEnabled = 0;
        mVelocity.x = gContentVelocityX[contentIndex];
        mVelocity.y = gContentVelocityY[contentIndex];
        mVisible = 0;
        mFallSlowed = 0;
        mUnk_3ea = 1;
        SetCurrentFunc(&gUntilCreatorGoneFuncEntry);
    } else if (mKind == COIN_KIND_COLLECTED) {
        mSlotIndex = (initWord >> 12) & 0xf;
        if (mSlotIndex >= 2) {
            mSlotIndex = GetCurrentSlotObject()->mOwnerSlot;
        }
        SetCurrentFunc(&gCollectedThenAddCoinFuncEntry);
        StartSoundId(SE_OBJ_GET_COIN, &mPos);
        Coin::DrawObject();
    } else if (mKind == COIN_KIND_FALL_SIDE) {
        SetCurrentFunc(&gFallToFacingSideFuncEntry);
        Coin::DrawObject();
    } else if (mKind == COIN_KIND_SCATTER_UP) {
        mPos.y = mPos.y + 0x11000;
        mScatterMask = 0xfff;
        mScatterThreshold = 0x1000;
        mScatterSubtract = 0;
        SetCurrentFunc(&gScatterFuncEntry);
    } else {
        if (mKind == COIN_KIND_RAISED_VERTICAL) {
            mPos.y = mPos.y + 0x11000;
        }
        mScatterMask = 0xfff;
        mScatterThreshold = 0x1000;
        mScatterSubtract = 0;
        SetCurrentFunc(&gScatterFuncEntry);
    }
    if (mKind == COIN_KIND_STRAIGHT) {
        mEndBoundsSize.mX = 0xc0;
        mEndBoundsSize.mY = 0x40;
        mViewBoundsSize.mX = 0xc0;
        mViewBoundsSize.mY = 0x40;
    } else if (mKind == COIN_KIND_PLACED_WIDE) {
        mEndBoundsSize.mX = 0x140;
        mEndBoundsSize.mY = 0x40;
        mViewBoundsSize.mX = 0x140;
        mViewBoundsSize.mY = 0x40;
    } else {
        mEndBoundsSize.mX = 0x80;
        mEndBoundsSize.mY = 0x40;
        mViewBoundsSize.mX = 0x80;
        mViewBoundsSize.mY = 0x40;
    }
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    return 1;
}

s32 Coin::Release() {
    mBounds.RemoveFromList();
    return 1;
}

void Coin::RequestEndOnEvent(SlotPlayer *taker) {
    Vector &centerOffset = mCenterOffset;
    Vector centerPos(mPos);
    AddScoreAtOffsetUnlessTwoSlots(0, 0, 0x18000, taker->mOwnerSlot);
    TryAddCoin(taker->mOwnerSlot);
    centerPos += centerOffset;
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    RequestEndAndAdjustEntry(1);
}

BOOL Coin::AdvanceNormalState() {
    mBounds.RemoveFromList();
    AdvanceCurrentFuncOrDefault();
    if (mKind - 1 <= 1u) {
        if (IsOutsideView() == 0) {
            mDefeated = 1;
        }
    }
    AdvanceDrawFrameAndFlicker();
    AdvanceExtraScale();
    this->RequestEndIfOutOfBounds(0);
    mBounds.RefreshBounds();
    return TRUE;
}

void Coin::DrawExtraEntry() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[mFlickerIndex + 21], mPos.x, mPos.y + 0x8000, 0, 0, 3,
                              &mExtraScale, 0, NULL, 0);
}

s32 Coin::DrawObject() {
    if (mHidden != 0) {
        return 1;
    }
    if (mDrawPulsed != 0) {
        if (mExtraScaleEnabled == 0) {
            u8 pulseOamFlags = this->ComputeStateDrawFlags(0);
            AddMainOamEntriesScrolled(gFileTableSlot9Tables5[mDrawFrameIndex + 15], mPos.x, mPos.y + 0x8000,
                                      pulseOamFlags, 0, 3, &mPulseScale, 0, NULL, 0);
        } else {
            if (mFlickerIndex != 0) {
                DrawExtraEntry();
            }
            AddMainOamEntriesScrolled(gFileTableSlot9Tables5[mDrawFrameIndex + 15], mPos.x, mPos.y + 0x8000, 0, 0, 3,
                                      NULL, 0, NULL, 0);
            if (mFlickerIndex == 0) {
                DrawExtraEntry();
            }
        }
    } else {
        u8 frameIndex;
        if (mKind == COIN_KIND_PLACED) {
            frameIndex = gCycleFrameIndex;
        } else {
            frameIndex = mDrawFrameIndex;
        }
        u8 oamFlags = this->ComputeStateDrawFlags(0);
        if (mKind == COIN_KIND_PLACED) {
            if (mDepthIndex != 0) {
                oamFlags = 32;
            }
        }
        AddMainOamEntriesScrolled(gFileTableSlot9Tables5[frameIndex + 15], mPos.x, mPos.y + 0x8000, oamFlags, 0, 3,
                                  NULL, 0, NULL, 0);
        if (gWrapLevel == 1) {
            Vector wrappedPos(mPos);
            BOOL isWrapped = FALSE;
            if (wrappedPos.x < 0x8000) {
                isWrapped = TRUE;
                wrappedPos.x += 0x100000;
            } else if (wrappedPos.x > 0xf8000) {
                wrappedPos.x -= 0x100000;
                isWrapped = TRUE;
            }
            if (isWrapped) {
                AddMainOamEntriesScrolled(gFileTableSlot9Tables5[frameIndex + 15], wrappedPos.x, wrappedPos.y + 0x8000,
                                          oamFlags, 0, 3, NULL, 0, NULL, 2);
            }
        }
    }
    return 1;
}

void Coin::AdvanceVisualsAfterMove() {}

void Coin::SetCreatorId(s32 creatorId) {
    mCreatorId = creatorId;
}

void Coin::StartDropFall(s32 facing, u8 unusedIndex) {
    BOOL isDropFalling = mCurrentFuncEntry == &gDropFallFuncEntry;
    if (isDropFalling) {
        return;
    }
    SetCurrentFunc(&gDropFallFuncEntry);
    mVelocity.x = gDropVelocityXByFacing[facing];
    mVelocity.y = 0;
}
