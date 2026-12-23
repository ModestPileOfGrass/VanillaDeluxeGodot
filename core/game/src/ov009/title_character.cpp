#include "ov009/title_character.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/emitter_managers.h"
#include "ov009/title_menu.h"
#include "ov009/s_logo.h"
#include "ov009/s_hana.h"
#include "ov009/title_bird.h"
#include "main/sub_oam_entries.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "ov009/load_mat_texture_params.h"
#include "ov009/title_flasher.h"
#include "ov009/title_koopajr.h"
#include "ov009/shell_green_b.h"
#include "fixed12.h"
#include "ov009/title_character_emitter_halfwords.h"
#include "ov009/peach.h"
#include "ov009/kinoji_entry.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"

// Frames of mStateFrames that the states of the title characters wait before they act: the angle of the shrink starts,
// the sound and animation start, the growth stops, the jump starts, the voice plays and the movement starts, and the
// sound and animation start after the stop.
#define TITLE_CHARACTER_ANGLE_DELAY_FRAMES 0x3c
#define TITLE_CHARACTER_SOUND_DELAY_FRAMES 0x4c
#define TITLE_CHARACTER_GROW_STOP_DELAY_FRAMES 0x28
#define TITLE_CHARACTER_JUMP_DELAY_FRAMES 0x32
#define TITLE_CHARACTER_YES_VOICE_FRAME 0x3c
#define TITLE_CHARACTER_MOVE_DELAY_FRAMES 0x50
#define TITLE_CHARACTER_STOP_SOUND_DELAY_FRAMES 0x78

template <class T> struct TitleCharacterEmitterHalfwords {
    static const s16 sValues[2];
};
template <class T> const s16 TitleCharacterEmitterHalfwords<T>::sValues[2] = {0x4000, 0};

ProcessKindRecord gTitleCharacterRecord = {{CreateTitleCharacter, 0x134, 0x12b}, LoadMatTextureParamsCallback};
TitleCharacterFn gTitleCharacterStateHandlerTable[44] = {
    &TitleCharacter::StopOnCreatorHalt,
    &TitleCharacter::StartSoundAfterAnimationEnd,
    &TitleCharacter::StartSoundOnCreatorSurprise,
    &TitleCharacter::StartMovingAfterAnimationEnd,
    &TitleCharacter::AdvanceShrinkAndIncreaseAngle,
    &TitleCharacter::AdvanceShrinkAndDecreaseAngle,
    &TitleCharacter::StartSoundAndAnimationAfterFrames,
    &TitleCharacter::StartSoundOnCreatorCatch,
    &TitleCharacter::StartMovingAfterAnimationFrame,
    &TitleCharacter::AdvanceGrowAndIncreaseAngle,
    &TitleCharacter::AdvanceGrowAndDecreaseAngle,
    &TitleCharacter::GrowAndStopAfterFrames,
    &TitleCharacter::StartMovingLeftAfterAnimationFrame,
    &TitleCharacter::StopAtLeftLimitAndNotifyCreator,
    &TitleCharacter::MoveRightFromEdgeOnCreator,
    &TitleCharacter::NotifyCreatorAtRightLimit,
    &TitleCharacter::MoveLeftOnCreatorState,
    &TitleCharacter::StartBrakingAtLeftPosition,
    &TitleCharacter::EmitAndStartAnimationWhenSlowLeft,
    &TitleCharacter::FaceRightAfterAnimationEnd,
    &TitleCharacter::StartMovingLeftWithRunAnimation,
    &TitleCharacter::ResetScaleAtLeftLimit,
    &TitleCharacter::MoveRightOnCreatorState,
    &TitleCharacter::StartBrakingAtRightPosition,
    &TitleCharacter::EmitAndStartAnimationWhenSlowRight,
    &TitleCharacter::FaceLeftAfterAnimationEnd,
    &TitleCharacter::StartJumpAfterFrames,
    &TitleCharacter::AdvanceJumpUntilLanding,
    &TitleCharacter::StartAnimationWhenSlow,
    &TitleCharacter::FaceRightWhenStopped,
    &TitleCharacter::StartMovingAfterFrames,
    &TitleCharacter::EmitUntilRightLimit,
    &TitleCharacter::StartCircleOnCreatorState,
    &TitleCharacter::AdvanceAroundCircleAndNotifyCreator,
    &TitleCharacter::StartMovingOnCreatorState,
    &TitleCharacter::NotifyCreatorAtPosition,
    &TitleCharacter::StopAtPositionAndStartSound,
    &TitleCharacter::StartSoundAndAnimationAfterStop,
    &TitleCharacter::StartMovingLeftLuigiRun,
    &TitleCharacter::StopAtLeftLimitAndResetScale,
    &TitleCharacter::MoveRightLuigiRunOnCreatorState,
    &TitleCharacter::StopAtRightLimitAndNotifyCreator,
    &TitleCharacter::StartCircleLuigiRunOnCreatorState,
    &TitleCharacter::AdvanceAroundCircle,
};

Process *CreateTitleCharacter(void) {
    return new TitleCharacter();
}

s32 TitleCharacter::TryInitOnCreate() {
    return TryCreateFittedHeap(0x700, gProcessHeap);
}

void ResetTitleCharacter(TitleCharacter *titleCharacter) {
    titleCharacter->mPos.x = -0x40000;
    titleCharacter->mPos.y = -0xa0000;
    titleCharacter->mPos.z = 0;
    titleCharacter->mRotation.mAngleX = 0;
    titleCharacter->mRotation.mAngleY = ANGLE_QUARTER_TURN;
    titleCharacter->mRotation.mAngleZ = 0;
    titleCharacter->mMoveRotation.mAngleX = 0;
    titleCharacter->mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    titleCharacter->mMoveRotation.mAngleZ = 0;
    titleCharacter->mScale.x = 0x2000;
    titleCharacter->mScale.y = 0x2000;
    titleCharacter->mScale.z = 0x2000;
    titleCharacter->mModel.SetBodyRowIndex(1);
    titleCharacter->mVerticalAcceleration = 0;
    titleCharacter->mVerticalTarget = 0;
    titleCharacter->mVelocity.y = 0;
    if ((titleCharacter->mCreationParam & 2) == 0) {
        titleCharacter->mModel.StartAnimation(0, 0);
        titleCharacter->mMoveSpeed = 0x800;
        titleCharacter->mTargetSpeed = 0x800;
        titleCharacter->mSpeedPerCall = 0;
        titleCharacter->SetState(TITLE_CHARACTER_STOP_ON_HALT);
    } else {
        titleCharacter->mModel.StartAnimation(0x11, 0);
        titleCharacter->mMoveSpeed = 0;
        titleCharacter->mSpeedPerCall = 0;
        titleCharacter->SetState(TITLE_CHARACTER_MOVE_ON_CREATOR);
    }
}

BOOL TitleCharacter::TryCreateModelsOrLocateTexture() {
    return mModel.TryInitModel((mCreationParam & 1), 0);
}

s32 TitleCharacter::Release() {
    return TRUE;
}

void TitleCharacter::NotifyEndRequested() {}

s32 TitleCharacter::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsZYX(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mModel.DrawWithScale(&mScale);
    return TRUE;
}

s32 TitleCharacter::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    mStateFrames = mStateFrames + 1;
    ApproachSpeedAndVelocityY();
    mVelocity.x = mVelocity.x - mCreator->mScrollSpeed;
    AdvancePosFromSpeed(0);
    mPos.z = 0;
    u32 frameBefore = mModel.mCharacterModel.GetAnimationFrameIndex();
    (this->*mStateHandler)();
    mModel.AdvanceAnimation();
    StartSoundOnAnimationFrames(frameBefore);
    if (mScale.x != 0x200) {
        mCreator->StartHanaAnimationOnPass(this);
    }
    return TRUE;
}

void TitleCharacter::StartSoundOnAnimationFrames(u32 frameBefore) {
    BackgroundPriority backgroundPriority = mCreator->mBackgroundPriority;
    if (backgroundPriority.mBackgroundTwoInFront != 0) {
        return;
    }
    u32 frameAfter = mModel.mCharacterModel.GetAnimationFrameIndex();
    switch (mModel.mAnimationIndex) {
        case 2:
            if ((frameBefore <= 7 && frameAfter >= 8) || (frameBefore <= 0x25 && frameAfter >= 0x26)) {
                StartSoundId(SE_PLY_OPDM_MA_FOOT, &mPos);
            }
            break;
        case 15:
            if ((frameBefore <= 14 && frameAfter >= 15) || (frameBefore <= 0x2c && frameAfter >= 0x2d)) {
                StartSoundId(SE_PLY_OPDM_MA_FOOT, &mPos);
            }
            break;
        case 1:
            if ((frameBefore <= 6 && frameAfter >= 7) || (frameBefore <= 0x27 && frameAfter >= 0x28)) {
                StartSoundId(SE_PLY_OPDM_MA_FOOT, &mPos);
            }
            break;
    }
}

BOOL LoadMatTextureParamsCallback(void) {
    return LoadMatTextureParams();
}

void TitleCharacter::StopOnCreatorHalt() {
    if (mCreator->mState != TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES) {
        return;
    }
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mModel.StartAnimation(8, 0);
    mUnk_510 = mPos.x;
    SetState(TITLE_CHARACTER_SOUND_AFTER_ANIMATION);
}

void TitleCharacter::StartSoundAfterAnimationEnd() {
    if (mModel.mCharacterModel.IsAnimationAtEnd() == 0) {
        return;
    }
    if ((mCreationParam & 1) == 0) {
        StartSoundId(SE_VOC_OPDM_UN_02, &mPos);
    } else {
        StartSoundId(SE_VOC_OPDM_UN_02_L, &mPos);
    }
    mModel.StartAnimation(9, 0);
    SetState(TITLE_CHARACTER_SOUND_ON_KOOPAJR);
}

void TitleCharacter::StartSoundOnCreatorSurprise() {
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES) {
        return;
    }
    if ((mCreationParam & 1) == 0) {
        StartSoundId(SE_VOC_OPDM_AWAWA_01, &mPos);
    } else {
        StartSoundId(SE_VOC_OPDM_AWAWA_01_L, &mPos);
    }
    mModel.StartAnimation(10, 0);
    SetState(TITLE_CHARACTER_MOVE_AFTER_ANIMATION);
}

void TitleCharacter::StartMovingAfterAnimationEnd() {
    if (mModel.mCharacterModel.GetAnimationFrameIndex() == 0xb) {
        CreateEmitterAt(3, &mPos);
    }
    if (mModel.mCharacterModel.IsAnimationAtEnd() == 0) {
        return;
    }
    mTargetSpeed = 0xa00;
    mSpeedPerCall = 0xa0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0x71c7;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(1, 0);
    mAngle = 0;
    SetState(TITLE_CHARACTER_SHRINK_INCREASE_ANGLE);
}

void TitleCharacter::AdvanceShrinkAndIncreaseAngle() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    s32 shrunkScale = mScale.x - 0x29;
    mScale.x = shrunkScale;
    mScale.y = shrunkScale;
    mScale.z = shrunkScale;
    if (mStateFrames > TITLE_CHARACTER_ANGLE_DELAY_FRAMES) {
        mAngle += 0x180;
        mPos.y = -0xa0000 - FX_SinIdx((u16) (s16) mAngle) * 0x14;
    }
    if (mAngle <= 0x5000) {
        return;
    }
    mMoveSpeed = 0x600;
    mSpeedPerCall = 0;
    SetState(TITLE_CHARACTER_SHRINK_DECREASE_ANGLE);
}

void TitleCharacter::AdvanceShrinkAndDecreaseAngle() {
    s32 shrunkScale = mScale.x - 8;
    mScale.x = shrunkScale;
    mScale.y = shrunkScale;
    mScale.z = shrunkScale;
    mAngle -= 0x140;
    mPos.y = -0xa0000 - FX_SinIdx((u16) (s16) mAngle) * 0x14;
    if (mAngle >= -0x600) {
        return;
    }
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mModel.StartAnimation(0xb, 0);
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0x71c7;
    mRotation.mAngleZ = 0;
    SetState(TITLE_CHARACTER_SOUND_AFTER_FRAMES);
}

void TitleCharacter::StartSoundAndAnimationAfterFrames() {
    if (mStateFrames <= TITLE_CHARACTER_SOUND_DELAY_FRAMES) {
        return;
    }
    if ((mCreationParam & 1) == 0) {
        StartSoundId(SE_VOC_OPDM_UN_01, &mPos);
    } else {
        StartSoundId(SE_VOC_OPDM_UN_01_L, &mPos);
    }
    mModel.StartAnimation(0xc, 0);
    SetState(TITLE_CHARACTER_SOUND_ON_KOOPAJR_SECOND);
}

void TitleCharacter::StartSoundOnCreatorCatch() {
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_CATCH) {
        return;
    }
    if ((mCreationParam & 1) == 0) {
        StartSoundId(SE_VOC_OPDM_AWAWA_02, &mPos);
    } else {
        StartSoundId(SE_VOC_OPDM_AWAWA_02_L, &mPos);
    }
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -0xe39;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xd, 0);
    SetState(TITLE_CHARACTER_MOVE_AT_ANIMATION_FRAME);
}

void TitleCharacter::StartMovingAfterAnimationFrame() {
    if (mModel.mCharacterModel.GetAnimationFrameIndex() < 0x3c) {
        return;
    }
    mTargetSpeed = 0xa00;
    mSpeedPerCall = 0xa0;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -0xe39;
    mMoveRotation.mAngleZ = 0;
    mModel.StartAnimation(1, 0);
    SetState(TITLE_CHARACTER_GROW_INCREASE_ANGLE);
}

void TitleCharacter::AdvanceGrowAndIncreaseAngle() {
    s32 grownScale = mScale.x + 8;
    if (grownScale > 0x2000) {
        grownScale = 0x2000;
    }
    mScale.x = grownScale;
    mScale.y = grownScale;
    mScale.z = grownScale;
    mAngle += 0x140;
    mPos.y = -0xa0000 - FX_SinIdx((u16) (s16) mAngle) * 0x14;
    if (mAngle < 0x5000) {
        return;
    }
    SetState(TITLE_CHARACTER_GROW_DECREASE_ANGLE);
}

void TitleCharacter::AdvanceGrowAndDecreaseAngle() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    s32 grownScale = mScale.x + 0x42;
    if (grownScale > 0x2000) {
        grownScale = 0x2000;
    }
    mScale.x = grownScale;
    mScale.y = grownScale;
    mScale.z = grownScale;
    mAngle -= 0x180;
    if (mAngle < 0) {
        mAngle = 0;
    }
    mPos.y = -0xa0000 - FX_SinIdx((u16) (s16) mAngle) * 0x14;
    if (mAngle > 0) {
        return;
    }
    StartSoundId(SE_PLY_OPDM_MA_BRAKE, &mPos);
    mModel.StartAnimation(7, 0);
    SetState(TITLE_CHARACTER_GROW_STOP_AFTER_FRAMES);
}

void TitleCharacter::GrowAndStopAfterFrames() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, NULL, NULL);
    s32 grownScale = mScale.x + 0x29;
    if (grownScale > 0x2000) {
        grownScale = 0x2000;
    }
    mScale.x = grownScale;
    mScale.y = grownScale;
    mScale.z = grownScale;
    if (mStateFrames <= TITLE_CHARACTER_GROW_STOP_DELAY_FRAMES) {
        return;
    }
    mMoveSpeed = 0;
    mSpeedPerCall = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xd, 0);
    SetState(TITLE_CHARACTER_LEFT_AT_ANIMATION_FRAME);
}

void TitleCharacter::StartMovingLeftAfterAnimationFrame() {
    if (mModel.mCharacterModel.GetAnimationFrameIndex() == 0xd) {
        CreateEmitterAt(3, &mPos);
    }
    if (mModel.mCharacterModel.GetAnimationFrameIndex() < 0x28) {
        return;
    }
    mTargetSpeed = 0x2300;
    mSpeedPerCall = 0x200;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mModel.StartAnimation(1, 0);
    SetState(TITLE_CHARACTER_STOP_AT_LEFT_NOTIFY);
}

void TitleCharacter::StopAtLeftLimitAndNotifyCreator() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x >= -0x20000) {
        return;
    }
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mCreator->SetState(TITLE_SEQUENCE_DISABLE_WINDOW);
    SetState(TITLE_CHARACTER_MOVE_RIGHT_FROM_EDGE);
    if ((mCreationParam & 4) == 0) {
        return;
    }
    mCreator->mViewOscillation.RequestLargest();
    StartSoundId(SE_AMB_OPDM_BABEL, NULL);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mModel.SetBodyRowIndex(0);
}

void TitleCharacter::MoveRightFromEdgeOnCreator() {
    if (mCreator->mState != TITLE_SEQUENCE_WINDOW_DISABLED) {
        return;
    }
    mPos.x = -0xa0000;
    mTargetSpeed = 0x2500;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    SetState(TITLE_CHARACTER_NOTIFY_AT_RIGHT_LIMIT);
}

void TitleCharacter::NotifyCreatorAtRightLimit() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x <= 0x120000) {
        return;
    }
    if (mCreator->mAlternateSequence == 0) {
        mCreator->SetState(TITLE_SEQUENCE_FADE_OR_MOVE_LEFT);
    } else {
        mCreator->SetState(TITLE_SEQUENCE_START_LUIGI_MOVE);
    }
    SetState(TITLE_CHARACTER_MOVE_LEFT_ON_CREATOR);
}

void TitleCharacter::MoveLeftOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_MOVE_FIRST_CHARACTER_LEFT) {
        return;
    }
    mTargetSpeed = 0x2300;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(2, 0);
    SetState(TITLE_CHARACTER_BRAKE_AT_LEFT);
}

void TitleCharacter::StartBrakingAtLeftPosition() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x >= 0x64000) {
        return;
    }
    StartSoundId(SE_PLY_OPDM_MA_BRAKE, &mPos);
    mTargetSpeed = 0;
    mSpeedPerCall = 0x140;
    mModel.StartAnimation(5, 0);
    SetState(TITLE_CHARACTER_EMIT_UNTIL_SLOW_LEFT);
}

void TitleCharacter::EmitAndStartAnimationWhenSlowLeft() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, NULL, NULL);
    if (mVelocity.x <= -0x1000) {
        return;
    }
    mModel.StartAnimation(6, 0);
    SetState(TITLE_CHARACTER_FACE_RIGHT_ANIMATION_END);
}

void TitleCharacter::FaceRightAfterAnimationEnd() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, NULL, NULL);
    if (mModel.mCharacterModel.IsAnimationAtEnd() == 0) {
        return;
    }
    StartSoundId(SE_VOC_OPDM_AWAWA_03, &mPos);
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mCreator->SetState(TITLE_SEQUENCE_MOVE_LEFT_RUN);
    mModel.StartAnimation(0xd, 0);
    SetState(TITLE_CHARACTER_MOVE_LEFT_RUN);
}

void TitleCharacter::StartMovingLeftWithRunAnimation() {
    if (mModel.mCharacterModel.GetAnimationFrameIndex() == 0xd) {
        CreateEmitterAt(3, &mPos);
    }
    if (mModel.mCharacterModel.GetAnimationFrameIndex() < 0x28) {
        return;
    }
    mTargetSpeed = 0x2300;
    mSpeedPerCall = 0x200;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(2, 0);
    SetState(TITLE_CHARACTER_RESET_SCALE_LEFT_LIMIT);
}

void TitleCharacter::ResetScaleAtLeftLimit() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x >= -0x20000) {
        return;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mModel.SetBodyRowIndex(0);
    SetState(TITLE_CHARACTER_MOVE_RIGHT_ON_CREATOR);
}

void TitleCharacter::MoveRightOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_FIRST_CHARACTER_RUN_RIGHT) {
        return;
    }
    StartSoundId(SE_VOC_OPDM_HOEE, &mPos);
    mTargetSpeed = 0x2300;
    mMoveSpeed = 0x2300;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    SetState(TITLE_CHARACTER_BRAKE_AT_RIGHT);
}

void TitleCharacter::StartBrakingAtRightPosition() {
    mObjectId =
        KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, TitleCharacterEmitterHalfwords<int>::sValues, NULL);
    if (mPos.x <= 0xa0000) {
        return;
    }
    StartSoundId(SE_PLY_OPDM_MA_BRAKE, &mPos);
    mTargetSpeed = 0;
    mSpeedPerCall = 0x140;
    mModel.StartAnimation(5, 0);
    SetState(TITLE_CHARACTER_EMIT_UNTIL_SLOW_RIGHT);
}

void TitleCharacter::EmitAndStartAnimationWhenSlowRight() {
    mObjectId =
        KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, TitleCharacterEmitterHalfwords<int>::sValues, NULL);
    if (mVelocity.x <= -0x1000) {
        return;
    }
    mModel.StartAnimation(6, 0);
    SetState(TITLE_CHARACTER_FACE_LEFT_ANIMATION_END);
}

void TitleCharacter::FaceLeftAfterAnimationEnd() {
    mObjectId =
        KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, TitleCharacterEmitterHalfwords<int>::sValues, NULL);
    if (mModel.mCharacterModel.IsAnimationAtEnd() == 0) {
        return;
    }
    StartSoundId(SE_VOC_OPDM_UN_01, &mPos);
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xe, 0);
    SetState(TITLE_CHARACTER_JUMP_AFTER_FRAMES);
}

void TitleCharacter::StartJumpAfterFrames() {
    if (mStateFrames < TITLE_CHARACTER_JUMP_DELAY_FRAMES) {
        return;
    }
    StartSoundId(SE_PLY_OPDM_MA_JUMP, &mPos);
    mVerticalAcceleration = -0x100;
    mVerticalTarget = -0x4000;
    mVelocity.y = 0x4000;
    mMoveSpeed = 0x3000;
    mSpeedPerCall = 0;
    mModel.StartAnimation(3, 0);
    CreateEmitterAt(3, &mPos);
    SetState(TITLE_CHARACTER_JUMP_UNTIL_LANDING);
}

void TitleCharacter::AdvanceJumpUntilLanding() {
    if (mVelocity.y > 0x2800) {
        mVerticalAcceleration = -0x100;
    } else if (mVelocity.y > 0x1800) {
        mVerticalAcceleration = -0x400;
    } else {
        if (mCreator->mState == TITLE_SEQUENCE_FIRST_CHARACTER_RUN_RIGHT) {
            mCreator->SetState(TITLE_SEQUENCE_JUMP_HIT);
            {
                Vector emitterPoint = mPos;
                emitterPoint.y += 0x18000;
                CreateEmitterAt(4, &emitterPoint);
                CreateEmitterAt(5, &emitterPoint);
            }
            StartSoundId(SE_PLY_OPDM_MA_HIT, &mPos);
            mCreator->mViewOscillation.RequestSmall();
        }
        mVerticalAcceleration = -0x580;
    }
    if (mVelocity.y >= 0) {
        return;
    }
    if (mPos.y >= -0xa0000) {
        return;
    }
    mPos.y = -0xa0000;
    mTargetSpeed = 0;
    mSpeedPerCall = 0x280;
    mVelocity.y = 0;
    mVerticalAcceleration = 0;
    mModel.StartAnimation(4, 0);
    CreateEmitterAt(3, &mPos);
    SetState(TITLE_CHARACTER_ANIMATION_WHEN_SLOW);
}

void TitleCharacter::StartAnimationWhenSlow() {
    if (mVelocity.x <= -0x1000) {
        return;
    }
    mModel.StartAnimation(6, 0);
    SetState(TITLE_CHARACTER_FACE_RIGHT_WHEN_STOPPED);
}

void TitleCharacter::FaceRightWhenStopped() {
    if (mVelocity.x != 0) {
        return;
    }
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mModel.StartAnimation(0xe, 0);
    SetState(TITLE_CHARACTER_MOVE_AFTER_FRAMES);
}

void TitleCharacter::StartMovingAfterFrames() {
    if (mStateFrames == TITLE_CHARACTER_YES_VOICE_FRAME) {
        StartSoundId(SE_VOC_OPDM_YES, &mPos);
    }
    if (mStateFrames < TITLE_CHARACTER_MOVE_DELAY_FRAMES) {
        return;
    }
    mTargetSpeed = 0x2300;
    mSpeedPerCall = 0x200;
    mModel.StartAnimation(2, 0);
    SetState(TITLE_CHARACTER_EMIT_UNTIL_RIGHT_LIMIT);
}

void TitleCharacter::EmitUntilRightLimit() {
    mObjectId =
        KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, TitleCharacterEmitterHalfwords<int>::sValues, NULL);
    if (mPos.x <= 0x120000) {
        return;
    }
    SetState(TITLE_CHARACTER_CIRCLE_ON_CREATOR);
}

void TitleCharacter::StartCircleOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_BACKGROUND_TWO_IN_FRONT) {
        return;
    }
    mAngle = 0x6b00;
    mScale.x = 0x200;
    mScale.y = 0x200;
    mScale.z = 0x200;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    SetState(TITLE_CHARACTER_AROUND_CIRCLE_NOTIFY);
}

void TitleCharacter::AdvanceAroundCircleAndNotifyCreator() {
    mAngle += 0x20;
    if (mAngle >= 0xc000) {
        mAngle = ANGLE_THREE_QUARTER_TURN;
        if (mCreator->mState < TITLE_SEQUENCE_REQUEST_TRANSITION) {
            mCreator->SetState(TITLE_SEQUENCE_REQUEST_TRANSITION);
        }
    }
    mPos.x = FX_SinIdx((u16) (s16) mAngle) * 0xf6 + 0xbb000;
    mPos.y = -(FX_CosIdx((u16) (s16) mAngle) * 0xf6 + 0x181000);
}

void TitleCharacter::StartMovingOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_LUIGI_MOVING) {
        return;
    }
    mMoveSpeed = 0x800;
    SetState(TITLE_CHARACTER_NOTIFY_AT_POSITION);
}

void TitleCharacter::NotifyCreatorAtPosition() {
    if (mPos.x <= -0x18000) {
        return;
    }
    SetState(TITLE_CHARACTER_STOP_WITH_SOUND);
    mCreator->SetState(TITLE_SEQUENCE_MOVE_FIRST_CHARACTER_LEFT);
}

void TitleCharacter::StopAtPositionAndStartSound() {
    if (mPos.x <= 0x28000) {
        return;
    }
    StartSoundId(SE_VOC_OPDM_UN_02_L, &mPos);
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mModel.StartAnimation(0x10, 0);
    SetState(TITLE_CHARACTER_SOUND_AFTER_STOP);
}

void TitleCharacter::StartSoundAndAnimationAfterStop() {
    if (mStateFrames <= TITLE_CHARACTER_STOP_SOUND_DELAY_FRAMES) {
        return;
    }
    StartSoundId(SE_VOC_OPDM_AWAWA_01_L, &mPos);
    mModel.StartAnimation(0xd, 0);
    SetState(TITLE_CHARACTER_MOVE_LEFT_LUIGI_RUN);
}

void TitleCharacter::StartMovingLeftLuigiRun() {
    if (mModel.mCharacterModel.GetAnimationFrameIndex() == 0xd) {
        CreateEmitterAt(3, &mPos);
    }
    if (mModel.mCharacterModel.GetAnimationFrameIndex() < 0x28) {
        return;
    }
    mTargetSpeed = 0x2300;
    mSpeedPerCall = 0x200;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xf, 0);
    SetState(TITLE_CHARACTER_STOP_LEFT_RESET_SCALE);
}

void TitleCharacter::StopAtLeftLimitAndResetScale() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x >= -0x20000) {
        return;
    }
    mMoveSpeed = 0;
    mSpeedPerCall = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mModel.SetBodyRowIndex(0);
    mModel.StartAnimation(0x10, 0);
    SetState(TITLE_CHARACTER_LUIGI_RIGHT_ON_CREATOR);
}

void TitleCharacter::MoveRightLuigiRunOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_LUIGI_MOVING_RIGHT) {
        return;
    }
    mTargetSpeed = 0x2300;
    mMoveSpeed = 0x2300;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xf, 0);
    StartSoundId(SE_VOC_OPDM_AWAWA_01_L, &mPos);
    SetState(TITLE_CHARACTER_STOP_AT_RIGHT_NOTIFY);
}

void TitleCharacter::StopAtRightLimitAndNotifyCreator() {
    mObjectId =
        KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, TitleCharacterEmitterHalfwords<int>::sValues, NULL);
    if (mPos.x <= 0x120000) {
        return;
    }
    mMoveSpeed = 0;
    mSpeedPerCall = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0x10, 0);
    SetState(TITLE_CHARACTER_LUIGI_CIRCLE_ON_CREATOR);
    mCreator->SetState(TITLE_SEQUENCE_PUT_BACKGROUND_TWO);
}

void TitleCharacter::StartCircleLuigiRunOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_BACKGROUND_TWO_IN_FRONT) {
        return;
    }
    mAngle = 0x5900;
    mScale.x = 0x200;
    mScale.y = 0x200;
    mScale.z = 0x200;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mModel.StartAnimation(0xf, 0);
    SetState(TITLE_CHARACTER_AROUND_CIRCLE);
}

void TitleCharacter::AdvanceAroundCircle() {
    mAngle += 0x20;
    if (mAngle >= 0xc000) {
        mAngle = ANGLE_THREE_QUARTER_TURN;
    }
    mPos.x = FX_SinIdx((u16) (s16) mAngle) * 0xf6 + 0xbb000;
    mPos.y = -(FX_CosIdx((u16) (s16) mAngle) * 0xf6 + 0x181000);
}

void TitleCharacter::SetState(s32 stateNumber) {
    mStateNumber = stateNumber;
    mObjectId = 0;
    mStateHandler = gTitleCharacterStateHandlerTable[stateNumber];
    mStateFrames = 0;
}
