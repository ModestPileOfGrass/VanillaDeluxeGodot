#include "ov090/traveling_rocking_mushroom.h"
#include "fixed12.h"
#include "ov090/rocking_mushroom.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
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
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "ov090/common.h"
#include "angle.h"
#include "timing.h"
#include "func_step.h"

// mAmplitudeStep: how the wave amplitude is chosen each time the wave wraps.
#define TRAVEL_AMPLITUDE_STEP_GROW 0
#define TRAVEL_AMPLITUDE_STEP_HALF_HEIGHT 1
#define TRAVEL_AMPLITUDE_STEP_RANDOM 2

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateTravelingRockingMushroom(void) {
    return new TravelingRockingMushroom;
}

BOOL TravelingRockingMushroom::SetCurrentFunc(TravelingRockingMushroomFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->**mCurrentFuncEntry)();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->**mCurrentFuncEntry)();
    }
    return TRUE;
}

void TravelingRockingMushroom::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gTravelingRockingMushroomHandler);
    }
    (this->**mCurrentFuncEntry)();
}

BOOL TravelingRockingMushroom::AdvanceUntilRiddenThenTravel() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mIsPositiveHalf = 0;
        mInitialHeightAmplitudeInteger = mHeightAmplitude >> 12;
        mInitialAngleAmplitude = mAngleAmplitude;
        mDoubledAngleAmplitude = mAngleAmplitude << 1;
        mUnk_78c = mAngleAmplitude >> 1;
        mHeightAmplitude = mInitialHeightAmplitudeInteger << 12;
        mWaveAngle = ANGLE_HALF_TURN;
        RefreshFromWaveAngle();
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (IsPlayerOnLines() != 0) {
            SetCurrentFunc(&gTravelFuncEntry);
        }
    }
    return TRUE;
}

BOOL TravelingRockingMushroom::AdvanceTravel() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mSpeedPerCall = 0x200;
        mFirstTimer = 16;
        mGrowingAngleAmplitude = 0x300;
        mGrowingHeightAmplitudeInteger = 8;
        mAngleAmplitude = mGrowingAngleAmplitude;
        mHeightAmplitude = mGrowingHeightAmplitudeInteger << 12;
        mAmplitudeStep = TRAVEL_AMPLITUDE_STEP_GROW;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mFollowsTiles != 0) {
            mTileFollower.AdvanceUnlessStopped();
            PlaneVector followerPos = mTileFollower.GetPos();
            mPos.x = followerPos.mX;
            mPos.y = followerPos.mY;
            mDrawPos.x = followerPos.mX;
            mDrawPos.y = followerPos.mY;
        } else {
            ApproachTargetVelocityX();
            AdvancePositionByAngle();
            mDrawPos.x = mPos.x;
            if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
                mFacing = mFacing ^ 1;
                mTargetVelocity.x = mTargetSpeedByFacing[mFacing];
                mVelocity.x = -mVelocity.x;
            }
        }
        u32 nextWaveAngle = (u16) (mWaveAnglePerCall + mWaveAngle);
        u8 wrapCount = 0;
        if (mIsPositiveHalf != 0) {
            if (nextWaveAngle >= 0x8000) {
                nextWaveAngle = 0;
                wrapCount++;
            }
        } else if ((s16) nextWaveAngle > 0) {
            nextWaveAngle = 0;
            wrapCount++;
        }
        if (wrapCount != 0) {
            u32 randomValue = AdvanceRandomAndSetCallerWrapper() >> 16;
            mIsPositiveHalf = (randomValue >> 4) & 1;
            nextWaveAngle = mIsPositiveHalf != 0 ? 0 : 0x8000;
            u16 nextAmplitude;
            if (mAmplitudeStep == TRAVEL_AMPLITUDE_STEP_GROW) {
                if (mFirstTimer == 0) {
                    mAmplitudeStep = TRAVEL_AMPLITUDE_STEP_HALF_HEIGHT;
                    mFirstTimer = 16;
                }
                mGrowingAngleAmplitude = mGrowingAngleAmplitude + 0x40;
                mGrowingHeightAmplitudeInteger = mGrowingHeightAmplitudeInteger + 4;
                if (mGrowingHeightAmplitudeInteger >= 32) {
                    mGrowingHeightAmplitudeInteger = 32;
                }
                nextAmplitude = mGrowingAngleAmplitude;
                mHeightAmplitude = mGrowingHeightAmplitudeInteger << 12;
            } else if (mAmplitudeStep == TRAVEL_AMPLITUDE_STEP_HALF_HEIGHT) {
                if (mFirstTimer == 0) {
                    mAmplitudeStep = TRAVEL_AMPLITUDE_STEP_RANDOM;
                }
                nextAmplitude = mInitialAngleAmplitude;
                mHeightAmplitude = (u8) (mInitialHeightAmplitudeInteger >> 1) << 12;
            } else {
                u8 isFullHeight = (randomValue >> 1) & 1;
                if (isFullHeight != 0) {
                    mHeightAmplitude = mInitialHeightAmplitudeInteger << 12;
                } else {
                    mHeightAmplitude = (u8) (mInitialHeightAmplitudeInteger >> 1) << 12;
                }
                u8 amplitudeBits = (randomValue >> 8) & 3;
                if (amplitudeBits == 0 || amplitudeBits == 2) {
                    nextAmplitude = mInitialAngleAmplitude;
                } else {
                    nextAmplitude = mDoubledAngleAmplitude;
                }
            }
            mAngleAmplitude = nextAmplitude;
        }
        mWaveAngle = nextWaveAngle;
        RefreshFromWaveAngle();
    }
    return TRUE;
}

s32 TravelingRockingMushroom::TryInitOnCreate() {
    if (RockingMushroom::TryInitOnCreate() != 0) {
        u32 creationValue = mCreationParam;
        mSpeedMultiplier = ((creationValue >> 24) & 0xf) + 1;
        mFollowsTiles = (creationValue >> 28) & 1;
        mDefeated = (creationValue >> 31) & 1;
        mFacing = FACING_RIGHT;
        s32 speed = MUL_FIXED12_ROUNDED((u32) (mSpeedMultiplier << 12), 0x400);
        mTargetSpeedByFacing[0] = speed;
        mTargetSpeedByFacing[1] = -speed;
        if (mFollowsTiles != 0) {
            mTileFollower.InitAtPosWithSpeed(&PlaneVector(mPos.x, mPos.y), speed, 0);
            mTileFollower.StartOnLeftTileOrFall();
        } else {
            mTargetVelocity.x = mTargetSpeedByFacing[mFacing];
            mTargetVelocity.y = 0;
            mTargetVelocity.z = 0;
        }
        mMainTileContact.SetBoundsFromObject(this, NULL, NULL, &gTravelingBounds, NULL);
        SetCurrentFunc(&gTravelingRockingMushroomHandler);
        mPendingReactions = 1;
        return TRUE;
    }
    return FALSE;
}

BOOL TravelingRockingMushroom::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    AngleLine *lines = mLines;
    lines[0].RefreshPointsFromOwner();
    lines[1].RefreshPointsFromOwner();
    lines[2].RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

TravelingRockingMushroomFn gTravelingRockingMushroomHandler = &TravelingRockingMushroom::AdvanceUntilRiddenThenTravel;
TravelingRockingMushroomFn gTravelFuncEntry = &TravelingRockingMushroom::AdvanceTravel;
const TileBoundsRecord gTravelingBounds = {0, 0x10000, 0x10000};
ProcessKindRecord gTravelingRockingMushroomRecord = {{CreateTravelingRockingMushroom, 0xc3, 0xf1},
                                                     LoadRockingMushroomFiles};
