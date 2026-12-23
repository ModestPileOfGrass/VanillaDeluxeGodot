#include "ov009/title_koopajr.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/emitter_managers.h"
#include "ov009/title_menu.h"
#include "ov009/title_flasher.h"
#include "ov009/shell_green_b.h"
#include "ov009/title_character.h"
#include "fixed12.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

const u16 gTitleKoopajrFirstSoundFrames[8] = {0xa, 0x28, 0x50, 0x71, 0x9a, 0xb9, 0xffff, 0x0};
const u16 gTitleKoopajrSecondSoundFrames[6] = {0x7, 0x14, 0x1e, 0x27, 0xffff, 0x0};

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair[2] = {1, 2};
TitleKoopajrFn gTitleKoopajrStateHandlers[8] = {
    &TitleKoopajr::AdvanceHoldThenStartFirstAnimation,
    &TitleKoopajr::AdvanceFirstAnimation,
    &TitleKoopajr::AdvanceSecondAnimation,
    &TitleKoopajr::StopAtLeftLimit,
    &TitleKoopajr::AdvanceHoldThenMoveRight,
    &TitleKoopajr::AdvanceUntilRightLimit,
    &TitleKoopajr::AdvanceHoldThenStartOrbit,
    &TitleKoopajr::AdvanceOrbit,
};

Process *CreateTitleKoopajr(void) {
    return new TitleKoopajr();
}

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair2[2] = {1, 2};
s32 TitleKoopajr::TryInitOnCreate() {
    return TryCreateFittedHeap(0x80, gProcessHeap);
}

void ResetTitleKoopajr(TitleKoopajr *koopajr) {
    koopajr->mKoopajrDemoNsbmdAndKoopajrTtlNsbca.StartAnimation(2, 0, 0x800, 0);
    koopajr->mPos.x = -0x40000;
    koopajr->mPos.y = -0xa0000;
    koopajr->mPos.z = 0;
    koopajr->mRotation.mAngleX = 0;
    koopajr->mRotation.mAngleY = -0x8000;
    koopajr->mRotation.mAngleZ = 0;
    koopajr->mScale.x = 0x1200;
    koopajr->mScale.y = 0x1200;
    koopajr->mScale.z = 0x1200;
    koopajr->mMoveSpeed = 0;
    koopajr->mSpeedPerCall = 0;
    koopajr->SetState(TITLE_KOOPAJR_STATE_HOLD_FIRST_ANIMATION);
}

BOOL TitleKoopajr::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_TTL_NSBCA);
    return mKoopajrDemoNsbmdAndKoopajrTtlNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) != 0;
}

s32 TitleKoopajr::Release() {
    return TRUE;
}

void TitleKoopajr::NotifyEndRequested() {}

s32 TitleKoopajr::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationsZYX(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mKoopajrDemoNsbmdAndKoopajrTtlNsbca.DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
    return TRUE;
}

s32 TitleKoopajr::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    ApproachTargetSpeed();
    AdvancePosFromSpeed(0);
    mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.AdvanceFrame();
    (this->*mStateHandler)();
    if (mStateNumber < TITLE_KOOPAJR_STATE_HOLD_ORBIT) {
        mCreator->StartHanaAnimationOnPass(this);
    }
    return TRUE;
}

void TitleKoopajr::AdvanceHoldThenStartFirstAnimation() {
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_FIRST_ANIMATION) {
        return;
    }
    mPos.x = 0x40000;
    mKoopajrDemoNsbmdAndKoopajrTtlNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
    SetState(TITLE_KOOPAJR_STATE_FIRST_ANIMATION);
    mFrameTableIndex = 0;
}

void TitleKoopajr::AdvanceFirstAnimation() {
    u16 soundFrame = gTitleKoopajrFirstSoundFrames[mFrameTableIndex];
    if (soundFrame == (u32) (mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16) {
        StartSoundId(SE_EMY_OPDM_KPJR_FOOT, &mPos);
        if (mCreationParam != 0 && mFrameTableIndex == 1) {
            StartSeqUnlessCurrent(BGM_OPENING_DEMO2, 0);
        }
        mFrameTableIndex = mFrameTableIndex + 1;
    }
    if (mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.IsAtEnd() != 1) {
        return;
    }
    StartSHanaAnimationForObject(mCreator->mFirstHana, this, 2);
    mKoopajrDemoNsbmdAndKoopajrTtlNsbca.StartAnimation(1, 0x40000000, 0x1000, 0);
    SetState(TITLE_KOOPAJR_STATE_SECOND_ANIMATION);
    mCreator->SetState(TITLE_SEQUENCE_KOOPAJR_CATCH);
    mFrameTableIndex = 0;
}

void TitleKoopajr::AdvanceSecondAnimation() {
    u16 soundFrame = gTitleKoopajrSecondSoundFrames[mFrameTableIndex];
    if (soundFrame == (u32) (mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16) {
        StartSoundId(SE_EMY_OPDM_KPJR_FOOT, &mPos);
        mFrameTableIndex = mFrameTableIndex + 1;
    }
    if (mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.IsAtEnd() != 1) {
        return;
    }
    mMoveSpeed = 0x2300;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = -0x4000;
    mMoveRotation.mAngleZ = 0;
    SetState(TITLE_KOOPAJR_STATE_STOP_AT_LEFT_LIMIT);
}

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair3[2] = {1, 2};
void TitleKoopajr::StopAtLeftLimit() {
    if (mPos.x >= -0x20000) {
        return;
    }
    mMoveSpeed = 0;
    SetState(TITLE_KOOPAJR_STATE_HOLD_MOVE_RIGHT);
}

void TitleKoopajr::AdvanceHoldThenMoveRight() {
    if (mCreator->mState != TITLE_SEQUENCE_WINDOW_DISABLED) {
        return;
    }
    mMoveSpeed = 0x2600;
    mSpeedPerCall = 0;
    mMoveRotation.mAngleX = 0;
    mMoveRotation.mAngleY = 0x4000;
    mMoveRotation.mAngleZ = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0x4000;
    mRotation.mAngleZ = 0;
    mKoopajrDemoNsbmdAndKoopajrTtlNsbca.StartAnimation(2, 0, 0x1000, 0);
    SetState(TITLE_KOOPAJR_STATE_UNTIL_RIGHT_LIMIT);
}

void TitleKoopajr::AdvanceUntilRightLimit() {
    u32 animationFrame = ((u32) mKoopajrDemoNsbmdAndKoopajrTtlNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16;
    if (animationFrame == 3 || animationFrame == 13) {
        StartSoundId(SE_EMY_OPDM_KPJR_FOOT, &mPos);
    }
    mObjectId = KeepOrAddEmitterEntry(mObjectId, 7, mPos, NULL, NULL, NULL, NULL);
    if (mPos.x <= 0x120000) {
        return;
    }
    mMoveSpeed = 0;
    SetState(TITLE_KOOPAJR_STATE_HOLD_ORBIT);
}

ProcessKindRecord gTitleKoopajrRecord = {{CreateTitleKoopajr, PROCESS_KIND_TITLE_KOOPAJR, 0x129},
                                         LoadTitleKoopajrFiles};

void TitleKoopajr::AdvanceHoldThenStartOrbit() {
    if (mCreator->mState != TITLE_SEQUENCE_BACKGROUND_TWO_IN_FRONT) {
        return;
    }
    mAngle = 0x7400;
    mScale.x = 0x400;
    mScale.y = 0x400;
    mScale.z = 0x400;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = -0x4000;
    mRotation.mAngleZ = 0;
    SetState(TITLE_KOOPAJR_STATE_ORBIT);
}

void TitleKoopajr::AdvanceOrbit() {
    mAngle += 0x20;
    if (mAngle >= 0xc000) {
        mAngle = 0xc000;
    }
    mPos.x = FX_SinIdx((u16) (s16) mAngle) * 0xf6 + 0xbb000;
    mPos.y = -(FX_CosIdx((u16) (s16) mAngle) * 0xf6 + 0x181000);
}

void TitleKoopajr::SetState(s32 state) {
    mStateNumber = state;
    mObjectId = 0;
    mStateHandler = gTitleKoopajrStateHandlers[state];
}

BOOL LoadTitleKoopajrFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_DEMO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_TTL_NSBCA, 0);
    return TRUE;
}
