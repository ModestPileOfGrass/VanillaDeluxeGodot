#include "ov009/shell_green_b.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "ov009/title_menu.h"
#include "ov009/title_flasher.h"
#include "ov009/title_koopajr.h"
#include "ov009/title_character.h"
#include "fixed12.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"

#define SHELL_GREEN_B_STATE_MOVE_LEFT_ON_CREATOR 0
#define SHELL_GREEN_B_STATE_STOP_AT_LEFT_LIMIT 1
#define SHELL_GREEN_B_STATE_VIEW_OSCILLATION 2
#define SHELL_GREEN_B_STATE_HANA_ANIMATIONS 3

// Frames in the oscillation state before the view oscillates, and the frames of the last state that start the animation
// of the first and of the second hana.
#define SHELL_GREEN_B_OSCILLATION_DELAY_FRAMES 0x1e
#define SHELL_GREEN_B_FIRST_HANA_FRAME 4
#define SHELL_GREEN_B_SECOND_HANA_FRAME 8

ProcessKindRecord gShellGreenBRecord = {{CreateShellGreenB, 0x133, 0x12a}, LoadShellGreenBNsbmd};

ShellGreenBFn gShellGreenBStateHandlerTable[4] = {
    &ShellGreenB::MoveLeftOnCreatorState,
    &ShellGreenB::StopAtLeftLimit,
    &ShellGreenB::RequestViewOscillationAfterFrames,
    &ShellGreenB::StartHanaAnimationsAtFrames,
};

Process *CreateShellGreenB(void) {
    return new ShellGreenB();
}

s32 ShellGreenB::TryInitOnCreate() {
    return TryCreateFittedHeap(0x40, gProcessHeap);
}

void ResetTitleShellGreenB(ShellGreenB *shellGreenB) {
    shellGreenB->mPos.x = 0x150000;
    shellGreenB->mPos.y = -0xa0000;
    shellGreenB->mPos.z = 0;
    shellGreenB->mRotation.mAngleX = 0;
    shellGreenB->mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    shellGreenB->mRotation.mAngleZ = 0;
    shellGreenB->mScale.x = 0x1932;
    shellGreenB->mScale.y = 0x1932;
    shellGreenB->mScale.z = 0x1932;
    shellGreenB->mMoveSpeed = 0;
    shellGreenB->SetState(SHELL_GREEN_B_STATE_MOVE_LEFT_ON_CREATOR);
}

BOOL ShellGreenB::TryCreateModelsOrLocateTexture() {
    return mShellGreenBNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_SHELL_GREEN_B_NSBMD), 0, 0) != 0;
}

s32 ShellGreenB::Release() {
    return TRUE;
}

void ShellGreenB::NotifyEndRequested() {}

s32 ShellGreenB::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsZYX(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mShellGreenBNsbmd.mDrawMatrix = gScratchMatrix;
    mShellGreenBNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 ShellGreenB::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    mStateFrames = mStateFrames + 1;
    ApproachTargetSpeed();
    AdvancePosFromSpeed(0);
    (this->*mStateHandler)();
    mRotation.mAngleY = mRotation.mAngleY + 0x1000;
    mCreator->StartHanaAnimationOnPass(this);
    return TRUE;
}

void ShellGreenB::MoveLeftOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_MOVE_LEFT_RUN) {
        return;
    }
    mMoveSpeed = 0x3100;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mMoveRotation.mAngleZ = 0;
    SetState(SHELL_GREEN_B_STATE_STOP_AT_LEFT_LIMIT);
}

void ShellGreenB::StopAtLeftLimit() {
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 6, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x >= -0x20000) {
        return;
    }
    mPos.x = -0x20000;
    mMoveSpeed = 0;
    SetState(SHELL_GREEN_B_STATE_VIEW_OSCILLATION);
}

void ShellGreenB::RequestViewOscillationAfterFrames() {
    if (mStateFrames < SHELL_GREEN_B_OSCILLATION_DELAY_FRAMES) {
        return;
    }
    mCreator->mViewOscillation.RequestLargest();
    mCreator->SetState(TITLE_SEQUENCE_FIRST_CHARACTER_RIGHT);
    StartSoundId(SE_AMB_OPDM_BABEL, NULL);
    SetState(SHELL_GREEN_B_STATE_HANA_ANIMATIONS);
}

void ShellGreenB::StartHanaAnimationsAtFrames() {
    if (mStateFrames == SHELL_GREEN_B_FIRST_HANA_FRAME) {
        StartSHanaAnimationForObject(mCreator->mFirstHana, this, 1);
        return;
    }
    if (mStateFrames != SHELL_GREEN_B_SECOND_HANA_FRAME) {
        return;
    }
    StartSHanaAnimationForObject(mCreator->mSecondHana, this, 1);
}

void ShellGreenB::SetState(s32 stateNumber) {
    mStateNumber = stateNumber;
    mObjectId = 0;
    mStateFrames = 0;
    mStateHandler = gShellGreenBStateHandlerTable[stateNumber];
}

BOOL LoadShellGreenBNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SHELL_GREEN_B_NSBMD, 0);
    return TRUE;
}
