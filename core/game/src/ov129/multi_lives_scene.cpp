#include "ov129/multi_lives_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "registers.h"
#include "main/textured_strip.h"
#include "main/nameplate_screen.h"
#include "main/connection_callback_queue.h"
#include "heap_block_free_and_resize.h"
#include "model_draw_state.h"
#include "background_pointer_getters.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_jump_scene.h"
#include "ov129/multi_lives_indicator_icon_entries.h"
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
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov127/common.h"
#include "ov129/pen_markers.h"
#include "main/sub_screen_animation.h"
#include "main/view_bounds_checks.h"
#include "main/common.h"
#include "vram_load_2d_graphics.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "main/file_loading.h"
#include "ov127/matrix_entry.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "timing.h"

RiseSwayMarker::RiseSwayMarker() {}

Process *CreateMultiLivesScene(void) {
    return new MultiLivesScene();
}

void RemoveLifeAndStartMarkerOfCharacter(MultiCharacter *character) {
    PlaneVector characterPos = character->ComputeScreenPos();
    PlaneVector startPos;
    startPos.mX = characterPos.mX;
    startPos.mY = 786432;
    RemoveLifeAndStartMarkerAtPos(startPos, character->GetPlayerIndex());
}

void MultiLivesScene::ResetForStartCode(s32 restartArg) {
    ShowLocalCharacterIndicator();
    ResetCharacters();
    gCharacterGravityPerScale = 192;
    RefreshLaunchAndGravity(4608);
    gFallOutCallback = RemoveLifeAndStartMarkerOfCharacter;
    gLaunchAtBottom = 1;
    gIndicator = gMultiLivesIndicatorEntry;
    mMarkerPool.ClearSlots();
    mPenMarkers.ClearPositionsAndFlagsWrapper();
    for (s32 i = 0; i < 4; i++) {
        mLivesRemaining[i] = 3;
        for (s32 j = 0; j < 3; j++) {
            mLifeLostTimers[i][j] = 48;
        }
    }
    mIconOffsetY = 0;
    mIconOffsetYPerCall = 0;
    mTileCycleCounter = 0;
    mBottomRaise = 0;
    mBottomRaiseTarget = 0;
    ResetScrollAndTimers();
}

BOOL MultiLivesScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MultiLivesScene::LoadMainBg1ToBg3() {
    void *bg3Chars = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_BG_STEP_ON_NCG_BIN);
    void *bg3Screen = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_BG_STEP_ON_NSC_BIN);
    void *bg2Screen = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_BG_STEP_ON_POLE_NSC_BIN);
    void *backgroundOneScreen = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_BG_STEP_ON_TOGE_NSC_BIN);
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_BG_STEP_ON_NCL_BIN);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x8008;
    reg_G2_BG3CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x3800);
    UncompressToHalfwords(bg3Chars, BG3_CHAR_U8() + 0x3800);
    UncompressToHalfwords(bg3Screen, G2_GetBG3ScrPtr());
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x8408;
    reg_G2_BG2CNT &= ~0x40;
    UncompressToHalfwords(bg2Screen, G2_GetBG2ScrPtr());
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 2;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x8808;
    MIi_CpuClear16(0, G2_GetBG1ScrPtr(), 0x800);
    UncompressToHalfwords(backgroundOneScreen, BG1_SCR_U8() + 0x800);
    GX_LoadBGPltt(backgroundPalette, 96, 416);
    FreeBlockIfNotNull(bg3Chars);
    FreeBlockIfNotNull(bg3Screen);
    FreeBlockIfNotNull(backgroundOneScreen);
    FreeBlockIfNotNull(bg2Screen);
    FreeBlockIfNotNull(backgroundPalette);
}

s32 MultiLivesScene::TryInitOnCreate() {
    void *objChars = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_US_D_2D_MGVS_STEP_ON_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_VS_STEP_ON_D_2D_MGVS_STEP_ON_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 128);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    LoadMainBg1ToBg3();
    gMainDispcntFlags = 31;
    G3X_SetFog(0, 0, 2, 4096);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    s32 cameraDepth = FX_Div(0xc0000, FX_SinCosTable_[0x200]);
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
    mMarkerPool.InitSlots(&mMarkers, 72, 8);
    if (!mCharacters[0].TryInitCharacters(gPresentParticipantCount)) {
        return FALSE;
    }
    SetScreenGap(16);
    mPenMarkers.ResetMarkers();
    mPenMarkers.SetFollowPen(-1);
    ResetForStartCode(-1);
    return TRUE;
}

void MultiLivesScene::AddGravityToCharactersAndScroll() {
    s32 scaleSquared = MUL_FIXED12_ROUNDED(mLaunchGravityScale, mLaunchGravityScale);
    s32 gravity = MUL_FIXED12_ROUNDED(scaleSquared, -768);
    if (gravity < -10240) {
        gravity = -10240;
    }
    for (s32 i = 0; i < 4; i++) {
        MultiCharacter *character = &mCharacters[i];
        if (gParticipantFlags[character->GetPlayerIndex()] & 2) {
            BOOL isBeforeRestart = TRUE;
            BOOL isNotTimerRestartHandler = character->mHandlerFunc != &MultiCharacter::AdvanceTimerThenRestart;
            if (isNotTimerRestartHandler) {
                BOOL isNotFallOutRestartHandler = character->mHandlerFunc != &MultiCharacter::AdvanceFallOutThenRestart;
                if (isNotFallOutRestartHandler) {
                    isBeforeRestart = FALSE;
                }
            }
            if (!isBeforeRestart) {
                character->GetPosition()->y += gravity;
            }
        }
    }
    mScrollY += gravity;
    gBottomScreenY = 188 - (mBottomRaise >> 12);
}

s32 gMultiLivesSceneArchiveSlots[4] = {0x13, 0x1c, 0x2a, 0x2f};
KindTableRecord gMultiLivesSceneRecord = {{CreateMultiLivesScene, 0x167, 0x167}, 1, 0xc, gMultiLivesSceneArchiveSlots};

void MultiLivesScene::ResetScrollAndTimers() {
    mTimer = 2 * FRAMES_PER_SECOND;
    mUnk_1716 = 60;
    mLaunchScaleFrames = 0;
    mBottomRaiseTimer = 20 * FRAMES_PER_SECOND;
    mScrollY = 1048576;
    mUnk_16fc = 16384;
    mUnk_1700 = 0;
    mLaunchGravityScale = 4608;
    mBottomRaise = 1048576;
    mBottomRaiseTarget = 0;
    mHandlerFunc = &MultiLivesScene::AdvanceBottomRaiseThenStartLaunch;
}

void MultiLivesScene::AdvanceBottomRaiseThenStartLaunch() {
    if (ApproachTargetValue(&mTileCycleCounter, 16384, 1024)) {
        mTileCycleCounter = 0;
    }
    s32 raisePerCall = 10240;
    s32 raiseRemaining = mBottomRaise - mBottomRaiseTarget;
    if (raiseRemaining < 16384) {
        raisePerCall = 2560;
    } else if (raiseRemaining < 32768) {
        raisePerCall = 5120;
    } else if (raiseRemaining < 65536) {
        raisePerCall = 7680;
    }
    BOOL hasArrived = ApproachTargetValue(&mBottomRaise, mBottomRaiseTarget, raisePerCall);
    mScrollY -= raisePerCall >> 1;
    AddGravityToCharactersAndScroll();
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) && hasArrived) {
        PlaceCharactersAndStartLaunch();
        EnterUntilAtMostOneHasLives();
    }
}

void MultiLivesScene::EnterUntilAtMostOneHasLives() {
    mTimer = 4 * FRAMES_PER_SECOND;
    mPenMarkers.ShowMarkers(-1);
    mHandlerFunc = &MultiLivesScene::AdvanceUntilAtMostOneHasLives;
}

void MultiLivesScene::AdvanceUntilAtMostOneHasLives() {
    if (ApproachTargetValue(&mTileCycleCounter, 16384, 1024)) {
        mTileCycleCounter = 0;
    }
    ApproachTargetValue(&mBottomRaise, mBottomRaiseTarget, 128);
    AddGravityToCharactersAndScroll();
    AdvanceCharactersAndContacts();
    if (ApproachTargetValueHalfword(&mBottomRaiseTimer, 0, 1)) {
        StartSound2(NCS_SE_MGS_TGRNDUP);
        ApproachTargetValue(&mBottomRaiseTarget, 507904, 32768);
        mBottomRaiseTimer = 8 * FRAMES_PER_SECOND;
    }
    if (ApproachTargetValueHalfword(&mLaunchScaleFrames, 270, 1)) {
        mLaunchScaleFrames = 0;
        ApproachTargetValue(&mLaunchGravityScale, 14336, 320);
        RefreshLaunchAndGravity(mLaunchGravityScale);
    }
    s32 livingCount = 0;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (mLivesRemaining[i] != 0) {
                livingCount++;
            }
        }
    }
    if (livingCount >= 2) {
        return;
    }
    StartOffscreenAndEnterFinishTimer();
}

void MultiLivesScene::StartOffscreenAndEnterFinishTimer() {
    SetLowMusicTargetBigStepFlagOn();
    mTimer = 90;
    mPenMarkers.HideMarkers(-1);
    u8 livingFlags[4] = {0, 0, 0, 0};
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (mLivesRemaining[i] != 0) {
                livingFlags[i] = 1;
            }
        }
    }
    StartRiseOrLowerCharactersOffscreen(livingFlags);
    mHandlerFunc = &MultiLivesScene::AdvanceFinishTimerThenEnterResult;
}

void MultiLivesScene::AdvanceFinishTimerThenEnterResult() {
    AdvanceCharactersAndContacts();
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        mHandlerFunc = &MultiLivesScene::AdvanceUntilAllHiddenThenShowResult;
    }
}

void MultiLivesScene::AdvanceUntilAllHiddenThenShowResult() {
    if (DoAllCharactersHidden()) {
        if (mIconOffsetY == (GetScreenGap() << 12) + 786432) {
            if (mLivesRemaining[gOwnParticipantIndex] != 0) {
                StartLiveSceneState(9);
            } else {
                s32 haveSameLives = 1;
                for (s32 i = 1; i < 4; i++) {
                    if (gParticipantFlags[i] & 2) {
                        if (mLivesRemaining[0] != mLivesRemaining[i]) {
                            haveSameLives = 0;
                            break;
                        }
                    }
                }
                if (haveSameLives != 0) {
                    StartLiveSceneState(12);
                } else {
                    StartLiveSceneState(10);
                }
            }
            mHandlerFunc = &MultiLivesScene::NopHandler;
        }
    }
    AdvanceCharactersAndContacts();
}

void MultiLivesScene::NopHandler() {}

s32 MultiLivesScene::AdvanceOnExecute() {
    AdvanceLifeLostTimersAndIcons();
    mMarkerPool.UpdateLiveItems();
    mPenMarkers.AdvanceFollowPensWrapper();
    (this->*mHandlerFunc)();
    return 1;
}

void SetGlobalLight(void) {
    Vector lightVector(0, 0, -4088);
    lightVector.RotateYZ(0);
    lightVector.RotateXZ(12288);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
}

void MultiLivesScene::AdvanceLifeLostTimersAndIcons() {
    s32 isLastLifeTimerDone = 0;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            for (s32 j = 0; j < 3; j++) {
                if (mLivesRemaining[i] <= j) {
                    if (ApproachTargetValueHalfword(&mLifeLostTimers[i][j], 0, 1)) {
                        if (j == 0) {
                            isLastLifeTimerDone = 1;
                        }
                    }
                }
            }
        }
    }
    if (isLastLifeTimerDone == 0) {
        return;
    }
    if (!ApproachTargetValue(&mIconOffsetY, (GetScreenGap() << 12) + 786432, mIconOffsetYPerCall)) {
        mIconOffsetYPerCall += 512;
    }
}

void MultiLivesScene::DrawLifeIcons() {
    s32 livesRemaining;
    s32 iconHorizontal;
    s32 j;
    s32 iconVertical;
    s32 entryVertical;
    s32 sideIndex;
    s32 leftHorizontal = 32;
    s32 rightHorizontal = 192;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            livesRemaining = mLivesRemaining[i];
            if (livesRemaining < 3 && (mLifeLostTimers[i][livesRemaining] & 8)) {
                continue;
            }
            sideIndex = i & 1;
            if (sideIndex != 0) {
                iconHorizontal = rightHorizontal;
            } else {
                iconHorizontal = leftHorizontal;
            }
            if (i & 2) {
                entryVertical = -144 - GetScreenGap();
            } else {
                entryVertical = -184 - GetScreenGap();
            }
            entryVertical += mIconOffsetY >> 12;
            DrawEntryByIndex(i, iconHorizontal, entryVertical, -1, -1);
            iconHorizontal -= 8;
            entryVertical += 16;
            iconVertical = entryVertical;
            for (j = 0; j < 3; j++) {
                if (j >= livesRemaining) {
                    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[1], iconHorizontal, iconVertical, NULL);
                } else {
                    DrawEntriesOnBoth(gIconEntryLists[sideIndex], iconHorizontal, iconVertical, -1, -1);
                }
                iconHorizontal += 18;
            }
        }
    }
}

s32 MultiLivesScene::DrawObject() {
    DrawLifeIcons();
    mMarkerPool.DrawLiveItems();
    mPenMarkers.DrawMarkers();
    SetGlobalLight();
    DrawCharacters();
    return 1;
}

s32 MultiLivesScene::Release() {
    return 1;
}

void RiseSwayMarker::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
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
    mTimer = 150;
}

void RiseSwayMarker::UpdateLiveItem() {
    mSwayAngle += 512;
    mSwayAmplitude = MUL_FIXED12_ROUNDED(mSwayAmplitude, mSwayAmplitudeFactor);
    mVelocity.mY -= 48;
    ApproachTargetValue(&mSwayAmplitudeFactor, 2048, 16);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
        return;
    }
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
}

void RiseSwayMarker::DrawLiveItem() {
    s32 noValue = -1;
    s32 swayOffset = (s32) (((s64) mSwayAmplitude * FX_SinCosTable_[(u16) mSwayAngle >> 4 << 1] + 0x800) >> 12);
    DrawEntriesOnLower(gRiseSwayMarkerEntries[3], (mPos.mX + swayOffset) >> 12, mPos.mY >> 12, noValue, noValue);
}

BOOL MultiLivesScene::TryContinueVBlankWrite() {
    if (!MultiCameraScene::TryContinueVBlankWrite()) {
        return FALSE;
    }
    if (gCurrentCameraIndex == 0) {
        s32 scrollPixels = mScrollY >> 12;
        SetMainBg2Scroll(0, scrollPixels);
        s32 halfScrollPixels = scrollPixels >> 1;
        reg_G2_BG2OFS = (scrollPixels << 16) & 0x1ff0000;
        SetMainBg3Scroll(0, halfScrollPixels);
        reg_G2_BG3OFS = (halfScrollPixels << 16) & 0x1ff0000;
        gMainDispcntFlags &= ~2;
    } else {
        s32 bottomRaisePixels = mBottomRaise >> 12;
        s32 bg2Scroll = (mScrollY >> 12) + 192 + GetScreenGap();
        s32 bg3Scroll = (mScrollY >> 13) + 192 + GetScreenGap();
        SetMainBg2Scroll(0, bg2Scroll);
        reg_G2_BG2OFS = (bg2Scroll << 16) & 0x1ff0000;
        SetMainBg3Scroll(0, bg3Scroll);
        reg_G2_BG3OFS = (bg3Scroll << 16) & 0x1ff0000;
        u16 *bg1ScreenLeft = BG1_SCR_U16();
        u16 *leftTile = bg1ScreenLeft + 0x722;
        u16 *bg1ScreenRight = BG1_SCR_U16();
        u32 tileOffset = (u32) (mTileCycleCounter << 4) >> 16;
        u16 *rightTile = bg1ScreenRight + 0x73d;
        u16 entry = 0x31d0 + tileOffset;
        *leftTile = entry;
        s32 bg1Scroll = bottomRaisePixels + 240;
        *rightTile = entry;
        entry = 0x31f0 + tileOffset;
        leftTile += 0x20;
        rightTile += 0x20;
        *leftTile = entry;
        *rightTile = entry;
        gMainDispcntFlags |= 2;
        SetMainBg1Scroll(0, bg1Scroll);
        reg_G2_BG1OFS = (bg1Scroll << 16) & 0x1ff0000;
    }
    return TRUE;
}

void RemoveLifeAndStartMarkerAtPos(PlaneVector &pos, s16 playerIndex) {
    MultiLivesScene *scene = (MultiLivesScene *) gLiveScene;
    LivePool *markerSlots = &scene->mMarkerPool;
    if (scene->mLivesRemaining[playerIndex] != 0) {
        scene->mLivesRemaining[playerIndex]--;
    }
    PlaneVector startPos = pos;
    markerSlots->StartFirstFreeSlotAtPos(&startPos, playerIndex);
}

RiseSwayMarker::~RiseSwayMarker() {}

