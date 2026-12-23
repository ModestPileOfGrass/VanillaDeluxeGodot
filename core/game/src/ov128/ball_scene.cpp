#include "autoload_2/sine_table.h"
#include "ov128/common.h"
#include "main/slot_players.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "particle_system.h"
#include "ov128/ball_scene.h"
#include "types.h"
#include "ov128/rising_target_scene.h"
#include "ov128/ball_scene_ball_progress_and_fixed_decor_entries.h"
#include "ov128/thrown_shot_piece_frame_entries.h"
#include "ov128/ball_scene_not_upper_piece_entries.h"
#include "ov128/ball_scene_decor_entries.h"
#include "ov128/ball_scene_drifter_particle_images.h"
#include "main/touch_record.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/emitter_managers.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "ov128/value_table_scene_state_machine.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "model_draw_state.h"
#include "uncompress_to_halfwords.h"
#include "fixed_vector_math_3.h"
#include "ov128/oam_source_entries.h"
#include "fixed12.h"
#include "timing.h"
// declarations kept out of the headers of the cpps that define these objects (the cpps define them as pointers)
extern OamSourceEntry *gNotUpperPieceOamEntry[];
extern OamSourceEntry *gDecorOamEntry[];
extern OamSourceEntry *gStartPosOamEntry[];

static inline void ClearHalfwords(void *dest, u16 value, u32 size) {
    MIi_CpuClear16(value, dest, size);
}

Process *CreateBallScene(void) {
    return new BallScene();
}

s32 gBallSceneArchiveSlots[2] = {31, 47};

KindTableRecord gBallSceneRecord = {{CreateBallScene, 347, 347}, 1, 9, gBallSceneArchiveSlots};

BallSceneFn gDrifterStateAdvanceFuncs[3] = {&BallScene::AdvanceToRandomState, &BallScene::AdvanceFastSteps,
                                            &BallScene::AdvanceSlowAndVerticalSteps};

const s32 gDrifterNextState[2] = {1, 2};

BallSceneFn gDrifterFastStepAdvanceFuncs[4] = {&BallScene::AdvanceFastPauseThenRandomStep,
                                               &BallScene::AdvanceFastRightThenBrake,
                                               &BallScene::AdvanceFastLeftThenBrake, &BallScene::AdvanceFastBrake};

const u8 gDrifterSlowNextStep[4] = {1, 2, 0, 0};

BallSceneFn gDrifterSlowStepAdvanceFuncs[4] = {&BallScene::AdvanceSlowPauseThenRandomStep,
                                               &BallScene::AdvanceSlowRightThenBrake,
                                               &BallScene::AdvanceSlowLeftThenBrake, &BallScene::AdvanceSlowBrake};

const u8 gDrifterFastNextStep[4] = {1, 2, 0, 0};

BallSceneFn gDrifterVerticalStepAdvanceFuncs[3] = {&BallScene::AdvanceVerticalToRandomTarget,
                                                   &BallScene::AdvanceVerticalToTarget,
                                                   &BallScene::AdvanceVerticalRemainingThenLower};

const TileEntryQuad gTileEntries[33] = {
    {61952, 61952, 61952, 61952}, {62400, 62401, 62432, 62433}, {62403, 62404, 62435, 62436},
    {62307, 62308, 62339, 62340}, {62310, 62311, 62342, 62343}, {62211, 62212, 62243, 62244},
    {62214, 62215, 62246, 62247}, {62412, 62413, 62444, 62445}, {62313, 62314, 62345, 62346},
    {62316, 62317, 62348, 62349}, {62217, 62218, 62249, 62250}, {62220, 62221, 62252, 62253},
    {62406, 62407, 62438, 62439}, {62350, 62351, 62382, 62383}, {62223, 62224, 62255, 62256},
    {62226, 62227, 62258, 62259}, {62418, 62419, 62450, 62451}, {62421, 62422, 62453, 62454},
    {62325, 62326, 62357, 62358}, {62328, 62329, 62360, 62361}, {62229, 62230, 62261, 62262},
    {62232, 62233, 62264, 62265}, {62430, 62431, 62462, 62463}, {62331, 62332, 62363, 62364},
    {62334, 62335, 62366, 62367}, {62235, 62236, 62267, 62268}, {62238, 62239, 62270, 62271},
    {62421, 62351, 62453, 62383}, {62350, 62431, 62382, 62463}, {62016, 62017, 62048, 62049},
    {62019, 62020, 62051, 62052}, {62112, 62113, 62144, 62145}, {62115, 62116, 62147, 62148},
};

void BallScene::ResetDrifters() {
    for (s32 i = 0; i < 50; i++) {
        mDrifters[i].mPosX = 0;
        mDrifters[i].mPosY = 0;
        mDrifters[i].mVelocityX = 0;
        mDrifters[i].mVelocityY = 0;
        mDrifters[i].mPauseRemaining = 0;
        mDrifters[i].mRunRemaining = 0;
        mDrifters[i].mVerticalRemaining = 0;
        mDrifters[i].mIsActive = 0;
        mDrifters[i].mState = DRIFTER_STATE_TO_RANDOM_STATE;
        mDrifters[i].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
        mDrifters[i].mVerticalStep = DRIFTER_VERTICAL_STEP_PICK_TARGET;
        mDrifters[i].mIsVisible = 0;
        mDrifters[i].mFirstImage = 0;
        mDrifters[i].mSecondImage = 1;
    }
    for (s32 i = 0; i < 50; i++) {
        mDrifters[i].mPosX = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) << 15;
        mDrifters[i].mPosY =
            mScrollPos.mY - 0x8000 +
            (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 24 >> 15) << 15);
        mDrifters[i].mIsActive = 1;
        mDrifters[i].mIsVisible = 1;
        mDrifters[i].mState = DRIFTER_STATE_TO_RANDOM_STATE;
        mDrifters[i].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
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

void BallScene::AdvanceDrifters() {
    for (s32 i = 0; i < 50; i++) {
        if (mDrifters[i].mIsActive != 0) {
            (this->*gDrifterStateAdvanceFuncs[mDrifters[i].mState])(i);
            if (mDrifters[i].mPosY - mScrollPos.mY >> 12 >= 200) {
                mDrifters[i].mPosX =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) << 15;
                mDrifters[i].mPosY = mScrollPos.mY - 0x8000;
                mDrifters[i].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
                mDrifters[i].mState = DRIFTER_STATE_TO_RANDOM_STATE;
                mDrifters[i].mVerticalStep = DRIFTER_VERTICAL_STEP_PICK_TARGET;
            }
        }
    }
}

void BallScene::AdvanceToRandomState(s32 drifterIndex) {
    u32 randomValue = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15;
    s32 tableIndex = 0;
    if (randomValue == 5) {
        tableIndex = 1;
    }
    mDrifters[drifterIndex].mState = gDrifterNextState[tableIndex];
    mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
}

void BallScene::AdvanceFastSteps(s32 drifterIndex) {
    (this->*gDrifterFastStepAdvanceFuncs[mDrifters[drifterIndex].mHorizontalStep])(drifterIndex);
}

void BallScene::AdvanceFastPauseThenRandomStep(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mVelocityX = 0;
        mDrifters[drifterIndex].mVelocityY =
            (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) << 4) + 1536;
        mDrifters[drifterIndex].mHorizontalStep =
            gDrifterFastNextStep[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15];
        mDrifters[drifterIndex].mPauseRemaining =
            (u8) ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15);
        mDrifters[drifterIndex].mRunRemaining =
            (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 48 >> 15) + 48);
    }
}

void BallScene::AdvanceFastRightThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < 1024) {
        mDrifters[drifterIndex].mVelocityX += 32;
        if (mDrifters[drifterIndex].mVelocityX >= 1024) {
            mDrifters[drifterIndex].mVelocityX = 1024;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_BRAKE;
    }
}

void BallScene::AdvanceFastLeftThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX > -1024) {
        mDrifters[drifterIndex].mVelocityX -= 32;
        if (mDrifters[drifterIndex].mVelocityX <= -1024) {
            mDrifters[drifterIndex].mVelocityX = 1024;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_BRAKE;
    }
}

void BallScene::AdvanceFastBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mVelocityX > 0) {
        mDrifters[drifterIndex].mVelocityX -= 32;
        if ((s16) mDrifters[drifterIndex].mVelocityX < 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
    } else if (mDrifters[drifterIndex].mVelocityX < 0) {
        mDrifters[drifterIndex].mVelocityX += 32;
        if (mDrifters[drifterIndex].mVelocityX > 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
    }
}

void BallScene::AdvanceSlowAndVerticalSteps(s32 drifterIndex) {
    (this->*gDrifterSlowStepAdvanceFuncs[mDrifters[drifterIndex].mHorizontalStep])(drifterIndex);
    (this->*gDrifterVerticalStepAdvanceFuncs[mDrifters[drifterIndex].mVerticalStep])(drifterIndex);
}

void BallScene::AdvanceSlowPauseThenRandomStep(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mVelocityX = 0;
        mDrifters[drifterIndex].mHorizontalStep =
            gDrifterSlowNextStep[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15];
        mDrifters[drifterIndex].mPauseRemaining =
            (u8) ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15);
        mDrifters[drifterIndex].mRunRemaining =
            (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 64 >> 15) + 96);
    }
}

void BallScene::AdvanceSlowRightThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX < 768) {
        mDrifters[drifterIndex].mVelocityX += 8;
        if (mDrifters[drifterIndex].mVelocityX >= 768) {
            mDrifters[drifterIndex].mVelocityX = 768;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_BRAKE;
        mDrifters[drifterIndex].mRunRemaining =
            (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
    }
}

void BallScene::AdvanceSlowLeftThenBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mPauseRemaining--;
        if ((s16) mDrifters[drifterIndex].mPauseRemaining < 0) {
            mDrifters[drifterIndex].mPauseRemaining = 0;
        }
        return;
    }
    if (mDrifters[drifterIndex].mVelocityX > -768) {
        mDrifters[drifterIndex].mVelocityX -= 8;
        if (mDrifters[drifterIndex].mVelocityX <= -768) {
            mDrifters[drifterIndex].mVelocityX = 768;
        }
    }
    if (mDrifters[drifterIndex].mRunRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_BRAKE;
        mDrifters[drifterIndex].mRunRemaining =
            (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
    }
}

void BallScene::AdvanceSlowBrake(s32 drifterIndex) {
    mDrifters[drifterIndex].mPosX += mDrifters[drifterIndex].mVelocityX;
    mDrifters[drifterIndex].mPosY += mDrifters[drifterIndex].mVelocityY;
    if (mDrifters[drifterIndex].mPauseRemaining != 0) {
        mDrifters[drifterIndex].mRunRemaining--;
        if ((s16) mDrifters[drifterIndex].mRunRemaining < 0) {
            mDrifters[drifterIndex].mRunRemaining = 0;
        }
    } else if (mDrifters[drifterIndex].mVelocityX > 0) {
        mDrifters[drifterIndex].mVelocityX -= 8;
        if ((s16) mDrifters[drifterIndex].mVelocityX < 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
    } else if (mDrifters[drifterIndex].mVelocityX < 0) {
        mDrifters[drifterIndex].mVelocityX += 8;
        if (mDrifters[drifterIndex].mVelocityX > 0) {
            mDrifters[drifterIndex].mVelocityX = 0;
        }
    } else {
        mDrifters[drifterIndex].mHorizontalStep = DRIFTER_HORIZONTAL_STEP_PAUSE;
    }
}

void BallScene::AdvanceVerticalToRandomTarget(s32 drifterIndex) {
    mDrifters[drifterIndex].mVelocityY = 0;
    mDrifters[drifterIndex].mTargetVelocityY =
        (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 4) + 768;
    mDrifters[drifterIndex].mVerticalStep = DRIFTER_VERTICAL_STEP_TO_TARGET;
    mDrifters[drifterIndex].mVerticalRemaining =
        (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
}

void BallScene::AdvanceVerticalToTarget(s32 drifterIndex) {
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
    } else {
        mDrifters[drifterIndex].mVerticalStep = DRIFTER_VERTICAL_STEP_LOWER;
        mDrifters[drifterIndex].mVerticalRemaining =
            (u8) (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) + 32);
    }
}

void BallScene::AdvanceVerticalRemainingThenLower(s32 drifterIndex) {
    if (mDrifters[drifterIndex].mVerticalRemaining != 0) {
        mDrifters[drifterIndex].mVerticalRemaining--;
        if ((s16) mDrifters[drifterIndex].mVerticalRemaining < 0) {
            mDrifters[drifterIndex].mVerticalRemaining = 0;
        }
    } else if (mDrifters[drifterIndex].mVelocityY > 256) {
        mDrifters[drifterIndex].mVelocityY -= 16;
        if ((s16) mDrifters[drifterIndex].mVelocityY < 256) {
            mDrifters[drifterIndex].mVelocityY = 256;
        }
    } else {
        mDrifters[drifterIndex].mVerticalStep = DRIFTER_VERTICAL_STEP_PICK_TARGET;
    }
}

void BallScene::DrawDrifters() {
    for (s32 i = 0; i < 50; i++) {
        if (mDrifters[i].mIsVisible != 0) {
            s32 drawX = mDrifters[i].mPosX >> 12;
            s32 drawY = mDrifters[i].mPosY - mScrollPos.mY >> 12;
            DrawMatrixEntryOnLowerAsIs(gDrifterParticleImages[mDrifters[i].mFirstImage], drawX, drawY, NULL);
            DrawMatrixEntryOnUpperAsIs(gDrifterParticleImages[mDrifters[i].mSecondImage], drawX, drawY, NULL);
        }
    }
}

BallParticle::BallParticle() {}

BallScene::BallScene() : mSnowmanHeadModelFile(FILE_SNOWBALL_SNOWMAN_HEAD_NSBMD), mModelHeader(NULL) {}

s32 BallScene::TryInitOnCreate() {
    SetIrqsPerFrame(1);
    reg_GX_POWCNT = reg_GX_POWCNT & ~0x8000;
    mMainOnBottom = 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x5214;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x5214;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1614;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1614;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCG_BIN, BG2_CHAR_U8() + 0x4000);
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCG_BIN, SUB_BG2_CHAR_U8() + 0x4000);
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKA_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_SNOWBALL_D_2D_MG_BG_YUKA_NSC_BIN, G2S_GetBG3ScrPtr());
    gMainDispcntFlags |= 12;
    gSubDispcntFlags |= 12;
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCL_BIN);
    FlushCacheRangeOrAll(backgroundPalette, 256);
    GX_LoadBGPltt(backgroundPalette, 256, 256);
    GXS_LoadBGPltt(backgroundPalette, 256, 256);
    FreeBlockIfNotNull(backgroundPalette);
    u8 *objectChars = (u8 *) LoadFileToHeapAndStoreCache(FILE_SNOWBALL_D_2D_MG_YUKIDAMA_NCG_BIN);
    UncompressToHalfwords(objectChars, OBJ_VRAM_PTR);
    UncompressToHalfwords(objectChars, SUB_OBJ_VRAM_PTR);
    FreeBlockIfNotNull(objectChars);
    void *objectPalette = LoadFileToHeapAndStoreCache(FILE_SNOWBALL_D_2D_MG_YUKIDAMA_NCL_BIN);
    FlushCacheRangeOrAll(objectPalette, 256);
    GX_LoadOBJPltt(objectPalette, 0, 256);
    GXS_LoadOBJPltt(objectPalette, 0, 256);
    FreeBlockIfNotNull(objectPalette);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    G3X_SetFog(0, 0, 2, 4096);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    mModelHeader = AcquireFileHeaderWithResSetup(&mSnowmanHeadModelFile);
    mModel.InitRenderObject(mModelHeader, 0, 0);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    gMainDispcntFlags |= 1;
    ResetGame();
    ResetMapPiecesAndDecor();
    WriteVisibleTileRows();
    return 1;
}

void BallScene::ResetForStartCode(s32 startCode) {
    SetLatestValueAndBeatBestIfLive(0);
    ResetGame();
    if (startCode != 19) {
        return;
    }
    ResetMapPiecesAndDecor();
    WriteVisibleTileRows();
}

s32 BallScene::Release() {
    if (mModelHeader != NULL) {
        ReleaseFileReference(&mSnowmanHeadModelFile);
    }
    return 1;
}

BOOL BallScene::TryContinueFrameStart() {
    return ValueTableScene::TryContinueFrameStart() != 0;
}

s32 BallScene::UpdateOnVBlank() {
    return ValueTableScene::UpdateOnVBlank() != 0;
}

BOOL BallScene::TryContinueVBlankWrite() {
    if (GetOpenCount() == 0) {
        if (mMainOnBottom == 0) {
            reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
            SetMainBg2Scroll(0, mScrollPos.mY >> 12);
            SetMainBg3Scroll(0, mScrollPos.mY >> 12);
            SetSubBg2Scroll(256, (mScrollPos.mY >> 12) + 272);
            SetSubBg3Scroll(0, (mScrollPos.mY >> 12) + 272);
            reg_G2_BG2OFS = (mScrollPos.mY >> 12) << 16 & 0x1ff0000;
            reg_G2_BG3OFS = (mScrollPos.mY >> 12) << 16 & 0x1ff0000;
            reg_G2S_DB_BG2OFS = (((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000) | 256;
            reg_G2S_DB_BG3OFS = ((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000;
        } else {
            reg_GX_POWCNT = reg_GX_POWCNT & ~0x8000;
            SetMainBg2Scroll(256, (mScrollPos.mY >> 12) + 272);
            SetMainBg3Scroll(0, (mScrollPos.mY >> 12) + 272);
            SetSubBg2Scroll(0, mScrollPos.mY >> 12);
            SetSubBg3Scroll(0, mScrollPos.mY >> 12);
            reg_G2_BG2OFS = (((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000) | 256;
            reg_G2_BG3OFS = ((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000;
            reg_G2S_DB_BG2OFS = (mScrollPos.mY >> 12) << 16 & 0x1ff0000;
            reg_G2S_DB_BG3OFS = (mScrollPos.mY >> 12) << 16 & 0x1ff0000;
        }
    }
    return ValueTableScene::TryContinueVBlankWrite() != 0;
}

s32 BallScene::AdvanceOnExecute() {
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    mPrevRotation.mAngleX = mRotation.mAngleX;
    mPrevRotation.mAngleY = mRotation.mAngleY;
    mPrevRotation.mAngleZ = mRotation.mAngleZ;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    s32 prevScrollY = mScrollPos.mY;
    s32 maxScrollY = (mRowCount << 16) - 0x1d0000;
    switch (mState) {
        case BALL_SCENE_STATE_COUNTDOWN:
            mCountdownRemaining--;
            if (mCountdownRemaining == 60) {
                mState = BALL_SCENE_STATE_FRAMES_REMAINING;
                OpenButton(13, 128, 96, 0, -1, 16);
                StartSound(NCS_SE_SYS_START_COUNT_0);
            } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
                StartSound(NCS_SE_SYS_START_COUNT_1);
            }
            break;
        case BALL_SCENE_STATE_FRAMES_REMAINING: {
            if (mCountdownRemaining > 0) {
                mCountdownRemaining--;
                if (mCountdownRemaining == 0) {
                    RemoveButtonsOfKind(13);
                }
            }
            u8 touchRecordIndex = gTouchRecordIndex;
            BOOL isPressed = FALSE;
            u8 isDown = gTouchRecords[touchRecordIndex].mDown;
            if (isDown != 0) {
                if (gTouchRecords[touchRecordIndex].mDownChanged != 0) {
                    isPressed = TRUE;
                }
            }
            if (isPressed != 0) {
                s32 pressY = gTouchRecords[touchRecordIndex].mY;
                mTouchPos.mX = gTouchRecords[touchRecordIndex].mX;
                pressY = (u8) pressY;
                mTouchPos.mY = pressY;
            } else if (isDown != 0) {
                PlaneVector velocityDelta;
                s32 touchX = gTouchRecords[touchRecordIndex].mX;
                velocityDelta.mX = ((touchX - mTouchPos.mX) << 12) / 296;
                s32 touchY = gTouchRecords[touchRecordIndex].mY;
                velocityDelta.mY = ((touchY - mTouchPos.mY) << 12) / 296;
                mTouchPos.mX = touchX;
                mTouchPos.mY = touchY;
                if (velocityDelta.ComputeLength() >= 1024) {
                    velocityDelta.mX = 0;
                    velocityDelta.mY = 0;
                }
                s16 velocityAngle = ComputeAngleFromComponents(mVelocity.mY, mVelocity.mX);
                velocityDelta.Rotate((s16) -velocityAngle);
                velocityDelta.mY *= 4;
                velocityDelta.Rotate(velocityAngle);
                if (mVelocity.mY >= 0) {
                    if (velocityDelta.mY > 0) {
                        velocityDelta.mY = 0;
                    }
                }
                if (velocityDelta.mY > 0) {
                    if (velocityDelta.mY >= -mVelocity.mY) {
                        mVelocity.mY = 0;
                        velocityDelta.mY = 0;
                    }
                }
                mVelocity.mX += velocityDelta.mX;
                mVelocity.mY += velocityDelta.mY;
            }
            if (mVelocity.mX != 0 || mVelocity.mY != 0) {
                if (mVelocity.ComputeLength() >= 0x8000) {
                    if (mVelocity.TryNormalize() != 0) {
                        mVelocity.MultiplyInPlace(0x8000);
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
                    mRadius += -mDownTravel / 128;
                    mDownTravel = 0;
                }
            } else {
                mRadius += (mPrevPos.mY - mPos.mY) / 128;
            }
            if (mRadius >= 0x37000) {
                mRadius = 0x37000;
            }
            if ((ComputePairDifference(&mPos, &mLastSoundPos.mX)).ComputeLength() >= 0x30000) {
                mLastSoundPos.mX = mPos.mX;
                mLastSoundPos.mY = mPos.mY;
                if (mRadius < 0x10000) {
                    StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_SMALL, mPos.mX);
                } else if (mRadius < 0x20000) {
                    StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_MEDIUM, mPos.mX);
                } else {
                    StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_LARGE, mPos.mX);
                }
            }
            mScrollPos.mY = mPos.mY - 0x190000;
            if (mScrollPos.mY > prevScrollY) {
                mScrollPos.mY = prevScrollY;
            }
            if (mScrollPos.mY < 0) {
                mScrollPos.mY = 0;
            }
            if (mScrollPos.mY >= maxScrollY) {
                mScrollPos.mY = maxScrollY;
            }
            if (mVelocity.ComputeLength() >= 16) {
                mRotation.mAngleX += (u16) (mVelocity.ComputeLength() * 10000 / mRadius);
                u16 targetAngleZ = ComputeAngleFromComponents(mVelocity.mX, mVelocity.mY);
                ApproachTargetAngle(&mRotation.mAngleZ, targetAngleZ, mVelocity.ComputeLength() / 16);
            }
            if (mAllPointsBlocked == 1 || mFramesRemaining <= 0) {
                mIsFailed = 1;
                mState = BALL_SCENE_STATE_FAIL_END_FRAMES;
                break;
            }
            mFramesRemaining--;
            mElapsedFrames++;
            s32 framesRemaining = mFramesRemaining;
            if (framesRemaining % 60 == 0) {
                StartSound(NCS_SE_SYS_START_COUNT_1);
            } else if (framesRemaining < 600 && framesRemaining % 30 == 0) {
                StartSound(NCS_SE_SYS_START_COUNT_1);
            } else if (framesRemaining < 180 && framesRemaining % 15 == 0) {
                StartSound(NCS_SE_SYS_START_COUNT_1);
            }
            if (mPos.mY - mRadius < (mFinishY << 12) + 0x10000) {
                SetLatestValueAndBeatBestIfLive(mElapsedFrames);
                mState = BALL_SCENE_STATE_GOAL_REACHED;
                StartSound2(NCS_SE_MGH_SB_GOAL);
            }
            break;
        }
        case BALL_SCENE_STATE_GOAL_REACHED:
            mEndFrames++;
            if (mEndFrames >= FRAMES_PER_SECOND) {
                SetOverrideKind(4);
                StartStateAndClearRevealIfLive(19);
                mResultRemaining = 180;
                mState = BALL_SCENE_STATE_RESULT_REMAINING;
            }
        case BALL_SCENE_STATE_RESULT_REMAINING: {
            mIsEntryEnabled = 0;
            if (mResultRemaining > 0) {
                mResultRemaining--;
            }
            BOOL isPressed = FALSE;
            u8 touchRecordIndex = gTouchRecordIndex;
            if (gTouchRecords[touchRecordIndex].mDown != 0) {
                if (gTouchRecords[touchRecordIndex].mDownChanged != 0) {
                    isPressed = TRUE;
                }
            }
            if (isPressed != 0) {
                mResultRemaining = 0;
            }
            ResolveContacts();
            if (mVelocity.mX != 0 || mVelocity.mY != 0) {
                s32 speed = mVelocity.ComputeLength();
                if (mPos.mY < 0xc0000) {
                    speed -= 128;
                }
                if (speed < 0) {
                    mVelocity.mX = 0;
                    mVelocity.mY = 0;
                } else if (mVelocity.TryNormalize() != 0) {
                    mVelocity.MultiplyInPlace(speed);
                }
            }
            mPos.mX += mVelocity.mX;
            mPos.mY += mVelocity.mY;
            if (mPos.mY < 0xe8000) {
                mMainOnBottom = 0;
            } else {
                mMainOnBottom = 1;
            }
            if (mVelocity.ComputeLength() >= 16) {
                mRotation.mAngleX += (s16) (mVelocity.ComputeLength() * 10000 / mRadius);
                mRotation.mAngleZ = ComputeAngleFromComponents(mVelocity.mX, mVelocity.mY);
            }
            mScrollPos.mY = mPos.mY - 0x190000;
            if (mScrollPos.mY > prevScrollY) {
                mScrollPos.mY = prevScrollY;
            }
            if (mScrollPos.mY < 0) {
                mScrollPos.mY = 0;
            }
            if (mScrollPos.mY >= maxScrollY) {
                mScrollPos.mY = maxScrollY;
            }
            break;
        }
        case BALL_SCENE_STATE_FAIL_END_FRAMES:
            if (mEndFrames < FRAMES_PER_SECOND) {
                if (mVelocity.mX != 0 || mVelocity.mY != 0) {
                    s32 speed = mVelocity.ComputeLength() + 256;
                    if (speed >= 0x8000) {
                        speed = 0x8000;
                    }
                    if (mVelocity.TryNormalize() != 0) {
                        mVelocity.MultiplyInPlace(speed);
                    }
                }
                mEndFrames++;
            } else if (mEndFrames == FRAMES_PER_SECOND) {
                if (mRadius > 0) {
                    mRadius -= 0x1000;
                    if (mRadius <= 0) {
                        mRadius = 0;
                        Vector emitterPos(mPos.mX - 0x80000, mScrollPos.mY - mPos.mY + 0x110000, 0x20000);
                        u32 firstEmitterEntry = KeepOrAddEmitterEntry(0, 4, Vector(emitterPos), NULL, NULL, NULL, NULL);
                        u32 secondEmitterEntry =
                            KeepOrAddEmitterEntry(0, 5, Vector(emitterPos), NULL, NULL, NULL, NULL);
                        ParticleEmitter *emitter = GetEmitterByHandleUnchecked(firstEmitterEntry);
                        if (emitter != NULL) {
                            emitter->mEmitRadius = -32222;
                            emitter->mRadialSpeed = 0x2e14;
                            emitter->mAxisSpeed = 0x29cf;
                            emitter->mStartSize = 0xc5f;
                        }
                        emitter = GetEmitterByHandleUnchecked(secondEmitterEntry);
                        if (emitter != NULL) {
                            emitter->mRadialSpeed = 0x4b17;
                            emitter->mStartSize = 0x3999;
                        }
                        StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_OVER, mPos.mX);
                        mEndFrames++;
                    }
                }
            } else {
                mEndFrames++;
                if (mEndFrames >= 90) {
                    SetOverrideKind(15);
                    StartStateAndClearRevealIfLive(3);
                    mState = BALL_SCENE_STATE_AFTER_FAIL;
                }
            }
            if (mVelocity.ComputeLength() >= 16) {
                mRotation.mAngleX += (s16) (mVelocity.ComputeLength() * 10000 / mRadius);
                mRotation.mAngleZ = ComputeAngleFromComponents(mVelocity.mX, mVelocity.mY);
            }
            break;
        case BALL_SCENE_STATE_AFTER_FAIL:
            mIsEntryEnabled = 0;
            break;
    }
    AdvanceDrifters();
    AdvanceParticles();
    RefreshCameraAndModelMatrix();
    return 1;
}

s32 BallScene::DrawObject() {
    mPieceCycleFrames++;
    if (mPieceCycleFrames >= 32) {
        mPieceCycleFrames = 0;
    }
    s32 progressY = ((mPos.mY >> 12) - mFinishY) * 124 / (mStartY - mFinishY);
    DrawEntriesOnBoth(gBallProgressAndFixedOamEntries[0], 240, progressY + 34, -1, 0);
    DrawEntriesOnBoth(gBallProgressAndFixedOamEntries[1], 240, 96, -1, 0);
    Vector lightVector(0, 0, -4088);
    lightVector.RotateYZ(-8192);
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    s32 j = mRadius;
    s32 k = j / 2 + j * 4;
    Vec3 scale = {k, k, k};
    if (mRadius > 0) {
        mModel.DrawWithScale(&scale);
    }
    WriteVisibleTileRows();
    for (s32 i = 0; i < 128; i++) {
        if (mPieceActive[i] == 1) {
            k = mPiecePos[i].mY;
            j = mScrollPos.mY;
            if (k >= j - 0x20000) {
                if (k < j + 0x1a0000 + (GetScreenGap() << 12)) {
                    if (mPieceIsUpper[i] == 1) {
                        s32 pieceFrameIndex = mPieceCycleFrames / 4 & 7;
                        if (mPieceTouched[i] == 1) {
                            pieceFrameIndex += 8;
                        }
                        DrawEntriesOnBoth(gPieceOamEntriesByFrame[pieceFrameIndex],
                                          mPiecePos[i].mX - mScrollPos.mX >> 12, (k - j >> 12) - 272, -1, -1);
                    } else {
                        DrawEntriesOnBoth(gNotUpperPieceOamEntry[0], mPiecePos[i].mX - mScrollPos.mX >> 12,
                                          (k - j >> 12) - 272, -1, 2);
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 128; i++) {
        if (mDecorActive[i] == 1) {
            k = mDecorPos[i].mY;
            j = mScrollPos.mY;
            if (k >= j - 0x40000) {
                if (k < j + 0x1c0000 + (GetScreenGap() << 12)) {
                    switch (mDecorKind[i]) {
                        case 0:
                        case 1:
                        case 2:
                            DrawEntriesOnBoth(gDecorOamEntry[0], mDecorPos[i].mX - mScrollPos.mX >> 12,
                                              (k - j >> 12) - 272, -1, 1);
                            break;
                        case BALL_SCENE_DECOR_KIND_BY_SIDE: {
                            s32 decorX = mDecorPos[i].mX;
                            s32 decorEntryIndex;
                            if (decorX < 0x80000) {
                                decorEntryIndex = 1;
                            } else {
                                decorEntryIndex = 0;
                            }
                            DrawEntriesOnBoth(gDecorOamEntriesBySide[decorEntryIndex], decorX - mScrollPos.mX >> 12,
                                              (k - j >> 12) - 272, -1, 1);
                            break;
                        }
                    }
                }
            }
        }
    }
    DrawEntriesOnBoth(gStartPosOamEntry[0], mStartPos.mX - mScrollPos.mX >> 12,
                      (mStartPos.mY - mScrollPos.mY >> 12) - 272, -1, 2);
    s32 countdownRemaining = mCountdownRemaining;
    if (countdownRemaining <= 240 && countdownRemaining > 60) {
        s32 countdownNumber = countdownRemaining / 60;
        if (countdownNumber >= 4) {
            countdownNumber = 3;
        }
        DrawNumberWithMatrix(128, 96, countdownNumber, -1, -1, 0x800, 0);
    } else {
        s32 state = mState;
        if (state == BALL_SCENE_STATE_FRAMES_REMAINING || state == BALL_SCENE_STATE_GOAL_REACHED ||
            (state == BALL_SCENE_STATE_RESULT_REMAINING && mResultRemaining > 0) ||
            (state == BALL_SCENE_STATE_FAIL_END_FRAMES && mEndFrames <= FRAMES_PER_SECOND)) {
            s32 framesRemaining = mFramesRemaining;
            s32 seconds = framesRemaining / 60;
            s32 remainderFrames = framesRemaining % 60;
            s32 scaledRemainder = remainderFrames * 100;
            s32 hundredths = scaledRemainder / 60;
            s32 timerY;
            if (framesRemaining < 600) {
                timerY = 12;
            } else if (framesRemaining >= 630) {
                timerY = -260;
            } else {
                timerY = (600 - framesRemaining) * 272 / 30 + 12;
            }
            DrawNumberUncapped(132, timerY, seconds, -1, -1, 1, 0);
            DrawNumberUncapped(156, timerY, hundredths / 10, -1, -1, 1, 0);
            s32 lastDigit = hundredths % 10;
            if (lastDigit == 5 || lastDigit == 0) {
                DrawNumberUncapped(172, timerY, lastDigit, -1, -1, 1, 0);
            } else {
                DrawNumberUncapped(172, timerY, lastDigit + 1, -1, -1, 1, 0);
            }
            DrawMatrixEntryOnBothAsIs(gOamSourceEntries[3], 92, timerY, NULL);
            DrawMatrixEntryOnBothAsIs(gOamSourceEntries[7], 144, timerY, NULL);
        }
    }
    DrawDrifters();
    DrawParticles();
    return 1;
}

void BallScene::ResetGame() {
    mStartY = 5824;
    mFinishY = 400;
    mRowCount = 368;
    mFramesRemaining = 1200;
    reg_GX_POWCNT = reg_GX_POWCNT & ~0x8000;
    mMainOnBottom = 1;
    SetScreenGap(80);
    s32 startPosY = mStartY << 12;
    mPos.mX = 0x80000;
    mPos.mY = startPosY;
    mLastSoundPos.mX = mPos.mX;
    mLastSoundPos.mY = mPos.mY;
    s32 scrollY = mPos.mY - 0x190000;
    mScrollPos.mX = 0;
    mScrollPos.mY = scrollY;
    SetMainBg2Scroll(256, mScrollPos.mY >> 12);
    SetMainBg3Scroll(0, mScrollPos.mY >> 12);
    SetSubBg2Scroll(0, (mScrollPos.mY >> 12) + 272);
    SetSubBg3Scroll(0, (mScrollPos.mY >> 12) + 272);
    reg_G2_BG2OFS = ((mScrollPos.mY >> 12) << 16 & 0x1ff0000) | 256;
    reg_G2_BG3OFS = (mScrollPos.mY >> 12) << 16 & 0x1ff0000;
    reg_G2S_DB_BG2OFS = ((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000;
    reg_G2S_DB_BG3OFS = ((mScrollPos.mY >> 12) + 272) << 16 & 0x1ff0000;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    PlaneVector *prevPos = &mPrevPos;
    mStartPos.mX = prevPos->mX;
    mStartPos.mY = prevPos->mY;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mRadius = 16384;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mPrevRotation.mAngleX = 0;
    mPrevRotation.mAngleY = 0;
    mPrevRotation.mAngleZ = 0;
    static Vector unitVectorY(0, 0x1000, 0);
    mUnitVectorY.x = unitVectorY.x;
    mUnitVectorY.y = unitVectorY.y;
    mUnitVectorY.z = unitVectorY.z;
    { Vector unitVector = mUnitVectorY.Normalize(); }
    mOrientation = gInitialQuaternion;
    WriteQuaternionBetweenVectors(&mOrientation, &unitVectorY, &mUnitVectorY);
    mOrientation.Normalize();
    RefreshCameraAndModelMatrix();
    for (s32 i = 0; i < 32; i++) {
        mPointContactNow[i] = 0;
        mPointContactAny[i] = 0;
        mPointBlocked[i] = 0;
    }
    mElapsedFrames = 0;
    mPieceContact = 0;
    mAllPointsBlocked = 0;
    mState = BALL_SCENE_STATE_COUNTDOWN;
    mDownTravel = 0;
    mIsFailed = 0;
    ResetDrifters();
    ClearParticles();
    mCountdownRemaining = 241;
    mEndFrames = 0;
    mPieceCycleFrames = 0;
    mUpperPieceTouched = 0;
    mResultRemaining = 0;
}

void BallScene::ResetMapPiecesAndDecor() {
    s32 i;
    for (i = 0; i < 128; i++) {
        mPieceActive[i] = 0;
        mPieceIsUpper[i] = 0;
        mPieceTouched[i] = 0;
    }
    for (i = 0; i < 128; i++) {
        mDecorActive[i] = 0;
    }
    mFinishCenterX = 0;
    s32 leftWall = 2;
    s32 rightWall = 13;
    s32 leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
    s32 rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
    s32 prevLeftSlope;
    s32 prevRightSlope;
    s32 pieceCooldown = 18;
    s32 row;
    for (i = mRowCount - 1; i >= 0; i--) {
        prevLeftSlope = leftSlope;
        prevRightSlope = rightSlope;
        leftSlope = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15;
        rightSlope = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15;
        if (i >= mRowCount - 8) {
            leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
            rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
        } else if (i <= mFinishY / 16) {
            leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
            rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
        } else {
            s32 wallGap = rightWall - leftWall;
            if (wallGap <= 10) {
                if (leftSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
                    leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                }
                if (rightSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
                    rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                }
            } else if (wallGap == 11 && leftSlope == BALL_SCENE_WALL_SLOPE_NARROWS &&
                       rightSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
                leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
            } else if (wallGap >= 13) {
                if (leftSlope == BALL_SCENE_WALL_SLOPE_WIDENS) {
                    leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                }
                if (rightSlope == BALL_SCENE_WALL_SLOPE_WIDENS) {
                    rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                }
            } else if (wallGap == 12 && leftSlope == BALL_SCENE_WALL_SLOPE_WIDENS &&
                       rightSlope == BALL_SCENE_WALL_SLOPE_WIDENS) {
                leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
            }
        }
        switch (leftSlope) {
            case BALL_SCENE_WALL_SLOPE_NONE:
                break;
            case BALL_SCENE_WALL_SLOPE_NARROWS:
                if (prevLeftSlope == BALL_SCENE_WALL_SLOPE_WIDENS) {
                    leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                } else if (leftWall >= 7) {
                    if (prevLeftSlope == BALL_SCENE_WALL_SLOPE_NONE) {
                        leftSlope = BALL_SCENE_WALL_SLOPE_WIDENS;
                        leftWall--;
                    } else {
                        leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                    }
                }
                break;
            case BALL_SCENE_WALL_SLOPE_WIDENS:
                if (prevLeftSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
                    leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                } else if (leftWall < 1) {
                    if (prevLeftSlope == BALL_SCENE_WALL_SLOPE_NONE) {
                        leftSlope = BALL_SCENE_WALL_SLOPE_NARROWS;
                    } else {
                        leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                    }
                } else {
                    leftWall--;
                }
                break;
            default:
                leftSlope = BALL_SCENE_WALL_SLOPE_NONE;
                break;
        }
        switch (rightSlope) {
            case BALL_SCENE_WALL_SLOPE_NONE:
                break;
            case BALL_SCENE_WALL_SLOPE_NARROWS:
                if (prevRightSlope == BALL_SCENE_WALL_SLOPE_WIDENS) {
                    rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                } else if (rightWall <= 9) {
                    if (prevRightSlope == BALL_SCENE_WALL_SLOPE_NONE) {
                        rightSlope = BALL_SCENE_WALL_SLOPE_WIDENS;
                        rightWall++;
                    } else {
                        rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                    }
                }
                break;
            case BALL_SCENE_WALL_SLOPE_WIDENS:
                if (prevRightSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
                    rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                } else if (rightWall >= 15) {
                    if (prevRightSlope == BALL_SCENE_WALL_SLOPE_NONE) {
                        rightSlope = BALL_SCENE_WALL_SLOPE_NARROWS;
                    } else {
                        rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                    }
                } else {
                    rightWall++;
                }
                break;
            default:
                rightSlope = BALL_SCENE_WALL_SLOPE_NONE;
                break;
        }
        for (s32 j = 0; j < leftWall; j++) {
            mTileKinds[j][i] = TILE_SOLID_FULL;
        }
        switch (leftSlope) {
            case BALL_SCENE_WALL_SLOPE_NONE:
                mTileKinds[leftWall][i] = TILE_SOLID_LEFT_HALF;
                mTileKinds[leftWall + 1][i] = TILE_EMPTY;
                break;
            case BALL_SCENE_WALL_SLOPE_NARROWS:
                mTileKinds[leftWall][i] = TILE_SOLID_NOT_BOTTOM_RIGHT;
                mTileKinds[leftWall + 1][i] = TILE_SOLID_TOP_LEFT;
                break;
            case BALL_SCENE_WALL_SLOPE_WIDENS:
                mTileKinds[leftWall][i] = TILE_SOLID_NOT_TOP_RIGHT;
                mTileKinds[leftWall + 1][i] = TILE_SOLID_BOTTOM_LEFT;
                break;
        }
        for (s32 j = leftWall + 2; j < rightWall - 1; j++) {
            mTileKinds[j][i] = TILE_EMPTY;
        }
        switch (rightSlope) {
            case BALL_SCENE_WALL_SLOPE_NONE:
                mTileKinds[rightWall - 1][i] = TILE_EMPTY;
                mTileKinds[rightWall][i] = TILE_SOLID_RIGHT_HALF;
                break;
            case BALL_SCENE_WALL_SLOPE_NARROWS:
                mTileKinds[rightWall - 1][i] = TILE_SOLID_TOP_RIGHT;
                mTileKinds[rightWall][i] = TILE_SOLID_NOT_BOTTOM_LEFT;
                break;
            case BALL_SCENE_WALL_SLOPE_WIDENS:
                mTileKinds[rightWall - 1][i] = TILE_SOLID_BOTTOM_RIGHT;
                mTileKinds[rightWall][i] = TILE_SOLID_NOT_TOP_LEFT;
                break;
        }
        for (s32 j = rightWall + 1; j < 16; j++) {
            mTileKinds[j][i] = TILE_SOLID_FULL;
        }
        if (leftSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
            leftWall++;
        }
        if (rightSlope == BALL_SCENE_WALL_SLOPE_NARROWS) {
            rightWall--;
        }
        if (i == mFinishY / 16 - 1) {
            mFinishCenterX = (rightWall + leftWall + 1) * 16 / 2 << 12;
        }
        if (i > mFinishY / 16 + 17) {
            if (pieceCooldown > 0) {
                pieceCooldown--;
            } else {
                if (rightWall - leftWall >= 13) {
                    if ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15 == 0) {
                        s32 randomPieceColumn =
                            leftWall +
                            ((rightWall - leftWall - 3) *
                                 (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) >>
                             15) +
                            2;
                        mTileKinds[randomPieceColumn][i] = TILE_PIECE_SPOT;
                        pieceCooldown = 16;
                        for (s32 j = 0; j < 128; j++) {
                            if (mPieceActive[j] == 0) {
                                mPiecePos[j].mX = (randomPieceColumn * 16 + 8) << 12;
                                mPiecePos[j].mY = (i * 16 + 8) << 12;
                                mPieceActive[j] = 1;
                                if (i < mRowCount / 2) {
                                    mPieceIsUpper[j] = 1;
                                }
                                break;
                            }
                        }
                    }
                } else if (rightWall - leftWall >= 10) {
                    if ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15 == 0) {
                        s32 edgePieceColumn;
                        if ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15 == 0) {
                            edgePieceColumn = leftWall + 2;
                        } else {
                            edgePieceColumn = rightWall - 2;
                        }
                        mTileKinds[edgePieceColumn][i] = TILE_PIECE_SPOT;
                        pieceCooldown = 16;
                        for (s32 j = 0; j < 128; j++) {
                            if (mPieceActive[j] == 0) {
                                mPiecePos[j].mX = (edgePieceColumn * 16 + 8) << 12;
                                mPiecePos[j].mY = (i * 16 + 8) << 12;
                                mPieceActive[j] = 1;
                                if (i < mRowCount / 2) {
                                    mPieceIsUpper[j] = 1;
                                }
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    for (s32 k = mFinishY / 16 - 1; k <= mFinishY / 16; k++) {
        for (s32 j = 0; j < 16; j++) {
            if (mTileKinds[j][k] == TILE_EMPTY) {
                mTileKinds[j][k] = TILE_FINISH_ROW_EMPTY;
            } else if (mTileKinds[j][k] == TILE_SOLID_LEFT_HALF) {
                mTileKinds[j][k] = TILE_FINISH_ROW_SOLID_LEFT_HALF;
            } else if (mTileKinds[j][k] == TILE_SOLID_RIGHT_HALF) {
                mTileKinds[j][k] = TILE_FINISH_ROW_SOLID_RIGHT_HALF;
            }
        }
    }
    s32 decorCount = 0;
    for (row = mRowCount - 1; row >= 0; row--) {
        for (s32 j = 0; j < 16; j++) {
            if (mTileKinds[j][row] == TILE_SOLID_FULL) {
                s32 randomValue = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15;
                if (randomValue < 4) {
                    mTileKinds[j][row] = randomValue + 29;
                } else if (randomValue == 4 && decorCount < 128) {
                    mDecorPos[decorCount].mX = (j * 16 + 8) << 12;
                    mDecorPos[decorCount].mY = (row * 16 + 8) << 12;
                    mDecorActive[decorCount] = 1;
                    mDecorKind[decorCount] =
                        (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
                    decorCount++;
                }
            }
        }
    }
}

void BallScene::WriteTileRow(s32 row, s32 half) {
    if (half == 1) {
        s32 rowOffset = (row & 15) * 64;
        for (s32 i = 0; i < 16; i++) {
            ClearHalfwords(BG2_SCR_U16() + rowOffset + i * 2, gTileEntries[mTileKinds[i][row]].mTopLeft, 2);
            ClearHalfwords(BG2_SCR_U16() + rowOffset + i * 2 + 1,
                                       gTileEntries[mTileKinds[i][row]].mTopRight, 2);
            ClearHalfwords(BG2_SCR_U16() + rowOffset + i * 2 + 32,
                                       gTileEntries[mTileKinds[i][row]].mBottomLeft, 2);
            ClearHalfwords(BG2_SCR_U16() + rowOffset + i * 2 + 33,
                                       gTileEntries[mTileKinds[i][row]].mBottomRight, 2);
            ClearHalfwords(SUB_BG2_SCR_U16() + rowOffset + i * 2, gTileEntries[mTileKinds[i][row]].mTopLeft,
                                       2);
            ClearHalfwords(SUB_BG2_SCR_U16() + rowOffset + i * 2 + 1,
                                       gTileEntries[mTileKinds[i][row]].mTopRight, 2);
            ClearHalfwords(SUB_BG2_SCR_U16() + rowOffset + i * 2 + 32,
                                       gTileEntries[mTileKinds[i][row]].mBottomLeft, 2);
            ClearHalfwords(SUB_BG2_SCR_U16() + rowOffset + i * 2 + 33,
                                       gTileEntries[mTileKinds[i][row]].mBottomRight, 2);
        }
    } else {
        s32 rowOffset = (row & 15) * 64;
        for (s32 i = 0; i < 16; i++) {
            ClearHalfwords((BG2_SCR_U16() + 1024) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mTopLeft, 2);
            ClearHalfwords((BG2_SCR_U16() + 1025) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mTopRight, 2);
            ClearHalfwords((BG2_SCR_U16() + 1056) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mBottomLeft, 2);
            ClearHalfwords((BG2_SCR_U16() + 1057) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mBottomRight, 2);
            ClearHalfwords((SUB_BG2_SCR_U16() + 1024) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mTopLeft, 2);
            ClearHalfwords((SUB_BG2_SCR_U16() + 1025) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mTopRight, 2);
            ClearHalfwords((SUB_BG2_SCR_U16() + 1056) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mBottomLeft, 2);
            ClearHalfwords((SUB_BG2_SCR_U16() + 1057) + rowOffset + i * 2,
                                       gTileEntries[mTileKinds[i][row]].mBottomRight, 2);
        }
    }
}

void BallScene::WriteVisibleTileRows() {
    s32 firstRow = (mScrollPos.mY >> 12) / 16 - 2;
    if (firstRow < 0) {
        firstRow = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        WriteTileRow(firstRow, 1);
        firstRow++;
    }
    s32 secondRow = ((mScrollPos.mY >> 12) + 272) / 16 - 2;
    for (s32 j = 0; j < 16; j++) {
        if (secondRow >= mRowCount) {
            return;
        }
        WriteTileRow(secondRow, 0);
        secondRow++;
    }
}

void BallScene::RefreshCameraAndModelMatrix() {
    s32 cameraDistance = FX_Div(0xc0000, FX_SinCosTable_[0x80]);
    if (mMainOnBottom == 0) {
        mCamera.mCamTarget.x = 0;
        mCamera.mCamTarget.y = 0xd0000;
        mCamera.mCamTarget.z = 0;
        mCamera.mCamPos.x = 0;
        mCamera.mCamPos.y = 0;
        mCamera.mCamPos.z = cameraDistance;
        mCamera.mFovAngle = 512;
        mCamera.RefreshMatrices();
    } else {
        mCamera.mCamTarget.x = 0;
        mCamera.mCamTarget.y = -0x60000;
        mCamera.mCamTarget.z = 0;
        mCamera.mCamPos.x = 0;
        mCamera.mCamPos.y = 0;
        mCamera.mCamPos.z = cameraDistance;
        mCamera.mFovAngle = 512;
        mCamera.RefreshMatrices();
    }
    {
        Vector translation(mPos.mX - 0x80000, mScrollPos.mY - mPos.mY + 0x110000, 0);
        WriteTranslationMatrix(&gScratchMatrix, translation.x, translation.y, translation.z);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mModel.mDrawMatrix = gScratchMatrix;
}

void BallScene::ResolveContacts() {
    s32 hadContact;
    PlaneVector point;
    s32 fastContact;
    for (s32 i = 0; i < 32; i++) {
        mPointContactNow[i] = 0;
        mPointContactAny[i] = 0;
        mPointBlocked[i] = 0;
    }
    mPieceContact = fastContact = 0;
    s32 centerBlocked = IsPointBlocked(&PlaneVector(mPos));
    s32 k = 0;
    PlaneVector contactPoint;
    do {
        hadContact = 0;
        s16 x = 0;
        for (s32 i = 0; i < 32; i++) {
            mPointContactNow[i] = 0;
            point.mX = 0;
            point.mY = 0;
            point.mY += mRadius;
            point.Rotate(x);
            point.mX += mPos.mX;
            point.mY += mPos.mY;
            if (IsPointSolid(&PlaneVector(point.mX, point.mY))) {
                mPointContactNow[i] = 1;
                mPointContactAny[i] = 1;
                hadContact = 1;
                if (mVelocity.ComputeLength() >= 0x800) {
                    fastContact = 1;
                }
                contactPoint.mX = point.mX;
                contactPoint.mY = point.mY;
            } else {
                if (TryMarkPieceTouched(&PlaneVector(point.mX, point.mY))) {
                    mPointContactNow[i] = 1;
                    mPointContactAny[i] = 1;
                    mPieceContact = 1;
                    hadContact = 1;
                    contactPoint.mX = point.mX;
                    contactPoint.mY = point.mY;
                }
            }
            if (IsPointBlocked(&PlaneVector(point.mX, point.mY))) {
                mPointBlocked[i] = 1;
            } else {
                mPointBlocked[i] = 0;
            }
            x += 0x800;
        }
        PlaneVector pushVector(0, 0);
        s16 y = 0;
        if (hadContact != 0) {
            for (s32 i = 0; i < 32; i++) {
                if (mPointContactNow[i] == 1) {
                    PlaneVector contactDirection(0, 0x800);
                    contactDirection.Rotate(y);
                    pushVector.mX += contactDirection.mX;
                    pushVector.mY += contactDirection.mY;
                }
                y += 0x800;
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
            s32 allBlocked = 1;
            for (s32 i = 0; i < 32; i++) {
                if (mPointBlocked[i] == 1) {
                    PlaneVector blockedDirection(0, 0x1000);
                    blockedDirection.Rotate(y);
                    pushVector.mX += blockedDirection.mX;
                    pushVector.mY += blockedDirection.mY;
                } else {
                    allBlocked = 0;
                }
                y += 0x800;
            }
            pushVector.TryNormalize();
            mVelocity.mX += pushVector.mX;
            mVelocity.mY += pushVector.mY;
            if (allBlocked == 1) {
                mAllPointsBlocked = 1;
            }
        }
        k++;
    } while (hadContact == 1 && k < 33);
    if (mPieceContact == 1) {
        s32 speed = mVelocity.ComputeLength();
        mRadius -= speed;
        if (mRadius < 0x4000) {
            mRadius = 0x4000;
        }
        if (speed >= 0x800) {
            Vector emitterPos(contactPoint.mX - 0x80000, mScrollPos.mY - contactPoint.mY + 0x110000, mRadius);
            u32 firstEmitterEntry = KeepOrAddEmitterEntry(0, 4, Vector(emitterPos), NULL, NULL, NULL, NULL);
            u32 secondEmitterEntry = KeepOrAddEmitterEntry(0, 5, Vector(emitterPos), NULL, NULL, NULL, NULL);
            ParticleEmitter *emitter = GetEmitterByHandleUnchecked(firstEmitterEntry);
            if (emitter != NULL) {
                emitter->mEmitRadius = (s16) ((mRadius - 0x4000) * 11 / 60 + 0x3000);
                emitter->mRadialSpeed = (s16) ((mRadius - 0x4000) * 36 / 10 / 60 + 0x1333);
                emitter->mAxisSpeed = (s16) ((mRadius - 0x4000) * 26 / 10 / 60 + 0x1666);
                emitter->mStartSize = (s16) (((mRadius - 0x4000) << 3) / 10 / 60 + 0x666);
            }
            emitter = GetEmitterByHandleUnchecked(secondEmitterEntry);
            if (emitter != NULL) {
                emitter->mRadialSpeed = (s16) ((mRadius - 0x4000) * 62 / 10 / 60 + 0x1ccc);
                emitter->mStartSize = (s16) ((mRadius - 0x4000) * 45 / 10 / 60 + 0x1800);
            }
            if (mState == BALL_SCENE_STATE_FRAMES_REMAINING) {
                StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_CRASH, contactPoint.mX);
                if (mUpperPieceTouched == 1) {
                    StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_PENGUIN, mUpperPiecePos.mX);
                    mUpperPieceTouched = 0;
                }
            }
        }
    } else if (fastContact == 1) {
        if (mState == BALL_SCENE_STATE_FRAMES_REMAINING) {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_SB_COL, contactPoint.mX);
        }
    }
    mUpperPieceTouched = 0;
    PlaneVector negatedContactDirection;
    PlaneVector anyContactDirection;
    negatedContactDirection.mX = 0;
    negatedContactDirection.mY = 0;
    for (s32 i = 0; i < 32; i++) {
        if (mPointContactAny[i] == 1) {
            anyContactDirection.mX = 0;
            anyContactDirection.mY = 0x1000;
            anyContactDirection.Rotate((s16) ((i << 16) / 32));
            negatedContactDirection.mX -= anyContactDirection.mX;
            negatedContactDirection.mY -= anyContactDirection.mY;
        }
    }
    if (negatedContactDirection.mX != 0 || negatedContactDirection.mY != 0) {
        negatedContactDirection.TryNormalize();
        s32 velocityProjection = MUL_FIXED12_ROUNDED(mVelocity.mX, negatedContactDirection.mX) +
                                 MUL_FIXED12_ROUNDED(mVelocity.mY, negatedContactDirection.mY);
        if (mPieceContact == 1) {
            s32 pieceRemovedSpeed = MUL_FIXED12_ROUNDED(velocityProjection, 0x1800);
            mVelocity.mX -= MUL_FIXED12_ROUNDED(pieceRemovedSpeed, negatedContactDirection.mX);
            mVelocity.mY -= MUL_FIXED12_ROUNDED(pieceRemovedSpeed, negatedContactDirection.mY);
            u16 velocityAngle = ComputeAngleFromComponents(mVelocity.mY, mVelocity.mX);
            s32 angleFactor = FX_SinIdx(velocityAngle);
            mVelocity.mX = mVelocity.mX / 8 + MUL_FIXED12_ROUNDED(mVelocity.mX, angleFactor) / 4;
            mVelocity.mY = mVelocity.mY / 8 + MUL_FIXED12_ROUNDED(mVelocity.mY, angleFactor) / 4;
        } else {
            s32 removedSpeed = MUL_FIXED12_ROUNDED(velocityProjection, 0x1200);
            mVelocity.mX -= MUL_FIXED12_ROUNDED(removedSpeed, negatedContactDirection.mX);
            mVelocity.mY -= MUL_FIXED12_ROUNDED(removedSpeed, negatedContactDirection.mY);
        }
    }
}

BOOL BallScene::IsPointSolid(PlaneVector *point) {
    s32 fixedRow = point->mY;
    if (fixedRow < -0x20000) {
        return TRUE;
    }
    if (fixedRow >= mRowCount << 16) {
        return TRUE;
    }
    if (fixedRow >= mScrollPos.mY + 0x1d0000) {
        return TRUE;
    }
    s32 fixedColumn = point->mX;
    if (fixedColumn < 0) {
        return TRUE;
    }
    if (fixedColumn >= 0x100000) {
        return TRUE;
    }
    u16 tileKind;
    if (fixedRow < 0) {
        tileKind = mTileKinds[(fixedColumn >> 12) / 16][0];
    } else {
        tileKind = mTileKinds[(fixedColumn >> 12) / 16][(fixedRow >> 12) / 16];
    }
    s32 pixelRow = fixedRow >> 12;
    s32 localRow = pixelRow & 15;
    const s32 pixelColumn = fixedColumn >> 12;
    s32 localColumn = pixelColumn & 15;
    s32 inTileSum = localColumn + localRow;
    s32 inTileDiff = localColumn - localRow;
    switch (tileKind) {
        case TILE_EMPTY:
        case TILE_FINISH_ROW_EMPTY:
            return FALSE;
        case TILE_SOLID_FULL:
            return TRUE;
        case TILE_SOLID_LEFT_HALF:
        case TILE_FINISH_ROW_SOLID_LEFT_HALF:
            if ((pixelColumn & 8) == 0) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_NOT_BOTTOM_RIGHT:
            if (inTileSum < 24) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_TOP_LEFT:
            if (inTileSum < 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_NOT_TOP_RIGHT:
            if (inTileDiff < 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_BOTTOM_LEFT:
            if (inTileDiff < -8) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_RIGHT_HALF:
        case TILE_FINISH_ROW_SOLID_RIGHT_HALF:
            if ((pixelColumn & 8) != 0) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_TOP_RIGHT:
            if (inTileDiff >= 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_NOT_BOTTOM_LEFT:
            if (inTileDiff >= -8) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_BOTTOM_RIGHT:
            if (inTileSum >= 24) {
                return TRUE;
            }
            return FALSE;
        case TILE_SOLID_NOT_TOP_LEFT:
            if (inTileSum >= 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_PIECE_SPOT:
            return FALSE;
        default:
            return FALSE;
    }
}

BOOL BallScene::TryMarkPieceTouched(PlaneVector *point) {
    for (s32 i = 0; i < 128; i++) {
        if (mPieceActive[i] == 1) {
            s32 pieceColumn = mPiecePos[i].mX;
            s32 pointColumn = point->mX;
            if (pointColumn >= pieceColumn + 0x10000) {
                continue;
            }
            if (pointColumn < pieceColumn - 0x10000) {
                continue;
            }
            s32 pieceRow = mPiecePos[i].mY;
            s32 pointRow = point->mY;
            if (pointRow >= pieceRow + 0x8000) {
                continue;
            }
            if (pointRow < pieceRow - 0x8000) {
                continue;
            }
            s32 rowDelta = pieceRow - pointRow;
            s32 columnDelta = pieceColumn - pointColumn;
            if (MUL_FIXED12_ROUNDED(columnDelta, columnDelta) + MUL_FIXED12_ROUNDED(rowDelta, rowDelta) / 4 >
                0x100000) {
                continue;
            }
            mPieceTouched[i] = 1;
            if (mPieceIsUpper[i] == 1) {
                mUpperPieceTouched = 1;
                mUpperPiecePos.mX = mPiecePos[i].mX;
                mUpperPiecePos.mY = mPiecePos[i].mY;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL BallScene::IsPointBlocked(PlaneVector *point) {
    s32 fixedColumn = point->mX;
    if (fixedColumn < 0) {
        return TRUE;
    }
    if (fixedColumn >= 0x100000) {
        return TRUE;
    }
    s32 fixedRow = point->mY;
    if (fixedRow < 0) {
        return FALSE;
    }
    if (fixedRow >= mRowCount << 16) {
        return FALSE;
    }
    if (fixedRow >= mScrollPos.mY + 0x1d0000) {
        return FALSE;
    }
    s32 pixelColumn = fixedColumn >> 12;
    s32 pixelRow = fixedRow >> 12;
    u16 tileKind = mTileKinds[pixelColumn / 16][pixelRow / 16];
    s32 localRow = pixelRow & 15;
    s32 localColumn = pixelColumn & 15;
    s32 inTileSum = localColumn + localRow;
    s32 inTileDiff = localColumn - localRow;
    switch (tileKind) {
        case TILE_EMPTY:
        case TILE_FINISH_ROW_EMPTY:
            return FALSE;
        case TILE_BLOCKED_FULL:
            return TRUE;
        case TILE_BLOCKED_LEFT_HALF:
        case TILE_FINISH_ROW_BLOCKED_LEFT_HALF:
            if ((pixelColumn & 8) == 0) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_NOT_BOTTOM_RIGHT:
            if (inTileSum < 24) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_TOP_LEFT:
            if (inTileSum < 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_NOT_TOP_RIGHT:
            if (inTileDiff < 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_BOTTOM_LEFT:
            if (inTileDiff < -8) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_RIGHT_HALF:
        case TILE_FINISH_ROW_BLOCKED_RIGHT_HALF:
            if ((pixelColumn & 8) != 0) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_TOP_RIGHT:
            if (inTileDiff >= 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_NOT_BOTTOM_LEFT:
            if (inTileDiff >= -8) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_BOTTOM_RIGHT:
            if (inTileSum >= 24) {
                return TRUE;
            }
            return FALSE;
        case TILE_BLOCKED_NOT_TOP_LEFT:
            if (inTileSum >= 8) {
                return TRUE;
            }
            return FALSE;
        case TILE_PIECE_SPOT:
            return FALSE;
        default:
            return FALSE;
    }
}

void BallScene::ClearParticles() {
    for (s32 i = 0; i < 32; i++) {
        mParticles[i].mPos.x = 0;
        mParticles[i].mPos.y = 0;
        mParticles[i].mPos.z = 0;
        mParticles[i].mVelocity.x = 0;
        mParticles[i].mVelocity.y = 0;
        mParticles[i].mVelocity.z = 0;
        mParticles[i].mFramesRemaining = 0;
        mParticles[i].mIsActive = 0;
        mParticles[i].mImageIndex = 0;
    }
}

void BallScene::AdvanceParticles() {
    for (s32 i = 0; i < 32; i++) {
        if (mParticles[i].mIsActive != 0) {
            if (mParticles[i].mFramesRemaining > 0) {
                mParticles[i].mFramesRemaining--;
                if (mParticles[i].mFramesRemaining <= 0) {
                    mParticles[i].mIsActive = 0;
                    return;
                }
            }
            mParticles[i].mVelocity.z -= 512;
            mParticles[i].mPos += mParticles[i].mVelocity;
            if (mParticles[i].mVelocity.z < 0 && mParticles[i].mPos.z < 0) {
                mParticles[i].mIsActive = 0;
                return;
            }
        }
    }
}

void BallScene::DrawParticles() {
    for (s32 i = 0; i < 32; i++) {
        if (mParticles[i].mIsActive != 0) {
            DrawMatrixEntryOnBoth(gDrifterParticleImages[mParticles[i].mImageIndex], mParticles[i].mPos.x >> 12,
                                  ((mParticles[i].mPos.y - mParticles[i].mPos.z - mScrollPos.mY) >> 12) - 272, -1, 0,
                                  NULL);
        }
    }
}

BallParticle::~BallParticle() {}

