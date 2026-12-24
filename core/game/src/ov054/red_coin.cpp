#include "coop.h"  // PORT: coop
#include "ov054/course_intro_screen.h"
#include "main/smoothed_value.h"
#include "main/common.h"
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
#include "ov011/file_table_slot_entry_tables.h"
#include "ov054/course_intro_digit_oam_entries.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mStep in AdvanceJumpAndPulse.
#define RED_COIN_JUMP_STEP_ARC 0
#define RED_COIN_JUMP_STEP_WAIT_AFTER_ARC 1
#define RED_COIN_JUMP_STEP_PULSE_IN_PLACE 2

// Frames mTimer waits after the arc, and frames mSequenceTimer shows each image of the sequence.
#define RED_COIN_AFTER_ARC_WAIT_FRAMES 8
#define RED_COIN_SEQUENCE_IMAGE_FRAMES 5

RedCoinFn gRedCoinUntilFlagSetFuncEntry = &RedCoin::AdvanceUntilFlagSet;
RedCoinFn gRedCoinDefaultFuncEntry = &RedCoin::AdvanceCollectUntilFlagClear;
RedCoinFn gRedCoinJumpAndPulseFuncEntry = &RedCoin::AdvanceJumpAndPulse;

BoundsRecord gRedCoinBoundsRecord = {-0x8000, 0x10000, 0x8000, 0, NULL, NULL, NULL};
ProcessKindRecord gRedCoinRecord = {{CreateRedCoin, 0x50, 0x5f}, 0};

const u16 gRedCoinImageSequence[4] = {0, 1, 0xe, 1};
const u32 gRedCoinContentKinds[3] = {0x1088, 0x1089, 0x1087};

inline ModelObject::~ModelObject() {}

Process *CreateRedCoin(void) {
    return new RedCoin;
}

BOOL RedCoin::SetCurrentFunc(RedCoinFn *newFuncEntry) {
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

void RedCoin::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gRedCoinDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL RedCoin::TryCollectOnContact() {
    if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_COIN_COLLECTED) != 0) {
        TryAddCoin(GetCurrentSlotObject()->mOwnerSlot);
        gRedCoinCounts[mCounterIndex] = gRedCoinCounts[mCounterIndex] + 1;
        Vector emitterPos(mPos.x, mPos.y + 0x8000, 0x200000);
        CreateEmitterAt(0xea, &emitterPos);
        mCollectedCount = gRedCoinCounts[mCounterIndex];
        if (mCollectedCount >= 8) {
            mCollectedCount = 8;
        }
        StartSoundIdWithVolume(SE_OBJ_GET_RED_COIN, &mPos, (u8) mCollectedCount);
        if (gRedCoinCounts[mCounterIndex] >= 8) {
            gRedCoinCounts[mCounterIndex] = 0;
        }
        SetCurrentFunc(&gRedCoinJumpAndPulseFuncEntry);
        return TRUE;
    }
    mBounds.AddToList();
    return FALSE;
}

void RedCoin::CreateContentByPower() {
    Vector position(0, 0, 0);
    SlotPlayer *firstPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    Vector *playerPosPtr = &firstPlayer->mPos;
    Vector playerPos = *playerPosPtr;
    position.x = playerPos.x & gWrapMask;
    position.y = -0x2000 - gViewTop[0];
    s32 powerClass;
    s8 power = firstPlayer->mPower;
    if (power == 0 || power == 4) {
        powerClass = 0;
    } else if (power == 1) {
        powerClass = 1;
    } else {
        powerClass = 2;
    }
    if (powerClass == 2) {
        StartSoundId(SE_SYS_STOCK_ITEM_USE, &mPos);
    }
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, gRedCoinContentKinds[powerClass], &position, NULL, NULL, NULL);
}

BOOL RedCoin::AdvanceUntilFlagSet() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((mFlagMask & gFlags) != 0) {
            mIsEnabled = 1;
            SetCurrentFunc(&gRedCoinDefaultFuncEntry);
        }
    }
    return TRUE;
}

BOOL RedCoin::AdvanceCollectUntilFlagClear() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (TryCollectOnContact() == 0) {
            if ((mFlagMask & gFlags) == 0) {
                gRedCoinCounts[mCounterIndex] = 0;
                mIsEnabled = 0;
                SetCurrentFunc(&gRedCoinUntilFlagSetFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL RedCoin::AdvanceJumpAndPulse() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mStep = RED_COIN_JUMP_STEP_ARC;
        mTimer = 0;
        mIsShrinking = 0;
        mPulseCount = 0;
        mTargetVelocity.y = -0x4000;
        mVerticalAcceleration = -0x300;
        mVelocity.y = 0x3000;
        mDrawScale.mX = 0x1000;
        mDrawScale.mY = 0x1000;
        mSequenceTimer = RED_COIN_SEQUENCE_IMAGE_FRAMES;
        mSequenceIndex = 0;
        mImageIndex = 0;
        mEndBoundsSize.mX = 0x10;
        mEndBoundsSize.mY = 0x10;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0x10;
        mViewBoundsSize.mX = 0x20;
        mViewBoundsSize.mY = 0x20;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mStep == RED_COIN_JUMP_STEP_ARC) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mVelocity.y <= -0x1800) {
                mTimer = RED_COIN_AFTER_ARC_WAIT_FRAMES;
                mStep = RED_COIN_JUMP_STEP_WAIT_AFTER_ARC;
            }
        } else if (mStep == RED_COIN_JUMP_STEP_WAIT_AFTER_ARC) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer == 0) {
                if (mCollectedCount == 8) {
                    mStep = RED_COIN_JUMP_STEP_PULSE_IN_PLACE;
                } else {
                    this->RequestEnd();
                }
            }
        }
        if (mCollectedCount == 8) {
            if (mIsShrinking == 0) {
                mDrawScale.mX += 0x8f;
                if (mDrawScale.mX >= 0x1664) {
                    mDrawScale.mX = 0x1664;
                    mIsShrinking = 1;
                    if (mPulseCount == 1) {
                        CreateContentByPower();
                    }
                }
            } else {
                mDrawScale.mX -= 0x8f;
                if (mDrawScale.mX <= 0x1000) {
                    mDrawScale.mX = 0x1000;
                    mIsShrinking = 0;
                    mPulseCount = mPulseCount + 1;
                    if (mPulseCount >= 4) {
                        this->RequestEnd();
                    }
                }
            }
            mDrawScale.mY = mDrawScale.mX;
            if (mSequenceTimer != 0) {
                mSequenceTimer = mSequenceTimer - 1;
            }
            if (mSequenceTimer == 0) {
                mSequenceTimer = RED_COIN_SEQUENCE_IMAGE_FRAMES;
                mSequenceIndex = mSequenceIndex + 1;
                if (mSequenceIndex >= 4) {
                    mSequenceIndex = 0;
                }
                mImageIndex = gRedCoinImageSequence[mSequenceIndex];
            }
        }
    }
    return TRUE;
}

s32 RedCoin::TryInitOnCreate() {
    mParameter = mCreationParam;
    mCounterIndex = mParameter & 0xf;
    mCollectedCount = 0;
    mBounds.InitFromRecord(this, &gRedCoinBoundsRecord, 0x20002, 0, NULL);
    mBounds.AddToList();
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mAlpha = 0xff;
    mUnk_49c = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x10;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x10;
    if ((gCreationFlagMask & gFlags) == 0) {
        mIsEnabled = 0;
        SetCurrentFunc(&gRedCoinUntilFlagSetFuncEntry);
    } else {
        mIsEnabled = 1;
        SetCurrentFunc(&gRedCoinDefaultFuncEntry);
    }
    return TRUE;
}

s32 RedCoin::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}

BOOL RedCoin::AdvanceNormalState() {
    mBounds.RemoveFromList();
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    if (mIsEnabled != 0) {
        mBounds.RefreshBounds();
    }
    return TRUE;
}

s32 RedCoin::DrawObject() {
    u16 collectedCount = mCollectedCount;
    if (collectedCount != 0) {
        AddMainOamEntriesScrolled(gFileTableSlot9Tables8[collectedCount - 1], mPos.x, mPos.y + 0x8000, 0, mImageIndex,
                                  3, &mDrawScale, 0, NULL, 0);
    } else {
        if (mIsEnabled == 0) {
            return TRUE;
        }
        u8 cycleFrame = gCycleFrameIndex;
        u8 drawFlags = ComputeStateDrawFlags(0);
        AddMainOamEntriesScrolled(gFileTableSlot9Tables5[cycleFrame + 15], mPos.x, mPos.y + 0x8000, drawFlags, 1, 3,
                                  NULL, 0, NULL, 0);
    }
    return TRUE;
}
