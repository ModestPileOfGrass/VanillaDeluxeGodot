#include "ov054/star_coin.h"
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
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/remembered_game_state.h"
#include "main/file_slot_loading.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact_find.h"
#include "ov000/sub_screen_panel.h"
#include "ov000/sub_screen_panel_entries.h"
#include "ov054/jump_step.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov010/frame_cycles.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mStep in AdvanceRiseHoldAndFall, and frames mHoldTimer holds in the hold step.
#define STAR_COIN_STEP_RISE 0
#define STAR_COIN_STEP_HOLD 1
#define STAR_COIN_STEP_FALL 2
#define STAR_COIN_HOLD_FRAMES 0x38

// StarCoin.mCollider.mContactCategoryBits: the bits that collect the coin.
#define STAR_COIN_COLLECT_CATEGORY_MASK 3
const u8 gStarCoinBitByIndex[4] = {1, 2, 4, 0};
const ColliderParams gStarCoinRaisedColliderParams = {0, -4096, 0xc000, 0xd000, 6, 0, 0x93, 0x400, 0x8000, NULL};
const ColliderParams gStarCoinColliderParams = {0, -12288, 0xc000, 0xf000, 6, 0, 0x93, 0x400, 0x8000, NULL};
ProcessKindRecord gStarCoinRecord = {{CreateStarCoin, 0x43, 0x9f}, LoadStarCoinFiles};
StarCoinFn gStarCoinDefaultFuncEntry = &StarCoin::AdvanceSpinUntilCollected;
StarCoinFn gRiseHoldAndFallFuncEntry = &StarCoin::AdvanceRiseHoldAndFall;

inline ModelObject::~ModelObject() {}

Process *CreateStarCoin(void) {
    return new StarCoin;
}

BOOL LoadStarCoinFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_COIN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BLIE_COIN_NSBMD, 0);
    return TRUE;
}

BOOL StarCoin::SetCurrentFunc(StarCoinFn *newFuncEntry) {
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

void StarCoin::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gStarCoinDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void StarCoin::Collect() {
    AddStarCoin(mCollider.mContactSlot);
    if (mIsAlreadyCollected == 0) {
        mIsNewlyCollected = 1;
    }
    AddBitPendingOrRememberedAndCount(mCoinIndex);
    AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, 0);
    SetPointValue(mPointValuePos.x, mPointValuePos.y, 1);
    StartSoundId(SE_OBJ_GET_DRAGON_COIN, &mPos);
    if (mFlagHandle != 0) {
        BOOL hasTickSound = FALSE;
        if (mUnk_504 == 0) {
            hasTickSound = TRUE;
        }
        WriteFlagAndFlagTimer(mFlagHandle - 1, mDurationTens, TRUE, 0, hasTickSound);
    }
    Vector position = mPos;
    CreateEmitterAt(0xf8, &position);
    CreateEmitterAt(0xf9, &position);
    CreateEmitterAt(0xfa, &position);
    if (mIsAlreadyCollected != 0) {
        mCollider.RemoveFromColliderList();
        this->RequestEnd();
    } else {
        mCollider.RemoveFromColliderList();
        SetCurrentFunc(&gRiseHoldAndFallFuncEntry);
    }
}

BOOL StarCoin::TryCollectOnContact() {
    u16 maskedContactBits = mCollider.mContactCategoryBits & STAR_COIN_COLLECT_CATEGORY_MASK;
    if (maskedContactBits == 0) {
        return FALSE;
    }
    Collect();
    return TRUE;
}

void StarCoin::ReactToEnemyContact() {
    if (mCollider.mContactSlot == -1) {
        return;
    }
    Collect();
}

s32 StarCoin::ReactToHazard() {}

BOOL StarCoin::IsVerticallyOutsideView(Vector *objectPos, OutsideViewBounds *bounds, s32 slotIndex) {
    PlaneVector extentOffset;
    PlaneVector extentSize;
    Vector position;
    extentOffset.mY = bounds->mExtentOffsetY;
    extentSize.mY = bounds->mExtentSizeY;
    position.y = objectPos->y + extentOffset.mY;
    return (extentSize.mY * 2 - (position.y + extentSize.mY + gViewTop[slotIndex])) >
           (u32) (gViewHeight[slotIndex] + extentSize.mY * 2);
}

BOOL StarCoin::AdvanceSpinUntilCollected() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        TryCollectOnContact();
        mRotation.mAngleY = gSpinRotation.mAngleY;
    }
    return TRUE;
}

BOOL StarCoin::AdvanceRiseHoldAndFall() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x3800;
        mVelocity.z = 0;
        mVerticalAcceleration = -0x300;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x6000;
        mTargetVelocity.z = 0;
        mStep = STAR_COIN_STEP_RISE;
        mHoldTimer = 0;
        mFallsUpward = 0;
        if ((u8) (gSlotFlags[0] & 1) != 0) {
            mFallsUpward = 1;
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mRotation.mAngleY += 0x1800;
        if (mStep == STAR_COIN_STEP_RISE) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mVelocity.y < 0) {
                if (mPos.y <= mHomePos.y) {
                    mPos.y = mHomePos.y;
                    mStep = STAR_COIN_STEP_HOLD;
                    mHoldTimer = STAR_COIN_HOLD_FRAMES;
                }
            }
        } else if (mStep == STAR_COIN_STEP_HOLD) {
            if (mHoldTimer != 0) {
                mHoldTimer = mHoldTimer - 1;
            }
            if (mHoldTimer == 0) {
                mStep = STAR_COIN_STEP_FALL;
                mVelocity.y = 0;
                mVerticalAcceleration = -0x700;
                if (mFallsUpward != 0) {
                    mTargetVelocity.x = 0;
                    mTargetVelocity.y = 0x8000;
                    mTargetVelocity.z = 0;
                } else {
                    mTargetVelocity.x = 0;
                    mTargetVelocity.y = -0x8000;
                    mTargetVelocity.z = 0;
                }
            }
        } else {
            if (mFallsUpward == 0) {
                AdvanceVelocityY();
            } else {
                s32 newVelocityY = mVelocity.y + 0x700;
                if (newVelocityY > mTargetVelocity.y) {
                    newVelocityY = mTargetVelocity.y;
                }
                mVelocity.y = newVelocityY;
            }
            AdvancePositionByAngle();
            OutsideViewBounds bounds;
            bounds.mExtentOffsetX = mBoundsOffset.mX << 12;
            bounds.mExtentOffsetY = mBoundsOffset.mY << 12;
            bounds.mExtentSizeX = mEndBoundsSize.mX << 11;
            bounds.mExtentSizeY = 0x80000;
            if (IsVerticallyOutsideView(&mPos, &bounds, (s8) gCurrentSlot) != 0) {
                gStarCoinPulseFlags = gStarCoinBitByIndex[mCoinIndex];
                mIsNewlyCollected = 0;
                this->RequestEnd();
            }
        }
    }
    return TRUE;
}

BOOL StarCoin::TryCreateModelsOrLocateTexture() {
    if (mIsAlreadyCollected == 0) {
        if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_COIN_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else {
        if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BLIE_COIN_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 StarCoin::TryInitOnCreate() {
    mPointValuePos.x = mPos.x;
    mPointValuePos.y = mPos.y;
    mPointValuePos.z = mPos.z;
    if (GetPointValue(mPos.x, mPos.y) != 0) {
        *gLastEntryFlagsPointer |= 1;
        return FALSE;
    }
    u32 parameter = mCreationParam;
    mCoinIndex = (parameter >> 8) & 0xf;
    mIsAlreadyCollected = 0;
    if (GetCurrentCourseLowBit(mCoinIndex) != 0) {
        mIsAlreadyCollected = 1;
    } else if ((u8) (gPendingCourseLowBits & (1 << mCoinIndex)) != 0) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (gRegionTransitionRecordNumber[0] != 0) {
        return FALSE;
    }
    mUnk_504 = (parameter >> 20) & 0xf;
    mPos.x += 0x10000;
    mPos.y -= 0x10000;
    mPos.z = 0x180000;
    mDepthKind = (parameter >> 12) & 0xf;
    mRotation.mAngleY = gSpinRotation.mAngleY;
    mIsNewlyCollected = 0;
    mScoreKind = REACTIVE_OBJECT_SCORE_KIND_NO_SCORE;
    if ((parameter & 0xf) != 0) {
        mPos.y -= 0x8000;
    }
    if (((parameter >> 4) & 0xf) != 0) {
        mPos.x += 0x8000;
    }
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    if (((parameter >> 16) & 0xf) != 0) {
        mCollider.SetupCollider(this, &gStarCoinRaisedColliderParams, 0);
    } else {
        mCollider.SetupCollider(this, &gStarCoinColliderParams, 0);
    }
    mCollider.AddToColliderList();
    if (mDepthKind != 0) {
        if (mDepthKind == 2) {
            mPos.z = 0x100000;
        } else {
            mPos.z = -0x100000;
            mCollider.mDepthFilter = gDepthFilterByIndex[mDepthKind];
        }
    }
    mFlagHandle = gCreationFlagHandles.mFlagHandleBytes[1];
    if (mFlagHandle != 0 && mUnk_504 == 0) {
        mDurationTens = 0x36;
    } else {
        mDurationTens = 0;
    }
    mPendingReactions = 1;
    mAlpha = 0xff;
    mUnk_49c = 0;
    SetCurrentFunc(&gStarCoinDefaultFuncEntry);
    return TRUE;
}

BOOL StarCoin::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    BOOL isRiseHoldAndFall = mCurrentFuncEntry == &gRiseHoldAndFallFuncEntry;
    if (isRiseHoldAndFall == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 StarCoin::Release() {
    if (mIsNewlyCollected != 0) {
        gStarCoinPulseFlags = gStarCoinBitByIndex[mCoinIndex];
    }
    return TRUE;
}
