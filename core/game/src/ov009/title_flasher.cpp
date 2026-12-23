#include "ov009/title_flasher.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/process_create_delete.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov009/title_menu.h"
#include "ov009/title_koopajr.h"
#include "ov009/shell_green_b.h"
#include "ov009/title_character.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "geometry_flush_and_node_opcodes.h"
#include "timing.h"
#include "main/sound_ids.h"

ProcessKindRecord gTitleFlasherRecord = {{CreateTitleFlasher, 0x131, 0xb}, NopLoadTitleFlasherFiles};

const s32 gFlashPositionsX[3] = {0xc0000, 0xb1000, 0xcf000};

TitleFlasherFn gTitleFlasherStateHandlers[4] = {
    &TitleFlasher::AdvanceUntilApproach,
    &TitleFlasher::AdvanceApproach,
    &TitleFlasher::AdvanceFlashes,
    &TitleFlasher::AdvanceDeparture,
};

Process *CreateTitleFlasher(void) {
    return new TitleFlasher();
}

TitleFlasher::TitleFlasher() {
    mState = TITLE_FLASHER_STATE_UNTIL_APPROACH;
}

TitleFlasher::~TitleFlasher() {}

s32 TitleFlasher::TryInitOnCreate() {
    ResetTitleFlasher(this);
    return TRUE;
}

s32 TitleFlasher::Release() {
    return TRUE;
}

s32 TitleFlasher::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    if (mState == TITLE_FLASHER_STATE_FLASHES && (mFlashStep & TITLE_FLASHER_FLASH_STEP_LIT_BIT) != 0) {
        MtxFx43 modelMatrix;
        NNS_G3dGeFlushBuffer();
        reg_G3_TEXIMAGE_PARAM = 0;
        reg_G3_TEXPLTT_BASE = 0;
        WriteTranslationMatrix(&gScratchMatrix, 0x80000, -0x60000, mPos.z - 0x2000);
        ConcatScaleMatrix(&gScratchMatrix, 0x20000, 0x20000, 0x20000);
        MTX_Concat43(&gScratchMatrix, &gViewMatrix, &modelMatrix);
        reg_G3_MTX_MODE = 1;
        G3_LoadMtx43(&modelMatrix);
        reg_G3_MTX_MODE = 3;
        reg_G3_MTX_IDENTITY = 0;
        reg_G3_MTX_MODE = 2;
        reg_G3_POLYGON_ATTR = 0x1000c0;
        reg_G3_BEGIN_VTXS = 3;
        reg_G3_NORMAL = 0x1ff00000;
        reg_G3_COLOR = 0x1ce7;
        reg_G3_VTX_16 = 0x3500bb00;
        reg_G3_VTX_16 = 0;
        reg_G3_VTX_16 = 0xcb00bb00;
        reg_G3_VTX_16 = 0;
        reg_G3_VTX_16 = 0x35004500;
        reg_G3_VTX_16 = 0;
        reg_G3_VTX_16 = 0xcb004500;
        reg_G3_VTX_16 = 0;
        reg_G3_END_VTXS = 0;
        reg_G3_MTX_POP = 1;
    }
    return TRUE;
}

s32 TitleFlasher::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    if (gTitleFlasherStateHandlers[mState] != NULL) {
        (this->*gTitleFlasherStateHandlers[mState])();
    }
    return TRUE;
}

void TitleFlasher::AdvanceUntilApproach() {
    if (mCreator->mState != TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES) {
        return;
    }
    mState = TITLE_FLASHER_STATE_APPROACH;
    mStateFrames = 0;
    mSwayAmplitude = 0x7000;
    mSwayAngle = 0;
    StartSoundId(SE_EMY_OPDM_JUGEM_APP, &mPos);
}

void TitleFlasher::AdvanceApproach() {
    KeepFollowingEmitters();
    ApproachTargetValue2(&mPos.y, -0x28000, 0xf6);
    AdvanceSway(0x222, 2);
    ApproachTargetValueHalfword(&mEmitterParameter, 0x2000, 0x31);
    if (mCreator->mState == TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES) {
        mState = TITLE_FLASHER_STATE_FLASHES;
        mFlashStep = TITLE_FLASHER_FLASH_STEP_LIT_BIT;
        mStateFrames = 0;
        mSwayAngle = 0;
        mSwayAmplitude = 0x16000;
        StartSoundId(SE_AMB_OPDM_THUNDER, &mPos);
    } else {
        mStateFrames++;
    }
}

void TitleFlasher::AdvanceFlashes() {
    if (mFlashStep >= 0x10) {
        KeepFirstFlashPositionEmitter();
    }
    KeepFollowingEmitters();
    AdvanceSway(0x1e1, 1);
    if (mFlashStep == TITLE_FLASHER_FLASH_STEP_NONE) {
        SetLightLevel(0x1f);
    } else if ((mFlashStep & TITLE_FLASHER_FLASH_STEP_LIT_BIT) != 0) {
        SetLightLevel(10);
        KeepFlashEmitters(mFlashStep >> 4);
        mCreator->mViewOscillation.RequestLarge();
        if (mStateFrames >= TITLE_FLASHER_FLASH_LIT_FRAMES) {
            mStateFrames = 0;
            mFlashStep = mFlashStep + 16;
            mFlashStep = mFlashStep & 0xf0;
        }
    } else {
        SetLightLevel(0x1f);
        if ((mFlashStep >> 4) == 3) {
            mFlashStep = TITLE_FLASHER_FLASH_STEP_NONE;
        } else if (mStateFrames >= TITLE_FLASHER_FLASH_GAP_FRAMES) {
            mStateFrames = 0;
            mFlashStep = mFlashStep | TITLE_FLASHER_FLASH_STEP_LIT_BIT;
            StartSoundId(SE_AMB_OPDM_THUNDER, &mPos);
        }
    }
    if (mCreator->mState != TITLE_SEQUENCE_KOOPAJR_FIRST_ANIMATION) {
        mStateFrames++;
        return;
    }
    mState = TITLE_FLASHER_STATE_DEPARTURE;
    mStateFrames = 0;
    mSwayAngle = 0x4500;
    mFlashStep = TITLE_FLASHER_FLASH_STEP_NONE;
}

void TitleFlasher::AdvanceDeparture() {
    KeepFirstFlashPositionEmitter();
    if (mPos.x < 0x120000) {
        KeepFollowingEmitters();
    }
    if (ComputeAbsoluteAngleDifference(mSwayAngle, 0x5000) >= 0x100) {
        mSwayAngle = mSwayAngle - 0x350;
    }
    mPos.x += mStateFrames * MUL_FIXED12_ROUNDED(FX_SinIdx((u16) mSwayAngle), 0x7b);
    mPos.y += 0x400;
    if (mCreator->mState != TITLE_SEQUENCE_WINDOW_DISABLED) {
        mStateFrames++;
        return;
    }
    ResetTitleFlasher(this);
}

void TitleFlasher::AdvanceSway(s32 angleStep, s32 amplitudeShift) {
    if (ComputeAbsoluteAngleDifference(mSwayAngle, (s16) (angleStep + 1)) > angleStep) {
        mSwayAngle = mSwayAngle - angleStep;
        s32 sineValue = FX_SinIdx((u16) mSwayAngle);
        mPos.x = gFlashPositionsX[0] + MUL_FIXED12_ROUNDED(sineValue, mSwayAmplitude);
        return;
    }
    mSwayAmplitude = mSwayAmplitude >> amplitudeShift;
    mSwayAngle = 0;
}

void ResetTitleFlasher(TitleFlasher *flasher) {
    flasher->mState = TITLE_FLASHER_STATE_UNTIL_APPROACH;
    flasher->mPos.x = gFlashPositionsX[0];
    flasher->mPos.y = -0x1e000;
    flasher->mPos.z = 0;
    flasher->mStateFrames = 0;
    flasher->mSwayAngle = 0;
    flasher->mFlashStep = TITLE_FLASHER_FLASH_STEP_NONE;
    flasher->mEmitterParameter = 0x99a;
    flasher->mFirstFollowingEmitterHandle = 0;
    flasher->mSecondFollowingEmitterHandle = 0;
    flasher->mFirstFlashEmitterHandle = 0;
    flasher->mSecondFlashEmitterHandle = 0;
    flasher->mThirdFlashEmitterHandle = 0;
    flasher->mFourthFlashEmitterHandle = 0;
    flasher->mFifthFlashEmitterHandle = 0;
    flasher->mFirstFlashPositionEmitterHandle = 0;
    flasher->mUnk_154 = 0;
    flasher->mUnk_158 = 0;
    flasher->SetLightLevel(0x1f);
}

void TitleFlasher::SetLightLevel(s32 lightLevel) {
    NNS_G3dGlbLightColor(0, (u16) (lightLevel | lightLevel << 5 | lightLevel << 10));
}

void TitleFlasher::KeepFollowingEmitters() {
    mFirstFollowingEmitterHandle =
        KeepOrAddEmitterEntry(mFirstFollowingEmitterHandle, 1, mPos, NULL, NULL, &mEmitterParameter, NULL);
    mSecondFollowingEmitterHandle =
        KeepOrAddEmitterEntry(mSecondFollowingEmitterHandle, 2, mPos, NULL, NULL, &mEmitterParameter, NULL);
}

void TitleFlasher::KeepFlashEmitters(s32 flashIndex) {
    Vector flashPos(gFlashPositionsX[flashIndex], -0x28000, mPos.z);
    mFirstFlashEmitterHandle = KeepOrAddEmitterEntry(mFirstFlashEmitterHandle, 8, flashPos, NULL, NULL, NULL, NULL);
    mSecondFlashEmitterHandle = KeepOrAddEmitterEntry(mSecondFlashEmitterHandle, 9, flashPos, NULL, NULL, NULL, NULL);
    mThirdFlashEmitterHandle = KeepOrAddEmitterEntry(mThirdFlashEmitterHandle, 10, flashPos, NULL, NULL, NULL, NULL);
    mFourthFlashEmitterHandle = KeepOrAddEmitterEntry(mFourthFlashEmitterHandle, 11, flashPos, NULL, NULL, NULL, NULL);
    mFifthFlashEmitterHandle = KeepOrAddEmitterEntry(mFifthFlashEmitterHandle, 12, flashPos, NULL, NULL, NULL, NULL);
}

void TitleFlasher::KeepFirstFlashPositionEmitter() {
    Vector emitterPos(gFlashPositionsX[0], -0x28000, mPos.z);
    mFirstFlashPositionEmitterHandle =
        KeepOrAddEmitterEntry(mFirstFlashPositionEmitterHandle, 0, emitterPos, NULL, NULL, NULL, NULL);
}

BOOL NopLoadTitleFlasherFiles(void) {
    return TRUE;
}
