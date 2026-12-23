#include "ov009/peach.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "ov009/kinoji_entry.h"
#include "ov009/title_character.h"
#include "types.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"

#define PEACH_STATE_START_ON_CREATOR_HALT 0
#define PEACH_STATE_NOTICE_AFTER_FRAMES 1
#define PEACH_STATE_AFTER_NOTICE_END 2
#define PEACH_STATE_SURPRISE_ON_CREATOR 3
#define PEACH_STATE_PERSON_AFTER_SURPRISE_END 4
#define PEACH_STATE_CATCH_ON_CREATOR 5
#define PEACH_STATE_MOVE_AFTER_ANIMATION_END 6
#define PEACH_STATE_FOLLOW_KOOPAJR_AND_SOUND 7
#define PEACH_STATE_FOLLOW_KOOPAJR 8

// Frames the notice state waits before it acts, and the frame of the follow state that starts her voice.
#define PEACH_NOTICE_DELAY_FRAMES 0x1e
#define PEACH_HELP_VOICE_FRAME 4

ProcessKindRecord gPeachRecord = {{CreatePeach, 0x135, 0x12c}, LoadPeachFiles};

PeachFn gPeachStateHandlerTable[9] = {
    &Peach::StartOnCreatorHalt,
    &Peach::StopAndStartNoticeAfterFrames,
    &Peach::StartNoticeWaitAfterNoticeEnd,
    &Peach::StartAnimationOnCreatorSurprise,
    &Peach::StartPersonAfterSurpriseEnd,
    &Peach::StartAnimationOnCreatorCatch,
    &Peach::MoveAfterAnimationEnd,
    &Peach::FollowKoopajrAndStartSound,
    &Peach::FollowKoopajr,
};

Process *CreatePeach(void) {
    return new Peach();
}

s32 Peach::TryInitOnCreate() {
    return TryCreateFittedHeap(0xa0, gProcessHeap);
}

void ResetTitlePeach(Peach *peach) {
    peach->mPos.x = -0x74000;
    peach->mPos.y = -0xa0000;
    peach->mPos.z = 0;
    peach->mRotation.mAngleX = 0;
    peach->mRotation.mAngleY = ANGLE_QUARTER_TURN;
    peach->mRotation.mAngleZ = 0;
    peach->mMoveRotation.mAngleX = 0;
    peach->mMoveRotation.mAngleY = ANGLE_QUARTER_TURN;
    peach->mMoveRotation.mAngleZ = 0;
    peach->mScale.x = 0x1200;
    peach->mScale.y = 0x1200;
    peach->mScale.z = 0x1200;
    peach->mMoveSpeed = 0x800;
    peach->mPeachNsbmdAndPeachTtlNsbca.StartAnimation(0, 0, 0x1000, 0);
    peach->SetState(PEACH_STATE_START_ON_CREATOR_HALT);
}

BOOL Peach::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_PEACH_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_PEACH_TTL_NSBCA);
    return mPeachNsbmdAndPeachTtlNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

s32 Peach::Release() {
    return TRUE;
}

void Peach::NotifyEndRequested() {}

s32 Peach::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsZYX(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mPeachNsbmdAndPeachTtlNsbca.mDrawMatrix = gScratchMatrix;
    mPeachNsbmdAndPeachTtlNsbca.DrawWithScale(&mScale);
    return TRUE;
}

s32 Peach::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    mStateFrames = mStateFrames + 1;
    ApproachTargetSpeed();
    AdvancePosFromSpeed(0);
    (this->*mStateHandler)();
    mPeachNsbmdAndPeachTtlNsbca.mFrameIndexCounter.AdvanceFrame();
    return TRUE;
}

void Peach::StartOnCreatorHalt() {
    if (mCreator->mState != TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES) {
        return;
    }
    SetState(PEACH_STATE_NOTICE_AFTER_FRAMES);
}

void Peach::StopAndStartNoticeAfterFrames() {
    if (mStateFrames < PEACH_NOTICE_DELAY_FRAMES) {
        return;
    }
    mMoveSpeed = 0;
    mTargetSpeed = 0;
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(1, 0x40000000, 0x1000, 0);
    SetState(PEACH_STATE_AFTER_NOTICE_END);
}

void Peach::StartNoticeWaitAfterNoticeEnd() {
    if (!mPeachNsbmdAndPeachTtlNsbca.mFrameIndexCounter.IsAtEnd()) {
        return;
    }
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(2, 0, 0x1000, 0);
    SetState(PEACH_STATE_SURPRISE_ON_CREATOR);
}

void Peach::StartAnimationOnCreatorSurprise() {
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES) {
        return;
    }
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(4, 0x40000000, 0x1000, 0);
    StartSoundId(SE_VOC_OPDM_PEACH_OH, &mPos);
    SetState(PEACH_STATE_PERSON_AFTER_SURPRISE_END);
}

void Peach::StartPersonAfterSurpriseEnd() {
    if (!mPeachNsbmdAndPeachTtlNsbca.mFrameIndexCounter.IsAtEnd()) {
        return;
    }
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(3, 0, 0x1000, 0);
    SetState(PEACH_STATE_CATCH_ON_CREATOR);
}

void Peach::StartAnimationOnCreatorCatch() {
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_CATCH) {
        return;
    }
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_HALF_TURN;
    mRotation.mAngleZ = 0;
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(5, 0x40000000, 0x1000, 0);
    StartSoundId(SE_VOC_OPDM_PEACH_CRY, &mPos);
    SetState(PEACH_STATE_MOVE_AFTER_ANIMATION_END);
}

void Peach::MoveAfterAnimationEnd() {
    if (mPeachNsbmdAndPeachTtlNsbca.mFrameIndexCounter.IsAtEnd()) {
        mMoveSpeed = 0x2300;
        mMoveRotation.mAngleX = 0;
        mMoveRotation.mAngleY = -ANGLE_QUARTER_TURN;
        mMoveRotation.mAngleZ = 0;
    }
    if (mCreator->mState != TITLE_SEQUENCE_WINDOW_DISABLED) {
        return;
    }
    mRotation.mAngleX = 0;
    mRotation.mAngleY = ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    mPeachNsbmdAndPeachTtlNsbca.StartAnimation(6, 0, 0x1000, 0);
    mMoveSpeed = 0;
    mSpeedPerCall = 0;
    SetState(PEACH_STATE_FOLLOW_KOOPAJR_AND_SOUND);
}

void Peach::FollowKoopajrAndStartSound() {
    mPos.x = mCreator->mKoopajr->mPos.x;
    if (mStateFrames == PEACH_HELP_VOICE_FRAME) {
        Vector unusedVector;
        StartSoundId(SE_VOC_OPDM_PEACH_HELP, &mPos);
    }
    if (mCreator->mState != TITLE_SEQUENCE_BACKGROUND_TWO_IN_FRONT) {
        return;
    }
    mScale.x = 0x400;
    mScale.y = 0x400;
    mScale.z = 0x400;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -ANGLE_QUARTER_TURN;
    mRotation.mAngleZ = 0;
    SetState(PEACH_STATE_FOLLOW_KOOPAJR);
}

void Peach::FollowKoopajr() {
    TitleKoopajr *koopajr = mCreator->mKoopajr;
    mPos.x = koopajr->mPos.x;
    mPos.y = koopajr->mPos.y;
}

void Peach::SetState(s32 stateNumber) {
    mStateNumber = stateNumber;
    mStateHandler = gPeachStateHandlerTable[stateNumber];
    mStateFrames = 0;
}

BOOL LoadPeachFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PEACH_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PEACH_TTL_NSBCA, 0);
    return TRUE;
}
