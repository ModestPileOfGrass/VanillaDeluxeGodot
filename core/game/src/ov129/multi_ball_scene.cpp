#include "ov129/multi_missile_scene.h"
#include "main/course_table.h"
#include "particle_system.h"
#include "ov129/multi_missile_scene_entries.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/live_scene.h"
#include "ov129/player_counter_tally.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov129/decor_kind_sequence_tables.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/vector.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "ov129/multi_ball_scene.h"
#include "ov129/multi_ball_drifter_start_pos_entries.h"
#include "ov129/multi_piece_entries.h"
#include "ov129/progress_entries_for_participant.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/multi_ball_decor_entry_table.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/textured_strip.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/emitter_managers.h"
#include "main/line_attachment.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov129/multi_scene_state_machine.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/sine_table.h"
#include "cpu_copy_clear_16.h"
// MultiBallScene.mDrifters[].mVelocityX: speed limit of the fast drifters; the right-moving one stops accelerating at
// it and the left-moving one tests against its negative.
#define MULTI_DRIFTER_FAST_MAX_VELOCITY_X 0x400
// MultiBallScene.mDrifters[].mVelocityX: speed limit of the slow drifters; the right-moving one stops accelerating at
// it and the left-moving one tests against its negative.
#define MULTI_DRIFTER_SLOW_MAX_VELOCITY_X 0x300
// MultiBallScene.mDrifters[].mVelocityY: the lowering drifter slows to this value and stops slowing at it.
#define MULTI_DRIFTER_LOWER_MIN_VELOCITY_Y 256
// MultiBall.mPos.mY below this value: the finished ball loses speed each call.
#define MULTI_BALL_FINISH_BRAKE_BELOW_Y 0xc0000
// MultiBallScene.mMainOnBottom: FALSE when the own ball mPos.mY is less than this value, TRUE otherwise.
#define MULTI_BALL_SCENE_MAIN_ON_BOTTOM_MIN_Y 0xe8000
// Camera.mFovAngle of both cameras.
#define MULTI_BALL_SCENE_CAMERA_FOV_ANGLE 0x200
#include "fixed_vector_math_3.h"
#include "fixed12.h"

enum {
    HANDLER_ADVANCE_FAST_PAUSE_THEN_RANDOM_STEP,
    HANDLER_ADVANCE_FAST_RIGHT_THEN_BRAKE,
};

const s32 gMultiDrifterNextState[2] = {MULTI_DRIFTER_STATE_FAST_STEPS, MULTI_DRIFTER_STATE_SLOW_AND_VERTICAL};
s32 gMultiBallSceneArchiveSlots[3] = {0x1f, 0x29, 0x2f};
u8 gIsSwitchSoundStarted;
const u16 gMultiTileEntries[33][4] = {
    0xf200, 0xf200, 0xf200, 0xf200, 0xf3c0, 0xf3c1, 0xf3e0, 0xf3e1, 0xf3c3, 0xf3c4, 0xf3e3, 0xf3e4, 0xf363, 0xf364,
    0xf383, 0xf384, 0xf366, 0xf367, 0xf386, 0xf387, 0xf303, 0xf304, 0xf323, 0xf324, 0xf306, 0xf307, 0xf326, 0xf327,
    0xf3cc, 0xf3cd, 0xf3ec, 0xf3ed, 0xf369, 0xf36a, 0xf389, 0xf38a, 0xf36c, 0xf36d, 0xf38c, 0xf38d, 0xf309, 0xf30a,
    0xf329, 0xf32a, 0xf30c, 0xf30d, 0xf32c, 0xf32d, 0xf3c6, 0xf3c7, 0xf3e6, 0xf3e7, 0xf38e, 0xf38f, 0xf3ae, 0xf3af,
    0xf30f, 0xf310, 0xf32f, 0xf330, 0xf312, 0xf313, 0xf332, 0xf333, 0xf3d2, 0xf3d3, 0xf3f2, 0xf3f3, 0xf3d5, 0xf3d6,
    0xf3f5, 0xf3f6, 0xf375, 0xf376, 0xf395, 0xf396, 0xf378, 0xf379, 0xf398, 0xf399, 0xf315, 0xf316, 0xf335, 0xf336,
    0xf318, 0xf319, 0xf338, 0xf339, 0xf3de, 0xf3df, 0xf3fe, 0xf3ff, 0xf37b, 0xf37c, 0xf39b, 0xf39c, 0xf37e, 0xf37f,
    0xf39e, 0xf39f, 0xf31b, 0xf31c, 0xf33b, 0xf33c, 0xf31e, 0xf31f, 0xf33e, 0xf33f, 0xf3d5, 0xf38f, 0xf3f5, 0xf3af,
    0xf38e, 0xf3df, 0xf3ae, 0xf3ff, 0xf240, 0xf241, 0xf260, 0xf261, 0xf243, 0xf244, 0xf263, 0xf264, 0xf2a0, 0xf2a1,
    0xf2c0, 0xf2c1, 0xf2a3, 0xf2a4, 0xf2c3, 0xf2c4};
MultiBallSceneFn gMultiDrifterStateAdvanceFuncs[3] = {&MultiBallScene::AdvanceToRandomState,
                                                      &MultiBallScene::AdvanceFastSteps,
                                                      &MultiBallScene::AdvanceSlowAndVerticalSteps};
const u8 gMultiDrifterSlowNextStep[4] = {1, 2, 0, 0};
MultiBallSceneFn gMultiDrifterFastStepAdvanceFuncs[4] = {
    MultiBallScene::HandlerFor(HANDLER_ADVANCE_FAST_PAUSE_THEN_RANDOM_STEP),
    MultiBallScene::HandlerFor(HANDLER_ADVANCE_FAST_RIGHT_THEN_BRAKE), &MultiBallScene::AdvanceFastLeftThenBrake,
    &MultiBallScene::AdvanceFastBrake};
inline MultiBallSceneFn MultiBallScene::HandlerFor(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_FAST_PAUSE_THEN_RANDOM_STEP ? &MultiBallScene::AdvanceFastPauseThenRandomStep
                                                              : &MultiBallScene::AdvanceFastRightThenBrake;
}
MultiBallSceneFn gMultiDrifterSlowStepAdvanceFuncs[4] = {
    &MultiBallScene::AdvanceSlowPauseThenRandomStep, &MultiBallScene::AdvanceSlowRightThenBrake,
    MultiBallScene::AdvanceSlowLeftThenBrakeFunc(), &MultiBallScene::AdvanceSlowBrake};
KindTableRecord gMultiBallSceneRecord = {{CreateMultiBallScene, 0x169, 0x169}, 1, 9, gMultiBallSceneArchiveSlots};
MultiBallSceneFn gMultiDrifterVerticalAdvanceFuncs[3] = {&MultiBallScene::AdvanceVerticalToRandomTarget,
                                                         &MultiBallScene::AdvanceVerticalToTarget,
                                                         &MultiBallScene::AdvanceVerticalRemainingThenLower};
ModelFile gBallModelFile(FILE_SNOWBALL_SNOWMAN_HEAD_NSBMD);
inline MultiBallSceneFn MultiBallScene::AdvanceSlowLeftThenBrakeFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiBallScene::AdvanceSlowLeftThenBrake;
}
const u8 gMultiDrifterFastNextStep[4] = {1, 2, 0, 0};
Process *CreateMultiBallScene() {
    return new MultiBallScene();
}

void MultiBallScene::ResetDrifters() {
    for (s32 i = 0; i < 50; i++) {
        mDrifters[i].mPosX = 0;
        mDrifters[i].mPosY = 0;
        mDrifters[i].mVelocityX = 0;
        mDrifters[i].mVelocityY = 0;
        mDrifters[i].mPauseRemaining = 0;
        mDrifters[i].mRunRemaining = 0;
        mDrifters[i].mVerticalRemaining = 0;
        mDrifters[i].mIsActive = FALSE;
        mDrifters[i].mState = MULTI_DRIFTER_STATE_TO_RANDOM_STATE;
        mDrifters[i].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
        mDrifters[i].mVerticalStep = MULTI_DRIFTER_VERTICAL_STEP_PICK_TARGET;
        mDrifters[i].mIsVisible = FALSE;
        mDrifters[i].mFirstImage = 0;
        mDrifters[i].mSecondImage = 1;
    }
    for (s32 i = 0; i < 50; i++) {
        mDrifters[i].mPosX = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15 << 15;
        mDrifters[i].mPosY = mScrollPosByPlayer[gOwnParticipantIndex].mY - 0x8000 +
                             ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 24 >> 15 << 15);
        mDrifters[i].mIsActive = TRUE;
        mDrifters[i].mIsVisible = TRUE;
        mDrifters[i].mState = MULTI_DRIFTER_STATE_TO_RANDOM_STATE;
        mDrifters[i].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
        mDrifters[i].mFirstImage = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15;
        u8 secondImage = mDrifters[i].mFirstImage +
                         ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15) + 1;
        if (secondImage >= 5) {
            secondImage -= 5;
        }
        mDrifters[i].mSecondImage = secondImage;
        mDrifters[i].mPauseRemaining = 0;
    }
}

void MultiBallScene::AdvanceDrifters() {
    for (s32 i = 0; i < 50; i++) {
        if (mDrifters[i].mIsActive != FALSE) {
            (this->*gMultiDrifterStateAdvanceFuncs[mDrifters[i].mState])(i);
            if (mDrifters[i].mPosY - mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12 >= 200) {
                mDrifters[i].mPosX =
                    (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15 << 15;
                mDrifters[i].mPosY = mScrollPosByPlayer[gOwnParticipantIndex].mY - 0x8000;
                mDrifters[i].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
                mDrifters[i].mState = MULTI_DRIFTER_STATE_TO_RANDOM_STATE;
                mDrifters[i].mVerticalStep = MULTI_DRIFTER_VERTICAL_STEP_PICK_TARGET;
            }
        }
    }
}

void MultiBallScene::AdvanceToRandomState(s32 drifterIndex) {
    s32 randomValue = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15;
    s32 tableIndex = 0;
    if (randomValue == 5) {
        tableIndex = 1;
    }
    mDrifters[drifterIndex].mState = gMultiDrifterNextState[tableIndex];
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
}

void MultiBallScene::AdvanceFastSteps(s32 drifterIndex) {
    (this->*gMultiDrifterFastStepAdvanceFuncs[mDrifters[drifterIndex].mHorizontalStep])(drifterIndex);
}

void MultiBallScene::AdvanceFastPauseThenRandomStep(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mVelocityX = 0;
    mDrifters[drifterIndex].mVelocityY =
        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15 << 4) + 0x600;
    mDrifters[drifterIndex].mHorizontalStep =
        gMultiDrifterFastNextStep[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15];
    mDrifters[drifterIndex].mPauseRemaining =
        (u8) ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15);
    mDrifters[drifterIndex].mRunRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 48 >> 15) + 48);
}

void MultiBallScene::AdvanceFastRightThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < MULTI_DRIFTER_FAST_MAX_VELOCITY_X) {
        mDrifters[drifterIndex].mVelocityX += 32;
        if (mDrifters[drifterIndex].mVelocityX >= MULTI_DRIFTER_FAST_MAX_VELOCITY_X) {
            mDrifters[drifterIndex].mVelocityX = MULTI_DRIFTER_FAST_MAX_VELOCITY_X;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_BRAKE;
}

void MultiBallScene::AdvanceFastLeftThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    s32 speedLimit = MULTI_DRIFTER_FAST_MAX_VELOCITY_X;
    if (mDrifters[drifterIndex].mVelocityX > -speedLimit) {
        mDrifters[drifterIndex].mVelocityX -= 32;
        if (mDrifters[drifterIndex].mVelocityX <= -speedLimit) {
            mDrifters[drifterIndex].mVelocityX = speedLimit;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_BRAKE;
}

void MultiBallScene::AdvanceFastBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mVelocityX > 0) {
        mDrifters[drifterIndex].mVelocityX -= 32;
        if ((s16) mDrifters[drifterIndex].mVelocityX < 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < 0) {
        mDrifters[drifterIndex].mVelocityX += 32;
        if (mDrifters[drifterIndex].mVelocityX > 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
}

void MultiBallScene::AdvanceSlowAndVerticalSteps(s32 drifterIndex) {
    (this->*gMultiDrifterSlowStepAdvanceFuncs[mDrifters[drifterIndex].mHorizontalStep])(drifterIndex);
    (this->*gMultiDrifterVerticalAdvanceFuncs[mDrifters[drifterIndex].mVerticalStep])(drifterIndex);
}

void MultiBallScene::AdvanceSlowPauseThenRandomStep(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mVelocityX = 0;
    mDrifters[drifterIndex].mHorizontalStep =
        gMultiDrifterSlowNextStep[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15];
    mDrifters[drifterIndex].mPauseRemaining =
        (u8) ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15);
    mDrifters[drifterIndex].mRunRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 64 >> 15) + 96);
}

void MultiBallScene::AdvanceSlowRightThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < MULTI_DRIFTER_SLOW_MAX_VELOCITY_X) {
        mDrifters[drifterIndex].mVelocityX += 8;
        if (mDrifters[drifterIndex].mVelocityX >= MULTI_DRIFTER_SLOW_MAX_VELOCITY_X) {
            mDrifters[drifterIndex].mVelocityX = MULTI_DRIFTER_SLOW_MAX_VELOCITY_X;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_BRAKE;
    mDrifters[drifterIndex].mRunRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
}

void MultiBallScene::AdvanceSlowLeftThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    s32 speedLimit = MULTI_DRIFTER_SLOW_MAX_VELOCITY_X;
    if (mDrifters[drifterIndex].mVelocityX > -speedLimit) {
        mDrifters[drifterIndex].mVelocityX -= 8;
        if (mDrifters[drifterIndex].mVelocityX <= -speedLimit) {
            mDrifters[drifterIndex].mVelocityX = speedLimit;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_BRAKE;
    mDrifters[drifterIndex].mRunRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
}

void MultiBallScene::AdvanceSlowBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX > 0) {
        mDrifters[drifterIndex].mVelocityX -= 8;
        if ((s16) mDrifters[drifterIndex].mVelocityX < 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < 0) {
        mDrifters[drifterIndex].mVelocityX += 8;
        if (mDrifters[drifterIndex].mVelocityX > 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mHorizontalStep = MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE;
}

void MultiBallScene::AdvanceVerticalToRandomTarget(s32 drifterIndex) {
    mDrifters[drifterIndex].mVelocityY = 0;
    mDrifters[drifterIndex].mTargetVelocityY =
        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15 << 4) + 0x300;
    mDrifters[drifterIndex].mVerticalStep = MULTI_DRIFTER_VERTICAL_STEP_TO_TARGET;
    mDrifters[drifterIndex].mVerticalRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
}

void MultiBallScene::AdvanceVerticalToTarget(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mTargetVelocityY > mDrifters[drifterIndex].mVelocityY) {
        mDrifters[drifterIndex].mVelocityY += 16;
        if (mDrifters[drifterIndex].mTargetVelocityY > mDrifters[drifterIndex].mVelocityY) {
            mDrifters[drifterIndex].mVelocityY = mDrifters[drifterIndex].mTargetVelocityY;
        }
    }
    if (mDrifters[drifterIndex].mVerticalRemaining != 0) {
        mDrifters[drifterIndex].mVerticalRemaining--;
        if ((s16) mDrifters[drifterIndex].mVerticalRemaining < 0) {
            mDrifters[drifterIndex].mVerticalRemaining = 0;
        }
        return;
    }
    mDrifters[drifterIndex].mVerticalStep = MULTI_DRIFTER_VERTICAL_STEP_LOWER;
    mDrifters[drifterIndex].mVerticalRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
}

void MultiBallScene::AdvanceVerticalRemainingThenLower(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mVerticalRemaining != 0) {
        mDrifters[drifterIndex].mVerticalRemaining--;
        if ((s16) mDrifters[drifterIndex].mVerticalRemaining < 0) {
            mDrifters[drifterIndex].mVerticalRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityY > MULTI_DRIFTER_LOWER_MIN_VELOCITY_Y) {
        mDrifters[drifterIndex].mVelocityY -= 16;
        if ((s16) mDrifters[drifterIndex].mVelocityY < MULTI_DRIFTER_LOWER_MIN_VELOCITY_Y) {
            mDrifters[drifterIndex].mVelocityY = MULTI_DRIFTER_LOWER_MIN_VELOCITY_Y;
        }
        return;
    }
    mDrifters[drifterIndex].mVerticalStep = MULTI_DRIFTER_VERTICAL_STEP_PICK_TARGET;
}

void MultiBallScene::DrawDrifters() {
    for (s32 i = 0; i < 50; i++) {
        if (mDrifters[i].mIsVisible != FALSE) {
            s32 screenColumn = mDrifters[i].mPosX >> 12;
            s32 screenRow = (mDrifters[i].mPosY - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12;
            DrawMatrixEntryOnLowerAsIs(gDrifterImages[mDrifters[i].mFirstImage], screenColumn, screenRow, NULL);
            DrawMatrixEntryOnUpperAsIs(gDrifterImages[mDrifters[i].mSecondImage], screenColumn, screenRow, NULL);
        }
    }
}

static inline BOOL IsTouchDownAndChanged(s32 touchIndex) {
    BOOL result = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
        result = TRUE;
    }
    return result;
}

MultiBall::MultiBall(MultiBallScene *scene, s32 playerIndex) {
    mScene = scene;
    mPlayerIndex = playerIndex;
    mUnk_17b = 1;
}

MultiBall::~MultiBall() {
    ReleaseFileReference(&gBallModelFile);
}

void MultiBall::InitModel() {
    mModel.InitRenderObject(AcquireFileHeaderWithResSetup(&gBallModelFile), 0, 0);
}

void MultiBall::ResetToStartPos() {
    s32 startColumn = mPlayerIndex * 32 + 80;
    s32 startRow = mScene->mStartY;
    mPos.mX = startColumn << 12;
    mPos.mY = startRow << 12;
    mLastSoundPos.mX = mPos.mX;
    mLastSoundPos.mY = mPos.mY;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    PlaneVector *startPosPtr = &mPrevPos;
    mStartPos.mX = startPosPtr->mX;
    mStartPos.mY = startPosPtr->mY;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mMaxSpeed = 0x8000;
    mRadius = 0x4000;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mPrevRotation.mAngleX = 0;
    mPrevRotation.mAngleY = 0;
    mPrevRotation.mAngleZ = 0;
    for (s32 i = 0; i < 32; i++) {
        mPointContactNow[i] = 0;
        mPointContactAny[i] = 0;
        mPointBlocked[i] = 0;
    }
    mPieceContact = FALSE;
    mAllPointsBlocked = FALSE;
    mUpperPieceTouched = FALSE;
    mDownTravel = 0;
    mIsFinished = FALSE;
    mContactTimer = 0;
}

void MultiBall::DrawModel() {
    Vec3 modelScale;
    s32 scaledRadius = mRadius / 2 + mRadius * 4;
    modelScale.x = scaledRadius;
    modelScale.y = scaledRadius;
    modelScale.z = scaledRadius;
    if (mRadius > 0) {
        mModel.DrawWithScale(&modelScale);
    }
}

void MultiBall::SetPrevPosAndRotation() {
    mPrevRotation.mAngleX = mRotation.mAngleX;
    mPrevRotation.mAngleY = mRotation.mAngleY;
    mPrevRotation.mAngleZ = mRotation.mAngleZ;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
}

void MultiBall::UpdateTouchDragAndMove() {
    s32 targetMaxSpeed = (mScene->GetRank(mPlayerIndex) + 8) << 12;
    if (targetMaxSpeed < mMaxSpeed) {
        mMaxSpeed -= 128;
        if (mMaxSpeed < targetMaxSpeed) {
            mMaxSpeed = targetMaxSpeed;
        }
    } else {
        mMaxSpeed += 128;
        if (mMaxSpeed > targetMaxSpeed) {
            mMaxSpeed = targetMaxSpeed;
        }
    }
    if (IsTouchDownAndChanged(mPlayerIndex) != 0) {
        s32 touchRow = gTouchRecords[mPlayerIndex].mY;
        mTouchPos.mX = gTouchRecords[mPlayerIndex].mX;
        touchRow = (u8) touchRow;
        mTouchPos.mY = touchRow;
    } else if (gTouchRecords[mPlayerIndex].mDown != 0) {
        PlaneVector touchVelocity;
        touchVelocity.mX = ((gTouchRecords[mPlayerIndex].mX - mTouchPos.mX) << 12) / 296;
        touchVelocity.mY = ((gTouchRecords[mPlayerIndex].mY - mTouchPos.mY) << 12) / 296;
        touchVelocity.MultiplyInPlace(((mScene->GetRank(mPlayerIndex) + 8) << 12) / 8);
        s32 secondTouchRow = gTouchRecords[mPlayerIndex].mY;
        mTouchPos.mX = gTouchRecords[mPlayerIndex].mX;
        secondTouchRow = (u8) secondTouchRow;
        mTouchPos.mY = secondTouchRow;
        if (touchVelocity.ComputeLength() >= 0x400) {
            touchVelocity.mX = 0;
            touchVelocity.mY = 0;
        }
        s16 velocityAngle = ComputeAngleFromComponents(mVelocity.mY, mVelocity.mX);
        touchVelocity.Rotate((s16) -velocityAngle);
        touchVelocity.mY = touchVelocity.mY * 4;
        touchVelocity.Rotate(velocityAngle);
        if (mIsFinished == FALSE) {
            if (mVelocity.mY >= 0) {
                if (touchVelocity.mY > 0) {
                    touchVelocity.mY = 0;
                }
            }
            if (touchVelocity.mY > 0) {
                if (touchVelocity.mY >= -mVelocity.mY) {
                    mVelocity.mY = 0;
                    touchVelocity.mY = 0;
                }
            }
        }
        mVelocity.mX += touchVelocity.mX;
        mVelocity.mY += touchVelocity.mY;
    }
    if (mVelocity.mX != 0 || mVelocity.mY != 0) {
        s32 speed = mVelocity.ComputeLength();
        s32 maxSpeed = mMaxSpeed;
        if (speed >= maxSpeed) {
            if (mVelocity.TryNormalize() != 0) {
                mVelocity.MultiplyInPlace(maxSpeed);
            }
        }
    }
    ResolveContacts();
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (mPos.mY >= mPrevPos.mY) {
        mDownTravel += mPos.mY - mPrevPos.mY;
    } else if (mDownTravel > 0) {
        mDownTravel += mPos.mY - mPrevPos.mY;
        if (mDownTravel < 0) {
            if (mRadius < 0x10000) {
                mRadius += -mDownTravel / 128;
            } else {
                mRadius += -mDownTravel / 256;
            }
            mDownTravel = 0;
        }
    } else {
        if (mRadius < 0x10000) {
            mRadius += (mPrevPos.mY - mPos.mY) / 128;
        } else {
            mRadius += (mPrevPos.mY - mPos.mY) / 256;
        }
    }
    if (mRadius >= 0x26000) {
        mRadius = 0x26000;
    }
    BOOL hasMovedFar;
    { hasMovedFar = (ComputePairDifference(&mPos, &mLastSoundPos.mX)).ComputeLength() >= 0x30000; }
    if (hasMovedFar == FALSE) {
        return;
    }
    mLastSoundPos.mX = mPos.mX;
    mLastSoundPos.mY = mPos.mY;
    if (mPlayerIndex == gOwnParticipantIndex) {
        if (mRadius < 0x10000) {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_SMALL, mPos.mX);
        } else if (mRadius < 0x20000) {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_MEDIUM, mPos.mX);
        } else {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_LARGE, mPos.mX);
        }
    } else {
        if (mRadius < 0x10000) {
            mScene->StartSoundByVerticalDistance(NCS_SE_VS_SB_SMALL_RV, &mPos);
        } else if (mRadius < 0x20000) {
            mScene->StartSoundByVerticalDistance(NCS_SE_VS_SB_MEDIUM_RV, &mPos);
        } else {
            mScene->StartSoundByVerticalDistance(NCS_SE_VS_SB_LARGE_RV, &mPos);
        }
    }
}

void MultiBall::UpdateRotationFromVelocity() {
    if (mVelocity.ComputeLength() < 16) {
        return;
    }
    mRotation.mAngleX += (u16) (mVelocity.ComputeLength() * 10000 / mRadius);
    u16 headingAngle = ComputeAngleFromComponents(mVelocity.mX, mVelocity.mY);
    ApproachTargetAngle(&mRotation.mAngleZ, headingAngle, mVelocity.ComputeLength() / 16);
}

void MultiBall::RefreshModelMatrix() {
    {
        Vector modelPos(mPos.mX - 0x80000, mScene->mScrollPosByPlayer[gOwnParticipantIndex].mY - mPos.mY + 0x110000, 0);
        WriteTranslationMatrix(&gScratchMatrix, modelPos.x, modelPos.y, modelPos.z);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mModel.mDrawMatrix = gScratchMatrix;
}

void MultiBall::ResolveContacts() {
    PlaneVector probePos;
    s32 hasFastBlock;
    for (s32 i = 0; i < 32; i++) {
        mPointContactNow[i] = 0;
        mPointContactAny[i] = 0;
        mPointBlocked[i] = 0;
    }
    mPieceContact = hasFastBlock = 0;
    s32 centerBlocked = IsPointBlocked(&mPos);
    PlaneVector contactPos;
    s32 passCount = 0;
    s32 anyContact;
    do {
        anyContact = 0;
        s16 probeAngle = 0;
        s32 i;
        for (i = 0; i < 32; i++) {
            mPointContactNow[i] = 0;
            probePos.mX = 0;
            probePos.mY = 0;
            probePos.mY += mRadius;
            probePos.Rotate(probeAngle);
            probePos.mX += mPos.mX;
            probePos.mY += mPos.mY;
            if (IsPointSolid(&probePos)) {
                mPointContactNow[i] = 1;
                mPointContactAny[i] = 1;
                anyContact = 1;
                if (mVelocity.ComputeLength() >= 0x800) {
                    hasFastBlock = 1;
                }
                contactPos.mX = probePos.mX;
                contactPos.mY = probePos.mY;
            } else if (TryMarkPieceTouchedOrRemoved(&probePos)) {
                mPointContactNow[i] = 1;
                mPointContactAny[i] = 1;
                mPieceContact = TRUE;
                anyContact = 1;
                contactPos.mX = probePos.mX;
                contactPos.mY = probePos.mY;
            }
            if (IsPointBlocked(&probePos)) {
                mPointBlocked[i] = 1;
            } else {
                mPointBlocked[i] = 0;
            }
            probeAngle += 0x800;
        }
        s32 pointIndex;
        s32 blockedIndex;
        s16 pointAngle = 0;
        PlaneVector pushVector(0, 0);
        if (anyContact != 0) {
            for (pointIndex = 0; pointIndex < 32; pointIndex++) {
                if (mPointContactNow[pointIndex] == 1) {
                    PlaneVector rotatedVector(0, 0x800);
                    rotatedVector.Rotate(pointAngle);
                    pushVector.mX += rotatedVector.mX;
                    pushVector.mY += rotatedVector.mY;
                }
                pointAngle += 0x800;
            }
            pushVector.TryNormalize();
            if (mVelocity.ComputeLength() < 0x800) {
                pushVector.MultiplyInPlace(mVelocity.ComputeLength());
            } else {
                pushVector.MultiplyInPlace(0x800);
            }
            mPos.mX -= pushVector.mX;
            mPos.mY -= pushVector.mY;
        } else if (centerBlocked == 1) {
            s32 allPointsBlocked = 1;
            for (blockedIndex = 0; blockedIndex < 32; blockedIndex++) {
                if (mPointBlocked[blockedIndex] == 1) {
                    PlaneVector rotatedVector(0, 0x1000);
                    rotatedVector.Rotate(pointAngle);
                    pushVector.mX += rotatedVector.mX;
                    pushVector.mY += rotatedVector.mY;
                } else {
                    allPointsBlocked = 0;
                }
                pointAngle += 0x800;
            }
            pushVector.TryNormalize();
            mVelocity.mX += pushVector.mX;
            mVelocity.mY += pushVector.mY;
            if (allPointsBlocked == 1) {
                mAllPointsBlocked = TRUE;
            }
        }
        passCount++;
    } while (anyContact == 1 && passCount < 33);
    if (mPieceContact == TRUE) {
        ShrinkRadiusWithBurst(mVelocity.ComputeLength(), &contactPos);
    } else if (hasFastBlock == 1) {
        MultiBallScene *scenePtr = mScene;
        if (scenePtr->mState == MULTI_BALL_SCENE_STATE_FRAMES_REMAINING) {
            if (mPlayerIndex == gOwnParticipantIndex) {
                StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_COL, contactPos.mX);
            } else {
                scenePtr->StartSoundByVerticalDistance(NCS_SE_VS_SB_COL_RV, &contactPos);
            }
        }
    }
    mUpperPieceTouched = FALSE;
    PlaneVector normal;
    PlaneVector pointDirection;
    normal.mX = 0;
    normal.mY = 0;
    for (s32 i = 0; i < 32; i++) {
        if (mPointContactAny[i] == 1) {
            pointDirection.mX = 0;
            pointDirection.mY = 0x1000;
            pointDirection.Rotate(((i << 16) / 32));
            normal.mX -= pointDirection.mX;
            normal.mY -= pointDirection.mY;
        }
    }
    if (normal.mX != 0 || normal.mY != 0) {
        normal.TryNormalize();
        s32 speedIntoNormal =
            MUL_FIXED12_ROUNDED(mVelocity.mX, normal.mX) + MUL_FIXED12_ROUNDED(mVelocity.mY, normal.mY);
        if (mPieceContact == TRUE) {
            s32 pieceReflectSpeed = MUL_FIXED12_ROUNDED(speedIntoNormal, 0x1800);
            mVelocity.mX -= MUL_FIXED12_ROUNDED(pieceReflectSpeed, normal.mX);
            mVelocity.mY -= MUL_FIXED12_ROUNDED(pieceReflectSpeed, normal.mY);
            u16 velocityAngle = ComputeAngleFromComponents(mVelocity.mY, mVelocity.mX);
            s32 angleTableValue = FX_SinIdx(velocityAngle);
            mVelocity.mX = mVelocity.mX / 8 + MUL_FIXED12_ROUNDED(mVelocity.mX, angleTableValue) / 4;
            mVelocity.mY = mVelocity.mY / 8 + MUL_FIXED12_ROUNDED(mVelocity.mY, angleTableValue) / 4;
        } else {
            s32 terrainReflectSpeed = MUL_FIXED12_ROUNDED(speedIntoNormal, 0x1200);
            mVelocity.mX -= MUL_FIXED12_ROUNDED(terrainReflectSpeed, normal.mX);
            mVelocity.mY -= MUL_FIXED12_ROUNDED(terrainReflectSpeed, normal.mY);
        }
    }
}

void MultiBall::ShrinkRadiusWithBurst(s32 shrinkAmount, PlaneVector *contactPosPtr) {
    mRadius -= shrinkAmount;
    if (mRadius < 0x4000) {
        mRadius = 0x4000;
    }
    if (shrinkAmount < 0x800) {
        return;
    }
    s32 radius = mRadius;
    s32 burstRow = mScene->mScrollPosByPlayer[gOwnParticipantIndex].mY - contactPosPtr->mY + 0x110000;
    s32 burstColumn = contactPosPtr->mX - 0x80000;
    Vector burstPos(burstColumn, burstRow, radius);
    u32 firstBurstId;
    {
        Vector firstBurstPos(burstColumn, burstRow, radius);
        firstBurstId = KeepOrAddEmitterEntry(0, 4, firstBurstPos, NULL, NULL, NULL, NULL);
    }
    u32 secondBurstId;
    {
        Vector secondBurstPos(burstPos);
        secondBurstId = KeepOrAddEmitterEntry(0, 5, secondBurstPos, NULL, NULL, NULL, NULL);
    }
    ParticleEmitter *firstBurstPtr = GetEmitterByHandleUnchecked(firstBurstId);
    if (firstBurstPtr != NULL) {
        firstBurstPtr->mEmitRadius = (s16) ((mRadius - 0x4000) * 11 / 60 + 0x3000);
        firstBurstPtr->mRadialSpeed = (s16) ((mRadius - 0x4000) * 36 / 10 / 60 + 0x1333);
        firstBurstPtr->mAxisSpeed = (s16) ((mRadius - 0x4000) * 26 / 10 / 60 + 0x1666);
        firstBurstPtr->mStartSize = (s16) ((mRadius - 0x4000) * 8 / 10 / 60 + 0x666);
    }
    ParticleEmitter *secondBurstPtr = GetEmitterByHandleUnchecked(secondBurstId);
    if (secondBurstPtr != NULL) {
        secondBurstPtr->mRadialSpeed = (s16) ((mRadius - 0x4000) * 62 / 10 / 60 + 0x1ccc);
        secondBurstPtr->mStartSize = (s16) ((mRadius - 0x4000) * 45 / 10 / 60 + 0x1800);
    }
    if (mScene->mState == MULTI_BALL_SCENE_STATE_FRAMES_REMAINING) {
        if (mPlayerIndex == gOwnParticipantIndex) {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_CRASH, contactPosPtr->mX);
        } else {
            mScene->StartSoundByVerticalDistance(NCS_SE_VS_SB_CRASH_RV, contactPosPtr);
        }
    }
}

void MultiBall::BrakeVelocityAfterFinish() {
    if (mVelocity.mX == 0 && mVelocity.mY == 0) {
        return;
    }
    s32 speed = mVelocity.ComputeLength();
    if (mPos.mY < MULTI_BALL_FINISH_BRAKE_BELOW_Y) {
        speed -= 0x80;
    }
    if (speed < 0) {
        mVelocity.mX = 0;
        mVelocity.mY = 0;
        return;
    }
    if (mVelocity.TryNormalize() == 0) {
        return;
    }
    mVelocity.MultiplyInPlace(speed);
}

void MultiBall::AccelerateVelocity() {
    if (mVelocity.mX == 0 && mVelocity.mY == 0) {
        return;
    }
    s32 speed = mVelocity.ComputeLength() + 0x100;
    if (speed >= 0x8000) {
        speed = 0x8000;
    }
    if (mVelocity.TryNormalize() == 0) {
        return;
    }
    mVelocity.MultiplyInPlace(speed);
}

BOOL MultiBall::IsPointSolid(PlaneVector *pointPtr) {
    s32 fixedRow = pointPtr->mY;
    if (fixedRow < 0) {
        return TRUE;
    }
    if (fixedRow >= mScene->mRowCount << 16) {
        return TRUE;
    }
    if (fixedRow >= mScene->mScrollPosByPlayer[mPlayerIndex].mY + 0x1d0000) {
        return TRUE;
    }
    s32 fixedColumn = pointPtr->mX;
    if (fixedColumn < 0) {
        return TRUE;
    }
    if (fixedColumn >= 0x100000) {
        return TRUE;
    }
    s32 tileKind = (fixedRow < 0) ? (mScene->mTileKinds[(fixedColumn >> 12) / 16][0])
                                  : (mScene->mTileKinds[(fixedColumn >> (u32) 12) / 16][(fixedRow >> 12) / 16]);
    s32 pixelRow = fixedRow >> 12;
    s32 pixelColumn = fixedColumn >> 12;
    s32 localRow = pixelRow & 15;
    s32 localColumn = pixelColumn & 15;
    s32 inTileTotal = localColumn + localRow;
    s32 inTileDifference = localColumn - localRow;
    switch (tileKind) {
        case MULTI_TILE_EMPTY:
            return FALSE;

        case MULTI_TILE_FINISH_ROW_EMPTY:
            return FALSE;

        case MULTI_TILE_SOLID_FULL:
            return TRUE;

        case MULTI_TILE_SOLID_LEFT_HALF:

        case MULTI_TILE_FINISH_ROW_SOLID_LEFT_HALF:
            return (fixedColumn >> 12 & 8) == 0;

        case MULTI_TILE_SOLID_NOT_BOTTOM_RIGHT:
            return inTileTotal < 24;

        case MULTI_TILE_SOLID_TOP_LEFT:
            return inTileTotal < 8;

        case MULTI_TILE_SOLID_NOT_TOP_RIGHT:
            return inTileDifference < 8;

        case MULTI_TILE_SOLID_BOTTOM_LEFT:
            return inTileDifference < -8;

        case MULTI_TILE_SOLID_RIGHT_HALF:

        case MULTI_TILE_FINISH_ROW_SOLID_RIGHT_HALF:
            return (fixedColumn >> 12 & 8) != 0;

        case MULTI_TILE_SOLID_TOP_RIGHT:
            return inTileDifference >= 8;

        case MULTI_TILE_SOLID_NOT_BOTTOM_LEFT:
            return inTileDifference >= -8;

        case MULTI_TILE_SOLID_BOTTOM_RIGHT:
            return inTileTotal >= 24;

        case MULTI_TILE_SOLID_NOT_TOP_LEFT:
            return inTileTotal >= 8;

        case MULTI_TILE_PIECE_SPOT:
            return FALSE;

        default:
            return FALSE;
    }
}

BOOL MultiBall::TryMarkPieceTouchedOrRemoved(PlaneVector *pointPtr) {
    for (s32 i = 0; i < 128; i++) {
        if (mScene->mPieceActive[i] == TRUE && mScene->mPieceIsRemoved[i] == FALSE) {
            s32 pieceColumn = mScene->mPiecePos[i].mX;
            s32 pointColumn = pointPtr->mX;
            if (pointColumn < pieceColumn + 0x10000 && pointColumn >= pieceColumn - 0x10000) {
                s32 pieceRow = mScene->mPiecePos[i].mY;
                s32 pointRow = pointPtr->mY;
                if (pointRow < pieceRow + 0x8000 && pointRow >= pieceRow - 0x8000) {
                    s32 rowDelta = pieceRow - pointRow;
                    s32 columnDelta = pieceColumn - pointColumn;
                    if (MUL_FIXED12_ROUNDED(columnDelta, columnDelta) + MUL_FIXED12_ROUNDED(rowDelta, rowDelta) / 4 <=
                        0x100000) {
                        mScene->mPieceTouched[i] = TRUE;
                        if (mScene->mPieceKind[i] == MULTI_BALL_PIECE_KIND_CYCLE_UPPER) {
                            mUpperPieceTouched = TRUE;
                            PlaneVector *piecePtr = &mScene->mPiecePos[i];
                            mUpperPiecePos.mX = piecePtr->mX;
                            mUpperPiecePos.mY = piecePtr->mY;
                        } else if (mScene->mPieceKind[i] == MULTI_BALL_PIECE_KIND_SEQUENCE_REMOVED) {
                            mScene->mPieceIsRemoved[i] = TRUE;
                            mScene->mPieceSequences[i].mIsRunning = TRUE;
                        }
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

BOOL MultiBall::IsPointBlocked(PlaneVector *pointPtr) {
    s32 fixedColumn = pointPtr->mX;
    if (fixedColumn < 0) {
        return TRUE;
    }
    if (fixedColumn >= 0x100000) {
        return TRUE;
    }
    s32 fixedRow = pointPtr->mY;
    if (fixedRow < 0) {
        return FALSE;
    }
    if (fixedRow >= mScene->mRowCount << 16) {
        return FALSE;
    }
    if (fixedRow >= mScene->mScrollPosByPlayer[mPlayerIndex].mY + 0x1d0000) {
        return FALSE;
    }
    s32 pixelColumn = fixedColumn >> 12;
    s32 pixelRow = fixedRow >> 12;
    s32 tileKind = mScene->mTileKinds[pixelColumn / 16][pixelRow / 16];
    s32 localRow = pixelRow & 15;
    s32 localColumn = pixelColumn & 15;
    s32 inTileTotal = localColumn + localRow;
    s32 inTileDifference = localColumn - localRow;
    switch (tileKind) {
        case MULTI_TILE_EMPTY:
        case MULTI_TILE_FINISH_ROW_EMPTY:
            return FALSE;
        case MULTI_TILE_BLOCKED_FULL:
            return TRUE;
        case MULTI_TILE_BLOCKED_LEFT_HALF:
        case MULTI_TILE_FINISH_ROW_BLOCKED_LEFT_HALF:
            return (pixelColumn & 8) == 0;
        case MULTI_TILE_BLOCKED_NOT_BOTTOM_RIGHT:
            return inTileTotal < 24;
        case MULTI_TILE_BLOCKED_TOP_LEFT:
            return inTileTotal < 8;
        case MULTI_TILE_BLOCKED_NOT_TOP_RIGHT:
            return inTileDifference < 8;
        case MULTI_TILE_BLOCKED_BOTTOM_LEFT:
            return inTileDifference < -8;
        case MULTI_TILE_BLOCKED_RIGHT_HALF:
        case MULTI_TILE_FINISH_ROW_BLOCKED_RIGHT_HALF:
            return (pixelColumn & 8) != 0;
        case MULTI_TILE_BLOCKED_TOP_RIGHT:
            return inTileDifference >= 8;
        case MULTI_TILE_BLOCKED_NOT_BOTTOM_LEFT:
            return inTileDifference >= -8;
        case MULTI_TILE_BLOCKED_BOTTOM_RIGHT:
            return inTileTotal >= 24;
        case MULTI_TILE_BLOCKED_NOT_TOP_LEFT:
            return inTileTotal >= 8;
        case MULTI_TILE_PIECE_SPOT:
            return FALSE;
        default:
            return FALSE;
    }
}

MultiBallScene::MultiBallScene() {}

MultiBallScene::~MultiBallScene() {}

s32 MultiBallScene::TryInitOnCreate() {
    SetIrqsPerFrame(1);
    reg_GX_POWCNT &= ~0x8000;
    mMainOnBottom = TRUE;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x5214;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1614;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCG_BIN, BG2_CHAR_U8() + 0x4000);
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKA_NSC_BIN, G2_GetBG3ScrPtr());
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 256);
    GX_LoadBGPltt(paletteData, 256, 256);
    FreeBlockIfNotNull(paletteData);
    paletteData = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_YUKIDAMA_NCG_BIN);
    UncompressToHalfwords(paletteData, OBJ_VRAM_PTR);
    FreeBlockIfNotNull(paletteData);
    paletteData = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_YUKIDAMA_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 256);
    GX_LoadOBJPltt(paletteData, 0, 256);
    FreeBlockIfNotNull(paletteData);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    G3X_SetFog(0, 0, 2, 0x1000);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    for (s32 i = 0; i < 4; i++) {
        mPlayers[i] = NULL;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPlayers[i] = new MultiBall(this, i);
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            mPlayers[i]->InitModel();
        }
    }
    mRankRows.ResetAll();
    mRankRows.EnableTimeMode();
    ResetGame();
    ResetMapPiecesAndDecor();
    WriteVisibleTileRows();
    WriteScreenEntryBuffer();
    gMainDispcntFlags |= 13;
    return 1;
}

void MultiBallScene::ResetForStartCode(s32 startCode) {
    ResetGame();
}

s32 MultiBallScene::Release() {
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            delete mPlayers[i];
            mPlayers[i] = NULL;
        }
    }
    return 1;
}

BOOL MultiBallScene::TryContinueFrameStart() {
    return LiveScene::TryContinueFrameStart() != 0;
}

s32 MultiBallScene::UpdateOnVBlank() {
    if (MultiCameraScene::UpdateOnVBlank() == 0) {
        return 0;
    }
    WriteScreenEntryBuffer();
    return 1;
}

BOOL MultiBallScene::TryContinueVBlankWrite() {
    if (GetOpenCount() == 0) {
        if (gCurrentCameraIndex == 0) {
            SetMainBg2Scroll(256, (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272);
            SetMainBg3Scroll(0, (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272);
            reg_G2_BG2OFS = (((mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272) << 16 & 0x1ff0000) | 0x100;
            reg_G2_BG3OFS = ((mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272) << 16 & 0x1ff0000;
        } else {
            SetMainBg2Scroll(0, mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12);
            SetMainBg3Scroll(0, mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12);
            reg_G2_BG2OFS = (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) << 16 & 0x1ff0000;
            reg_G2_BG3OFS = (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) << 16 & 0x1ff0000;
        }
    }
    return MultiCameraScene::TryContinueVBlankWrite() != 0;
}

s32 MultiBallScene::AdvanceOnExecute() {
    for (s32 i = 0; i < 128; i++) {
        mPieceSequences[i].AdvanceImage();
    }
    mRankRows.AdvanceHandlerFunc();
    s32 prevScrollPosByPlayer[4];
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            prevScrollPosByPlayer[i] = mScrollPosByPlayer[i].mY;
            mPlayers[i]->SetPrevPosAndRotation();
            if (mMarkerRemainingByPlayer[i] > 0) {
                mMarkerRemainingByPlayer[i] = mMarkerRemainingByPlayer[i] - 1;
            }
        }
    }
    s32 maxScrollPos = (mRowCount << 16) - 0x1d0000;
    switch (mState) {
        case MULTI_BALL_SCENE_STATE_COUNTDOWN:
            mCountdownRemaining--;
            if (mCountdownRemaining == 60) {
                mState = MULTI_BALL_SCENE_STATE_FRAMES_REMAINING;
                OpenButton(13, 128, 96, 0, -1, 16);
                StartSound(NCS_SE_SYS_START_COUNT_0);
            } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
                StartSound(NCS_SE_SYS_START_COUNT_1);
            }
            break;

        case MULTI_BALL_SCENE_STATE_FRAMES_REMAINING: {
            if (mCountdownRemaining > 0) {
                mCountdownRemaining--;
                if (mCountdownRemaining == 0) {
                    RemoveButtonsOfKind(13);
                }
            }
            mFramesRemaining--;
            if (mFramesRemaining <= 0) {
                mState = MULTI_BALL_SCENE_STATE_END_FRAMES;
                SetLowMusicTargetBigStepFlagOn();
            }
            s32 framesRemaining = mFramesRemaining;
            if (framesRemaining % 60 == 0 && framesRemaining >= 0) {
                if (framesRemaining == 0) {
                    StartSound(NCS_SE_VS_TIMEUP_A);
                } else if (framesRemaining <= 180) {
                    StartSound(NCS_SE_VS_COUNT_A0);
                } else if (framesRemaining <= 360) {
                    StartSound(NCS_SE_VS_COUNT_A1);
                } else if (framesRemaining <= 600) {
                    StartSound(NCS_SE_VS_COUNT_A2);
                }
            }
            if (mTimerSlideRemaining > 0) {
                mTimerSlideRemaining--;
            }
            for (s32 i = 0; i < 4; i++) {
                if (mPlayers[i] != NULL) {
                    mPlayers[i]->UpdateTouchDragAndMove();
                    if (mIsFinishedByPlayer[i] != TRUE) {
                        mElapsedFramesByPlayer[i]++;
                        if (mPlayers[i]->mPos.mY - mPlayers[i]->mRadius < (mFinishY << 12) + 0x10000) {
                            mPlayers[i]->mIsFinished = TRUE;
                            mIsFinishedByPlayer[i] = TRUE;
                            if (i == gOwnParticipantIndex) {
                                OpenButton(4, 128, 96, 0, -1, 16);
                            }
                            StartSound2(NCS_SE_MGH_SB_GOAL);
                            mFinishedCount++;
                            if (mState != MULTI_BALL_SCENE_STATE_END_FRAMES) {
                                if (mFinishedCount >= gPresentParticipantCount) {
                                    SetLowMusicTargetBigStepFlagOn();
                                    mState = MULTI_BALL_SCENE_STATE_END_FRAMES;
                                }
                            }
                        }
                    }
                }
            }
            if (mPlayers[gOwnParticipantIndex]->mPos.mY < MULTI_BALL_SCENE_MAIN_ON_BOTTOM_MIN_Y) {
                mMainOnBottom = FALSE;
            } else {
                mMainOnBottom = TRUE;
            }
            for (s32 i = 0; i < 4; i++) {
                if (mPlayers[i] != NULL) {
                    mScrollPosByPlayer[i].mY = mPlayers[i]->mPos.mY - 0x190000;
                    if (mScrollPosByPlayer[i].mY > prevScrollPosByPlayer[i]) {
                        mScrollPosByPlayer[i].mY = prevScrollPosByPlayer[i];
                    }
                    if (mScrollPosByPlayer[i].mY < 0) {
                        mScrollPosByPlayer[i].mY = 0;
                    }
                    if (mScrollPosByPlayer[i].mY >= maxScrollPos) {
                        mScrollPosByPlayer[i].mY = maxScrollPos;
                    }
                    mPlayers[i]->UpdateRotationFromVelocity();
                }
            }
            for (s32 i = 0; i < 4; i++) {
                if (i != gOwnParticipantIndex && mPlayers[i] != NULL) {
                    MultiBall *localBallPtr = mPlayers[gOwnParticipantIndex];
                    MultiBall *otherBallPtr = mPlayers[i];
                    if (localBallPtr->mPos.mY > otherBallPtr->mPos.mY &&
                        localBallPtr->mPrevPos.mY <= otherBallPtr->mPrevPos.mY) {
                        if (mMarkerRemainingByPlayer[i] < 120) {
                            mMarkerRemainingByPlayer[i] = 120;
                        }
                    }
                }
            }
            break;
        }

        case MULTI_BALL_SCENE_STATE_END_FRAMES: {
            for (s32 i = 0; i < 4; i++) {
                if (mPlayers[i] != NULL) {
                    if (mIsFinishedByPlayer[i] == TRUE) {
                        mPlayers[i]->ResolveContacts();
                        mPlayers[i]->BrakeVelocityAfterFinish();
                        PlaneVector *positionPtr = &mPlayers[i]->mPos;
                        s32 *velocityPtr = &mPlayers[i]->mVelocity.mX;
                        positionPtr->mX += velocityPtr[0];
                        positionPtr->mY += velocityPtr[1];
                        if (mPlayers[gOwnParticipantIndex]->mPos.mY < MULTI_BALL_SCENE_MAIN_ON_BOTTOM_MIN_Y) {
                            mMainOnBottom = FALSE;
                        } else {
                            mMainOnBottom = TRUE;
                        }
                    } else if (mEndFrames < 60) {
                        mPlayers[i]->AccelerateVelocity();
                    } else if (mPlayers[i]->mRadius > 0) {
                        mPlayers[i]->mRadius -= 0x1000;
                        if (mPlayers[i]->mRadius <= 0) {
                            mPlayers[i]->mRadius = 0;
                            s32 burstRow =
                                mScrollPosByPlayer[gOwnParticipantIndex].mY - mPlayers[i]->mPos.mY + 0x110000;
                            s32 burstColumn = mPlayers[i]->mPos.mX - 0x80000;
                            Vector burstPos(burstColumn, burstRow, 0x20000);
                            u32 firstBurstId;
                            {
                                Vector firstBurstPos(burstColumn, burstRow, 0x20000);
                                firstBurstId = KeepOrAddEmitterEntry(0, 4, firstBurstPos, NULL, NULL, NULL, NULL);
                            }
                            u32 secondBurstId;
                            {
                                Vector secondBurstPos(burstPos);
                                secondBurstId = KeepOrAddEmitterEntry(0, 5, secondBurstPos, NULL, NULL, NULL, NULL);
                            }
                            ParticleEmitter *firstBurstPtr = GetEmitterByHandleUnchecked(firstBurstId);
                            if (firstBurstPtr != NULL) {
                                firstBurstPtr->mEmitRadius = -32222;
                                firstBurstPtr->mRadialSpeed = 0x2e14;
                                firstBurstPtr->mAxisSpeed = 0x29cf;
                                firstBurstPtr->mStartSize = 0xc5f;
                            }
                            ParticleEmitter *secondBurstPtr = GetEmitterByHandleUnchecked(secondBurstId);
                            if (secondBurstPtr != NULL) {
                                secondBurstPtr->mRadialSpeed = 0x4b17;
                                secondBurstPtr->mStartSize = 0x3999;
                            }
                            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_OVER, mPlayers[i]->mPos.mX);
                        }
                    }
                    mPlayers[i]->UpdateRotationFromVelocity();
                }
            }
            for (s32 i = 0; i < 4; i++) {
                if (mPlayers[i] != NULL) {
                    mScrollPosByPlayer[i].mY = mPlayers[i]->mPos.mY - 0x190000;
                    if (mScrollPosByPlayer[i].mY > prevScrollPosByPlayer[i]) {
                        mScrollPosByPlayer[i].mY = prevScrollPosByPlayer[i];
                    }
                    if (mScrollPosByPlayer[i].mY < 0) {
                        mScrollPosByPlayer[i].mY = 0;
                    }
                    if (mScrollPosByPlayer[i].mY >= maxScrollPos) {
                        mScrollPosByPlayer[i].mY = maxScrollPos;
                    }
                }
            }
            s32 isAllShrunk = 1;
            for (s32 i = 0; i < 4; i++) {
                if (mPlayers[i] != NULL && mIsFinishedByPlayer[i] == FALSE && mPlayers[i]->mRadius > 0) {
                    isAllShrunk = 0;
                    break;
                }
            }
            if (mEndFrames < 60 || isAllShrunk == 1) {
                mEndFrames++;
            }
            if (mEndFrames >= 90) {
                for (s32 i = 0; i < 4; i++) {
                    if ((gParticipantFlags[i] & 2) != 0) {
                        s32 rank = 0;
                        if (mPlayers[i]->mIsFinished != FALSE) {
                            for (s32 j = 0; j < 4; j++) {
                                if ((gParticipantFlags[j] & 2) != 0 && mPlayers[j]->mIsFinished != FALSE) {
                                    if (mElapsedFramesByPlayer[j] < mElapsedFramesByPlayer[i]) {
                                        rank++;
                                    }
                                }
                            }
                        } else {
                            for (s32 j = 0; j < 4; j++) {
                                if ((gParticipantFlags[j] & 2) != 0) {
                                    if (mPlayers[j]->mIsFinished != FALSE) {
                                        rank++;
                                    } else if (mPlayers[j]->mPos.mY < mPlayers[i]->mPos.mY) {
                                        rank++;
                                    }
                                }
                            }
                        }
                        mRankByPlayer[i] = rank;
                    }
                }
                for (s32 i = 0; i < 4; i++) {
                    if ((gParticipantFlags[i] & 2) != 0) {
                        if (mPlayers[i]->mIsFinished != FALSE) {
                            mRankRows.SetRowRank((s16) mRankByPlayer[i], i);
                            mRankRows.SetRowValue(i, (s16) mElapsedFramesByPlayer[i]);
                        } else {
                            s32 travelledDistance = (mStartY - (mPlayers[i]->mPos.mY >> 12)) / 8;
                            if (travelledDistance < 0) {
                                travelledDistance = 0;
                            }
                            mRankRows.SetRowRank((s16) mRankByPlayer[i], i);
                            mRankRows.mRows[i].mSecondValue = travelledDistance;
                            mRankRows.mRows[i].mHasSecondValue = 1;
                        }
                    }
                }
                RemoveButtonsOfKind(4);
                mRankRows.StartRanking();
                mState = MULTI_BALL_SCENE_STATE_RANKING;
            }
            break;
        }

        case MULTI_BALL_SCENE_STATE_RANKING:
            if (mRankRows.mIsRevealDone != FALSE) {
                SetKindLayer(1);
                if (IsAllTied()) {
                    StartLiveSceneState(12);
                } else {
                    StartLiveSceneState(GetRank(gOwnParticipantIndex) + 21);
                }
                mState = MULTI_BALL_SCENE_STATE_AFTER_RANKING;
            }
            break;

        case MULTI_BALL_SCENE_STATE_AFTER_RANKING:
            break;
    }
    ResolvePlayerContacts();
    AdvanceDrifters();
    RefreshCamerasAndModelMatrices();
    RefreshRanks();
    return 1;
}

BOOL MultiBallScene::IsAllTied() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mRankByPlayer[i] > 0) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

s32 MultiBallScene::GetRank(s32 playerIndex) {
    return mRankByPlayer[playerIndex];
}

void MultiBallScene::RefreshRanks() {
    s32 finishedCount = 0;
    s32 maxRank = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL && mPlayers[i]->mIsFinished != FALSE) {
            s32 rank = 0;
            finishedCount++;
            for (s32 j = 0; j < 4; j++) {
                if (mPlayers[j] != NULL && mPlayers[j]->mIsFinished != FALSE) {
                    if (mElapsedFramesByPlayer[i] > mElapsedFramesByPlayer[j]) {
                        rank++;
                    }
                }
            }
            mRankByPlayer[i] = rank;
            if (maxRank < rank) {
                maxRank = rank;
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL && mPlayers[i]->mIsFinished == FALSE) {
            s32 unfinishedRank = finishedCount;
            for (s32 j = 0; j < 4; j++) {
                if (mPlayers[j] != NULL && mPlayers[j]->mIsFinished == FALSE) {
                    if (mPlayers[i]->mPos.mY > mPlayers[j]->mPos.mY) {
                        unfinishedRank++;
                    }
                }
            }
            mRankByPlayer[i] = unfinishedRank;
            if (maxRank < unfinishedRank) {
                maxRank = unfinishedRank;
            }
        }
    }
}

s32 MultiBallScene::DrawObject() {
    s32 localPlayerIndex;
    s32 ownParticipantIndex;
    mRankRows.DrawRows();
    mPieceCycleFrames++;
    if (mPieceCycleFrames >= 32) {
        mPieceCycleFrames = 0;
    }
    mMarkerCycleFrames++;
    if (mMarkerCycleFrames >= 60) {
        mMarkerCycleFrames = 0;
    }
    if (mState == MULTI_BALL_SCENE_STATE_FRAMES_REMAINING) {
        if (mPlayers[gOwnParticipantIndex] != NULL && mPlayers[gOwnParticipantIndex]->mIsFinished == FALSE) {
            DrawEntriesOnLower(gOwnRankEntries[mRankByPlayer[gOwnParticipantIndex]], 32, 32, -1, 0);
        }
    }
    ownParticipantIndex = gOwnParticipantIndex;
    if (mPlayers[ownParticipantIndex] != NULL) {
        if ((mMarkerCycleFrames >= 30 && mState == MULTI_BALL_SCENE_STATE_COUNTDOWN) ||
            mState == MULTI_BALL_SCENE_STATE_FRAMES_REMAINING) {
            MultiBall *ballPtr = mPlayers[gOwnParticipantIndex];
            DrawEntryByIndex(
                ownParticipantIndex, (ballPtr->mPos.mX - mScrollPosByPlayer[ownParticipantIndex].mX) >> 12,
                ((ballPtr->mPos.mY + ballPtr->mRadius - mScrollPosByPlayer[ownParticipantIndex].mY) >> 12) - 248, -1,
                -1);
            DrawEntriesOnBoth(gMultiBallEntryLists[ownParticipantIndex],
                              (mPlayers[ownParticipantIndex]->mPos.mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >>
                                  12,
                              ((mPlayers[ownParticipantIndex]->mPos.mY + mPlayers[ownParticipantIndex]->mRadius -
                                mScrollPosByPlayer[gOwnParticipantIndex].mY) >>
                               12) -
                                  256,
                              -1, 0);
        }
        DrawEntriesOnBoth(
            gEntryListPair.mFirstEntries, 240,
            ((mPlayers[gOwnParticipantIndex]->mPos.mY >> 12) - mFinishY) * 124 / (mStartY - mFinishY) + 34, -1, 0);
        s32 localPlayerIndexCopy = gOwnParticipantIndex;
        DrawEntriesOnBoth(
            gProgressEntriesByParticipant[localPlayerIndexCopy], 228,
            ((mPlayers[localPlayerIndexCopy]->mPos.mY >> 12) - mFinishY) * 124 / (mStartY - mFinishY) + 34, -1, 0);
    }
    for (s32 i = 0; i < 4; i++) {
        localPlayerIndex = gOwnParticipantIndex;
        if (i != localPlayerIndex && mPlayers[i] != NULL) {
            if (mState == MULTI_BALL_SCENE_STATE_COUNTDOWN || mMarkerRemainingByPlayer[i] > 0) {
                DrawEntryByIndex(
                    i, (mPlayers[i]->mPos.mX - mScrollPosByPlayer[localPlayerIndex].mX) >> 12,
                    ((mPlayers[i]->mPos.mY - mPlayers[i]->mRadius - mScrollPosByPlayer[localPlayerIndex].mY) >> 12) -
                        280,
                    -1, -1);
            }
            DrawEntriesOnBoth(gEntryListPair.mFirstEntries, 240,
                              ((mPlayers[i]->mPos.mY >> 12) - mFinishY) * 124 / (mStartY - mFinishY) + 34, -1, 0);
            DrawEntriesOnBoth(gProgressEntriesByParticipant[i], 228,
                              ((mPlayers[i]->mPos.mY >> 12) - mFinishY) * 124 / (mStartY - mFinishY) + 34, -1, 0);
        }
    }
    DrawEntriesOnBoth(gEntryListPair.mSecondEntries, 240, 96, -1, 0);
    Vector lightVector(0, 0, -4088);
    lightVector.RotateYZ(-8192);
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            mPlayers[i]->DrawModel();
        }
    }
    WriteVisibleTileRows();
    for (s32 i = 0; i < 128; i++) {
        if (mPieceActive[i] == TRUE) {
            localPlayerIndex = gOwnParticipantIndex;
            ownParticipantIndex = mPiecePos[i].mY;
            if (ownParticipantIndex >= mScrollPosByPlayer[gOwnParticipantIndex].mY - 0x20000) {
                if (ownParticipantIndex < mScrollPosByPlayer[localPlayerIndex].mY + 0x1a0000 + (GetScreenGap() << 12)) {
                    if (mPieceKind[i] == MULTI_BALL_PIECE_KIND_CYCLE_UPPER) {
                        s32 imageIndex = (mPieceCycleFrames / 4) & 7;
                        if (mPieceTouched[i] == TRUE) {
                            imageIndex += 8;
                        }
                        DrawEntriesOnBoth(
                            gKind1PieceCycleEntries[imageIndex],
                            (mPiecePos[i].mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                            ((ownParticipantIndex - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272, -1, -1);
                    } else if (mPieceKind[i] == MULTI_BALL_PIECE_KIND_SEQUENCE_REMOVED) {
                        mPieceSequences[i].DrawImage(
                            (mPiecePos[i].mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                            ((ownParticipantIndex - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272);
                    } else {
                        DrawEntriesOnBoth(
                            gMultiPieceEntriesPointer,
                            (mPiecePos[i].mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                            ((ownParticipantIndex - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272, -1, 2);
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 128; i++) {
        if (mDecorActive[i] == TRUE) {
            localPlayerIndex = gOwnParticipantIndex;
            ownParticipantIndex = mDecorPos[i].mY;
            if (ownParticipantIndex >= mScrollPosByPlayer[gOwnParticipantIndex].mY - 0x40000) {
                if (ownParticipantIndex < mScrollPosByPlayer[localPlayerIndex].mY + 0x1c0000 + (GetScreenGap() << 12)) {
                    switch (mDecorKind[i]) {
                        case 0:
                        case 1:
                        case 2:
                            DrawEntriesOnBoth(
                                gDecorKind0To2Image,
                                (mDecorPos[i].mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                                ((ownParticipantIndex - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272, -1,
                                1);
                            break;
                        case MULTI_BALL_SCENE_DECOR_KIND_BY_SIDE: {
                            s32 decorColumn = mDecorPos[i].mX;
                            DrawEntriesOnBoth(
                                gMultiBallDecorEntryTable[decorColumn < 0x80000 ? 1 : 0],
                                (decorColumn - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                                ((ownParticipantIndex - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272, -1,
                                1);
                            break;
                        }
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            DrawEntriesOnBoth(
                gStartPosEntryPointer, (mPlayers[i]->mStartPos.mX - mScrollPosByPlayer[gOwnParticipantIndex].mX) >> 12,
                ((mPlayers[i]->mStartPos.mY - mScrollPosByPlayer[gOwnParticipantIndex].mY) >> 12) - 272, -1, 2);
        }
    }
    s32 countdownFrames = mCountdownRemaining;
    if (countdownFrames <= 240 && countdownFrames > 60) {
        s32 countdownDigit = countdownFrames / 60;
        if (countdownDigit >= 4) {
            countdownDigit = 3;
        }
        DrawFourDigitNumberWithMatrix(128, 96, countdownDigit, -1, -1, 2048, 0, 0);
    } else if (mState == MULTI_BALL_SCENE_STATE_FRAMES_REMAINING || mState == 2 || (mState == 3 && mUnk_f38 > 0) ||
               (mState == MULTI_BALL_SCENE_STATE_END_FRAMES && mEndFrames <= 60)) {
        s32 framesRemaining = mFramesRemaining;
        s32 secondsWhole = framesRemaining / 60;
        s32 hundredths = framesRemaining % 60 * 100 / 60;
        s32 digitRow;
        if (mTimerSlideRemaining < 600) {
            digitRow = 12;
        } else if (mTimerSlideRemaining >= 630) {
            digitRow = -260;
        } else {
            digitRow = (600 - mTimerSlideRemaining) * 272 / 30 + 12;
        }
        DrawNumberByDivision(132, digitRow, secondsWhole, -1, -1, 1, 0);
        DrawNumberByDivision(156, digitRow, hundredths / 10, -1, -1, 1, 0);
        s32 lastDigit = hundredths % 10;
        if (lastDigit == 5 || lastDigit == 0) {
            DrawNumberByDivision(172, digitRow, lastDigit, -1, -1, 1, 0);
        } else {
            DrawNumberByDivision(172, digitRow, lastDigit + 1, -1, -1, 1, 0);
        }
        DrawMatrixEntryOnBothAsIs(gMultiEntryLists[3], 92, digitRow, NULL);
        DrawMatrixEntryOnBothAsIs(gMultiEntryLists[26], 144, digitRow, NULL);
    }
    DrawDrifters();
    return 1;
}

void MultiBallScene::ResetGame() {
    mStartY = 0x2fc0;
    mFinishY = 400;
    mRowCount = 768;
    reg_GX_POWCNT &= ~0x8000;
    mMainOnBottom = TRUE;
    SetScreenGap(80);
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            mPlayers[i]->ResetToStartPos();
            mIsFinishedByPlayer[i] = FALSE;
            mElapsedFramesByPlayer[i] = 0;
            s32 startRow = mPlayers[i]->mPos.mY;
            mScrollPosByPlayer[i].mX = 0;
            mScrollPosByPlayer[i].mY = startRow - 0x190000;
            mMarkerRemainingByPlayer[i] = 0;
        }
    }
    mFramesRemaining = 3600;
    if (gCurrentCameraIndex == 0) {
        SetMainBg2Scroll(256, (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272);
        SetMainBg3Scroll(0, (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272);
        reg_G2_BG2OFS = (((mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272) << 16 & 0x1ff0000) | 0x100;
        reg_G2_BG3OFS = ((mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272) << 16 & 0x1ff0000;
    } else {
        SetMainBg2Scroll(0, mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12);
        SetMainBg3Scroll(0, mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12);
        reg_G2_BG2OFS = (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) << 16 & 0x1ff0000;
        reg_G2_BG3OFS = (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) << 16 & 0x1ff0000;
    }
    RefreshCamerasAndModelMatrices();
    mTimerSlideRemaining = 3600;
    mState = MULTI_BALL_SCENE_STATE_COUNTDOWN;
    ResetDrifters();
    mCountdownRemaining = 241;
    mEndFrames = 0;
    mPieceCycleFrames = 0;
    mMarkerCycleFrames = 0;
    mUnk_f38 = 0;
    mFinishedCount = 0;
    for (s32 i = 0; i < 4; i++) {
        mRankByPlayer[i] = i;
    }
}

void MultiBallScene::ResetMapPiecesAndDecor() {
    for (s32 i = 0; i < 128; i++) {
        mPieceActive[i] = FALSE;
        mPieceIsRemoved[i] = FALSE;
        mPieceKind[i] = 0;
        mPieceTouched[i] = FALSE;
        mPieceSequences[i].SetupFromTable(gFirstAndSecondSequenceTables, 2, 1, 1, 1);
        mPieceSequences[i].mIsRunning = FALSE;
        mPieceSequences[i].mScreenGap = GetScreenGap();
        mPieceSequences[i].TryStartImage(0);
    }
    for (s32 i = 0; i < 128; i++) {
        mDecorActive[i] = FALSE;
    }
    mFinishCenterX = 0;
    s32 leftWall = 2;
    s32 rightWall = 13;
    s32 leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
    s32 rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
    s32 row = mRowCount - 1;
    s32 prevLeftSlope;
    s32 prevRightSlope;
    s32 pieceCooldown = 18;
    for (; row >= 0; row--) {
        prevLeftSlope = leftSlope;
        prevRightSlope = rightSlope;
        leftSlope = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
        rightSlope = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
        if (row >= mRowCount - 8) {
            leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
            rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
        } else if (row <= mFinishY / 16) {
            leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
            rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
        } else {
            s32 gapWidth = rightWall - leftWall;
            if (gapWidth <= 11) {
                if (leftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
                    leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                }
                if (rightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
                    rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                }
            } else if (gapWidth == 12 && leftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS &&
                       rightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
                leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
            } else if (gapWidth >= 14) {
                if (leftSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS) {
                    leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                }
                if (rightSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS) {
                    rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                }
            } else if (gapWidth == 13 && leftSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS &&
                       rightSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS) {
                leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
            }
        }
        switch (leftSlope) {
            case MULTI_BALL_SCENE_WALL_SLOPE_NONE:
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_NARROWS:
                if (prevLeftSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS) {
                    leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                } else if (leftWall >= 6) {
                    if (prevLeftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NONE) {
                        leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_WIDENS;
                        leftWall--;
                    } else {
                        leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                    }
                }
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_WIDENS:
                if (prevLeftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
                    leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                } else if (leftWall < 1) {
                    if (prevLeftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NONE) {
                        leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NARROWS;
                    } else {
                        leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                    }
                } else {
                    leftWall--;
                }
                break;
            default:
                leftSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                break;
        }
        switch (rightSlope) {
            case MULTI_BALL_SCENE_WALL_SLOPE_NONE:
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_NARROWS:
                if (prevRightSlope == MULTI_BALL_SCENE_WALL_SLOPE_WIDENS) {
                    rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                } else if (rightWall <= 10) {
                    if (prevRightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NONE) {
                        rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_WIDENS;
                        rightWall++;
                    } else {
                        rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                    }
                }
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_WIDENS:
                if (prevRightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
                    rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                } else if (rightWall >= 15) {
                    if (prevRightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NONE) {
                        rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NARROWS;
                    } else {
                        rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                    }
                } else {
                    rightWall++;
                }
                break;
            default:
                rightSlope = MULTI_BALL_SCENE_WALL_SLOPE_NONE;
                break;
        }
        for (s32 i = 0; i < leftWall; i++) {
            mTileKinds[i][row] = MULTI_TILE_SOLID_FULL;
        }
        switch (leftSlope) {
            case MULTI_BALL_SCENE_WALL_SLOPE_NONE:
                mTileKinds[leftWall][row] = MULTI_TILE_SOLID_LEFT_HALF;
                mTileKinds[leftWall + 1][row] = MULTI_TILE_EMPTY;
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_NARROWS:
                mTileKinds[leftWall][row] = MULTI_TILE_SOLID_NOT_BOTTOM_RIGHT;
                mTileKinds[leftWall + 1][row] = MULTI_TILE_SOLID_TOP_LEFT;
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_WIDENS:
                mTileKinds[leftWall][row] = MULTI_TILE_SOLID_NOT_TOP_RIGHT;
                mTileKinds[leftWall + 1][row] = MULTI_TILE_SOLID_BOTTOM_LEFT;
                break;
        }
        for (s32 i = leftWall + 2; i < rightWall - 1; i++) {
            mTileKinds[i][row] = MULTI_TILE_EMPTY;
        }
        switch (rightSlope) {
            case MULTI_BALL_SCENE_WALL_SLOPE_NONE:
                mTileKinds[rightWall - 1][row] = MULTI_TILE_EMPTY;
                mTileKinds[rightWall][row] = MULTI_TILE_SOLID_RIGHT_HALF;
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_NARROWS:
                mTileKinds[rightWall - 1][row] = MULTI_TILE_SOLID_TOP_RIGHT;
                mTileKinds[rightWall][row] = MULTI_TILE_SOLID_NOT_BOTTOM_LEFT;
                break;
            case MULTI_BALL_SCENE_WALL_SLOPE_WIDENS:
                mTileKinds[rightWall - 1][row] = MULTI_TILE_SOLID_BOTTOM_RIGHT;
                mTileKinds[rightWall][row] = MULTI_TILE_SOLID_NOT_TOP_LEFT;
                break;
        }
        for (s32 i = rightWall + 1; i < 16; i++) {
            mTileKinds[i][row] = MULTI_TILE_SOLID_FULL;
        }
        if (leftSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
            leftWall++;
        }
        if (rightSlope == MULTI_BALL_SCENE_WALL_SLOPE_NARROWS) {
            rightWall--;
        }
        if (row == mFinishY / 16 - 1) {
            mFinishCenterX = ((rightWall + leftWall + 1) * 16 / 2) << 12;
        }
        if (row > mFinishY / 16 + 17) {
            if (pieceCooldown > 0) {
                pieceCooldown--;
            } else {
                if (rightWall - leftWall >= 13) {
                    if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) == 0) {
                        s32 pieceColumn =
                            leftWall +
                            ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * (rightWall - leftWall - 3) >> 15) + 2;
                        mTileKinds[pieceColumn][row] = 12;
                        pieceCooldown = 16;
                        for (s32 i = 0; i < 128; i++) {
                            if (mPieceActive[i] == FALSE) {
                                mPiecePos[i].mX = (pieceColumn * 16 + 8) << 12;
                                mPiecePos[i].mY = (row * 16 + 8) << 12;
                                mPieceActive[i] = TRUE;
                                break;
                            }
                        }
                    }
                } else if (rightWall - leftWall >= 10) {
                    if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) == 0) {
                        s32 sidePieceColumn;
                        if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) == 0) {
                            sidePieceColumn = leftWall + 2;
                        } else {
                            sidePieceColumn = rightWall - 2;
                        }
                        mTileKinds[sidePieceColumn][row] = 12;
                        pieceCooldown = 16;
                        for (s32 i = 0; i < 128; i++) {
                            if (mPieceActive[i] == FALSE) {
                                mPiecePos[i].mX = (sidePieceColumn * 16 + 8) << 12;
                                mPiecePos[i].mY = (row * 16 + 8) << 12;
                                mPieceActive[i] = TRUE;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 128; i++) {
        if (mPieceActive[i] == TRUE) {
            if (mPiecePos[i].mY < (mRowCount << 16) / 2) {
                s32 removableRoll = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
                if (removableRoll <= 1) {
                    mPieceKind[i] = MULTI_BALL_PIECE_KIND_SEQUENCE_REMOVED;
                }
            } else if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) == 0) {
                mPieceKind[i] = MULTI_BALL_PIECE_KIND_SEQUENCE_REMOVED;
            }
        }
    }
    for (s32 i = mFinishY / 16 - 1; i <= mFinishY / 16; i++) {
        for (s32 pieceColumn = 0; pieceColumn < 16; pieceColumn++) {
            u16 tileKind = mTileKinds[pieceColumn][i];
            if (tileKind == MULTI_TILE_EMPTY) {
                mTileKinds[pieceColumn][i] = MULTI_TILE_FINISH_ROW_EMPTY;
            } else if (tileKind == MULTI_TILE_SOLID_LEFT_HALF) {
                mTileKinds[pieceColumn][i] = MULTI_TILE_FINISH_ROW_SOLID_LEFT_HALF;
            } else if (tileKind == MULTI_TILE_SOLID_RIGHT_HALF) {
                mTileKinds[pieceColumn][i] = MULTI_TILE_FINISH_ROW_SOLID_RIGHT_HALF;
            }
        }
    }
    s32 decorCount = 0;
    s32 i;
    for (i = mRowCount - 1; i >= 0; i--) {
        for (s32 pieceColumn = 0; pieceColumn < 16; pieceColumn++) {
            if (mTileKinds[pieceColumn][i] == MULTI_TILE_SOLID_FULL) {
                s32 decorRoll = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15;
                if (decorRoll < 4) {
                    mTileKinds[pieceColumn][i] = decorRoll + 29;
                } else if (decorRoll == 4) {
                    if (decorCount < 128) {
                        mDecorPos[decorCount].mX = (pieceColumn * 16 + 8) << 12;
                        mDecorPos[decorCount].mY = (i * 16 + 8) << 12;
                        mDecorActive[decorCount] = TRUE;
                        mDecorKind[decorCount] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                        decorCount++;
                    }
                }
            }
        }
    }
}

static inline void SetCameraTargetXyz(Camera *camera, s32 targetX, s32 targetY, s32 targetZ) {
    camera->mCamTarget.x = targetX;
    camera->mCamTarget.y = targetY;
    camera->mCamTarget.z = targetZ;
}

static inline void SetCameraPosXyz(Camera *camera, s32 posX, s32 posY, s32 posZ) {
    camera->mCamPos.x = posX;
    camera->mCamPos.y = posY;
    camera->mCamPos.z = posZ;
}

static inline void AddPlaneVectorInPlace(PlaneVector *destination, const PlaneVector &addend) {
    destination->mX += addend.mX;
    destination->mY += addend.mY;
}

static inline void SubtractPlaneVectorInPlace(PlaneVector &vector, const PlaneVector &subtrahend) {
    vector.mX -= subtrahend.mX;
    vector.mY -= subtrahend.mY;
}

void MultiBallScene::WriteTileRow(s32 row, s32 half) {
    if (half == 1) {
        s32 rowOffset = row & 15;
        rowOffset <<= 6;
        for (s32 i = 0; i < 16; i++) {
            u16 tileKind = mTileKinds[i][row];
            u16 *entryPtr = &mScreenEntryBuffer[rowOffset + i * 2];
            MIi_CpuClear16(gMultiTileEntries[tileKind][0], entryPtr, 2);
            MIi_CpuClear16(gMultiTileEntries[tileKind][1], entryPtr + 1, 2);
            MIi_CpuClear16(gMultiTileEntries[tileKind][2], entryPtr + 32, 2);
            MIi_CpuClear16(gMultiTileEntries[tileKind][3], entryPtr + 33, 2);
        }
    } else {
        s32 secondRowOffset = row & 15;
        secondRowOffset <<= 6;
        secondRowOffset += 0x400;
        for (s32 i = 0; i < 16; i++) {
            u16 secondTileKind = mTileKinds[i][row];
            u16 *secondEntryPtr = &mScreenEntryBuffer[secondRowOffset + i * 2];
            MIi_CpuClear16(gMultiTileEntries[secondTileKind][0], secondEntryPtr, 2);
            MIi_CpuClear16(gMultiTileEntries[secondTileKind][1], secondEntryPtr + 1, 2);
            MIi_CpuClear16(gMultiTileEntries[secondTileKind][2], secondEntryPtr + 32, 2);
            MIi_CpuClear16(gMultiTileEntries[secondTileKind][3], secondEntryPtr + 33, 2);
        }
    }
}

void MultiBallScene::WriteVisibleTileRows() {
    s32 half = 1;
    s32 firstRow = (mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) / 16 - 2;
    if (firstRow < 0) {
        firstRow = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        WriteTileRow(firstRow, half);
        firstRow++;
    }
    s32 passCount = 0;
    s32 secondRow = ((mScrollPosByPlayer[gOwnParticipantIndex].mY >> 12) + 272) / 16 - 2;
    s32 secondHalf = 0;
    for (; passCount < 16; passCount++) {
        if (secondRow >= mRowCount) {
            return;
        }
        WriteTileRow(secondRow, secondHalf);
        secondRow++;
    }
}

void MultiBallScene::WriteScreenEntryBuffer() {
    MIi_CpuCopy16(mScreenEntryBuffer, G2_GetBG2ScrPtr(), 0x1000);
}

void MultiBallScene::ResolvePlayerContacts() {
    for (s32 i = 0; i < 4; i++) {
        MultiBall *ballPtr = mPlayers[i];
        if (ballPtr != NULL) {
            if (ballPtr->mContactTimer > 0) {
                ballPtr->mContactTimer--;
            }
        }
    }
    s32 firstVelocityZero = 0;
    s32 secondVelocityZero = 0;
    s32 offsetScale = 0x800;
    s32 collisionCooldown = 10;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            MultiBall *pairFirstPtr = mPlayers[i];
            if (pairFirstPtr->mContactTimer <= 0 && pairFirstPtr->mIsFinished == FALSE) {
                s32 firstReach = pairFirstPtr->mRadius * 5 / 4;
                s32 firstReachSquared = MUL_FIXED12_ROUNDED(firstReach, firstReach);
                for (s32 otherIndex = i + 1; otherIndex < 4; otherIndex++) {
                    if ((gParticipantFlags[otherIndex] & 2) != 0) {
                        if (mPlayers[otherIndex]->mContactTimer <= 0 && mPlayers[otherIndex]->mIsFinished == FALSE) {
                            s32 secondReach = mPlayers[otherIndex]->mRadius * 5 / 4;
                            s32 secondReachSquared = MUL_FIXED12_ROUNDED(secondReach, secondReach);
                            PlaneVector offset;
                            MultiBall *pairSecondPtr = mPlayers[otherIndex];
                            MultiBall *firstBallPtr = mPlayers[i];
                            offset.SetXY(firstBallPtr->mPos.mX - pairSecondPtr->mPos.mX,
                                         firstBallPtr->mPos.mY - pairSecondPtr->mPos.mY);
                            if (offset.ComputeLengthSquared() < firstReachSquared + secondReachSquared) {
                                PlaneVector firstVelocity;
                                PlaneVector secondVelocity;
                                firstVelocity = mPlayers[i]->mVelocity;
                                secondVelocity = mPlayers[otherIndex]->mVelocity;
                                s32 firstSpeed = firstVelocity.ComputeLength();
                                s32 secondSpeed = secondVelocity.ComputeLength();
                                if (firstVelocity.TryNormalize() == 0) {
                                    firstVelocity.mX = firstVelocityZero;
                                    firstVelocity.mY = firstVelocityZero;
                                } else {
                                    firstVelocity.MultiplyInPlace(FX_Div(firstReachSquared, secondReachSquared));
                                    firstVelocity.MultiplyInPlace(firstSpeed);
                                }
                                if (secondVelocity.TryNormalize() == 0) {
                                    secondVelocity.mX = secondVelocityZero;
                                    secondVelocity.mY = secondVelocityZero;
                                } else {
                                    secondVelocity.MultiplyInPlace(FX_Div(secondReachSquared, firstReachSquared));
                                    secondVelocity.MultiplyInPlace(secondSpeed);
                                }
                                s16 angle = ComputeAngleFromComponents(offset.mY, offset.mX);
                                s32 negatedAngle = -angle;
                                firstVelocity.Rotate(negatedAngle);
                                secondVelocity.Rotate(negatedAngle);
                                s32 pairSecondPtr = firstVelocity.mX;
                                firstVelocity.mX = secondVelocity.mX;
                                secondVelocity.mX = pairSecondPtr;
                                firstVelocity.Rotate(angle);
                                secondVelocity.Rotate(angle);
                                if (offset.TryNormalize() != 0) {
                                    offset.MultiplyInPlace(offsetScale);
                                    AddPlaneVectorInPlace(&firstVelocity, offset);
                                    SubtractPlaneVectorInPlace(secondVelocity, offset);
                                }
                                if (mPlayers[i]->mPos.mY < mPlayers[otherIndex]->mPos.mY) {
                                    if (mPlayers[i]->mPos.mX < mPlayers[otherIndex]->mPos.mX) {
                                        firstVelocity.mX -= 0x1000;
                                    } else {
                                        firstVelocity.mX += 0x1000;
                                    }
                                    secondVelocity.mY -= 0x1000;
                                } else {
                                    if (mPlayers[otherIndex]->mPos.mX < mPlayers[i]->mPos.mX) {
                                        secondVelocity.mX -= 0x1000;
                                    } else {
                                        secondVelocity.mX += 0x1000;
                                    }
                                    firstVelocity.mY -= 0x1000;
                                }
                                MultiBall *ballToUpdate = mPlayers[i];
                                ballToUpdate->mVelocity.mX = firstVelocity.mX;
                                ballToUpdate->mVelocity.mY = firstVelocity.mY;
                                ballToUpdate->mContactTimer = collisionCooldown;
                                ballToUpdate = mPlayers[otherIndex];
                                ballToUpdate->mVelocity.mX = secondVelocity.mX;
                                ballToUpdate->mVelocity.mY = secondVelocity.mY;
                                ballToUpdate->mContactTimer = collisionCooldown;
                                mPlayers[i]->ShrinkRadiusWithBurst(secondSpeed, &mPlayers[i]->mPos);
                                mPlayers[otherIndex]->ShrinkRadiusWithBurst(firstSpeed, &mPlayers[otherIndex]->mPos);
                            }
                        }
                    }
                }
            }
        }
    }
}

void MultiBallScene::RefreshCamerasAndModelMatrices() {
    s32 cameraDepth = FX_Div(0xc0000, FX_SinCosTable_[0x80]);
    SetCameraTargetXyz(gFirstCamera, 0, -0x60000, 0);
    SetCameraPosXyz(gFirstCamera, 0, 0, cameraDepth);
    gFirstCamera->mFovAngle = MULTI_BALL_SCENE_CAMERA_FOV_ANGLE;
    SetCameraTargetXyz(gSecondCamera, 0, 0xb0000, 0);
    SetCameraPosXyz(gSecondCamera, 0, 0, cameraDepth);
    gSecondCamera->mFovAngle = MULTI_BALL_SCENE_CAMERA_FOV_ANGLE;
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i] != NULL) {
            mPlayers[i]->RefreshModelMatrix();
        }
    }
}

void MultiBallScene::StartSoundByVerticalDistance(s32 soundId, PlaneVector *positionPtr) {
    PlaneVector offset = ComputePairDifference(&mPlayers[gOwnParticipantIndex]->mPos, &positionPtr->mX);
    offset.mX = 0;
    s32 volume = 127 - offset.ComputeLength() / 16384;
    if (volume <= 0) {
        return;
    }
    StartSoundWithVolumeAndFixedXPan(soundId, positionPtr->mX, volume);
}
