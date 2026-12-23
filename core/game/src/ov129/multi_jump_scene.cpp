#include "autoload_2/sine_table.h"
#include "ov129/multi_jump_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "particle_system.h"
#include "ov129/multi_lives_indicator_icon_entries.h"
#include "ov129/multi_lives_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/live_scene.h"
#include "ov129/player_counter_tally.h"
#include "ov129/multi_character.h"
#include "ov129/live_pool.h"
#include "ov129/entries_and_counters.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov127/common.h"
#include "ov129/pen_markers.h"
#include "registers.h"
#include "main/connection_callback_queue.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/view_bounds_checks.h"
#include "main/common.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "ov129/multi_find_scene.h"
#include "main/textured_strip.h"
#include "main/emitter_managers.h"
#include "heap_block_free_and_resize.h"
#include "main/file_loading.h"
#include "ov127/matrix_entry.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "timing.h"
// Not read. The data order of this file needs this object here; what it held is not known.
static const s16 sUnreadPair[2] = {1, 2};
// gScore at which gFloaterCount becomes 4
#define MULTI_JUMP_SCORE_FOR_4_FLOATERS 3
// gScore at which gFloaterCount becomes 5
#define MULTI_JUMP_SCORE_FOR_5_FLOATERS 6
// gScore at which gFloaterCount becomes 6
#define MULTI_JUMP_SCORE_FOR_6_FLOATERS 15

MultiJumpCounterAddToken::MultiJumpCounterAddToken() {}

MultiJumpContactAddToken::MultiJumpContactAddToken() {}

MultiJumpContactRemoveToken::MultiJumpContactRemoveToken() {}

MultiJumpFallOutRemoveToken::MultiJumpFallOutRemoveToken() {}

Process *CreateMultiJumpScene(void) {
    return new MultiJumpScene();
}

void StartContactCounterTokens(MultiCharacter *addCharacter, MultiCharacter *removeCharacter) {
    {
        PlaneVector addPos = addCharacter->ComputeScreenPos();
        StartContactCounterAddToken(addPos, addCharacter->GetPlayerIndex());
    }
    PlaneVector removePos = removeCharacter->ComputeScreenPos();
    StartContactCounterRemoveToken(removePos, removeCharacter->GetPlayerIndex());
}

void RemoveFromCounterAndStartToken(MultiCharacter *character) {
    RemoveFromCounterIfLive((s16) character->GetPlayerIndex(), 5);
    PlaneVector characterPos = character->ComputeScreenPos();
    PlaneVector startPos;
    startPos.mX = characterPos.mX;
    startPos.mY = 786432;
    StartFallOutCounterRemoveToken(startPos, character->GetPlayerIndex());
}

void MultiJumpScene::ResetForStartCode(s32 startCode) {
    ShowLocalCharacterIndicator();
    ResetCharacters();
    gFloaterCount = 3;
    ClearScoreAndStartFloaters(NULL, 0);
    mCounterAddTokenPool.ClearSlots();
    mContactAddTokenPool.ClearSlots();
    mContactRemoveTokenPool.ClearSlots();
    mFallOutRemoveTokenPool.ClearSlots();
    mEntriesAndCounters.ClearBlinkValuesAndOffset();
    mEntriesAndCounters.SetCounterAlignment(1, -1);
    mEntriesAndCounters.SetCounterMaxKind(3);
    for (s32 i = 0; i < 4; i++) {
        PlaneVector entryPos;
        if (i & 1) {
            entryPos.mX = 753664;
        } else {
            entryPos.mX = 131072;
        }
        if (i & 2) {
            entryPos.mY = -688128 - (GetScreenGap() << 12);
        } else {
            entryPos.mY = -753664 - (GetScreenGap() << 12);
        }
        mEntriesAndCounters.SetEntryPosXAndDrawMode(entryPos.mX, -1, i);
        mEntriesAndCounters.SetEntryPosYAndDrawMode(entryPos.mY, -1, i);
        entryPos.mX += 196608;
        mEntriesAndCounters.SetCounterPosXAndDrawMode(entryPos.mX, -1, i);
        mEntriesAndCounters.SetCounterPosYAndDrawMode(entryPos.mY, -1, i);
    }
    mEntriesAndCounters.mIsMarkerOnCounterLine = 1;
    mPenMarkers.ClearPositionsAndFlagsWrapper();
    StartCountdown();
}

BOOL MultiJumpScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MultiJumpScene::LoadMainBg2() {
    void *bg2Chars = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NCG_BIN);
    void *bg2Screen = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NSC_BIN);
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MG_BG_JUMP_NCL_BIN);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x8008;
    reg_G2_BG2CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 16384);
    UncompressToHalfwords(bg2Chars, BG2_CHAR_U8() + 16384);
    UncompressToHalfwords(bg2Screen, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(backgroundPalette, 96, 416);
    FreeBlockIfNotNull(bg2Chars);
    FreeBlockIfNotNull(bg2Screen);
    FreeBlockIfNotNull(backgroundPalette);
}

s32 MultiJumpScene::TryInitOnCreate() {
    void *objChars = LoadFileToHeapAndStoreCache(FILE_JUMP_US_D_2D_MG_JUMP_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_JUMP_D_2D_MGVS_JUMP_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 128);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    LoadMainBg2();
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 46, 16, 16);
    gMainDispcntFlags = 21;
    G3X_SetFog(0, 0, 2, 4096);
    s32 cameraDepth = FX_Div(786432, FX_SinCosTable_[0x200]);
    Camera *secondCamera = gSecondCamera;
    Camera *firstCamera = gFirstCamera;
    firstCamera->mCamTarget.x = 0;
    firstCamera->mCamTarget.y = -409600;
    firstCamera->mCamTarget.z = 0;
    firstCamera->mCamPos.x = 0;
    firstCamera->mCamPos.y = 0;
    firstCamera->mCamPos.z = cameraDepth;
    firstCamera->mFovAngle = 2048;
    firstCamera->RefreshMatrices();
    secondCamera->mCamTarget.x = 0;
    secondCamera->mCamTarget.y = 532480;
    secondCamera->mCamTarget.z = 0;
    secondCamera->mCamPos.x = 0;
    secondCamera->mCamPos.y = 0;
    secondCamera->mCamPos.z = cameraDepth;
    secondCamera->mFovAngle = 2048;
    secondCamera->RefreshMatrices();
    if (!mFloaters->TryInitFloaters(6)) {
        return FALSE;
    }
    mCounterAddTokenPool.InitSlots(&mCounterAddTokens, 52, 16);
    mContactAddTokenPool.InitSlots(&mContactAddTokens, 52, 8);
    mContactRemoveTokenPool.InitSlots(&mContactRemoveTokens, 52, 8);
    mFallOutRemoveTokenPool.InitSlots(&mFallOutRemoveTokens, 72, 8);
    mEntriesAndCounters.ResetAll();
    gIsScorePopupEnabled = 1;
    if (!mCharacters[0].TryInitCharacters(gPresentParticipantCount)) {
        return FALSE;
    }
    gContactCallback = StartContactCounterTokens;
    gFallOutCallback = RemoveFromCounterAndStartToken;
    SetScreenGap(16);
    mPenMarkers.ResetMarkers();
    mPenMarkers.SetFollowPen(-1);
    ResetForStartCode(-1);
    return TRUE;
}

void MultiJumpScene::StartCountdown() {
    mTimer = 2 * FRAMES_PER_SECOND;
    mSecondsRemaining = 60;
    mSecondFrames = 0;
    mScrollY = 0;
    mScrollYPerCall = -2048;
    mHandlerFunc = &MultiJumpScene::AdvanceCountdownThenStartRun;
}

void MultiJumpScene::AdvanceCountdownThenStartRun() {
    mTimer--;
    if (mTimer == 0) {
        PlaceCharactersAndStartLaunch();
        StartRun();
    }
    AdvanceFloatersAndPushApart();
}

void MultiJumpScene::StartRun() {
    mTimer = 4 * FRAMES_PER_SECOND;
    mPenMarkers.ShowMarkers(-1);
    mHandlerFunc = &MultiJumpScene::AdvanceRun;
}

void MultiJumpScene::AdvanceRun() {
    s32 countBefore = gScore;
    mScrollY += mScrollYPerCall;
    s32 isLaunchDue = 0;
    switch (gActiveFloaterCount) {
        case 0:
            isLaunchDue = 1;
            break;
        case 1:
            if (ApproachTargetValueHalfword(&mTimer, isLaunchDue, 2)) {
                isLaunchDue = 1;
            }
            break;
        default:
            if (ApproachTargetValueHalfword(&mTimer, isLaunchDue, 1)) {
                isLaunchDue = 1;
            }
            break;
    }
    if (isLaunchDue != 0 && gActiveFloaterCount < gFloaterCount) {
        StartParkedFloaterFromLateRecords();
        mTimer = 240 - gScore * 6;
        s32 launchTimer = mTimer;
        if (launchTimer < 60) {
            launchTimer = 60;
        }
        mTimer = launchTimer;
    }
    AdvanceFloatersAndPushApart();
    s32 launchGravityScale = ((60 - mSecondsRemaining) << 6) + 5632;
    if (launchGravityScale > 12288) {
        launchGravityScale = 12288;
    }
    RefreshLaunchAndGravity(launchGravityScale);
    AdvanceCharactersAndContacts();
    if (countBefore != gScore) {
        switch (gScore) {
            case MULTI_JUMP_SCORE_FOR_4_FLOATERS:
                gFloaterCount = 4;
                break;
            case MULTI_JUMP_SCORE_FOR_5_FLOATERS:
                gFloaterCount = 5;
                break;
            case MULTI_JUMP_SCORE_FOR_6_FLOATERS:
                gFloaterCount = 6;
                break;
        }
    }
    if (!ApproachTargetValueHalfword(&mSecondFrames, 60, 1)) {
        return;
    }
    mSecondFrames = 0;
    if (ApproachTargetValueHalfword(&mSecondsRemaining, 0, 1)) {
        StartSound2(NCS_SE_VS_TIMEUP_A);
        StartFinishTimer();
        return;
    }
    s32 secondsRemaining = mSecondsRemaining;
    if (secondsRemaining <= 3) {
        StartSound2(NCS_SE_VS_COUNT_A0);
    } else if (secondsRemaining <= 6) {
        StartSound2(NCS_SE_VS_COUNT_A1);
    } else if (secondsRemaining <= 10) {
        StartSound2(NCS_SE_VS_COUNT_A2);
    }
}

void MultiJumpScene::StartFinishTimer() {
    mTimer = 32;
    SetLowMusicTargetBigStepFlagOn();
    mPenMarkers.HideMarkers(-1);
    mHandlerFunc = &MultiJumpScene::AdvanceFinishTimerThenStartResult;
}

void MultiJumpScene::AdvanceFinishTimerThenStartResult() {
    mScrollY += mScrollYPerCall;
    AdvanceFloatersAndPushApart();
    AdvanceCharactersAndContacts();
    if (!ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        return;
    }
    u8 highestFlags[4] = {0, 0, 0, 0};
    if (!mEntriesAndCounters.DoCounterValuesMatch()) {
        for (s32 i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                if (mEntriesAndCounters.IsCounterHighest((s16) i)) {
                    highestFlags[i] = 1;
                }
            }
        }
    }
    StartRiseOrLowerCharactersOffscreen(highestFlags);
    StartAllFloatersFlyAway();
    mEntriesAndCounters.StartOffsetMove(786432);
    mHandlerFunc = &MultiJumpScene::AdvanceUntilAllHiddenThenShowResult;
}

void MultiJumpScene::AdvanceUntilAllHiddenThenShowResult() {
    if (DoAllCharactersHidden() && IsEveryFloaterParked()) {
        if (mEntriesAndCounters.DoCounterValuesMatch()) {
            StartLiveSceneState(12);
        } else if (mEntriesAndCounters.IsCounterHighest(gOwnParticipantIndex)) {
            StartLiveSceneState(9);
        } else {
            StartLiveSceneState(10);
        }
        mHandlerFunc = &MultiJumpScene::NopHandler;
    }
    AdvanceFloatersAndPushApart();
    AdvanceCharactersAndContacts();
}

void MultiJumpScene::NopHandler() {}

s32 MultiJumpScene::AdvanceOnExecute() {
    mEmitterHandle = KeepEmitterWithExpireAllKeeper(mEmitterHandle, 3, 524288, 1048576, -589824, NULL);
    ParticleEmitter *emitter = GetEmitterByHandleUnchecked(mEmitterHandle);
    if (emitter != NULL) {
        emitter->mStartSize = 16384;
        emitter->mEmitInterval = 44;
    }
    mCounterAddTokenPool.UpdateLiveItems();
    mContactAddTokenPool.UpdateLiveItems();
    mContactRemoveTokenPool.UpdateLiveItems();
    mFallOutRemoveTokenPool.UpdateLiveItems();
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPenMarkers.AdvanceFollowPensWrapper();
    (this->*mHandlerFunc)();
    return 1;
}

void SetBothGlobalLights(void) {
    Vector firstLightVector(0, 0, -4088);
    firstLightVector.RotateYZ(0);
    firstLightVector.RotateXZ(12288);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightVector(0, firstLightVector.x, firstLightVector.y, firstLightVector.z);
    Vector secondLightVector(0, 0, -4088);
    secondLightVector.RotateYZ(0);
    secondLightVector.RotateXZ(12288);
    NNS_G3dGlbLightColor(1, 0x7fff);
    NNS_G3dGlbLightVector(1, secondLightVector.x, secondLightVector.y, secondLightVector.z);
}

s32 MultiJumpScene::DrawObject() {
    PlaneVector *entriesOffset = &mEntriesAndCounters.mOffset;
    s32 secondsHorizontal = (entriesOffset->mX >> 12) + 128;
    s32 screenOffset = GetScreenGap();
    s32 secondsVertical = (entriesOffset->mY >> 12) - 186 - screenOffset;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[3], secondsHorizontal, secondsVertical, NULL);
    DrawNumberByDivision(secondsHorizontal, secondsVertical + 16, mSecondsRemaining, -1, -1,
                         NUMBER_ALIGNMENT_CENTERED_ON_X, 0);
    mCounterAddTokenPool.DrawLiveItems();
    mContactAddTokenPool.DrawLiveItems();
    mContactRemoveTokenPool.DrawLiveItems();
    mFallOutRemoveTokenPool.DrawLiveItems();
    mEntriesAndCounters.DrawEntriesAndCounters();
    mPenMarkers.DrawMarkers();
    SetBothGlobalLights();
    DrawCharacters();
    DrawFloaters();
    return 1;
}

s32 MultiJumpScene::Release() {
    return 1;
}

KindTableRecord gMultiJumpSceneRecord = {{CreateMultiJumpScene, 0x168, 0x168}, 1, 0xc, gMultiJumpSceneArchiveSlots};

void MultiJumpCounterAddToken::StartAtPosWithAmount(PlaneVector *startPos, s16 playerIndex, s16 amount) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 65536;
    mPlayerIndex = playerIndex;
    mAmount = amount;
    AddToCounterIfLive(mPlayerIndex, amount);
    mIsActive = 1;
    mTimer = 80;
}

s32 gMultiJumpSceneArchiveSlots[4] = {0x13, 0x1c, 0x11, 0x2f};

void MultiJumpCounterAddToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    if (mTimer < 64) {
        ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
    }
}

void MultiJumpCounterAddToken::DrawLiveItem() {
    if (mTimer >= 64) {
        return;
    }
    if (mPlayerIndex != gOwnParticipantIndex) {
        return;
    }
    s32 positionHorizontal = mPos.mX >> 12;
    s32 imageHorizontal = positionHorizontal - 8;
    s32 positionVertical = mPos.mY >> 12;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 8], imageHorizontal, positionVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;
        case 1:
            glyphBase = 80;
            break;
        case 2:
            glyphBase = 0;
            break;
        case 3:
            glyphBase = 40;
            break;
        default:
            glyphBase = 60;
            break;
    }
    DrawNumberByDivision(imageHorizontal + 16, positionVertical, mAmount, -1, -1, 0, glyphBase);
}

void MultiJumpContactAddToken::StartAtPosWithAmount(PlaneVector *startPos, s16 playerIndex, s16 amount) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 65536;
    mPlayerIndex = playerIndex;
    mAmount = amount;
    AddToCounterIfLive(mPlayerIndex, amount);
    mIsActive = 1;
    mTimer = 64;
}

void MultiJumpContactAddToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void MultiJumpContactAddToken::DrawLiveItem() {
    if (mPlayerIndex != gOwnParticipantIndex) {
        return;
    }
    s32 imageHorizontal = (mPos.mX - 8) >> 12;
    s32 positionVertical = mPos.mY >> 12;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 8], imageHorizontal, positionVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;
        case 1:
            glyphBase = 80;
            break;
        case 2:
            glyphBase = 0;
            break;
        case 3:
            glyphBase = 40;
            break;
        default:
            glyphBase = 60;
            break;
    }
    DrawNumberByDivision(imageHorizontal + 16, positionVertical, mAmount, -1, -1, 0, glyphBase);
}

void MultiJumpContactRemoveToken::StartAtPosWithAmount(PlaneVector *startPos, s16 playerIndex, s16 amount) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY += 65536;
    mPlayerIndex = playerIndex;
    mAmount = amount;
    RemoveFromCounterIfLive(mPlayerIndex, amount);
    mIsActive = 1;
    mTimer = 64;
}

void MultiJumpContactRemoveToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void MultiJumpContactRemoveToken::DrawLiveItem() {
    if (mPlayerIndex != gOwnParticipantIndex) {
        return;
    }
    s32 imageHorizontal = (mPos.mX - 8) >> 12;
    s32 positionVertical = mPos.mY >> 12;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 14], imageHorizontal, positionVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;
        case 1:
            glyphBase = 80;
            break;
        case 2:
            glyphBase = 0;
            break;
        case 3:
            glyphBase = 40;
            break;
        default:
            glyphBase = 60;
            break;
    }
    DrawNumberByDivision(imageHorizontal + 16, positionVertical, mAmount, -1, -1, 0, glyphBase);
}

void MultiJumpFallOutRemoveToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    s32 clampedHorizontal = mPos.mX;
    if (clampedHorizontal < 131072) {
        clampedHorizontal = 131072;
    } else if (clampedHorizontal > 917504) {
        clampedHorizontal = 917504;
    }
    mPos.mX = clampedHorizontal;
    mVelocity.mX = 0;
    mVelocity.mY = -1024;
    mSwayAngle = 0;
    mSwayAmplitudeFactor = 4096;
    mSwayAmplitude = 196608;
    mPlayerIndex = playerIndex;
    mIsActive = 1;
    mTimer = 90;
}

void MultiJumpFallOutRemoveToken::UpdateLiveItem() {
    mSwayAngle += 512;
    mSwayAmplitude = MUL_FIXED12_ROUNDED(mSwayAmplitude, mSwayAmplitudeFactor);
    mVelocity.mY -= 64;
    ApproachTargetValue(&mSwayAmplitudeFactor, 2048, 16);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
        return;
    }
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
}

void MultiJumpFallOutRemoveToken::DrawLiveItem() {
    if (mPlayerIndex != gOwnParticipantIndex) {
        return;
    }
    s32 swayedHorizontal;
    u32 positionVertical = mPos.mY >> 12;
    s32 swayOffset = (s32) ((s64) mSwayAmplitude * FX_SinCosTable_[(u16) mSwayAngle >> 4 << 1] + 0x800 >> 12);
    swayedHorizontal = mPos.mX + swayOffset >> 12;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 14], swayedHorizontal, positionVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;

        case 1:
            glyphBase = 80;
            break;

        case 2:
            glyphBase = 0;
            break;

        case 3:
            glyphBase = 40;
            break;

        default:
            glyphBase = 60;
            break;
    }

    DrawNumberByDivision(swayedHorizontal + 16, positionVertical, 5, -1, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, glyphBase);
}

BOOL MultiJumpScene::TryContinueVBlankWrite() {
    if (!MultiCameraScene::TryContinueVBlankWrite()) {
        return FALSE;
    }
    if (gCurrentCameraIndex == 0) {
        s32 scrollPixels = mScrollY >> 12;
        SetMainBg2Scroll(0, scrollPixels);
        reg_G2_BG2OFS = (scrollPixels << 16) & 0x1ff0000;
    } else {
        s32 bg2Scroll = (mScrollY >> 12) + 192 + GetScreenGap();
        SetMainBg2Scroll(0, bg2Scroll);
        reg_G2_BG2OFS = (bg2Scroll << 16) & 0x1ff0000;
    }
    return TRUE;
}

void StartCounterAddToken(PlaneVector &pos, s16 playerIndex, s16 amount) {
    PlaneVector startPos = pos;
    MultiJumpScene *scene = (MultiJumpScene *) gLiveScene;
    scene->mCounterAddTokenPool.StartFirstFreeSlotAtPosWithAmount(&startPos, playerIndex, amount);
}

void StartContactCounterAddToken(PlaneVector &pos, s16 playerIndex) {
    PlaneVector startPos = pos;
    MultiJumpScene *scene = (MultiJumpScene *) gLiveScene;
    scene->mContactAddTokenPool.StartFirstFreeSlotAtPosWithAmount(&startPos, playerIndex, 2);
}

void StartContactCounterRemoveToken(PlaneVector &pos, s16 playerIndex) {
    PlaneVector startPos = pos;
    MultiJumpScene *scene = (MultiJumpScene *) gLiveScene;
    scene->mContactRemoveTokenPool.StartFirstFreeSlotAtPosWithAmount(&startPos, playerIndex, 2);
}

void StartFallOutCounterRemoveToken(PlaneVector &pos, s16 playerIndex) {
    PlaneVector startPos = pos;
    MultiJumpScene *scene = (MultiJumpScene *) gLiveScene;
    scene->mFallOutRemoveTokenPool.StartFirstFreeSlotAtPos(&startPos, playerIndex);
}

void PosAmountLiveItem::StartFromRecord(LiveItemStartRecord *request) {
    PlaneVector startPos = request->mStartPos;
    StartAtPosWithAmount(&startPos, request->mPlayerIndex, request->mAmount);
}

void LivePool::StartFirstFreeSlotAtPosWithAmount(PlaneVector *startPos, s16 playerIndex, s16 amount) {
    LiveItemStartRecord startRecord;
    startRecord.mStartPos.mX = startPos->mX;
    startRecord.mStartPos.mY = startPos->mY;
    startRecord.mPlayerIndex = playerIndex;
    startRecord.mAmount = amount;
    StartFirstFreeSlot(&startRecord);
}

MultiJumpFallOutRemoveToken::~MultiJumpFallOutRemoveToken() {}

MultiJumpContactRemoveToken::~MultiJumpContactRemoveToken() {}

MultiJumpContactAddToken::~MultiJumpContactAddToken() {}

MultiJumpCounterAddToken::~MultiJumpCounterAddToken() {}
