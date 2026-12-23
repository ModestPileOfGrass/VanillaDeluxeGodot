#include "ov129/multi_missile_scene.h"
#include "main/slot_players.h"
#include "main/course_table.h"
#include "particle_system.h"
#include "ov129/multi_missile_scene_entries.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/live_scene.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/player_counter_tally.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov129/decor_kind_sequence_tables.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/sine_table.h"
#include "ov129/supply_sequence_images.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "ov129/life_icon_entries.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov127/climb_decor_marker_entries.h"
#include "ov129/run_marker_sequence_images.h"
#include "ov129/aim_marker_sequence_entries.h"
#include "autoload_2/vector.h"
#include "registers.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/emitter_managers.h"
#include "geometry_buffer_op_write.h"
#include "main/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "matrix_4x3_basic_2.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "linked_list_ops.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "uncompress_to_halfwords.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"
#include "angle.h"
#include "timing.h"

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline void WriteGeBufferOp1bTriple(s32 x, s32 y, s32 z) {
    s32 geVector[3];
    geVector[0] = x;
    geVector[1] = y;
    geVector[2] = z;
    NNS_G3dGeBufferOP_N(0x1b, geVector, 3);
}

ScoreToken::ScoreToken() {}

Process *CreateMultiMissileScene() {
    return new MultiMissileScene();
}

void MultiMissileScene::LoadBgAndObjGraphics() {
    void *objectChars = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_YUKIDAMA_NCG_BIN);
    void *objectPalette = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_YUKIDAMA_NCL_BIN);
    void *backgroundChars = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_BG_YUKIDAMA_NCG_BIN);
    void *backgroundScreen = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_BG_YUKIWARS_NSC_BIN);
    void *foregroundScreen = LoadFileToHeapAndStoreCache(FILE_VS_SNOWBALL_D_2D_MGVS_BG_YUKIWARS_KIWA_NSC_BIN);
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_SNOWBALL_D_2D_MG_BG_YUKIDAMA_NCL_BIN);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x8008;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x8408;
    reg_G2_BG2CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x4000);
    UncompressToHalfwords(backgroundChars, BG2_CHAR_U8() + 0x4000);
    UncompressToHalfwords(foregroundScreen, G2_GetBG2ScrPtr());
    UncompressToHalfwords(backgroundScreen, G2_GetBG3ScrPtr());
    GX_LoadBGPltt(backgroundPalette, 256, 256);
    UncompressToHalfwords(objectChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objectPalette, 0, 256);
    FreeBlockIfNotNull(backgroundChars);
    FreeBlockIfNotNull(backgroundScreen);
    FreeBlockIfNotNull(foregroundScreen);
    FreeBlockIfNotNull(backgroundPalette);
    FreeBlockIfNotNull(objectChars);
    FreeBlockIfNotNull(objectPalette);
}

s32 GetTeamOfPlayer(s32 playerIndex) {
    return gTeamRow[playerIndex] & 1;
}

BOOL IsPlayerOnOpposingTeam(s32 playerIndex) {
    s32 localTeamBit = gTeamRow[gOwnParticipantIndex] & 1;
    if (localTeamBit != 0) {
        return (gTeamRow[playerIndex] & 1) == 0;
    }
    return (gTeamRow[playerIndex] & 1) != 0;
}

s32 MultiMissileScene::TryInitOnCreate() {
    u8 playerCount = gPresentParticipantCount;
    s32 firstTeamMask = 0;
    s32 secondTeamMask = 0;
    if (playerCount == 2) {
        mTeamTableIndex = 0;
        gTeamRow = gTeamRowTwoPlayers;
    } else {
        mTeamTableIndex = AdvanceRandomAndSetCallerShifted() * 3 >> 12;
        if (playerCount == 3) {
            gTeamRow = gTeamRowsThreePlayers[mTeamTableIndex];
        } else {
            gTeamRow = gTeamRowsFourPlayers[mTeamTableIndex];
        }
    }
    for (s32 i = 0; i < playerCount; i++) {
        if (GetTeamOfPlayer(i) == 0) {
            firstTeamMask |= 1 << i;
        } else {
            secondTeamMask |= 1 << i;
        }
    }
    LoadBgAndObjGraphics();
    gMainDispcntFlags = 29;
    G3X_SetFog(0, 0, 2, 0x1000);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    s32 cameraDepth = FX_Div(0xc0000, FX_SinCosTable_[0x100]);
    s32 firstCameraUpZero = 0;
    s32 secondCameraUpZero = 0;
    s32 firstCameraZero = 0;
    s32 fixedOne = 0x1000;
    s32 cameraUpY = -fixedOne;
    s32 fovAngle = 0x400;
    s32 secondCameraZero = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            Camera *firstCameraPtr;
            Camera *secondCameraPtr;
            if ((u8) i == 255) {
                firstCameraPtr = gFirstCamera;
            } else {
                MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
                firstCameraPtr = &scene->mCameras[(u8) i * 2];
            }
            if ((u8) i == 255) {
                secondCameraPtr = gSecondCamera;
            } else {
                MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
                secondCameraPtr = &scene->mCameras[(u8) i * 2 + 1];
            }
            if (GetTeamOfPlayer(i) == 0) {
                s32 firstCameraOffset = (gScreenOffset >> 1) + 97 << 12;
                firstCameraPtr->mCamTarget.x = firstCameraZero;
                firstCameraPtr->mCamTarget.y = -firstCameraOffset;
                firstCameraPtr->mCamTarget.z = firstCameraZero;
                firstCameraPtr->mCamPos.x = firstCameraZero;
                firstCameraPtr->mCamPos.y = firstCameraZero;
                firstCameraPtr->mCamPos.z = cameraDepth;
                firstCameraPtr->mFovAngle = fovAngle;
                firstCameraPtr->RefreshMatrices();
                s32 secondCameraOffset = (gScreenOffset >> 1) + 97 << 12;
                secondCameraPtr->mCamTarget.x = secondCameraZero;
                secondCameraPtr->mCamTarget.y = secondCameraOffset;
                secondCameraPtr->mCamTarget.z = secondCameraZero;
                secondCameraPtr->mCamPos.x = secondCameraZero;
                secondCameraPtr->mCamPos.y = secondCameraZero;
                secondCameraPtr->mCamPos.z = cameraDepth;
                secondCameraPtr->mFovAngle = fovAngle;
                secondCameraPtr->RefreshMatrices();
            } else {
                s32 firstCameraOffsetMirrored = (gScreenOffset >> 1) + 97 << 12;
                firstCameraPtr->mCamTarget.x = firstCameraUpZero;
                firstCameraPtr->mCamTarget.y = firstCameraOffsetMirrored;
                firstCameraPtr->mCamTarget.z = firstCameraUpZero;
                firstCameraPtr->mCamPos.x = firstCameraUpZero;
                firstCameraPtr->mCamPos.y = firstCameraUpZero;
                firstCameraPtr->mCamPos.z = cameraDepth;
                firstCameraPtr->mFovAngle = fovAngle;
                firstCameraPtr->mCamUp.x = firstCameraUpZero;
                firstCameraPtr->mCamUp.y = cameraUpY;
                firstCameraPtr->mCamUp.z = firstCameraUpZero;
                firstCameraPtr->RefreshMatrices();
                s32 secondCameraOffsetMirrored = (gScreenOffset >> 1) + 97 << 12;
                secondCameraPtr->mCamTarget.x = secondCameraUpZero;
                secondCameraPtr->mCamTarget.y = -secondCameraOffsetMirrored;
                secondCameraPtr->mCamTarget.z = secondCameraUpZero;
                secondCameraPtr->mCamPos.x = secondCameraUpZero;
                secondCameraPtr->mCamPos.y = secondCameraUpZero;
                secondCameraPtr->mCamPos.z = cameraDepth;
                secondCameraPtr->mFovAngle = fovAngle;
                secondCameraPtr->mCamUp.x = secondCameraUpZero;
                secondCameraPtr->mCamUp.y = cameraUpY;
                secondCameraPtr->mCamUp.z = secondCameraUpZero;
                secondCameraPtr->RefreshMatrices();
            }
        }
    }
    SetScreenGap(40);
    mSupplies->SetPool(6);
    InitMissiles(mMissiles, 32);
    InitPlayers(mPlayers, gPresentParticipantCount);
    PlaneVector firstCameraOffset(0xa2, -0xb6 - GetScreenGap());
    PlaneVector secondCameraOffset(0x18, 0xb4);
    u8 localPlayerIndex = gOwnParticipantIndex;
    u8 playerCountByte = gPresentParticipantCount;
    if (GetTeamOfPlayer(localPlayerIndex) != 0) {
        if (playerCountByte < 3) {
            firstCameraOffset.mX += 42;
        }
        mTeamScores[0].InitPosAndPlayerMask(&firstCameraOffset, firstTeamMask);
        mTeamScores[1].InitPosAndPlayerMask(&secondCameraOffset, secondTeamMask);
    } else {
        if (playerCountByte < 4) {
            firstCameraOffset.mX += 42;
        }
        mTeamScores[0].InitPosAndPlayerMask(&secondCameraOffset, firstTeamMask);
        mTeamScores[1].InitPosAndPlayerMask(&firstCameraOffset, secondTeamMask);
    }
    mScoreTokenPool.InitSlots(mScoreTokens, 0x34, 8);
    ResetForStartCode(-1);
    return 1;
}

void MultiMissileScene::EnterRouletteOrCountdownState() {
    if (gPresentParticipantCount == 2) {
        mRoulette.mHandlerFunc = 0;
        EnterCountdownState();
        return;
    }
    mSecondsRemaining = 60;
    mSecondFramesRemaining = 0;
    mCountdownRemaining = 4;
    mRoulette.StartWithTeamTableIndex(mTeamTableIndex);
    mHandlerFunc = gAdvanceRouletteFunc;
}

void MultiMissileScene::AdvanceRouletteThenEnterCountdown() {
    if (mRoulette.AdvanceHandlerFuncUntilFinished() != 0) {
        EnterCountdownState();
    }
}

void MultiMissileScene::EnterCountdownState() {
    mSecondsRemaining = 60;
    mSecondFramesRemaining = 0;
    mCountdownRemaining = 4;
    mIsBannerClearPending = 1;
    mHandlerFunc = gAdvanceCountdownThenEnterMainFunc;
}

void MultiMissileScene::AdvanceCountdownThenEnterMain() {
    if (ApproachTargetValueHalfword(&mSecondFramesRemaining, 0, 1) == 0) {
        return;
    }
    mSecondFramesRemaining = 60;
    if (ApproachTargetValueHalfword(&mCountdownRemaining, 0, 1) != 0) {
        OpenButton(13, 128, 96, 0, -1, 16);
        EnterReadyStateForPlayers();
        EnterReadyStateForSupplies();
        StartSound(NCS_SE_SYS_START_COUNT_0);
        EnterMainState();
    } else {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    }
}

void MultiMissileScene::EnterMainState() {
    mHandlerFunc = gAdvanceSecondsThenEnterEndFunc;
}

void MultiMissileScene::AdvanceSecondsThenEnterEnd() {
    if (ApproachTargetValueHalfword(&mSecondFramesRemaining, 0, 1) == 0) {
        return;
    }
    mSecondFramesRemaining = 60;
    if (mIsBannerClearPending != 0) {
        RemoveButtonsOfKind(47);
        mIsBannerClearPending = 0;
    }
    if (ApproachTargetValueHalfword(&mSecondsRemaining, 0, 1) != 0) {
        StartSound2(NCS_SE_VS_TIMEUP_A);
        EnterEndState();
        return;
    }
    if (mSecondsRemaining <= 3) {
        StartSound2(NCS_SE_VS_COUNT_A0);
        return;
    }
    if (mSecondsRemaining <= 6) {
        StartSound2(NCS_SE_VS_COUNT_A1);
        return;
    }
    if (mSecondsRemaining <= 10) {
        StartSound2(NCS_SE_VS_COUNT_A2);
    }
}

void MultiMissileScene::EnterEndState() {
    EnterStandStateForPlayers();
    EnterNopStateForSupplies();
    mSecondFramesRemaining = 120;
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = gAdvanceEndTimerThenEnterResultFunc;
}

void MultiMissileScene::AdvanceEndTimerThenEnterResult() {
    if (ApproachTargetValueHalfword(&mSecondFramesRemaining, 0, 1) == 0) {
        return;
    }
    s32 teamScores[2] = {0, 0};
    s32 localTeamIndex;
    s32 opposingTeamIndex;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        localTeamIndex = 1;
        opposingTeamIndex = 0;
    } else {
        localTeamIndex = 0;
        opposingTeamIndex = 1;
    }
    teamScores[0] = mTeamScores[0].mScore;
    teamScores[1] = mTeamScores[1].mScore;
    s32 winningTeam;
    s32 opposingScore = teamScores[opposingTeamIndex];
    s32 localScore = teamScores[localTeamIndex];
    if (localScore == opposingScore) {
        StartLiveSceneState(12);
    } else if (localScore > opposingScore) {
        StartLiveSceneState(9);
        winningTeam = localTeamIndex;
    } else {
        StartLiveSceneState(11);
        winningTeam = opposingTeamIndex;
    }
    if (teamScores[localTeamIndex] != teamScores[opposingTeamIndex]) {
        LoserPoseOrders loserPoseOrders = gLoserPoseOrders;
        s32 orderIndex = AdvanceRandomAndSetCallerShifted() * 2 >> 12;
        s32 startPoseIndex = AdvanceRandomAndSetCallerShifted() * 3 >> 12;
        s32 i = 0;
        Thrower *throwerPtr = mPlayers;
        PoseOrder *poseOrderPtr = &loserPoseOrders.mPoseOrders[orderIndex];
        for (; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                if (winningTeam == GetTeamOfPlayer(i)) {
                    throwerPtr->EnterWinnerState();
                } else {
                    throwerPtr->EnterLoserState(poseOrderPtr->mPoseIndices[startPoseIndex]);
                    startPoseIndex++;
                    if (startPoseIndex > 2) {
                        startPoseIndex = 0;
                    }
                }
            }
            throwerPtr++;
        }
    }
    EnterResultState();
}

void MultiMissileScene::EnterResultState() {
    mHandlerFunc = gNopHandlerAfterResultFunc;
}

void MultiMissileScene::NopHandler() {}

s32 MultiMissileScene::AdvanceOnExecute() {
    mScoreTokenPool.UpdateLiveItems();
    (this->*mHandlerFunc)();
    UpdateSupplies();
    UpdateMissiles();
    UpdatePlayers();
    return 1;
}

s32 MultiMissileScene::DrawObject() {
    if (mRoulette.TryDrawTeamLineup() == 0) {
        mTeamScores[0].DrawIconsAndScore();
        mTeamScores[1].DrawIconsAndScore();
        Thrower *localThrowerPtr = &mPlayers[gOwnParticipantIndex];
        if (localThrowerPtr->mAmmoCount != 0 || localThrowerPtr->IsAmmoCountShown() != 0) {
            DrawNumberByDivision(0xe4, 8, mPlayers[gOwnParticipantIndex].mAmmoCount, 0, 0,
                                 NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, 0);
            DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[1], 0xd5, 8, NULL);
            HalfScaleMatrix halfScaleMatrix = gHalfScaleMatrix;
            DrawMatrixEntryOnLowerAsIs(gEntryListPair.mFirstEntries, 0xc5, 8, halfScaleMatrix.mElements);
        }
    }
    DrawNumberByDivision(20, 18, mSecondsRemaining, 1, 0, 0, 0);
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 20, 6, NULL);
    if (mCountdownRemaining > 0 && mCountdownRemaining < 4) {
        DrawFourDigitNumberWithMatrix(0x80, 0x60, mCountdownRemaining, -1, -1, 0x800, 0, 0);
    }
    Vector lightVector(0, 0, -4088);
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        lightVector.RotateYZ(0x2000);
        lightVector.RotateXZ(0x1000);
    } else {
        lightVector.RotateYZ(-0x2000);
        lightVector.RotateXZ(-0x1000);
    }
    NNS_G3dGlbLightVector(0, lightVector.x, lightVector.y, lightVector.z);
    NNS_G3dGlbLightColor(0, 0x7fff);
    mScoreTokenPool.DrawLiveItems();
    DrawSupplies();
    DrawMissiles();
    DrawPlayers();
    return 1;
}

s32 MultiMissileScene::Release() {
    return 1;
}

BOOL MultiMissileScene::TryContinueVBlankWrite() {
    if (MultiCameraScene::TryContinueVBlankWrite() == 0) {
        return FALSE;
    }
    if (gCurrentCameraIndex == 0) {
        SetMainBg2Scroll(0, 0);
        reg_G2_BG2OFS = 0;
        SetMainBg3Scroll(0, 0);
        reg_G2_BG3OFS = 0;
    } else {
        SetMainBg2Scroll(0, 192);
        reg_G2_BG2OFS = 0xc00000;
        SetMainBg3Scroll(0, 192);
        reg_G2_BG3OFS = 0xc00000;
    }
    return TRUE;
}

void MultiMissileScene::ResetForStartCode(s32 startCode) {
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 0x2e, 16, 16);
    ResetSupplies();
    ClearMissiles();
    ResetPlayers();
    gFirstKindX = 128;
    gFirstKindY = 96;
    gSecondKindX = 128;
    gSecondKindY = 96;
    gTimerKindX = 128;
    gTimerKindY = 96;
    mScoreTokenPool.ClearSlots();
    EnterRouletteOrCountdownState();
}

BOOL MultiMissileScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MirrorPointForOpponent(s32 playerIndex, ScreenPoint *screenPointPtr) {
    if (IsPlayerOnOpposingTeam(playerIndex) == 0) {
        return;
    }
    screenPointPtr->mPosX = 255 - screenPointPtr->mPosX;
    s32 screenHeight = GetScreenGap();
    screenPointPtr->mPosY = -1 - screenPointPtr->mPosY - screenHeight;
}

void MirrorPointForSecondTeam(s32 playerIndex, ScreenPoint *screenPointPtr) {
    if (GetTeamOfPlayer(playerIndex) == 0) {
        return;
    }
    screenPointPtr->mPosX = 255 - screenPointPtr->mPosX;
    s32 screenHeight = GetScreenGap();
    screenPointPtr->mPosY = -1 - screenPointPtr->mPosY - screenHeight;
}

void MirrorPointForSecondTeam2(s32 playerIndex, ScreenPoint *screenPointPtr) {
    if (GetTeamOfPlayer(playerIndex) == 0) {
        return;
    }
    screenPointPtr->mPosX = 255 - screenPointPtr->mPosX;
    s32 screenHeight = GetScreenGap();
    screenPointPtr->mPosY = -1 - screenPointPtr->mPosY - screenHeight;
}

void ScreenPoint::ConvertToWorldPos(Vector *worldPosPtr) {
    s32 screenOffset = gScreenOffset;
    TouchPoint touchPoint(mPosX, mPosY);
    worldPosPtr->x = (touchPoint.mPosX - 128) << 12;
    worldPosPtr->y = -(s16) (touchPoint.mPosY + ((screenOffset << 15) >> 16)) << 12;
    worldPosPtr->z = 0;
}

void ConvertToScreenPoint(Vector *worldPosPtr, ScreenPoint *screenPointPtr) {
    Vector worldPosCopy = *worldPosPtr;
    s32 fixedRow = worldPosCopy.y;
    s32 fixedColumn = worldPosCopy.x;
    s32 screenOffset = gScreenOffset;
    s32 screenRow;
    screenRow = (-fixedRow >> 12) - (screenOffset >> 1);
    screenPointPtr->mPosX = fixedColumn + 0x80000 >> 12;
    screenPointPtr->mPosY = screenRow;
}

void ConvertTeamPointToWorld(s32 playerIndex, ScreenPoint *screenPointPtr, Vector *worldPosPtr) {
    ScreenPoint mirroredPoint;
    mirroredPoint.mPosX = screenPointPtr->mPosX;
    mirroredPoint.mPosY = screenPointPtr->mPosY;
    MirrorPointForSecondTeam(playerIndex, &mirroredPoint);
    mirroredPoint.ConvertToWorldPos(worldPosPtr);
}

void ConvertWorldToTeamPoint(s32 playerIndex, Vector *worldPosPtr, ScreenPoint *screenPointPtr) {
    ConvertToScreenPoint(worldPosPtr, screenPointPtr);
    MirrorPointForSecondTeam2(playerIndex, screenPointPtr);
}

void ScreenPoint::StartScoreToken(s16 playerIndex, s16 amount) {
    s32 fixedRow = mPosY << 12;
    s32 fixedColumn = mPosX << 12;
    PlaneVector fixedPoint(fixedColumn, fixedRow);
    PlaneVector tokenPos(fixedColumn, fixedRow);
    MultiMissileScene *scene = (MultiMissileScene *) gLiveScene;
    scene->mScoreTokenPool.MissileStartFirstFreeSlotAtPosWithAmount(&tokenPos, playerIndex, amount);
}

void AddTeamScore(s32 playerIndex, s32 amount) {
    PTR_AT(TeamScore, gLiveScene, 0x27e0)[GetTeamOfPlayer(playerIndex)].mScore += amount;
}

void StartBurstAtPos(Vector &pos) {
    u32 firstBurstId;
    {
        Vector firstBurstPos(pos.x, pos.y, pos.z);
        firstBurstId = KeepOrAddEmitterEntry(0, 4, firstBurstPos, NULL, NULL, NULL, NULL);
    }
    u32 secondBurstId;
    {
        Vector secondBurstPos(pos.x, pos.y, pos.z);
        secondBurstId = KeepOrAddEmitterEntry(0, 5, secondBurstPos, NULL, NULL, NULL, NULL);
    }
    ParticleEmitter *firstBurstPtr = GetEmitterByHandleUnchecked(firstBurstId);
    ParticleEmitter *secondBurstPtr = GetEmitterByHandleUnchecked(secondBurstId);
    if (firstBurstPtr != NULL) {
        firstBurstPtr->mStartSize = 0x1000;
        firstBurstPtr->mRadialSpeed = 0xc00;
    }
    if (secondBurstPtr != NULL) {
        secondBurstPtr->mStartSize = 0x1000;
        secondBurstPtr->mRadialSpeed = 0xc00;
    }
}

void ApplyNodeScale(NNSG3dRS *renderState) {
    s32 nodeIndex = (renderState->mFlag & 0x10) ? renderState->mCurrentNodeDesc : -1;
    if (nodeIndex != 15) {
        return;
    }
    s32 positionScale = renderState->mPosScale;
    s32 inversePositionScale = renderState->mInvPosScale;
    s32 scaleVector[3];
    scaleVector[0] = positionScale;
    scaleVector[1] = positionScale;
    scaleVector[2] = positionScale;
    NNS_G3dGeBufferOP_N(27, scaleVector, 3);
    s32 geWord = 30;
    NNS_G3dGeBufferOP_N(19, &geWord, 1);
    s32 inverseScaleVector[3];
    inverseScaleVector[0] = inversePositionScale;
    inverseScaleVector[1] = inversePositionScale;
    inverseScaleVector[2] = inversePositionScale;
    NNS_G3dGeBufferOP_N(27, inverseScaleVector, 3);
}

void SetMaterialPaletteWrapper(NNSG3dRS *renderState) {
    ((Thrower *) renderState->mRenderObj->mPtrUser)->SetMaterialPalette(renderState);
}

void Thrower::SetMaterialPalette(NNSG3dRS *renderState) {
    renderState->mMatAnmResult->mPrmTexPltt = gModelTexPltt + gPlayerTexPlttOffsets[mPlayerIndex];
}

void SetRenderCallbacks(NNSG3dRS *renderState) {
    renderState->mCbVecFunc[4] = SetMaterialPaletteWrapper;
    renderState->mCbVecTiming[4] = 2;
    renderState->mCbVecFunc[6] = ApplyNodeScale;
    renderState->mCbVecTiming[6] = 3;
}

Thrower::Thrower() : mPlayerIndex(-1) {}

Thrower::~Thrower() {
    if (mPlayerIndex != -1) {
        ReleaseFileReference(&gBodyModelFile);
        ReleaseFileReference(&gStandAnmFile);
        ReleaseFileReference(&gRunAnmFile);
        ReleaseFileReference(&gThrowAnmFile);
        ReleaseFileReference(&gStruckAnmFile);
        ReleaseFileReference(&gWinnerAnmFile);
        ReleaseFileReference(&gLoserFirstAnmFile);
        ReleaseFileReference(&gLoserSecondAnmFile);
        ReleaseFileReference(&gLoserThirdAnmFile);
        ReleaseFileReference(&gHeadModelFile);
        ReleaseFileReference(&gHeadAnmFile);
    }
}

void Thrower::InitModelsAndSequences(s32 playerIndex) {
    NNSG3dResFileHeader *bodyModelFile = AcquireFileHeaderWithResSetup(&gBodyModelFile);
    mBodyModel.TryInitModelAndAnmEntries(bodyModelFile, AcquireFileHeader(&gStandAnmFile), 0, 0, 0);
    AcquireFileHeader(&gRunAnmFile);
    AcquireFileHeader(&gThrowAnmFile);
    AcquireFileHeader(&gStruckAnmFile);
    AcquireFileHeader(&gWinnerAnmFile);
    AcquireFileHeader(&gLoserFirstAnmFile);
    AcquireFileHeader(&gLoserSecondAnmFile);
    AcquireFileHeader(&gLoserThirdAnmFile);
    NNSG3dResFileHeader *headModelFile = AcquireFileHeaderWithResSetup(&gHeadModelFile);
    mHeadModel.TryInitModelAndAnmEntries(headModelFile, AcquireFileHeader(&gHeadAnmFile), 0, 0, 0);
    gModelTexPltt = mBodyModel.GetMatData(0)->mTexPlttBase;
    mBodyModel.mRenderObject.mPtrUser = this;
    mBodyModel.SetInitFunc(SetRenderCallbacks);
    mHeadModel.mRenderObject.mPtrUser = this;
    mHeadModel.SetRenderObjectCallback(SetMaterialPaletteWrapper, NULL, 4, 2);
    mBodyModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
    mPlayerIndex = playerIndex;
    mRunMarkerSequence.SetupFromTable(&gRunMarkerSequenceTable, 2, 0, 1, 1);
    mRunMarkerSequence.mIsShown = 0;
    mRunMarkerSequence.mScreenGap = GetScreenGap();
    mRunMarkerSequence.mPriorityOverride = 2;
    mAimMarkerSequence.SetupFromTable(&gAimMarkerSequenceTable, 2, 0, 1, 1);
    mAimMarkerSequence.mIsShown = 0;
    mAimMarkerSequence.mScreenGap = GetScreenGap();
    mAimMarkerSequence.mPriorityOverride = 0;
    mEmptyWarningRemaining = 0;
    AddToTargetList();
    ResetPosAndAmmo();
    RefreshModelMatrix();
}

void Thrower::ResetPosAndAmmo() {
    mBlinkRemaining = 0;
    if (gPresentParticipantCount == 3 && GetTeamOfPlayer(mPlayerIndex) != 0) {
        mAmmoCount = 20;
    } else {
        mAmmoCount = 10;
    }
    Vec3 *startPosPtr = &gTeamStartPositions[gTeamRow[mPlayerIndex]];
    mPos.x = startPosPtr->x;
    mPos.y = startPosPtr->y;
    mPos.z = startPosPtr->z;
    mTargetPos.x = mPos.x;
    mTargetPos.y = mPos.y;
    mTargetPos.z = mPos.z;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        mRotation.mAngleX = 0x6000;
    } else {
        mRotation.mAngleX = ANGLE_EIGHTH_TURN;
    }
    if (GetTeamOfPlayer(mPlayerIndex) != 0) {
        mRotation.mAngleY = 0;
        if (gPresentParticipantCount != 2) {
            mPos.y += 0x60000;
        }
    } else {
        mRotation.mAngleY = -ANGLE_HALF_TURN;
        if (gPresentParticipantCount != 2) {
            mPos.y -= 0x60000;
        }
    }
    EnterStandState();
}

void Thrower::AdvanceHandlerFuncAndTimers() {
    (this->*mHandlerFunc)();
    ApproachTargetValue(&mBlinkRemaining, 0, 1);
    ApproachTargetValue(&mEmptyWarningRemaining, 0, 1);
    mBodyModel.AdvanceAnimationBlend();
}

void Thrower::EnterStandState() {
    mRunMarkerSequence.mIsShown = 0;
    mAimMarkerSequence.mIsShown = 0;
    mBodyModel.StartAnimationBlend(gStandAnmFile.mData, 0, 4, 0, 0x800, 0);
    mHandlerFunc = gNopHandlerInStandFunc;
}

void Thrower::NopHandler() {}

void Thrower::EnterRunToTargetState() {
    mBodyModel.StartAnimationBlend(gRunAnmFile.mData, 0, 4, 0, 0x800, 0);
    mHandlerFunc = gAdvanceRunToTargetFunc;
}

void Thrower::AdvanceRunToTargetThenEnterStand() {
    if (ApproachTargetVectorByDistance(&mPos, &mTargetPos, 0x2000) != 0) {
        EnterStandState();
    }
}

void Thrower::EnterReadyState() {
    if (mAmmoCount == 0 && mPlayerIndex == gOwnParticipantIndex) {
        ShowHintOnLocalSideSupplies();
    }
    mBodyModel.StartAnimationBlend(gStandAnmFile.mData, 0, 4, 0, 0x800, 0);
    mHandlerFunc = gAdvanceTouchFunc;
}

void Thrower::AdvanceTouchThenEnterRunOrThrow() {
    if (gTouchRecords[mPlayerIndex].mDown == 0) {
        return;
    }
    if (mIsMarkerShown != 0) {
        mIsMarkerShown = 0;
    }
    s32 playerIndex = mPlayerIndex;
    if (gTouchRecords[playerIndex].mY >= 0x60) {
        EnterRunTowardTouchState();
        AdvanceRunTowardTouchThenEnterReady();
        return;
    }
    BOOL isPressed = gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0;
    if (isPressed == 0) {
        return;
    }
    if (mAmmoCount > 0) {
        EnterThrowState();
        AdvanceThrowThenEnterReadyOrRun();
        return;
    }
    if (mEmptyWarningRemaining == 0) {
        mEmptyWarningRemaining = 48;
    }
    if (mPlayerIndex == gOwnParticipantIndex) {
        StartSound2(NCS_SE_VS_SWAR_NOBALL);
    }
}

void Thrower::EnterRunTowardTouchState() {
    mBodyModel.StartAnimationBlend(gRunAnmFile.mData, 0, 4, 0, 0x1000, 0);
    mPlayingSoundId = 0;
    mHandlerFunc = gAdvanceRunTowardTouchFunc;
}

void Thrower::AdvanceRunTowardTouchThenEnterReady() {
    s32 playerIndex = mPlayerIndex;
    if (gTouchRecords[playerIndex].mDown != 0) {
        s16 y;
        s16 x;
        y = gTouchRecords[playerIndex].mY;
        x = gTouchRecords[playerIndex].mX;
        mRunTouchPoint.mPosX = x;
        mRunTouchPoint.mPosY = y;
        y = mRunTouchPoint.mPosY;
        if (y < 96) {
            y = 96;
        }
        mRunTouchPoint.mPosY = y;
        ConvertTeamPointToWorld(mPlayerIndex, &mRunTouchPoint, &mTargetPos);
        MirrorPointForOpponent(mPlayerIndex, &mRunTouchPoint);
        mRunMarkerSequence.AdvanceImage();
        mRunMarkerSequence.mIsShown = 1;
        if (mPos.IsNotEqualTo(&mTargetPos) != 0) {
            Vector targetOffset = ComputeVectorDifference(mTargetPos, mPos);
            ApproachTargetVectorByDistance(&mPos, &mTargetPos, 0x2800);
            mAimAngle = ComputeAngleFromComponents(targetOffset.x, -targetOffset.y);
            ApproachTargetAngle(&mRotation.mAngleY, mAimAngle, 0x800);
        }
        ScreenPoint screenPoint;
        ConvertWorldToTeamPoint(gOwnParticipantIndex, &mPos, &screenPoint);
        s32 soundId;
        if (IsPlayerOnOpposingTeam(mPlayerIndex) != 0) {
            soundId = 180;
        } else {
            soundId = 179;
        }
        mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, soundId, 2, 0,
                                                            ComputeSoundPanFromFixedX(screenPoint.mPosX << 12), 0, 0);
    } else {
        mTargetPos.x = mPos.x;
        mTargetPos.y = mPos.y;
        mTargetPos.z = mPos.z;
        mRunMarkerSequence.mIsShown = 0;
        EnterReadyState();
    }
}

void Thrower::EnterThrowState() {
    s32 playerIndex = mPlayerIndex;
    u8 touchRow;
    touchRow = gTouchRecords[playerIndex].mY;
    mAimTouchPoint.mPosX = gTouchRecords[playerIndex].mX;
    touchRow = (s32) touchRow;
    mAimTouchPoint.mPosY = touchRow;
    ConvertTeamPointToWorld(mPlayerIndex, &mAimTouchPoint, &mAimPos);
    MirrorPointForOpponent(mPlayerIndex, &mAimTouchPoint);
    Vector aimOffset = ComputeVectorDifference(mAimPos, mPos);
    mAimAngle = ComputeAngleFromComponents(aimOffset.x, -aimOffset.y);
    mAimMarkerSequence.mIsShown = 1;
    mBodyModel.StartAnimationBlend(gThrowAnmFile.mData, 0, 2, 0x40000000, 0x800, 0);
    mBodyModel.mFrameIndexCounter.mFramePosition = 0;
    mHandlerFunc = gAdvanceThrowFunc;
}

void Thrower::AdvanceThrowThenEnterReadyOrRun() {
    mAimMarkerSequence.AdvanceImage();
    ApproachTargetAngle(&mRotation.mAngleY, mAimAngle, 0x800);
    if (mBodyModel.mFrameIndexCounter.DoesStepPassFrame(6) != 0) {
        s32 soundId;
        if (IsPlayerOnOpposingTeam(mPlayerIndex) != 0) {
            soundId = 183;
        } else {
            soundId = 182;
        }
        ScreenPoint screenPoint;
        ConvertWorldToTeamPoint(gOwnParticipantIndex, &mPos, &screenPoint);
        StartSound2(NCS_SE_VS_SWAR_THROW);
        StartSoundWithPanFromFixedX(soundId, screenPoint.mPosX << 12);
        AddMissile(mPos, &mAimPos, mPlayerIndex);
        ApproachTargetValue(&mAmmoCount, 0, 1);
    }
    if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
        mAimMarkerSequence.mIsShown = 0;
        s32 playerIndex = mPlayerIndex;
        if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mY >= 0x60) {
            EnterRunTowardTouchState();
            AdvanceRunTowardTouchThenEnterReady();
            return;
        }
        EnterReadyState();
        return;
    }
    if ((((u32) mBodyModel.mFrameIndexCounter.mFramePosition << 4) >> 16) <= 6) {
        return;
    }
    s32 secondPlayerIndex = mPlayerIndex;
    BOOL isPressed = FALSE;
    if (gTouchRecords[secondPlayerIndex].mDown != 0) {
        if (gTouchRecords[secondPlayerIndex].mDownChanged != 0) {
            isPressed = TRUE;
        }
    }
    if (isPressed == 0) {
        return;
    }
    if (gTouchRecords[secondPlayerIndex].mY >= 0x60) {
        return;
    }
    if (mAmmoCount <= 0) {
        return;
    }
    EnterThrowState();
}

void Thrower::EnterStruckState() {
    ScreenPoint screenPoint;
    ConvertWorldToTeamPoint(gOwnParticipantIndex, &mPos, &screenPoint);
    mRunMarkerSequence.mIsShown = 0;
    mAimMarkerSequence.mIsShown = 0;
    mBodyModel.StartAnimationBlend(gStruckAnmFile.mData, 0, 4, 0x40000000, 0x800, 0);
    mBlinkRemaining = 90;
    StartBurstAtPos(mPos);
    StartSoundWithPanFromFixedX(NCS_SE_MGS_YFALL, screenPoint.mPosX << 12);
    StartSound2(NCS_SE_VS_SWAR_HIT);
    mHandlerFunc = gAdvanceStruckFunc;
}

void Thrower::AdvanceStruckThenEnterReadyOrRun() {
    if (mBodyModel.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    s32 playerIndex = mPlayerIndex;
    if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mY >= 0x60) {
        EnterRunTowardTouchState();
        AdvanceRunTowardTouchThenEnterReady();
    } else {
        EnterReadyState();
    }
}

void Thrower::EnterWinnerState() {
    mBodyModel.StartAnimationBlend(gWinnerAnmFile.mData, 0, 4, 0, 0x800, 0);
    StartSound2(NCS_SE_MGS_YGENKI);
    mHandlerFunc = gAdvanceRotationToFrontFunc;
}

void Thrower::AdvanceRotationToFront() {
    s16 targetAngle = 0;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        targetAngle = -ANGLE_HALF_TURN;
    }
    ApproachTargetAngle(&mRotation.mAngleY, targetAngle, 0x800);
}

void Thrower::EnterLoserState(s32 poseIndex) {
    NNSG3dResFileHeader *poseFile;
    switch (poseIndex) {
        case 0:
            poseFile = gLoserFirstAnmFile.mData;
            break;
        case 1:
            poseFile = gLoserSecondAnmFile.mData;
            break;
        case 2:
        default:
            poseFile = gLoserThirdAnmFile.mData;
            break;
    }
    mBodyModel.StartAnimationBlend(poseFile, 0, 4, 0, 0x800, 0);
    mHandlerFunc = gAdvanceRotationToFrontInLoserFunc;
}

void Thrower::AdvanceRotationToFrontInLoser() {
    s16 targetAngle = 0;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        targetAngle = -ANGLE_HALF_TURN;
    }
    ApproachTargetAngle(&mRotation.mAngleY, targetAngle, 0x800);
}

BOOL Thrower::IsAmmoCountShown() {
    if (mEmptyWarningRemaining & 8) {
        return FALSE;
    }
    return TRUE;
}

BOOL Thrower::TryContactMissile(Missile *missilePtr) {
    if (mHandlerFunc == gNopHandlerInContactFunc) {
        return FALSE;
    }
    if (GetTeamOfPlayer(missilePtr->mPlayerIndex) == GetTeamOfPlayer(mPlayerIndex) || mBlinkRemaining > 0) {
        return FALSE;
    }
    Vector offset = ComputeVectorDifference(missilePtr->mPos, mPos);
    offset.z = 0;
    if (offset.ComputeLength() >= 0x14000) {
        return FALSE;
    }
    ScreenPoint screenPoint;
    ConvertWorldToTeamPoint(gOwnParticipantIndex, &mPos, &screenPoint);
    screenPoint.StartScoreToken(missilePtr->mPlayerIndex, 5);
    EnterStruckState();
    return TRUE;
}

void Thrower::DrawModelsAndMarkers() {
    u16 mainOnBottom = gCurrentCameraIndex;
    s32 teamBit = GetTeamOfPlayer(mPlayerIndex);
    s32 isOpposingSide = teamBit ^ GetTeamOfPlayer(gOwnParticipantIndex);
    if (mainOnBottom == 0 && isOpposingSide != 0) {
        return;
    }
    if (mainOnBottom == 1 && isOpposingSide == 0) {
        return;
    }
    if (mPlayerIndex == gOwnParticipantIndex) {
        mRunMarkerSequence.DrawImage(mRunTouchPoint.mPosX, mRunTouchPoint.mPosY);
        mAimMarkerSequence.DrawImage(mAimTouchPoint.mPosX, mAimTouchPoint.mPosY);
        if (mIsMarkerShown != 0) {
            ScreenPoint screenPoint;
            ConvertWorldToTeamPoint(mPlayerIndex, &mPos, &screenPoint);
            screenPoint.mPosY += 12;
            DrawEntriesOnBoth(gMultiBallEntryLists[mPlayerIndex], screenPoint.mPosX, screenPoint.mPosY, -1, -1);
            screenPoint.mPosY += 8;
            DrawEntryByIndex(mPlayerIndex, screenPoint.mPosX, screenPoint.mPosY, -1, -1);
        }
    }
    RefreshModelMatrix();
    Vec3 modelScale = gPlayerModelScale;
    if ((mBlinkRemaining & 15) < 8) {
        mBodyModel.DrawWithScale(&modelScale);
        s32 headRestoreSlot = 30;
        NNS_G3dGeBufferOP_N(20, &headRestoreSlot, 1);
        mHeadModel.DrawWithoutTransformSetup();
    }
    NNS_G3dGeFlushBuffer();
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    MtxFx43 scaledMatrix;
    MtxFx43 plainMatrix;
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &plainMatrix);
    ConcatScaleMatrix(&gScratchMatrix, 0xc00, 0xc00, 0xc00);
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &scaledMatrix);
    s32 positionVectorMode = 2;
    NNS_G3dGeBufferOP_N(16, &positionVectorMode, 1);
    NNS_G3dGeBufferOP_N(23, &plainMatrix, 12);
    s32 positionMode = 1;
    NNS_G3dGeBufferOP_N(16, &positionMode, 1);
    NNS_G3dGeBufferOP_N(23, &scaledMatrix, 12);
    Vec3 shadowScale;
    shadowScale.x = 0x100000;
    shadowScale.y = 0x100000;
    shadowScale.z = 0x100000;
    NNS_G3dGeBufferOP_N(27, &shadowScale, 3);
    s32 textureMode = 3;
    NNS_G3dGeBufferOP_N(16, &textureMode, 1);
    NNS_G3dGeBufferOP_N(21, NULL, 0);
    s32 textureParamWord = 0;
    NNS_G3dGeBufferOP_N(42, &textureParamWord, 1);
    s32 paletteBaseWord = 0;
    NNS_G3dGeBufferOP_N(43, &paletteBaseWord, 1);
    s32 polygonAttributeWord = 0x010c00c0;
    NNS_G3dGeBufferOP_N(41, &polygonAttributeWord, 1);
    s32 diffuseAmbientWord = 0xf294;
    NNS_G3dGeBufferOP_N(48, &diffuseAmbientWord, 1);
    s32 specularEmissionWord = 0;
    NNS_G3dGeBufferOP_N(49, &specularEmissionWord, 1);
    s32 primitiveTypeWord = 2;
    NNS_G3dGeBufferOP_N(64, &primitiveTypeWord, 1);
    const u16 *vertexPtr = gShadowVertices;
    s32 i = 8;
    while (i-- != 0) {
        u32 vertexArgs[2];
        vertexArgs[0] = vertexPtr[0] | (vertexPtr[1] << 16);
        vertexArgs[1] = 0;
        NNS_G3dGeBufferOP_N(35, vertexArgs, 2);
        vertexPtr += 3;
    }
    NNS_G3dGeBufferOP_N(65, NULL, 0);
    NNS_G3dGeFlushBuffer();
}

void Thrower::RefreshModelMatrix() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mBodyModel.mDrawMatrix = gScratchMatrix;
}

void InitPlayers(Thrower *throwerPtr, s32 playerCount) {
    gPlayers = throwerPtr;
    gPlayerCount = playerCount;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->InitModelsAndSequences(i);
        }
        throwerPtr++;
    }
}

void ResetPlayers() {
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->ResetPosAndAmmo();
            throwerPtr->mIsMarkerShown = 1;
        }
        throwerPtr++;
    }
}

void EnterRunToTargetStateForPlayers() {
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->EnterRunToTargetState();
        }
        throwerPtr++;
    }
}

void EnterReadyStateForPlayers() {
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->EnterReadyState();
        }
        throwerPtr++;
    }
}

void EnterStandStateForPlayers() {
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->EnterStandState();
        }
        throwerPtr++;
    }
}

void UpdatePlayers() {
    s32 lowerBound;
    s32 upperBound;
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->AdvanceHandlerFuncAndTimers();
            s32 screenHeight = GetScreenGap();
            if (GetTeamOfPlayer(throwerPtr->mPlayerIndex) != 0) {
                lowerBound = -(-96 - (screenHeight >> 1)) << 12;
                upperBound = -(-192 - (screenHeight >> 1)) << 12;
            } else {
                lowerBound = -((screenHeight >> 1) + 192) << 12;
                upperBound = -((screenHeight >> 1) + 96) << 12;
            }
            throwerPtr->ResolveSupplyContacts();
            if (throwerPtr->mHandlerFunc != gNopHandlerInClampFunc &&
                throwerPtr->mHandlerFunc != gAdvanceRunToTargetInClampFunc) {
                s32 currentRow = throwerPtr->mPos.y;
                if (currentRow >= lowerBound) {
                    if (currentRow <= upperBound) {
                        upperBound = currentRow;
                    }
                    lowerBound = upperBound;
                }
                throwerPtr->mPos.y = lowerBound;
                s32 currentColumn = throwerPtr->mPos.x;
                if (currentColumn < -0x80000) {
                    currentColumn = -0x80000;
                } else if (currentColumn > 0x80000) {
                    currentColumn = 0x80000;
                }
                throwerPtr->mPos.x = currentColumn;
            }
        }
        throwerPtr++;
    }
    Thrower *firstThrowerPtr = gPlayers;
    for (s32 i = 0; i < 3; i++) {
        Thrower *otherThrowerPtr = firstThrowerPtr + 1;
        for (s32 j = i + 1; j < 4; j++) {
            if (GetTeamOfPlayer(i) == GetTeamOfPlayer(j)) {
                Vector offset = ComputeVectorDifference(firstThrowerPtr->mPos, otherThrowerPtr->mPos);
                s32 distance = offset.ComputeLength();
                if (distance < 0x10000) {
                    s32 pushAmount = (0x10000 - distance) >> 1;
                    if (offset.TryNormalize() != 0) {
                        offset.MultiplyInPlace(pushAmount);
                        firstThrowerPtr->mPos += offset;
                        SubtractVectorInPlace(&otherThrowerPtr->mPos, offset);
                    }
                }
            }
            otherThrowerPtr++;
        }
        firstThrowerPtr++;
    }
}

void DrawPlayers() {
    Thrower *throwerPtr = gPlayers;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            throwerPtr->DrawModelsAndMarkers();
        }
        throwerPtr++;
    }
}

Missile::Missile() {
    mIsActive = 0;
}

Missile::~Missile() {
    ReleaseFileReference(&gMissileModelFile);
}

void Missile::InitModel() {
    mModel.LocateModelAndTex(AcquireFileHeaderWithResSetup(&gMissileModelFile), 0, NULL);
    NNS_G3dMdlSetMdlDiffAll(mModel.mModelResource, 0x7fff);
    NNS_G3dMdlSetMdlAmbAll(mModel.mModelResource, 0x418c);
    mIsActive = 0;
}

static s32 data_ov129_unused_12[2] = {1, 1}; // no code reads it; the link drops it
ModelFile gBodyModelFile(FILE_SNOWWAR_YOSHI_MODEL_NSBMD);
AnimationFile gStandAnmFile(0xe006);
AnimationFile gRunAnmFile(0xe001);
static s32 data_ov129_unused_04[2] = {1, 1}; // no code reads it; the link drops it
Vec3 gTeamStartPositions[4] = {
    {0x40000, -0xa0000, 0},
    {-0x40000, 0xa0000, 0},
    {-0x40000, -0xa0000, 0},
    {0x40000, 0xa0000, 0},
};
const s32 gPlayerTexPlttOffsets[4] = {2, 0, 6, 4};
MissileTarget *gTargetListHead;
static s32 data_ov129_unused_14[2] = {1, 1}; // no code reads it; the link drops it
const s32 gTeamRowTwoPlayers[4] = {0, 1, 2, 3};
s32 gModelTexPltt;
Thrower *gPlayers;
static s32 data_ov129_unused_07[2] = {1, 1}; // no code reads it; the link drops it
static s32 data_ov129_unused_10[2] = {1, 1};
AnimationFile gThrowAnmFile(0xe007);
static s32 data_ov129_unused_03[2] = {1, 1}; // no code reads it; the link drops it
s32 gMissileCount;
static s32 data_ov129_unused_09[2] = {1, 1}; // no code reads it; the link drops it
const Vec3 gPlayerModelScale = {0x1c00, 0x1c00, 0x1c00};

void Missile::Start(Vector *startPosPtr, Vector *targetPosPtr, s32 playerIndex) {
    static Vector depthAxis(0, 0, 0x1000);
    mPos = *startPosPtr;
    mVelocity = ComputeVectorDifference(*targetPosPtr, *startPosPtr);
    mVelocity.TryNormalize();
    mSideDirection = mVelocity.ComputeCrossProduct(depthAxis);
    mTrailLength = 0;
    mVelocity.MultiplyInPlace(0x7000);
    mIsActive = 1;
    mFramesRemaining = 120;
    mPlayerIndex = playerIndex;
    mPos.z += 0x8000;
    mPos += mVelocity.ComputeMultiplied(0x4000);
}

const LoserPoseOrders gLoserPoseOrders = {0, 1, 2, 2, 1, 0};
static s32 data_ov129_unused_00[2] = {1, 1}; // no code reads it; the link drops it
s32 gSupplyCount;
static s32 data_ov129_unused_08[2] = {1, 1}; // no code reads it; the link drops it
Supply *gSupplies;
const s32 *gTeamRow;
s32 gPlayerCount;
const s32 gTeamRowsFourPlayers[3][4] = {0, 1, 2, 3, 0, 2, 1, 3, 0, 1, 3, 2};
KindTableRecord gMultiMissileSceneRecord = {
    {CreateMultiMissileScene, 0x17e, 0x17e}, 1, 9, gMultiMissileSceneArchiveSlots};
static s32 data_ov129_unused_06[2] = {1, 1};
static s32 data_ov129_unused_01[2] = {1, 1};
static s32 data_ov129_unused_11[2] = {1, 1};
static s32 data_ov129_unused_02[2] = {1, 1};
AnimationFile gStruckAnmFile(0xe008);
const Vec3 gMissileScale = {0x4b00, 0x4b00, 0x4b00};
AnimationFile gWinnerAnmFile(0xe005);
AnimationFile gLoserFirstAnmFile(0xe002);
AnimationFile gLoserSecondAnmFile(0xe003);
AnimationFile gLoserThirdAnmFile(0xe004);
const HalfScaleMatrix gHalfScaleMatrix = {0x800, 0, 0, 0x800};
ModelFile gHeadModelFile(FILE_SNOWWAR_YOSHI_HEAD_NSBMD);
AnimationFile gHeadAnmFile(0xe000);
ModelFile gMissileModelFile(FILE_SNOWWAR_YUKIDAMA_NSBMD);
s32 gIsHintActive;
const s32 gTeamRowsThreePlayers[3][4] = {0, 1, 2, 3, 0, 2, 1, 3, 1, 0, 2, 3};
s32 gMultiMissileSceneArchiveSlots[4] = {0x1f, 0x29, 0x20, 0x2f};
Missile *gMissiles;
static s32 data_ov129_unused_13[2] = {1, 1};
const u16 gShadowVertices[24] = {0xff00, 0,      0, 0xff4b, 0x5a, 0, 0xff4b, 0xffa5, 0, 0,     0x80, 0,
                                 0,      0xff80, 0, 0xb5,   0x5a, 0, 0xb5,   0xffa5, 0, 0x100, 0,    0};
static s32 data_ov129_unused_05[2] = {1, 1};

BOOL Missile::TryContactTargets() {
    MissileTarget *targetPtr = gTargetListHead;
    while (targetPtr != NULL) {
        if (targetPtr->TryContactMissile(this) != 0) {
            return TRUE;
        }
        targetPtr = targetPtr->mNext;
    }
    return FALSE;
}

void Missile::UpdateFlightAndContacts() {
    if (ApproachTargetValue(&mFramesRemaining, 0, 1) != 0 || TryContactTargets() != 0) {
        mIsActive = 0;
    }
    mPos += mVelocity;
    ApproachTargetValue(&mTrailLength, 0xc000, 0xc00);
}

void Missile::DrawModelAndTail() {
    s32 commandArg1;
    s32 commandArg2;
    s32 commandArg3;
    s32 commandArg4;
    s32 commandArg5;
    s32 commandArg6;
    s32 commandArg7;
    s32 commandArg8;
    s32 k;
    u32 leftVertexArgs[2];
    u32 rightVertexArgs[2];
    u32 tipVertexArgs[2];
    Vec3 missileScale = gMissileScale;
    NNS_G3dGlbFlushP();
    Vector drawPos(mPos);
    MtxFx43 positionMatrix;
    MtxFx43 positionVectorMatrix;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        drawPos.y -= 0x4000;
    } else {
        drawPos.y += 0x4000;
    }
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    mModel.DrawMaterialShape(&gScratchMatrix, 1, &missileScale, 0, 0);
    NNS_G3dGeFlushBuffer();
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &positionVectorMatrix);
    MTX_Concat43(&gScratchMatrix, &gViewMatrix, &positionMatrix);
    commandArg1 = 2;
    NNS_G3dGeBufferOP_N(0x10, &commandArg1, 1);
    NNS_G3dGeBufferOP_N(0x17, &positionVectorMatrix, 12);
    commandArg2 = 1;
    NNS_G3dGeBufferOP_N(0x10, &commandArg2, 1);
    NNS_G3dGeBufferOP_N(0x17, &positionMatrix, 12);
    WriteGeBufferOp1bTriple(0x100000, 0x100000, 0x100000);
    commandArg3 = 3;
    NNS_G3dGeBufferOP_N(0x10, &commandArg3, 1);
    NNS_G3dGeBufferOP_N(0x15, NULL, 0);
    commandArg4 = 0;
    NNS_G3dGeBufferOP_N(0x2a, &commandArg4, 1);
    commandArg5 = 0;
    NNS_G3dGeBufferOP_N(0x2b, &commandArg5, 1);
    commandArg6 = 0x010a00c0;
    NNS_G3dGeBufferOP_N(0x29, &commandArg6, 1);
    commandArg7 = 0xd210;
    NNS_G3dGeBufferOP_N(0x30, &commandArg7, 1);
    commandArg8 = 0;
    NNS_G3dGeBufferOP_N(0x31, &commandArg8, 1);
    k = 0;
    NNS_G3dGeBufferOP_N(0x40, &k, 1);
    {
        Vector trailTipOffset;
        Vector leftTrailOffset;
        Vector rightTrailOffset;
        trailTipOffset = mVelocity.ComputeMultiplied(-mTrailLength);
        leftTrailOffset = mSideDirection.ComputeMultiplied(-0x2000);
        rightTrailOffset = mSideDirection.ComputeMultiplied(0x2000);
        leftVertexArgs[0] = (u16) ((leftTrailOffset.x << 8) >> 16) | ((u16) ((leftTrailOffset.y << 8) >> 16) << 16);
        leftVertexArgs[1] = (u16) ((leftTrailOffset.z << 8) >> 16);
        NNS_G3dGeBufferOP_N(0x23, leftVertexArgs, 2);
        rightVertexArgs[0] = (u16) ((rightTrailOffset.x << 8) >> 16) | ((u16) ((rightTrailOffset.y << 8) >> 16) << 16);
        rightVertexArgs[1] = (u16) ((rightTrailOffset.z << 8) >> 16);
        NNS_G3dGeBufferOP_N(0x23, rightVertexArgs, 2);
        tipVertexArgs[0] = (u16) ((trailTipOffset.x << 8) >> 16) | ((u16) ((trailTipOffset.y << 8) >> 16) << 16);
        tipVertexArgs[1] = (u16) ((trailTipOffset.z << 8) >> 16);
        NNS_G3dGeBufferOP_N(0x23, tipVertexArgs, 2);
    }
    NNS_G3dGeBufferOP_N(0x41, NULL, 0);
    NNS_G3dGeFlushBuffer();
}

void AddMissile(Vector &pos, Vector *targetPosPtr, s32 playerIndex) {
    Missile *missilePtr = gMissiles;
    for (s32 i = 0; i < gMissileCount; i++) {
        if (missilePtr->mIsActive == 0) {
            missilePtr->Start(&pos, targetPosPtr, playerIndex);
            return;
        }
        missilePtr++;
    }
}

void InitMissiles(Missile *missilePtr, s32 missileCount) {
    gMissiles = missilePtr;
    gMissileCount = missileCount;
    gTargetListHead = NULL;
    for (s32 i = 0; i < gMissileCount; i++) {
        missilePtr->InitModel();
        missilePtr++;
    }
}

void ClearMissiles() {
    Missile *missilePtr = gMissiles;
    for (s32 i = 0; i < gMissileCount; i++) {
        missilePtr->mIsActive = 0;
        missilePtr++;
    }
}

void UpdateMissiles() {
    Missile *missilePtr = gMissiles;
    for (s32 i = 0; i < gMissileCount; i++) {
        if (missilePtr->mIsActive != 0) {
            missilePtr->UpdateFlightAndContacts();
        }
        missilePtr++;
    }
}

void DrawMissiles() {
    Missile *missilePtr = gMissiles;
    for (s32 i = 0; i < gMissileCount; i++) {
        if (missilePtr->mIsActive != 0) {
            missilePtr->DrawModelAndTail();
        }
        missilePtr++;
    }
}

void MissileTarget::AddToTargetList() {
    MissileTarget **linkPtr = &gTargetListHead;
    MissileTarget *nodePtr = gTargetListHead;
    while (nodePtr != NULL) {
        if (nodePtr == this) {
            break;
        }
        linkPtr = &nodePtr->mNext;
        nodePtr = nodePtr->mNext;
    }
    *linkPtr = this;
    mNext = NULL;
}

Supply::Supply() : mHandlerFunc(0) {}

BOOL Supply::TryContactMissile(Missile *missilePtr) {
    if (mHandlerFunc != gAdvanceTouchNearInMissileFunc) {
        return FALSE;
    }
    if ((GetTeamOfPlayer(missilePtr->mPlayerIndex) != 0 && mScreenPoint.mPosY < 0) ||
        (GetTeamOfPlayer(missilePtr->mPlayerIndex) == 0 && mScreenPoint.mPosY >= 0)) {
        return FALSE;
    }
    Vector offset = ComputeVectorDifference(missilePtr->mPos, mPos);
    offset.z = 0;
    if (offset.ComputeLength() >= 0x16000) {
        return FALSE;
    }
    ScreenPoint screenPoint;
    screenPoint.mPosX = mScreenPoint.mPosX;
    screenPoint.mPosY = mScreenPoint.mPosY;
    MirrorPointForSecondTeam(gOwnParticipantIndex, &screenPoint);
    screenPoint.StartScoreToken(missilePtr->mPlayerIndex, 1);
    EnterBurstState();
    return TRUE;
}

void Supply::EnterNopState() {
    mHandlerFunc = gSupplyNopHandlerFunc;
}

void Supply::NopHandler() {}

void Supply::EnterReadyState() {
    mHandlerFunc = gAdvanceTouchNearThenEnterBurstFunc;
}

void Supply::AdvanceTouchNearThenEnterBurst() {
    for (s32 i = 0; i < 4; i++) {
        if (GetTeamOfPlayer(i) == 0 && mScreenPoint.mPosY < 0) {
            continue;
        }
        if (GetTeamOfPlayer(i) != 0 && mScreenPoint.mPosY >= 0) {
            continue;
        }
        if ((gParticipantFlags[i] & 2) == 0) {
            continue;
        }
        BOOL isPressed = gTouchRecords[i].mDown != 0 && gTouchRecords[i].mDownChanged != 0;
        if (isPressed == 0) {
            continue;
        }
        ScreenPoint touchPoint;
        Vector touchWorldPos;
        touchPoint.mPosX = gTouchRecords[i].mX;
        touchPoint.mPosY = gTouchRecords[i].mY;
        ConvertTeamPointToWorld(i, &touchPoint, &touchWorldPos);
        Vector offset = ComputeVectorDifference(touchWorldPos, mPos);
        if (offset.ComputeLength() < 0xa000) {
            EnterBurstState();
        } else {
            if (GetTeamOfPlayer(i) != 0) {
                offset.y += 0x10000;
            } else {
                offset.y -= 0x10000;
            }
            if (offset.ComputeLength() < 0x8000) {
                EnterBurstState();
            }
        }
    }
}

void Supply::EnterBurstState() {
    ScreenPoint screenPoint;
    s32 soundPan;
    MirrorPointForSecondTeam(gOwnParticipantIndex, &screenPoint);
    if (screenPoint.mPosX > 32) {
        soundPan = 20;
    } else if (screenPoint.mPosX < -32) {
        soundPan = 64;
    } else {
        soundPan = 108;
    }
    mSequence.mIsRunning = 1;
    StartBurstAtPos(mPos);
    StartSoundSeqArcAndSetupTracks(1, NCS_SE_VS_SWAR_BREAK_SNOWMAN, 4, 0, 0, soundPan);
    mIsHintShown = 0;
    mHandlerFunc = gSupplyNopAfterBurstFunc;
}

void Supply::NopHandlerAfterBurst() {}

void Supply::EnterScaleUpState() {
    mCounter = 480;
    mHandlerFunc = gAdvanceScaleUpFunc;
}

void Supply::AdvanceScaleUpThenEnterScaleDown() {
    ApproachTargetValue(&mScale.mX, 0x10000, 0x200);
    mScale.mY = mScale.mX;
    s32 scaleY = mScale.mY;
    s32 scaleX = mScale.mX;
    mSequence.mScale.mX = scaleX;
    mSequence.mScale.mY = scaleY;
    if (ApproachTargetValue(&mCounter, 0, 1) != 0) {
        EnterScaleDownState();
    }
}

void Supply::EnterScaleDownState() {
    ScreenPoint screenPoint;
    s32 soundPan;
    MirrorPointForSecondTeam(gOwnParticipantIndex, &screenPoint);
    if (screenPoint.mPosX > 32) {
        soundPan = 20;
    } else if (screenPoint.mPosX < -32) {
        soundPan = 64;
    } else {
        soundPan = 108;
    }
    mScale.mX = 0x10000;
    mScale.mY = 0x10000;
    mSequence.TryStartImage(0);
    mSequence.mIsRunning = 0;
    StartBurstAtPos(mPos);
    StartSoundSeqArcAndSetupTracks(1, NCS_SE_VS_SWAR_RIVIVAL, 4, 0, 0, soundPan);
    mIsHintShown = 0;
    mCounter = 0;
    mHandlerFunc = gAdvanceScaleDownThenEnterReadyFunc;
}

void Supply::AdvanceScaleDownThenEnterReady() {
    BOOL isScaleDone = ApproachTargetValue(&mScale.mX, 0x1000, 0x200);
    mScale.mY = mScale.mX;
    s32 scaleY = mScale.mY;
    s32 scaleX = mScale.mX;
    mSequence.mScale.mX = scaleX;
    mSequence.mScale.mY = scaleY;
    if (isScaleDone != 0) {
        if (gIsHintActive != 0 && ((GetTeamOfPlayer(gOwnParticipantIndex) != 0 && mScreenPoint.mPosY < 0) ||
                                   (GetTeamOfPlayer(gOwnParticipantIndex) == 0 && mScreenPoint.mPosY > 0))) {
            mIsHintShown = 1;
        } else {
            mIsHintShown = 0;
        }
        mCounter = 0;
        EnterReadyState();
    } else {
        if (ApproachTargetValue(&mCounter, 16, 1) != 0) {
            StartBurstAtPos(mPos);
            mCounter = 0;
        }
    }
}

void Supply::Init(ScreenPoint *screenPointPtr) {
    mSequence.SetupFromTable(gFirstAndSecondSequenceTables, 2, 1, 1, 1);
    mSequence.mIsRunning = 0;
    mSequence.mScreenGap = GetScreenGap();
    mHintSequence.SetupFromTable(&gSupplySequenceTable, 2, 0, 1, 1);
    mHintSequence.mScreenGap = GetScreenGap();
    mSequence.TryStartImage(0);
    mScreenPoint.mPosX = screenPointPtr->mPosX;
    mScreenPoint.mPosY = screenPointPtr->mPosY;
    mScale.mX = 0x1000;
    mScale.mY = 0x1000;
    mScreenPoint.ConvertToWorldPos(&mPos);
    EnterNopState();
    mIsHintShown = 0;
    AddToTargetList();
}

void Supply::AdvanceHandlerFuncAndSequences() {
    (this->*mHandlerFunc)();
    mSequence.AdvanceImage();
    mHintSequence.AdvanceImage();
}

void Supply::DrawSequences() {
    ScreenPoint screenPoint;
    if (mHandlerFunc == gAdvanceScaleUpInDrawFunc) {
        if (mScale.mX == 0x10000) {
            return;
        }
    }
    screenPoint.mPosX = mScreenPoint.mPosX;
    screenPoint.mPosY = mScreenPoint.mPosY;
    MirrorPointForSecondTeam(gOwnParticipantIndex, &screenPoint);
    mSequence.DrawImage(screenPoint.mPosX, screenPoint.mPosY);
    if (mIsHintShown == 0) {
        return;
    }
    if (mSequence.mImageIndex != 0) {
        return;
    }
    mHintSequence.DrawImage(screenPoint.mPosX + 16, screenPoint.mPosY - 12);
}

void Supply::SetPool(s32 supplyCount) {
    gSupplies = this;
    gSupplyCount = supplyCount;
}

void ResetSupplies() {
    ScreenPoint screenPoint;
    ScreenPoint spotPoints[6];
    spotPoints[0].mPosX = 20;
    spotPoints[0].mPosY = 104;
    ScreenPoint *secondSpotPtr = &spotPoints[1];
    secondSpotPtr->mPosX = 128;
    secondSpotPtr->mPosY = 128;
    ScreenPoint *thirdSpotPtr = &spotPoints[2];
    thirdSpotPtr->mPosX = 236;
    thirdSpotPtr->mPosY = 152;
    s32 firstScreenHeight = GetScreenGap();
    ScreenPoint *fourthSpotPtr = &spotPoints[3];
    fourthSpotPtr->mPosX = 20;
    fourthSpotPtr->mPosY = -104 - firstScreenHeight;
    s32 secondScreenHeight = GetScreenGap();
    ScreenPoint *fifthSpotPtr = &spotPoints[4];
    fifthSpotPtr->mPosX = 128;
    fifthSpotPtr->mPosY = -128 - secondScreenHeight;
    s32 thirdScreenHeight = GetScreenGap();
    ScreenPoint *sixthSpotPtr = &spotPoints[5];
    sixthSpotPtr->mPosX = 236;
    sixthSpotPtr->mPosY = -152 - thirdScreenHeight;
    Supply *supplyPtr = gSupplies;
    for (s32 i = 0; i < gSupplyCount; i++) {
        screenPoint.mPosX = spotPoints[i].mPosX;
        screenPoint.mPosY = spotPoints[i].mPosY;
        supplyPtr->Init(&screenPoint);
        supplyPtr++;
    }
}

void UpdateSupplies() {
    Supply *supplyPtr = gSupplies;
    for (s32 i = 0; i < gSupplyCount; i++) {
        supplyPtr->AdvanceHandlerFuncAndSequences();
        supplyPtr++;
    }
}

void DrawSupplies() {
    Supply *supplyPtr = gSupplies;
    for (s32 i = 0; i < gSupplyCount; i++) {
        supplyPtr->DrawSequences();
        supplyPtr++;
    }
}

void ShowHintOnLocalSideSupplies() {
    Supply *supplyPtr = gSupplies;
    gIsHintActive = 1;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        for (s32 i = 0; i < gSupplyCount; i++) {
            if (supplyPtr->mScreenPoint.mPosY < 0) {
                supplyPtr->mIsHintShown = 1;
            }
            supplyPtr++;
        }
    } else {
        for (s32 i = 0; i < gSupplyCount; i++) {
            if (supplyPtr->mScreenPoint.mPosY > 0) {
                supplyPtr->mIsHintShown = 1;
            }
            supplyPtr++;
        }
    }
}

void HideHintOnLocalSideSupplies() {
    Supply *supplyPtr = gSupplies;
    gIsHintActive = 0;
    if (GetTeamOfPlayer(gOwnParticipantIndex) != 0) {
        for (s32 i = 0; i < gSupplyCount; i++) {
            if (supplyPtr->mScreenPoint.mPosY < 0) {
                supplyPtr->mIsHintShown = 0;
            }
            supplyPtr++;
        }
    } else {
        for (s32 i = 0; i < gSupplyCount; i++) {
            if (supplyPtr->mScreenPoint.mPosY > 0) {
                supplyPtr->mIsHintShown = 0;
            }
            supplyPtr++;
        }
    }
}

void EnterReadyStateForSupplies() {
    Supply *supplyPtr = gSupplies;
    for (s32 i = 0; i < gSupplyCount; i++) {
        supplyPtr->EnterReadyState();
        supplyPtr++;
    }
}

void EnterNopStateForSupplies() {
    Supply *supplyPtr = gSupplies;
    for (s32 i = 0; i < gSupplyCount; i++) {
        supplyPtr->EnterNopState();
        supplyPtr++;
    }
}

void Thrower::ResolveSupplyContacts() {
    Supply *supplyPtr;
    s32 i;
    s32 ammoCount;
    ammoCount = 10;
    supplyPtr = gSupplies;
    for (i = 0; i < gSupplyCount; i++) {
        if ((GetTeamOfPlayer(mPlayerIndex) != 0 && supplyPtr->mScreenPoint.mPosY < 0) ||
            (GetTeamOfPlayer(mPlayerIndex) == 0 && supplyPtr->mScreenPoint.mPosY >= 0)) {
            if (supplyPtr->mHandlerFunc == gAdvanceTouchNearInPushFunc) {
                Vector &m260Ref = mPos;
                Vector offset = ComputeVectorDifference(m260Ref, supplyPtr->mPos);
                Vector &v2Ref = offset;
                s32 distance = VEC_Mag(&v2Ref);
                if (distance < 0x18000) {
                    if (v2Ref.TryNormalize() != 0) {
                        v2Ref.MultiplyInPlace(0x18000 - distance);
                        m260Ref += offset;
                    }
                }
            } else if (supplyPtr->mHandlerFunc == gSupplyNopAfterBurstCheckFunc) {
                Vector secondOffset = ComputeVectorDifference(mPos, supplyPtr->mPos);
                Vector &v3Ref = secondOffset;
                if (VEC_Mag(&v3Ref) < 0x18000) {
                    if (v3Ref.TryNormalize() != 0) {
                        StartSound2(NCS_SE_VS_SWAR_GET_SNOWBALL);
                        ammoCount = 10;
                        if (gPresentParticipantCount == 3) {
                            if (GetTeamOfPlayer(mPlayerIndex) != 0) {
                                ammoCount = ammoCount << 1;
                            }
                        }
                        mAmmoCount = ammoCount;
                        if (gOwnParticipantIndex == mPlayerIndex) {
                            HideHintOnLocalSideSupplies();
                        }
                        supplyPtr->EnterScaleUpState();
                    }
                }
            }
        }
        supplyPtr++;
    }
}

void ScoreTokenBase::StartFromRecord(LiveItemStartRecord *tokenRequestPtr) {
    PlaneVector tokenPos = tokenRequestPtr->mStartPos;
    StartAtPosWithAmount(&tokenPos, tokenRequestPtr->mPlayerIndex, tokenRequestPtr->mAmount);
}

void LivePool::MissileStartFirstFreeSlotAtPosWithAmount(PlaneVector *posPtr, s16 playerIndex, s16 amount) {
    LiveItemStartRecord tokenRequest;
    tokenRequest.mStartPos.mX = posPtr->mX;
    tokenRequest.mStartPos.mY = posPtr->mY;
    tokenRequest.mPlayerIndex = playerIndex;
    tokenRequest.mAmount = amount;
    StartFirstFreeSlot(&tokenRequest);
}

void ScoreToken::StartAtPosWithAmount(PlaneVector *posPtr, s16 playerIndex, s16 amount) {
    mPos.mX = posPtr->mX;
    mPos.mY = posPtr->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 0x10000;
    mPlayerIndex = playerIndex;
    mAmount = amount;
    AddTeamScore(mPlayerIndex, amount);
    mIsActive = 1;
    mTimer = 64;
}

void ScoreToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void ScoreToken::DrawLiveItem() {
    s32 screenColumn = mPos.mX - 8 >> 12;
    s32 screenRow = mPos.mY >> 12;
    if (mAmount > 9) {
        screenColumn -= 8;
    }
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 8], screenColumn, screenRow, NULL);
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
    DrawNumberByDivision(screenColumn + 16, screenRow, mAmount, -1, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, glyphBase);
}

TeamScore::TeamScore() {
    mScore = 0;
    mPlayerMask = 0;
}

TeamScore::~TeamScore() {}

void TeamScore::InitPosAndPlayerMask(PlaneVector *posPtr, s32 playerMask) {
    mPlayerMask = playerMask;
    mScore = 0;
    mImageIndex = 0;
    mImageShownFrames = 0;
    mPos.mX = posPtr->mX;
    mPos.mY = posPtr->mY;
}

void TeamScore::DrawIconsAndScore() {
    s32 iconColumn;
    s32 iconRow;
    s32 shownCount = 0;
    s32 columnOffset = 0;
    BOOL isLocalTeam = FALSE;
    iconColumn = mPos.mX;
    iconRow = mPos.mY;
    if (gRegionCode != REGION_CODE_J) {
        columnOffset = 2;
    }
    if (mPlayerMask & 1 << gOwnParticipantIndex) {
        isLocalTeam = TRUE;
        if (ApproachTargetValueHalfword(&mImageShownFrames, 50, 1)) {
            mImageIndex ^= 1;
            mImageShownFrames = 0;
        }
    }
    if (isLocalTeam != 0) {
        DrawEntriesOnBoth(gLocalMarkerEntries[mImageIndex], iconColumn - 15, iconRow, -1, -1);
    }
    for (s32 i = 0; i < 4; i++) {
        if (mPlayerMask & 1 << i && gParticipantFlags[i] & 2) {
            if (shownCount > 0) {
                DrawEntriesOnBoth(gMarkerEntryTables[4], iconColumn, iconRow, -1, -1);
                iconColumn += 22;
            }
            DrawEntryByIndex(i, iconColumn, iconRow, -1, -1);
            iconColumn += 20;
            shownCount++;
        }
    }

    if (isLocalTeam != 0) {
        DrawEntriesOnBoth(gLocalMarkerEntries[mImageIndex + 2], iconColumn - 10 + columnOffset, iconRow, -1, -1);
    }
    s32 scoreColumn;
    if (shownCount == 2) {
        scoreColumn = mPos.mX + 84 + columnOffset;
    } else {
        scoreColumn = mPos.mX + 42 + columnOffset;
    }
    if (mScore < 100) {
        DrawNumberByDivision(scoreColumn, iconRow, mScore, -1, -1, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 60);
    } else {
        DrawSixDigitNumber(scoreColumn, iconRow, mScore, -1, -1, 1, 0);
    }
}

void TeamRoulette::StartWithTeamTableIndex(s32 teamTableIndex) {
    mTicksRemaining = (AdvanceRandomAndSetCallerShifted() << 2 >> 12) + 22;
    mTeamTableIndex = teamTableIndex;
    EnterSlideState();
}

BOOL TeamRoulette::TryFinishTicks() {
    if (ApproachTargetValue(&mTickFramesRemaining, 0, 1)) {
        if (ApproachTargetValue(&mTicksRemaining, 0, 1)) {
            StartSound(NCS_SE_VS_MENU_GAMEDECISION);
            return TRUE;
        }
        if (mTicksRemaining < 2) {
            mTickFramesRemaining = 20;
        } else if (mTicksRemaining < 5) {
            mTickFramesRemaining = 12;
        } else {
            mTickFramesRemaining = 5;
        }
        StartSound(NCS_SE_VS_MENU_GAMESELECT);
    }
    return FALSE;
}

void TeamRoulette::EnterSlideState() {
    mPos.mX = 0x80000;
    mPos.mY = 0x60000;
    mTickFramesRemaining = 5;
    mHandlerFunc = gAdvanceSlideAndTickFunc;
}

void TeamRoulette::AdvanceSlideAndTick() {
    if (ApproachTargetValue(&mPos.mY, 0x60000, 0x4000)) {
        EnterTickState();
    }
    TryFinishTicks();
}

void TeamRoulette::EnterTickState() {
    mHandlerFunc = gAdvanceTickThenEnterHoldStateFunc;
}

void TeamRoulette::AdvanceTickThenEnterHoldState() {
    if (TryFinishTicks()) {
        EnterHoldState();
    }
}

void TeamRoulette::EnterHoldState() {
    mTickFramesRemaining = 90;
    mHandlerFunc = gAdvanceHoldThenStartPlayersFunc;
}

void TeamRoulette::AdvanceHoldThenStartPlayers() {
    if (ApproachTargetValue(&mTickFramesRemaining, 0, 1)) {
        EnterRunToTargetStateForPlayers();
        mHandlerFunc = 0;
    }
}

BOOL TeamRoulette::AdvanceHandlerFuncUntilFinished() {
    if (mHandlerFunc == 0) {
        return TRUE;
    }
    (this->*mHandlerFunc)();
    return FALSE;
}

BOOL TeamRoulette::TryDrawTeamLineup() {
    if (mHandlerFunc != 0) {
        if (mHandlerFunc == gAdvanceSlideAndTickInDrawFunc) {
            return TRUE;
        }
        s32 tableRow = (mTeamTableIndex + mTicksRemaining) % 3;
        const s32 *teamRowPtr;
        if (gPresentParticipantCount == 3) {
            teamRowPtr = gTeamRowsThreePlayers[tableRow];
        } else {
            teamRowPtr = gTeamRowsFourPlayers[tableRow];
        }
        s32 localTeamBit = teamRowPtr[gOwnParticipantIndex] & 1;
        s32 firstTeamCount = 0;
        s32 secondTeamCount = 0;
        s32 unusedValue = 0;
        s32 firstTeamColumn = 160;
        s32 secondTeamColumn = 64;
        s32 secondTeamDrawMode = 0;
        s32 firstTeamDrawMode = 0;
        for (s32 i = 0; i < gPresentParticipantCount; i++) {
            s32 teamBit = teamRowPtr[i] & 1;
            if (localTeamBit != teamBit) {
                s32 secondTeamRow = (mPos.mY >> 12) - 32;
                if (secondTeamCount > 0) {
                    DrawEntriesOnLower(gMarkerEntryTables[4], secondTeamColumn, secondTeamRow, -1, -1);
                    secondTeamColumn += 22;
                }
                DrawEntryByIndex(i, secondTeamColumn, secondTeamRow, secondTeamDrawMode, -1);
                secondTeamColumn += 20;
                secondTeamCount++;
            } else {
                if (teamBit != 0 && gPresentParticipantCount == 3) {
                    firstTeamColumn += 42;
                }
                s32 firstTeamRow = (mPos.mY >> 12) + 32;
                if (firstTeamCount > 0) {
                    DrawEntriesOnLower(gMarkerEntryTables[4], firstTeamColumn, firstTeamRow, -1, -1);
                    firstTeamColumn += 22;
                }
                DrawEntryByIndex(i, firstTeamColumn, firstTeamRow, firstTeamDrawMode, -1);
                firstTeamColumn += 20;
                firstTeamCount++;
            }
        }
        DrawEntriesOnLower(gTeamLineupEntryLists[0], mPos.mX >> 12, mPos.mY >> 12, -1, -1);
        return TRUE;
    }
    return FALSE;
}

ScoreToken::~ScoreToken() {}

Supply::~Supply() {}
