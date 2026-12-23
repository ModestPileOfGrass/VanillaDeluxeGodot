#include "ov128/jump_scene.h"
#include "main/course_table.h"
#include "particle_system.h"
#include "autoload_2/sine_table.h"
#include "ov128/common.h"
#include "ov128/ribbon_scene.h"
#include "ov128/find_scene.h"
#include "ov128/chain.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov127/common.h"
#include "ov127/character.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/connection_callback_queue.h"
#include "main/emitter_managers.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov127/fall_marker.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "fixed_vector_math_3.h"
#include "ov128/oam_source_entries.h"
#include "timing.h"

static inline BOOL IsConnectionStateNotEightOrStepZero() {
    return gConnectionState != CONNECTION_STATE_NOP_HANDLER || gConnectionStep == 0;
}

NumberPopup::NumberPopup() {}

Process *CreateJumpScene(void) {
    return new JumpScene();
}

s32 gJumpSceneArchiveSlots[4] = {17, 19, 28, 47};
KindTableRecord gKindRecord346 = {{CreateJumpScene, 346, 346}, 1, 12, gJumpSceneArchiveSlots};

void JumpScene::ResetForStartCode(s32 startCode) {
    HideIndicator();
    ResetCharactersAndSpeeds(0, 0);
    gFloaterCount = 3;
    ClearScoreAndStartFloaters(NULL, 0);
    ClearNumberPopups();
    EnterStartTimer();
}

BOOL JumpScene::TryAllowSceneFinish(s32 callerState) {
    ResetFallMarkers(0, NULL);
    return TRUE;
}

void JumpScene::LoadBg2() {
    void *charFileData = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NCG_BIN);
    void *screenFileData = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NSC_BIN);
    void *paletteFileData = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NCL_BIN);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x9110;
    reg_G2_BG2CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 16384);
    UncompressToHalfwords(charFileData, BG2_CHAR_U8() + 16384);
    UncompressToHalfwords(screenFileData, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(paletteFileData, 96, 416);
    FreeBlockIfNotNull(charFileData);
    FreeBlockIfNotNull(screenFileData);
    FreeBlockIfNotNull(paletteFileData);
}

s32 JumpScene::TryInitOnCreate() {
    void *objCharFileData = LoadFileToHeapAndStoreCache(FILE_JUMP_US_D_2D_MG_JUMP_NCG_BIN);
    void *objPaletteFileData = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_JUMP_NCL_BIN);
    UncompressToHalfwords(objCharFileData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteFileData, 0, 128);
    FreeBlockIfNotNull(objCharFileData);
    FreeBlockIfNotNull(objPaletteFileData);
    LoadBg2();
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 46, 16, 16);
    gMainDispcntFlags = 21;
    G3X_SetFog(0, 0, 2, 4096);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    s32 cameraZ = FX_Div(786432, FX_SinCosTable_[0x200]);
    mCameras[0].mCamTarget.x = 0;
    mCameras[0].mCamTarget.y = -409600;
    mCameras[0].mCamTarget.z = 0;
    mCameras[0].mCamPos.x = 0;
    mCameras[0].mCamPos.y = 0;
    mCameras[0].mCamPos.z = cameraZ;
    mCameras[0].mFovAngle = 2048;
    mCameras[0].RefreshMatrices();
    mCameras[1].mCamTarget.x = 0;
    mCameras[1].mCamTarget.y = 532480;
    mCameras[1].mCamTarget.z = 0;
    mCameras[1].mCamPos.x = 0;
    mCameras[1].mCamPos.y = 0;
    mCameras[1].mCamPos.z = cameraZ;
    mCameras[1].mFovAngle = 2048;
    mCameras[1].RefreshMatrices();
    if (mFloaters->TryInitFloaters(6) == 0) {
        return 0;
    }
    mNumberPopups->SetupPool(16);
    gIsScorePopupEnabled = 1;
    if (mCharacters->TryInitCharacters(3) == 0) {
        return 0;
    }
    SetScreenGap(16);
    ResetForStartCode(-1);
    return 1;
}

void JumpScene::EnterStartTimer() {
    mTimer = 2 * FRAMES_PER_SECOND;
    mScrollY = 0;
    mScrollYPerCall = -2048;
    ShowIndicator();
    mHandlerFunc = &JumpScene::AdvanceStartTimerThenEnterScroll;
}

void JumpScene::AdvanceStartTimerThenEnterScroll() {
    mTimer--;
    if (mTimer == 0) {
        if (mBlinkCycles == 0) {
            mIsEntryEnabled = 1;
            mBlinkCycles = 1;
            mEntryBlinkFrames = 0;
        }
        PlaceCharactersFromStartTable();
        EnterScroll();
    }
    AdvanceFloatersAndPushApart();
}

void JumpScene::EnterScroll() {
    mTimer = 4 * FRAMES_PER_SECOND;
    mHandlerFunc = &JumpScene::AdvanceScrollAndLatestValue;
}

void JumpScene::AdvanceScrollAndLatestValue() {
    s32 previousScore = gScore;
    s32 isFloaterDue = 0;
    mScrollY += mScrollYPerCall;
    switch (gActiveFloaterCount) {
        case 0:
            isFloaterDue = 1;
            break;
        case 1:
            if (ApproachTargetValueHalfword(&mTimer, isFloaterDue, 2)) {
                isFloaterDue = 1;
            }
            break;
        default:
            if (ApproachTargetValueHalfword(&mTimer, isFloaterDue, 1)) {
                isFloaterDue = 1;
            }
            break;
    }
    if (isFloaterDue != 0 && gActiveFloaterCount < gFloaterCount) {
        if (gScore > 9) {
            StartParkedFloaterFromLateRecords();
        } else {
            StartParkedFloaterFromEarlyRecords();
        }
        mTimer = 240 - gScore * 6;
        s32 clampedTimer = mTimer;
        if (clampedTimer < 60) {
            clampedTimer = 60;
        }
        mTimer = clampedTimer;
        s32 speedSquared = (gScore << 4) + 5632;
        if (speedSquared > 8704) {
            speedSquared = 8704;
        }
        RefreshCharacterSpeedsFromSquared(speedSquared);
    }
    AdvanceFloatersAndPushApart();
    AdvanceCharactersAndFallMarkers();
    if (previousScore != gScore) {
        switch (gScore) {
            case 3:
                gFloaterCount = 4;
                mIsEntryEnabled = 0;
                break;
            case 17:
                gFloaterCount = 5;
                break;
            case 27:
                gFloaterCount = 6;
                break;
        }
        SetLatestValueAndBeatBestIfLive(gScore);
    }
    if (gCharacterFallsRemaining != 0) {
        return;
    }
    EnterScrollThenFinish();
}

void JumpScene::EnterScrollThenFinish() {
    mTimer = 32;
    mHandlerFunc = &JumpScene::AdvanceScrollThenEnterFinish;
}

void JumpScene::AdvanceScrollThenEnterFinish() {
    mScrollY += mScrollYPerCall;
    AdvanceFloatersAndPushApart();
    AdvanceCharactersAndFallMarkers();
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    StartLowerCharactersOffscreen();
    StartAllFloatersFlyAway();
    mHandlerFunc = &JumpScene::AdvanceSetLatestValueWhenDone;
}

void JumpScene::AdvanceSetLatestValueWhenDone() {
    if (IsEveryCharacterHidden() != 0 && IsEveryFloaterParked() != 0) {
        SetLatestValueAndBeatBestIfLive(gScore);
        StartStateAndClearRevealIfLive(18);
        mIsEntryEnabled = 0;
        mHandlerFunc = &JumpScene::NopHandler;
    }
    AdvanceFloatersAndPushApart();
    AdvanceCharactersAndFallMarkers();
}

void JumpScene::NopHandler() {}

s32 JumpScene::AdvanceOnExecute() {
    mEmitterHandle = KeepEmitterWithExpireAllKeeper(mEmitterHandle, 3, 524288, 1048576, -589824, NULL);
    ParticleEmitter *emitter = GetEmitterByHandleUnchecked(mEmitterHandle);
    if (emitter != NULL) {
        emitter->mStartSize = 16384;
        emitter->mEmitInterval = 44;
    }
    UpdateNumberPopups();
    (this->*mHandlerFunc)();
    return 1;
}

void SetupGlobalLights(void) {
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightColor(1, 0x7fff);
    Vector light0Vector(0, 0, -4088);
    light0Vector.RotateYZ(8192);
    light0Vector.RotateXZ(0);
    NNS_G3dGlbLightVector(0, light0Vector.x, light0Vector.y, light0Vector.z);
    Vector light1Vector(0, 0, -4088);
    light1Vector.RotateYZ(8192);
    light1Vector.RotateXZ(0);
    NNS_G3dGlbLightVector(1, light1Vector.x, light1Vector.y, light1Vector.z);
}

s32 JumpScene::DrawObject() {
    DrawNumberAndEntry(gScore, 4);
    DrawNumberPopups();
    SetupGlobalLights();
    DrawCharactersAndFallMarkers();
    DrawFloaters();
    if (gCurrentCameraIndex == 1) {
        s32 characterFallsRemaining = gCharacterFallsRemaining;
        s32 y;
        s32 i;
        for (y = 110, i = 0; i < 3; i++, y += 18) {
            if (i >= characterFallsRemaining) {
                DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[1], y, 12, NULL);
            } else {
                DrawEntriesOnUpper(gJumpSceneOamEntry, y, 12, -1, -1);
            }
        }
    }
    return 1;
}

BOOL JumpScene::TryContinueVBlankWrite() {
    if (TwoCameraScene::TryContinueVBlankWrite() == 0) {
        return FALSE;
    }
    if (gCurrentCameraIndex == 0) {
        s32 bg2ScrollY = mScrollY >> 12;
        SetMainBg2Scroll(0, bg2ScrollY);
        reg_G2_BG2OFS = (bg2ScrollY << 16) & 0x1ff0000;
    } else {
        s32 bg2ScrollY = (mScrollY >> 12) + 192 + GetScreenGap();
        SetMainBg2Scroll(0, bg2ScrollY);
        reg_G2_BG2OFS = (bg2ScrollY << 16) & 0x1ff0000;
    }
    return TRUE;
}

s32 JumpScene::Release() {
    AddToTableIfLive();
    return 1;
}

void NumberPopup::SetupPool(s32 popupCount) {
    gNumberPopups = this;
    gNumberPopupCount = popupCount;
    gNumberPopupGlyphBase = 0;
}

void AddNumberPopup(s32 popupX, s32 popupY, s32 number) {
    s32 i;
    for (i = gNumberPopupCount - 1; i >= 0; i--) {
        if (gNumberPopups[i].mIsActive == 0) {
            gNumberPopups[i].InitAtPosition(popupX, popupY, number);
            return;
        }
    }
}

void ClearNumberPopups(void) {
    s32 i;
    for (i = 0; i < gNumberPopupCount; i++) {
        gNumberPopups[i].mIsActive = 0;
    }
    gActivePopupHead = NULL;
}

void UpdateNumberPopups(void) {
    s32 i;
    for (i = 0; i < gNumberPopupCount; i++) {
        gNumberPopups[i].UpdatePopup();
    }
}

void DrawNumberPopups(void) {
    NumberPopup *popup = gActivePopupHead;
    if (popup == NULL) {
        return;
    }
    do {
        popup->DrawPopup();
        popup = popup->mNext;
    } while (popup != NULL);
}

void NumberPopup::AddToActiveList() {
    mNext = gActivePopupHead;
    gActivePopupHead = this;
}

void NumberPopup::RemoveFromActiveList() {
    NumberPopup *previousPopup = gActivePopupHead;
    if (previousPopup == this) {
        gActivePopupHead = mNext;
        return;
    }
    NumberPopup *currentPopup = previousPopup->mNext;
    while (currentPopup != NULL) {
        if (currentPopup == this) {
            previousPopup->mNext = mNext;
            return;
        }
        previousPopup = currentPopup;
        currentPopup = currentPopup->mNext;
    }
}

void NumberPopup::InitAtPosition(s32 popupX, s32 popupY, s32 number) {
    mPos.mX = popupX;
    mPos.mY = popupY;
    mSpeedPerCall.mX = 0;
    mSpeedPerCall.mY = 16384;
    mTargetPos.mX = popupX;
    mTargetPos.mY = popupY - 262144;
    if (mTargetPos.mY < 32768 && mTargetPos.mY > -(GetScreenGap() << 12)) {
        mTargetPos.mY = 32768;
    } else if (mTargetPos.mY < -753664 - (GetScreenGap() << 12)) {
        mTargetPos.mY = -753664 - (GetScreenGap() << 12);
    }
    mTimer = 128;
    mIsActive = 1;
    mNumber = number;
    AddToActiveList();
}

void NumberPopup::UpdatePopup() {
    if (mIsActive == 0) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromActiveList();
        mIsActive = 0;
    }
    ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
    mSpeedPerCall.MultiplyInPlace(3840);
}

void NumberPopup::DrawPopup() {
    if (mIsActive == 0) {
        return;
    }
    DrawNumberUncapped(mPos.mX >> 12, mPos.mY >> 12, mNumber, -1, -1, 0, gNumberPopupGlyphBase);
}

NumberPopup::~NumberPopup() {}

NumberPopup *gNumberPopups;
NumberPopup *gActivePopupHead;
s32 gNumberPopupCount;
s32 gNumberPopupGlyphBase;
