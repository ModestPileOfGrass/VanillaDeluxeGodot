#include "ov129/multi_drop_bin_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/ring_piece_sequence_tables.h"
#include "ov129/ring_piece_next_player_box_entries.h"
#include "ov129/ring_piece_taken_count_entries.h"
#include "ov129/ring_piece_center_image_entries.h"
#include "types.h"
#include "ov129/common.h"
#include "ov127/part_dropper.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov129/player_cycle.h"
#include "ov129/entries_and_counters.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "file_archive_access.h"
#include "ov129/multi_character.h"
#include "ov127/floater.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "ov127/matrix_entry.h"
#include "ov127/touch_button.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
// MultiDropBinScene.mDrops[].mPosX: the drop reverses its mVelocityX at these side limits.
#define MULTI_DROP_BIN_DROP_MIN_POS_X 0x8000
// MultiDropBinScene.mDrops[].mPosX: the drop reverses its mVelocityX at these side limits.
#define MULTI_DROP_BIN_DROP_MAX_POS_X 0xf8000
#define MULTI_DROP_BIN_STEP_WAIT_FOR_TOUCH 0
#define MULTI_DROP_BIN_STEP_TOUCHED_UNTIL_DONE 1
#define MULTI_DROP_BIN_STEP_NEXT_PLAYER 2
#include "uncompress_to_halfwords.h"
#include "ov127/climb_decor_marker_entries.h"
#include "ov127/drop_bin_actor_image_clear_entries.h"
#include "ov127/drop_bin_entries_by_image_index.h"
#include "ov127/drop_image_spinner_entries.h"

static inline BOOL IsTouchDownAndChanged(s32 playerIndex) {
    BOOL result = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0) {
        result = TRUE;
    }
    return result;
}

static inline BOOL func_ov129_020dd614_inline2(u8 playerIndex) {
    return gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0;
}

const u8 gMultiActorCycleImages[4] = {0, 8, 9, 8};
inline MultiDropBinSceneVoidNoArgFn MultiDropBinScene::AdvanceTimerThenBlankBinTilesFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiDropBinScene::AdvanceTimerThenBlankBinTiles;
}
MultiDropBinSceneVoidNoArgFn gMultiGameStateAdvanceFuncs[6] = {&MultiDropBinScene::NopHandler,
                                                               &MultiDropBinScene::AdvanceDropsAndBinsBeforeTouch,
                                                               &MultiDropBinScene::AdvanceDropsBinsUntilAllTouched,
                                                               &MultiDropBinScene::AdvanceDropsBinsThenEndMessage,
                                                               MultiDropBinScene::AdvanceTimerThenBlankBinTilesFunc(),
                                                               &MultiDropBinScene::AdvanceTimerShowingRankMessage};
MultiDropBinSceneIndexFn gMultiDropStateAdvanceFuncs[6] = {
    &MultiDropBinScene::AdvanceDropTimerThenFall, &MultiDropBinScene::AdvanceDropFallThroughRows,
    &MultiDropBinScene::AdvanceDropSeekBin,       &MultiDropBinScene::AdvanceDropIntoBin,
    &MultiDropBinScene::NopDropStateHandler,      &MultiDropBinScene::AdvanceDropRiseThenStartMove};
const u8 gMultiActorCycleFrameCounts[4] = {4, 4, 6, 4};
const s32 gPlayerColumnStartSpacingXByCount[10] = {0, 0, 0x80, 0x80, 0x50, 0x60, 0x30, 0x50, 0x20, 0x40};
const s32 gMultiSeekRowY[6] = {-0xa8, -0x6c, -0x30, 0x30, 0x70, 0xb0};
const s32 gMultiFallVelocityChoicesX[3] = {0, 0xc00, -0xc00};
const u16 gMultiActorSequenceFrameCounts[14] = {0x3c, 6, 4, 2, 2, 2, 2, 2, 2, 3, 3, 4, 0x28, 4};
const s32 gMultiIntoBinRowY[6] = {-0xa8, -0x6c, -0x30, 0x30, 0x70, 0xb0};
const s32 gMultiRiseExitRowY[6] = {-0xa8, -0x6c, -0x30, 0x30, 0x70, 0xb0};
const u16 gBinMarkerTileByPlayer[4] = {0xd300, 0xc304, 0xb308, 0xa30c};
KindTableRecord gMultiDropBinSceneRecord = {
    {CreateMultiDropBinScene, 0x16d, 0x16d}, 1, 0xb, gMultiDropBinSceneArchiveSlots};
const s32 gMultiSpinnerRowExtent[6] = {0x12, 0x12, 0x12, 0x1a, 0x1a, 0x1a};
MultiDropBinSceneIndexFn gMultiBinStateAdvanceFuncs[5] = {
    &MultiDropBinScene::AdvanceBinImageAndHandleTouch, &MultiDropBinScene::AdvanceBinJump,
    &MultiDropBinScene::AdvanceBinTimerThenStartCountNumber, &MultiDropBinScene::AdvanceBinTimerThenFinishStep,
    &MultiDropBinScene::ClearBinActive};
const u8 gMultiActorUnblockImages[12] = {0, 0xa, 0xb, 0xc, 0xd, 0xe, 0xd, 0xe, 0xd, 0xe, 0xd, 0xe};
MultiDropBinSceneIndexFn gMultiActorStateAdvanceFuncs[5] = {
    &MultiDropBinScene::AdvanceActorTimer, &MultiDropBinScene::AdvanceActorSequenceThenNextState,
    &MultiDropBinScene::AdvanceActorCycleThenTimer, &MultiDropBinScene::ClearActorImageIndex,
    MultiDropBinScene::AdvanceActorSequenceAndUnblockFunc()};
const s32 gMultiSeekRowExtent[6] = {0x10, 0x10, 0x10, 0x18, 0x18, 0x18};
const s32 gMultiSpinnerVelocityChoicesX[2] = {0xc00, -0xc00};
const s32 gMultiBinRowY[3] = {0x30, 0x70, 0xb0};
const u8 gMultiActorUnblockFrameCounts[12] = {0x1e, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 0x78};
const s32 gMultiSpinnerRowY[6] = {-0xa8, -0x6c, -0x30, 0x30, 0x70, 0xb0};
const s32 gMultiFallRowY[6] = {-0xa8, -0x6c, -0x30, 0x30, 0x70, 0xb0};
const u8 gMultiActorSequenceImages[16] = {0, 1, 2, 3, 4, 5, 6, 5, 6, 5, 6, 5, 6, 7, 0, 0};
MultiDropBinSceneIndexFn gMultiSpinnerStateAdvanceFuncs[4] = {
    &MultiDropBinScene::NopSpinnerStateHandler, &MultiDropBinScene::AdvanceSpinnerRise,
    &MultiDropBinScene::AdvanceSpinnerTimerThenFall, &MultiDropBinScene::AdvanceSpinnerFall};
const s32 gMultiFallRowExtent[6] = {0x10, 0x10, 0x10, 0x18, 0x18, 0x18};
s32 gMultiDropBinSceneArchiveSlots[2] = {0x2d, 0x2f};
inline MultiDropBinSceneIndexFn MultiDropBinScene::AdvanceActorSequenceAndUnblockFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiDropBinScene::AdvanceActorSequenceAndUnblock;
}
const u16 gMultiDropImageFrameCounts[8] = {4, 4, 4, 4, 4, 4, 4, 0};
Process *CreateMultiDropBinScene(void) {
    return new MultiDropBinScene();
}

s32 MultiDropBinScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *topCharFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_US_D_2D_MGVS_BG_WRECKING_CREW_NCG_BIN);
    UncompressToHalfwords(topCharFile, BG3_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(topCharFile);
    void *topPaletteFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_BG_WRECKING_CREW_NCL_BIN);
    GX_LoadBGPltt(topPaletteFile, 288, 224);
    FreeBlockIfNotNull(topPaletteFile);
    void *topScreenFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_BG_WRECKING_CREW_UP_NSC_BIN);
    UncompressToHalfwords(topScreenFile, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(topScreenFile);
    void *objCharFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_WRECKING_CREW_NCG_BIN);
    void *objPaletteFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_WRECKING_CREW_NCL_BIN);
    UncompressToHalfwords(objCharFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteFile, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1210;
    void *subCharFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_US_D_2D_MGVS_BG_WRECKING_CREW_NCG_BIN);
    UncompressToHalfwords(subCharFile, SUB_BG3_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(subCharFile);
    void *subPaletteFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_BG_WRECKING_CREW_NCL_BIN);
    GXS_LoadBGPltt(subPaletteFile, 288, 224);
    FreeBlockIfNotNull(subPaletteFile);
    void *subScreenFile = LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_D_2D_MGVS_BG_WRECKING_CREW_DOWN_NSC_BIN);
    UncompressToHalfwords(subScreenFile, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(subScreenFile);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1410;
    MIi_CpuClear16(512, G2S_GetBG2ScrPtr(), 2048);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x1610;
    void *passScreenFile =
        LoadFileToHeapAndStoreCache(FILE_VS_WRECKING_CREW_US_D_2D_MGVS_BG_WRECKING_CREW_DOWN_PASS_NSC_BIN);
    UncompressToHalfwords(passScreenFile, G2S_GetBG0ScrPtr());
    FreeBlockIfNotNull(passScreenFile);
    UncompressToHalfwords(objCharFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteFile, 0, 256);
    FreeBlockIfNotNull(objCharFile);
    FreeBlockIfNotNull(objPaletteFile);
    SetIrqsPerFrame(1);
    ResetAllRecords();
    InitBins();
    InitActor();
    InitSpinner();
    SetScreenGap(32);
    mIsFadeClearSkipped = 1;
    mCounterGroup.ResetAll();
    mCounterGroup.mIsSigned = 1;
    gSlideSpeedPerCall = 8;
    mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
    return TRUE;
}

s32 MultiDropBinScene::AdvanceOnExecute() {
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    (this->*gMultiGameStateAdvanceFuncs[mState])();
    mCounterGroup.AdvanceBlinkingAndOffsetMove();
    AdvanceActor();
    AdvanceSpinner();
    AdvanceCountNumbers();
    AdvancePenalties();
    AdvanceButtons();
    AdvanceNextPlayerAfterStepFrames();
    AdvanceTimerAndAlternatingOffset();
    return 1;
}

s32 MultiDropBinScene::DrawObject() {
    mPlayerCycle.DrawCurrentPlayer();
    mCounterGroup.DrawEntriesAndCounters();
    DrawAlternatingEntryNearEnd();
    RefreshLocalButtonFlag();
    DrawDrops();
    DrawPenalties();
    DrawRemainingCountAndActor();
    DrawSpinner();
    DrawBinPuffs();
    DrawCountNumbers();
    DrawTouchMarkers();
    DrawBinsAndCounts();
    return 1;
}

void MultiDropBinScene::ResetForStartCode(s32 startCode) {
    ResetAllRecords();
    mCounterGroup.ClearBlinkValuesAndOffset();
    RemoveButtonsOfKind(47);
    InitBins();
    InitActor();
    InitSpinner();
    mState = MULTI_DROP_BIN_STATE_NOP;
}

void MultiDropBinScene::NopHandler() {}

void MultiDropBinScene::AdvanceDropsAndBinsBeforeTouch() {
    AdvanceDropsThenAllowTouch();
    AdvanceBins();
}

void MultiDropBinScene::AdvanceDropsBinsUntilAllTouched() {
    if (NopAlwaysZero() != 0) {
        return;
    }
    for (s32 i = 0; i < 40; i++) {
        if (mDrops[i].mIsActive != 0) {
            (this->*gMultiDropStateAdvanceFuncs[mDrops[i].mState])(i);
            AdvanceDropImageIndex(i);
        }
    }
    AdvanceBins();
    AdvanceBinPuffs();
    if (mState == MULTI_DROP_BIN_STATE_END_MESSAGE) {
        return;
    }
    s32 filledBinsRemaining = 0;
    for (s32 i = 0; i < 24; i++) {
        if (mBins[i].mDropCount != 0) {
            if (mBins[i].mState != MULTI_BIN_STATE_CLEAR_ACTIVE) {
                filledBinsRemaining++;
            }
        }
    }
    mFilledBinsRemaining = filledBinsRemaining;
    if (filledBinsRemaining != 0) {
        return;
    }
    mState = MULTI_DROP_BIN_STATE_END_MESSAGE;
    mCounterGroup.StopEntryBlinking(-1);
    ClearButtons();
    mEndTimer = 48;
}

void MultiDropBinScene::AdvanceDropsBinsThenEndMessage() {
    s32 movingCount = 0;
    s32 i;
    for (i = 0; i < 40; i++) {
        if (mDrops[i].mIsActive != 0) {
            (this->*gMultiDropStateAdvanceFuncs[mDrops[i].mState])(i);
            if (mDrops[i].mState != MULTI_DROP_STATE_HIDDEN_NO_ADVANCE) {
                movingCount++;
            }
            if (mDrops[i].mIsShown != 0) {
                AdvanceDropImageIndex(i);
            }
        }
    }
    for (i = 0; i < 24; i++) {
        if (mBins[i].mState == MULTI_BIN_STATE_JUMP && mBins[i].mIsActive != 0) {
            movingCount++;
        }
    }
    AdvanceBins();
    AdvanceBinPuffs();
    if (mEndTimer != 0) {
        mEndTimer--;
        if (mEndTimer != 0) {
            return;
        }
        mTimer = 64;
        RemoveButtonsOfKind(47);
        ClearTouchMarkers();
        SetLowMusicTargetBigStepFlagOn();
        mIsRemainingCountShown = 0;
        return;
    }
    if (movingCount != 0) {
        return;
    }
    if (mTimer != 0) {
        mTimer--;
        if (mTimer > 0) {
            return;
        }
        if (ComputeCounterRankIfLive(gOwnParticipantIndex) == 0) {
            mIsActorCycleBlocked = 0;
            StartActorCycleUnlessBlocked();
            StartSound2(NCS_SE_VS_COIN_WARIO_WIN);
        } else {
            StartActorSequenceAndBlock();
            StartSound2(NCS_SE_MGT_COIN_WARIO_VO_1);
        }
        mTimer = 0;
    } else {
        mTimer = 112;
        mState = MULTI_DROP_BIN_STATE_BLANK_BIN_TILES;
        mCounterGroup.StartOffsetMove(786432);
    }
}

void MultiDropBinScene::AdvanceTimerThenBlankBinTiles() {
    if (mTimer != 0) {
        mTimer--;
        if (mTimer < 0) {
            mTimer = 0;
        }
        return;
    }
    mTimer = 1;
    mState = MULTI_DROP_BIN_STATE_RANK_MESSAGE;
    for (s32 i = 0; i < 24; i++) {
        if (mBins[i].mIsActive != 0) {
            mBins[i].mImageIndex = 9;
            WriteBinTiles(i);
        }
    }
}

void MultiDropBinScene::AdvanceTimerShowingRankMessage() {
    if (mTimer == 0) {
        return;
    }
    mTimer--;
    for (s32 i = 0; i < 24; i++) {
        mBins[i].mImageIndex = 9;
        WriteBinTiles(i);
    }
    u8 localPlayer = gOwnParticipantIndex;
    if (mCounterGroup.DoCounterValuesMatch()) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(ComputeCounterRankIfLive(localPlayer) + 13);
    }
}

void MultiDropBinScene::ResetAllRecords() {
    s32 i;
    s32 j;
    s32 k;
    s32 countNumberIndex;
    for (i = 0; i < 40; i++) {
        mDrops[i].mPosX = 0;
        mDrops[i].mPosY = 0;
        mDrops[i].mVelocityX = 0;
        mDrops[i].mVelocityY = 0;
        mDrops[i].mTimer = 0;
        mDrops[i].mImageShownFrames = 0;
        mDrops[i].mTargetRow = 0;
        mDrops[i].mState = MULTI_DROP_STATE_TIMER_THEN_FALL;
        mDrops[i].mIsShown = 0;
        mDrops[i].mIsActive = 0;
        mDrops[i].mImageIndex = 0;
        mDrops[i].mLandingsRemaining = 0;
        mDrops[i].mCurrentRow = 0;
        mDrops[i].mBinIndex = 0;
    }
    for (j = 0; j < 24; j++) {
        mBins[j].mPosX = 0;
        mBins[j].mPosY = 0;
        mBins[j].mState = MULTI_BIN_STATE_IMAGE_AND_TOUCH;
        mBins[j].mIsActive = 0;
        mBins[j].mIsShown = 0;
        mBins[j].mDropCount = 0;
        mBins[j].mIsBlocked = 0;
        mBins[j].mIsTouched = 0;
    }
    for (k = 0; k < 32; k++) {
        mBinPuffs[k].mIsActive = 0;
        mBinPuffs[k].mIsShown = 0;
    }
    for (countNumberIndex = 0; countNumberIndex < 24; countNumberIndex++) {
        mCountNumbers[countNumberIndex].mIsActive = 0;
        mCountNumbers[countNumberIndex].mIsShown = 0;
    }
    mAreDropsInitialized = 0;
    mDropKind = 0;
    mState = MULTI_DROP_BIN_STATE_NOP;
    mTimer = 0;
    mIsActorCycleBlocked = 0;
    ResetActorFlags();
    ClearSpinnerActiveAndShown();
    ClearPenalties();
    ClearButtons();
    ResetCurrentPlayer();
    ClearTouchMarkers();
    mAlternatingOffsetTimer = 0;
    mUnk_1092 = 16;
    mUnk_1095 = 0;
    mIsRemainingCountShown = 0;
    mFilledBinsRemaining = 0;
    mEndTimer = 0;
}

void MultiDropBinScene::InitDrops() {
    mDropKind = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
    u8 targetRowOffset = 0;
    s32 dropCount;
    if (mDropKind == 0) {
        dropCount = 16;
    } else if (mDropKind == 1) {
        dropCount = 28;
    } else {
        dropCount = 40;
    }
    for (s32 i = 0; i < dropCount; i++) {
        mDrops[i].mPosX = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) * 32 + 16) << 12;
        mDrops[i].mPosY = -0xf0000;
        mDrops[i].mIsActive = 1;
        mDrops[i].mIsShown = 1;
        mDrops[i].mTimer = (i & 15) * 8 + ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) * 16;
        mDrops[i].mTargetRow = targetRowOffset + 3;
        targetRowOffset++;
        if (targetRowOffset >= 3) {
            targetRowOffset = 0;
        }
    }
    mAreDropsInitialized = 1;
}

void MultiDropBinScene::AdvanceDropImageIndex(s32 dropIndex) {
    mDrops[dropIndex].mImageShownFrames++;
    if (mDrops[dropIndex].mImageShownFrames < gMultiDropImageFrameCounts[mDrops[dropIndex].mImageIndex]) {
        return;
    }
    mDrops[dropIndex].mImageIndex++;
    if (mDrops[dropIndex].mImageIndex >= 6) {
        mDrops[dropIndex].mImageIndex = 0;
    }
    mDrops[dropIndex].mImageShownFrames = 0;
}

void MultiDropBinScene::AdvanceDropsThenAllowTouch() {
    if (mAreDropsInitialized == 0) {
        return;
    }
    s32 movingDropCount = 0;
    for (s32 i = 0; i < 40; i++) {
        if (mDrops[i].mIsActive != 0) {
            (this->*gMultiDropStateAdvanceFuncs[mDrops[i].mState])(i);
            if (mDrops[i].mState != MULTI_DROP_STATE_HIDDEN_NO_ADVANCE) {
                movingDropCount++;
            }
            AdvanceDropImageIndex(i);
        }
    }
    if (movingDropCount != 0) {
        return;
    }
    mState = MULTI_DROP_BIN_STATE_UNTIL_ALL_TOUCHED;
    StartSound2(NCS_SE_MGM_C_CHANGE);
    mCounterGroup.StartEntryBlinking(mCurrentPlayer);
    OpenButton(mCurrentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 80, 0, -1, 4);
    OpenButton(26, 128, 72, 1, -1, 16);
    mIsRemainingCountShown = 1;
    ShowButtons();
    EnableTouchMarkers();
}

void MultiDropBinScene::ReverseXVelocityAtSideLimits(s32 dropIndex) {
    s32 pixelLeft = mDrops[dropIndex].mPosX >> 12;
    if (pixelLeft < 8) {
        mDrops[dropIndex].mPosX = MULTI_DROP_BIN_DROP_MIN_POS_X;
        mDrops[dropIndex].mVelocityX = -mDrops[dropIndex].mVelocityX;
    } else if (pixelLeft > 248) {
        mDrops[dropIndex].mPosX = MULTI_DROP_BIN_DROP_MAX_POS_X;
        mDrops[dropIndex].mVelocityX = -mDrops[dropIndex].mVelocityX;
    }
}

void MultiDropBinScene::AdvanceDropTimerThenFall(s32 dropIndex) {
    if (mDrops[dropIndex].mTimer != 0) {
        mDrops[dropIndex].mTimer--;
        if ((s16) mDrops[dropIndex].mTimer < 0) {
            mDrops[dropIndex].mTimer = 0;
        }
        return;
    }
    mDrops[dropIndex].mState = MULTI_DROP_STATE_FALL_THROUGH_ROWS;
    mDrops[dropIndex].mLandingsRemaining = 1;
}

void MultiDropBinScene::AdvanceDropFallThroughRows(s32 dropIndex) {
    mDrops[dropIndex].mPosX += mDrops[dropIndex].mVelocityX;
    mDrops[dropIndex].mPosY += mDrops[dropIndex].mVelocityY;
    mDrops[dropIndex].mVelocityY += 1024;
    ReverseXVelocityAtSideLimits(dropIndex);
    u8 landingsRemaining = mDrops[dropIndex].mLandingsRemaining;
    s32 pixelTop = mDrops[dropIndex].mPosY >> 12;
    u8 rowIndex = mDrops[dropIndex].mCurrentRow;
    if (landingsRemaining != 0) {
        s32 landingTop = gMultiFallRowY[rowIndex] - gMultiFallRowExtent[rowIndex];
        if (pixelTop < landingTop) {
            return;
        }
        mDrops[dropIndex].mVelocityX =
            gMultiFallVelocityChoicesX[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15];
        mDrops[dropIndex].mVelocityY = -11776;
        mDrops[dropIndex].mPosY = landingTop << 12;
        mDrops[dropIndex].mLandingsRemaining--;
        s32 soundPan = ((mDrops[dropIndex].mPosX >> 12) - 128) >> 1;
        if (soundPan >= 60) {
            soundPan = 60;
        }
        if (soundPan <= -60) {
            soundPan = -60;
        }
        StartSoundSeqArcAndSetTrackPan(1, NCS_SE_MGM_COIN_BOUNCE, 0xffff, soundPan);
        if (mDrops[dropIndex].mLandingsRemaining == 0) {
            mDrops[dropIndex].mCurrentRow++;
        }
        if (mDrops[dropIndex].mCurrentRow > mDrops[dropIndex].mTargetRow) {
            mDrops[dropIndex].mState = MULTI_DROP_STATE_SEEK_BIN;
        }
    } else {
        mDrops[dropIndex].mLandingsRemaining = 1;
        s32 randomValue = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15;
        if (randomValue == 2 || randomValue == 5) {
            mDrops[dropIndex].mLandingsRemaining++;
        }
    }
}

void MultiDropBinScene::AdvanceDropSeekBin(s32 dropIndex) {
    s32 binPixelLeft;
    u32 dropTop;
    s32 binOffsetFirst;
    s32 binOffsetSecond;
    mDrops[dropIndex].mPosX += mDrops[dropIndex].mVelocityX;
    mDrops[dropIndex].mPosY += mDrops[dropIndex].mVelocityY;
    mDrops[dropIndex].mVelocityY += 1024;
    ReverseXVelocityAtSideLimits(dropIndex);
    s32 targetRow = mDrops[dropIndex].mTargetRow;
    s32 landingTop = gMultiSeekRowY[targetRow] - gMultiSeekRowExtent[targetRow];
    if (mDrops[dropIndex].mPosY >> 12 > landingTop) {
        mDrops[dropIndex].mPosY = landingTop << 12;
        mDrops[dropIndex].mVelocityY = 0;
        if (mDrops[dropIndex].mVelocityX == 0) {
            s32 directionBit = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15 & 1;
            if (directionBit != 0) {
                mDrops[dropIndex].mVelocityX = 3072;
            } else {
                mDrops[dropIndex].mVelocityX = -3072;
            }
        }
    }
    dropTop = mDrops[dropIndex].mPosY;
    if (dropTop != landingTop << 12) {
        return;
    }
    s32 firstBinIndex = targetRow - 3 << 3;
    for (s32 i = 0; i < 8; i++) {
        s32 dropCountLimit = 2;
        s32 dropPixelLeft = mDrops[dropIndex].mPosX >> 12;
        binOffsetFirst = (mBins[firstBinIndex + i].mPosX >> 12) - dropPixelLeft;
        if (mDropKind == 1) {
            dropCountLimit = 3;
            binPixelLeft = mBins[(u32) firstBinIndex + i].mPosX >> 12;
            binOffsetSecond = binPixelLeft - dropPixelLeft;
        } else {
            if (mDropKind == 2) {
                dropCountLimit = 5;
            }
            binPixelLeft = mBins[firstBinIndex + i].mPosX >> 12;
            binOffsetSecond = binPixelLeft - dropPixelLeft;
        }
        if (binOffsetFirst > -6 && binOffsetSecond < 6 && mBins[firstBinIndex + i].mIsBlocked == 0 &&
            mBins[firstBinIndex + i].mDropCount <= dropCountLimit) {
            mBins[firstBinIndex + i].mDropCount++;
            mDrops[dropIndex].mState = MULTI_DROP_STATE_INTO_BIN;
            mDrops[dropIndex].mVelocityY = 512;
            mDrops[dropIndex].mBinIndex = firstBinIndex + i;
            return;
        }
    }
}

void MultiDropBinScene::AdvanceDropIntoBin(s32 dropIndex) {
    mDrops[dropIndex].mPosY += mDrops[dropIndex].mVelocityY;
    mDrops[dropIndex].mVelocityY += 1024;
    s32 binRowTop = gMultiIntoBinRowY[mDrops[dropIndex].mTargetRow];
    if (mDrops[dropIndex].mPosY >> 12 <= binRowTop) {
        return;
    }
    mDrops[dropIndex].mPosX = mBins[mDrops[dropIndex].mBinIndex].mPosX;
    mDrops[dropIndex].mPosY = binRowTop << 12;
    mDrops[dropIndex].mVelocityY = 0;
    mDrops[dropIndex].mVelocityX = 0;
    mDrops[dropIndex].mState = MULTI_DROP_STATE_HIDDEN_NO_ADVANCE;
    mDrops[dropIndex].mIsShown = 0;
}

void MultiDropBinScene::NopDropStateHandler(s32 dropIndex) {}

void MultiDropBinScene::AdvanceDropRiseThenStartMove(s32 dropIndex) {
    s32 oldVelocityY = mDrops[dropIndex].mVelocityY;
    mDrops[dropIndex].mPosY += oldVelocityY;
    mDrops[dropIndex].mVelocityY += 1536;
    if (oldVelocityY <= 0 && mDrops[dropIndex].mVelocityY >= 0) {
        s32 soundPan = ((mDrops[dropIndex].mPosX >> 12) - 128) >> 1;
        if (soundPan >= 60) {
            soundPan = 60;
        }
        if (soundPan <= -60) {
            soundPan = -60;
        }
        StartSoundSeqArcAndSetTrackPan(1, NCS_SE_MGT_COIN_COIN, 0xffff, soundPan);
    }
    s32 pixelTop = mDrops[dropIndex].mPosY >> 12;
    u8 targetRow = mDrops[dropIndex].mTargetRow;
    if (mDrops[dropIndex].mVelocityY < 0) {
        return;
    }
    if (pixelTop <= gMultiRiseExitRowY[targetRow] - 32) {
        return;
    }
    mDrops[dropIndex].mState = MULTI_DROP_STATE_HIDDEN_NO_ADVANCE;
    mDrops[dropIndex].mIsShown = 0;
    mDrops[dropIndex].mIsActive = 0;
    PlaneVector startPos(mDrops[dropIndex].mPosX, mDrops[dropIndex].mPosY);
    s32 presentBefore = 0;
    s32 i;
    u8 *presentFlags = gParticipantFlags;
    for (i = 0; i < 4; i++) {
        if ((*presentFlags & 2) != 0) {
            if (i == mDrops[dropIndex].mPlayerIndex) {
                break;
            }
            presentBefore++;
        }
        presentFlags++;
    }
    s32 tableOffset = gPresentParticipantCount * 2;
    PlaneVector targetPos((presentBefore * gPlayerColumnStartSpacingXByCount[tableOffset + 1] +
                           gPlayerColumnStartSpacingXByCount[tableOffset])
                              << 12,
                          -786432);
    AddToParticlePool(1, 32, &startPos, &startPos, &targetPos, NULL);
}

void MultiDropBinScene::DrawDrops() {
    if (mState == MULTI_DROP_BIN_STATE_RANK_MESSAGE && mTimer == 0) {
        return;
    }
    for (s32 i = 0; i < 40; i++) {
        if (mDrops[i].mIsShown != 0) {
            u8 dropState = mDrops[i].mState;
            s32 drawLeft = mDrops[i].mPosX >> 12;
            s32 drawTop = mDrops[i].mPosY >> 12;
            s32 drawArg = dropState >= 3 ? 1 : 0;
            if (dropState == 5 && mDrops[i].mVelocityY >= -15360) {
                drawArg = 0;
            }
            DrawMatrixEntryOnBoth(gDropImageEntries[mDrops[i].mImageIndex], drawLeft, drawTop, -1, drawArg, NULL);
        }
    }
}

void MultiDropBinScene::StartDropRiseFromBin(s32 binIndex) {
    for (s32 i = 0; i < 40; i++) {
        if (mDrops[i].mIsActive != 0 && mDrops[i].mState == MULTI_DROP_STATE_HIDDEN_NO_ADVANCE &&
            binIndex == mDrops[i].mBinIndex) {
            mDrops[i].mPosY = mBins[binIndex].mPosY - 0x20000;
            mDrops[i].mIsShown = 1;
            mDrops[i].mState = MULTI_DROP_STATE_RISE_THEN_START_MOVE;
            mDrops[i].mVelocityY = -0x4800;
            mDrops[i].mTimer = 0;
            mDrops[i].mPlayerIndex = mBins[binIndex].mPlayerIndex;
            s32 soundPan = ((mBins[binIndex].mPosX >> 12) - 128) >> 1;
            if (soundPan >= 60) {
                soundPan = 60;
            }
            if (soundPan <= -60) {
                soundPan = -60;
            }
            StartSoundSeqArcAndSetTrackPan(1, NCS_SE_MGT_COIN_PUNCH, 0xffff, soundPan);
            return;
        }
    }
}

void MultiDropBinScene::InitBins() {
    s32 column;
    s32 i;
    s32 rowIndex;
    s32 j;
    s32 k;
    s32 blockedColumns[3];
    s32 otherBlockedColumns[3];
    for (i = 0; i < 3; i++) {
        blockedColumns[i] = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) << 3) >> 15;
    }
    for (j = 0; j < 3; j++) {
        otherBlockedColumns[j] =
            (blockedColumns[j] + ((((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 6) >> 15) + 1) & 7;
    }
    rowIndex = 0;
    column = 0;
    for (k = 0; k < 24; k++) {
        mBins[k].mPosX = (column * 32 + 16) << 12;
        mBins[k].mPosY = gMultiBinRowY[rowIndex] << 12;
        mBins[k].mIsActive = 1;
        mBins[k].mIsShown = 0;
        mBins[k].mUnk_1d = 0;
        mBins[k].mImageIndex = 0;
        mBins[k].mImageShownFrames = 0;
        WriteBinTiles(k);
        column++;
        if (column >= 8) {
            rowIndex++;
            column = 0;
        }
    }
    mBins[blockedColumns[0]].mIsBlocked = 1;
    mBins[otherBlockedColumns[0]].mIsBlocked = 1;
    mBins[blockedColumns[1] + 8].mIsBlocked = 1;
    mBins[otherBlockedColumns[1] + 8].mIsBlocked = 1;
    mBins[blockedColumns[2] + 16].mIsBlocked = 1;
    mBins[otherBlockedColumns[2] + 16].mIsBlocked = 1;
}

void MultiDropBinScene::AdvanceBins() {
    for (s32 i = 0; i < 24; i++) {
        (this->*gMultiBinStateAdvanceFuncs[mBins[i].mState])(i);
    }
}

void MultiDropBinScene::AdvanceBinImageAndHandleTouch(s32 binIndex) {
    if (mBins[binIndex].mImageIndex != 0 && mBins[binIndex].mImageIndex != 9) {
        mBins[binIndex].mImageShownFrames++;
        if (mBins[binIndex].mImageShownFrames >= 4) {
            mBins[binIndex].mImageShownFrames = 0;
            mBins[binIndex].mImageIndex++;
            if (mBins[binIndex].mImageIndex >= 6) {
                mBins[binIndex].mImageIndex = 0;
            }
            WriteBinTiles(binIndex);
        }
    }
    if (mState != MULTI_DROP_BIN_STATE_UNTIL_ALL_TOUCHED) {
        return;
    }
    if (mStep != MULTI_DROP_BIN_STEP_WAIT_FOR_TOUCH) {
        return;
    }
    u8 touchPlayer = mCurrentPlayer;
    if (!IsTouchDownAndChanged(touchPlayer)) {
        return;
    }
    if ((gParticipantFlags[touchPlayer] & 2) == 0) {
        return;
    }
    if (!func_ov129_020dd614_inline2(touchPlayer)) {
        return;
    }
    s32 touchOffsetLeft = gTouchRecords[touchPlayer].mX - (mBins[binIndex].mPosX >> 12);
    s32 touchOffsetTop = gTouchRecords[touchPlayer].mY - (mBins[binIndex].mPosY >> 12);
    if (touchOffsetLeft <= -16 || touchOffsetLeft >= 16 || touchOffsetTop <= -16 || touchOffsetTop >= 16) {
        return;
    }
    mButtonTouchCount = 0;
    mStep = MULTI_DROP_BIN_STEP_TOUCHED_UNTIL_DONE;
    ShowTouchMarkerAtTouch(mCurrentPlayer);
    if (mBins[binIndex].mDropCount != 0) {
        mBins[binIndex].mState = MULTI_BIN_STATE_JUMP;
        mBins[binIndex].mHomeY = mBins[binIndex].mPosY;
        mBins[binIndex].mVelocityY = -0x3000;
        mBins[binIndex].mReleasedCount = 0;
        mBins[binIndex].mPlayerIndex = mCurrentPlayer;
        mBins[binIndex].mIsShown = 1;
        StartDropRiseFromBin(binIndex);
        StartSound2(NCS_SE_VS_COIN_WARIO_OK);
    } else {
        AddPenalty(mBins[binIndex].mPosX, mBins[binIndex].mPosY, mCurrentPlayer);
        AddBinPuff(binIndex);
        mBins[binIndex].mIsShown = 0;
        s32 soundPan = ((mBins[binIndex].mPosX >> 12) - 128) >> 1;
        if (soundPan >= 60) {
            soundPan = 60;
        }
        if (soundPan <= -60) {
            soundPan = -60;
        }
        StartSoundSeqArcAndSetTrackPan(1, NCS_SE_MGT_COIN_BLOCK, 0xffff, soundPan);
        StartSound2(NCS_SE_MGT_COIN_WARIO_VO_1);
        mBins[binIndex].mState = MULTI_BIN_STATE_TIMER_THEN_FINISH_STEP;
        mBins[binIndex].mTimer = 32;
        StartActorSequenceAndBlock();
    }
    mCounterGroup.StopEntryBlinking(mCurrentPlayer);
    RemoveButtonsOfKind(mCurrentPlayer + 28);
    mBins[binIndex].mImageIndex = 9;
    WriteBinTiles(binIndex);
}

void MultiDropBinScene::AdvanceBinJump(s32 binIndex) {
    mBins[binIndex].mPosY += mBins[binIndex].mVelocityY;
    mBins[binIndex].mVelocityY += 0x400;
    if (mBins[binIndex].mPosY < mBins[binIndex].mHomeY) {
        return;
    }
    mBins[binIndex].mPosY = mBins[binIndex].mHomeY;
    mBins[binIndex].mReleasedCount++;
    AddToCounterIfLive(mBins[binIndex].mPlayerIndex, 1);
    StartActorCycleUnlessBlocked();
    if (mBins[binIndex].mDropCount == mBins[binIndex].mReleasedCount) {
        mBins[binIndex].mState = MULTI_BIN_STATE_TIMER_THEN_COUNT_NUMBER;
        mBins[binIndex].mTimer = 16;
        mStep = MULTI_DROP_BIN_STEP_NEXT_PLAYER;
    } else {
        mBins[binIndex].mVelocityY = -0x3000;
        StartDropRiseFromBin(binIndex);
    }
}

void MultiDropBinScene::AdvanceBinTimerThenStartCountNumber(s32 binIndex) {
    if (mBins[binIndex].mTimer != 0) {
        mBins[binIndex].mTimer--;
        return;
    }
    mBins[binIndex].mState = MULTI_BIN_STATE_CLEAR_ACTIVE;
    mBins[binIndex].mIsShown = 0;
    StartCountNumber(binIndex);
    WriteBinMarkerTiles(binIndex);
}

void MultiDropBinScene::AdvanceBinTimerThenFinishStep(s32 binIndex) {
    if (mBins[binIndex].mTimer != 0) {
        mBins[binIndex].mTimer--;
        return;
    }
    mBins[binIndex].mState = MULTI_BIN_STATE_CLEAR_ACTIVE;
    mBins[binIndex].mIsShown = 0;
    mStep = MULTI_DROP_BIN_STEP_NEXT_PLAYER;
}

void MultiDropBinScene::ClearBinActive(s32 binIndex) {
    mBins[binIndex].mIsActive = 0;
}

void MultiDropBinScene::DrawBinsAndCounts() {
    if (mState == MULTI_DROP_BIN_STATE_RANK_MESSAGE && mTimer == 0) {
        return;
    }
    for (s32 i = 0; i < 24; i++) {
        s32 drawLeft = mBins[i].mPosX >> 12;
        s32 drawTop = mBins[i].mPosY >> 12;
        s32 drawArg = (mState == MULTI_DROP_BIN_STATE_RANK_MESSAGE) ? (1) : (0);
        if (mBins[i].mState == MULTI_BIN_STATE_CLEAR_ACTIVE) {
            drawArg = 1;
        }
        if (mState != MULTI_DROP_BIN_STATE_RANK_MESSAGE) {
            if (mBins[i].mIsShown != 0) {
                DrawEntriesOnBoth(gDropBinClearEntryTable[0], drawLeft, drawTop, -1, drawArg);
            }
        } else if (mBins[i].mIsTouched == 0 && mBins[i].mDropCount != 0) {
            DrawNumberByDivision(drawLeft, drawTop, mBins[i].mDropCount, 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, 60);
        }
    }
}

void MultiDropBinScene::AddBinPuff(s32 binIndex) {
    for (s32 i = 0; i < 32; i++) {
        if (mBinPuffs[i].mIsActive == 0) {
            mBinPuffs[i].mIsActive = 1;
            mBinPuffs[i].mIsShown = 1;
            mBinPuffs[i].mPosX = mBins[binIndex].mPosX;
            mBinPuffs[i].mPosY = mBins[binIndex].mPosY;
            mBinPuffs[i].mImageShownFrames = 0;
            mBinPuffs[i].mImageIndex = 0;
            return;
        }
    }
}

void MultiDropBinScene::AdvanceBinPuffs() {
    for (s32 i = 0; i < 32; i++) {
        if (mBinPuffs[i].mIsActive != 0) {
            mBinPuffs[i].mImageShownFrames++;
            if (mBinPuffs[i].mImageShownFrames >= 4) {
                mBinPuffs[i].mImageShownFrames = 0;
                mBinPuffs[i].mImageIndex++;
                if (mBinPuffs[i].mImageIndex >= 6) {
                    mBinPuffs[i].mIsShown = 0;
                    mBinPuffs[i].mIsActive = 0;
                }
            }
        }
    }
}

void MultiDropBinScene::DrawBinPuffs() {
    for (s32 i = 0; i < 32; i++) {
        if (mBinPuffs[i].mIsShown != 0) {
            DrawEntriesOnBoth(gEntriesByImageIndex[mBinPuffs[i].mImageIndex], mBinPuffs[i].mPosX >> 12,
                              mBinPuffs[i].mPosY >> 12, -1, -1);
        }
    }
}

void MultiDropBinScene::StartCountNumber(s32 binIndex) {
    mCountNumbers[binIndex].mPosX = mBins[binIndex].mPosX;
    mCountNumbers[binIndex].mPosY = mBins[binIndex].mPosY;
    mCountNumbers[binIndex].mNumber = mBins[binIndex].mDropCount;
    mCountNumbers[binIndex].mPlayerIndex = mBins[binIndex].mPlayerIndex;
    mCountNumbers[binIndex].mIsActive = 1;
    mCountNumbers[binIndex].mTimer = 24;
}

void MultiDropBinScene::AdvanceCountNumbers() {
    for (s32 i = 0; i < 24; i++) {
        if (mCountNumbers[i].mIsActive != 0 && mCountNumbers[i].mTimer != 0) {
            mCountNumbers[i].mTimer--;
            if ((s16) mCountNumbers[i].mTimer <= 0) {
                mCountNumbers[i].mIsShown = 1;
            }
        }
    }
}

void MultiDropBinScene::DrawCountNumbers() {
    if (mState == MULTI_DROP_BIN_STATE_RANK_MESSAGE && mTimer == 0) {
        return;
    }
    for (s32 i = 0; i < 24; i++) {
        if (mCountNumbers[i].mIsShown != 0) {
            DrawNumberByDivision(mCountNumbers[i].mPosX >> 12, mCountNumbers[i].mPosY >> 12, mCountNumbers[i].mNumber,
                                 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, 60);
        }
    }
}

void MultiDropBinScene::DrawAlternatingEntryNearEnd() {
    if (mState != MULTI_DROP_BIN_STATE_RANK_MESSAGE) {
        return;
    }
    if (mTimer > 128) {
        return;
    }
    if (mTimer == 0) {
        return;
    }
    DrawAlternatingEntry(224, 160);
}

void MultiDropBinScene::ResetActorFlags() {
    mActors[0].mIsActive = 0;
    mActors[0].mIsShown = 1;
}

void MultiDropBinScene::InitActor() {
    mActors[0].mIsActive = 1;
    mActors[0].mState = MULTI_ACTOR_STATE_TIMER;
    mActors[0].mIsShown = 1;
    mActors[0].mTimer = 40;
    mActors[0].mImageShownFrames = 0;
    mActors[0].mImageIndex = 0;
    mActors[0].mSequenceIndex = 0;
    mActorPosX = 0x70000;
    mActorPosY = 0x8e000;
}

void MultiDropBinScene::AdvanceActor() {
    if (mActors[0].mIsActive == 0) {
        return;
    }
    (this->*gMultiActorStateAdvanceFuncs[mActors[0].mState])(0);
}

void MultiDropBinScene::AdvanceActorTimer(s32 actorIndex) {
    BOOL isCycleDone = mPlayerCycle.mTimer < 0;
    if (!isCycleDone) {
        return;
    }
    if (mActors[actorIndex].mTimer != 0) {
        mActors[actorIndex].mTimer--;
        if (mActors[actorIndex].mTimer == 24) {
            StartSound2(NCS_SE_MGT_COIN_WARIO_VO_0);
        }
        return;
    }
    mActors[actorIndex].mState = MULTI_ACTOR_STATE_SEQUENCE_THEN_CYCLE;
    mActors[actorIndex].mImageShownFrames = 0;
}

void MultiDropBinScene::AdvanceActorSequenceThenNextState(s32 actorIndex) {
    mActors[actorIndex].mImageShownFrames++;
    if (mActors[actorIndex].mImageShownFrames < gMultiActorSequenceFrameCounts[mActors[actorIndex].mSequenceIndex]) {
        return;
    }
    mActors[actorIndex].mImageShownFrames = 0;
    mActors[actorIndex].mSequenceIndex++;
    if (mActors[actorIndex].mSequenceIndex == MULTI_ACTOR_SEQUENCE_INDEX_OFFSET_TIMER) {
        mAlternatingOffsetTimer = 64;
    }
    if (mActors[actorIndex].mSequenceIndex == MULTI_ACTOR_SEQUENCE_INDEX_SPINNER_RISE) {
        StartSpinnerRise();
        StartSound2(NCS_SE_MGT_COIN_WARIO_PUNCH);
    }
    if (mActors[actorIndex].mSequenceIndex < MULTI_ACTOR_SEQUENCE_LENGTH) {
        mActors[actorIndex].mImageIndex = gMultiActorSequenceImages[mActors[actorIndex].mSequenceIndex];
        return;
    }
    mActors[actorIndex].mTimer = 180;
    mActors[actorIndex].mState = MULTI_ACTOR_STATE_CYCLE_THEN_TIMER;
    mActors[actorIndex].mSequenceIndex = 0;
    mActors[actorIndex].mImageShownFrames = 0;
    mState++;
}

void MultiDropBinScene::AdvanceActorCycleThenTimer(s32 actorIndex) {
    mActors[actorIndex].mImageShownFrames++;
    if (mActors[actorIndex].mImageShownFrames >= gMultiActorCycleFrameCounts[mActors[actorIndex].mSequenceIndex]) {
        mActors[actorIndex].mImageShownFrames = 0;
        mActors[actorIndex].mSequenceIndex++;
        mActors[actorIndex].mSequenceIndex &= MULTI_ACTOR_CYCLE_SEQUENCE_MASK;
    }
    mActors[actorIndex].mImageIndex = gMultiActorCycleImages[mActors[actorIndex].mSequenceIndex];
    if (mState >= MULTI_DROP_BIN_STATE_BLANK_BIN_TILES) {
        return;
    }
    if (mActors[actorIndex].mTimer != 0) {
        mActors[actorIndex].mTimer--;
        return;
    }
    mActors[actorIndex].mState = MULTI_ACTOR_STATE_CLEAR_IMAGE_INDEX;
    mActors[actorIndex].mSequenceIndex = 0;
    mActors[actorIndex].mImageShownFrames = 0;
    mActors[actorIndex].mTimer = 0;
}

void MultiDropBinScene::ClearActorImageIndex(s32 actorIndex) {
    mActors[actorIndex].mImageIndex = 0;
}

void MultiDropBinScene::AdvanceActorSequenceAndUnblock(s32 actorIndex) {
    mActors[actorIndex].mImageShownFrames++;
    if (mActors[actorIndex].mImageShownFrames < gMultiActorUnblockFrameCounts[mActors[actorIndex].mSequenceIndex]) {
        return;
    }
    mActors[actorIndex].mImageShownFrames = 0;
    mActors[actorIndex].mSequenceIndex++;
    if (mActors[actorIndex].mSequenceIndex >= MULTI_ACTOR_UNBLOCK_SEQUENCE_LENGTH) {
        if (mState == MULTI_DROP_BIN_STATE_RANK_MESSAGE) {
            mActors[actorIndex].mSequenceIndex = MULTI_ACTOR_UNBLOCK_SEQUENCE_LOOP_START;
            return;
        }
        mActors[actorIndex].mState = MULTI_ACTOR_STATE_CLEAR_IMAGE_INDEX;
        mActors[actorIndex].mSequenceIndex = 0;
        mActors[actorIndex].mImageShownFrames = 0;
        mActors[actorIndex].mTimer = 0;
        mIsActorCycleBlocked = 0;
    } else {
        mActors[actorIndex].mImageIndex = gMultiActorUnblockImages[mActors[actorIndex].mSequenceIndex];
    }
}

void MultiDropBinScene::DrawRemainingCountAndActor() {
    if (mIsRemainingCountShown != 0) {
        s32 countDrawLeft = 144;
        if (gRegionCode == REGION_CODE_U) {
            countDrawLeft += 38;
        }
        DrawNumberByDivision(countDrawLeft, 88, mFilledBinsRemaining, 1, -1, -1, 0);
    }
    if (mActors[0].mIsShown == 0) {
        return;
    }
    DrawEntriesOnUpper(gDropBinActorImageEntries[mActors[0].mImageIndex], mActorPosX >> 12, mActorPosY >> 12, -1, -1);
}

void MultiDropBinScene::StartActorCycleUnlessBlocked() {
    if (mIsActorCycleBlocked != 0) {
        return;
    }
    if (mActors[0].mState == MULTI_ACTOR_STATE_CYCLE_THEN_TIMER) {
        mActors[0].mTimer = 60;
        return;
    }
    mActors[0].mTimer = 60;
    mActors[0].mState = MULTI_ACTOR_STATE_CYCLE_THEN_TIMER;
    mActors[0].mSequenceIndex = 0;
    mActors[0].mImageShownFrames = 0;
}

void MultiDropBinScene::StartActorSequenceAndBlock() {
    mActors[0].mState = MULTI_ACTOR_STATE_SEQUENCE_AND_UNBLOCK;
    mActors[0].mSequenceIndex = 0;
    mActors[0].mImageShownFrames = 0;
    mIsActorCycleBlocked = 1;
}

void MultiDropBinScene::ClearSpinnerActiveAndShown() {
    mSpinnerBlock.mSpinners[0].mIsActive = 0;
    mSpinnerBlock.mSpinners[0].mIsShown = 0;
}

void MultiDropBinScene::InitSpinner() {
    mSpinnerBlock.mSpinners[0].mIsActive = 1;
    mSpinnerBlock.mSpinners[0].mIsShown = 1;
    mSpinnerBlock.mSpinners[0].mImageIndex = 0;
    mSpinnerBlock.mSpinners[0].mState = MULTI_SPINNER_STATE_NOP;
    mSpinnerBlock.mSpinners[0].mAngle = 0;
    mSpinnerBlock.mSpinners[0].mPosX = 0x97000;
    mSpinnerBlock.mSpinners[0].mPosY = -0x46000;
}

void MultiDropBinScene::AdvanceSpinner() {
    if (mSpinnerBlock.mSpinners[0].mIsActive == 0) {
        return;
    }
    (this->*gMultiSpinnerStateAdvanceFuncs[mSpinnerBlock.mSpinners[0].mState])(0);
}

void MultiDropBinScene::NopSpinnerStateHandler(s32 spinnerIndex) {}

void MultiDropBinScene::StartSpinnerRise() {
    mSpinnerBlock.mSpinners[0].mState = MULTI_SPINNER_STATE_RISE;
    mSpinnerBlock.mSpinners[0].mImageIndex = 1;
    mSpinnerBlock.mSpinners[0].mVelocityX = 0;
    mSpinnerBlock.mSpinners[0].mVelocityY = -0x4000;
}

void MultiDropBinScene::AdvanceSpinnerRise(s32 spinnerIndex) {
    mSpinnerBlock.mSpinners[spinnerIndex].mPosY += mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY;
    mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY -= 256;
    mSpinnerBlock.mSpinners[spinnerIndex].mAngle += 0x400;
    if ((mSpinnerBlock.mSpinners[spinnerIndex].mPosY >> 12) > -240) {
        return;
    }
    mSpinnerBlock.mSpinners[spinnerIndex].mPosY = -0xf0000;
    mSpinnerBlock.mSpinners[spinnerIndex].mState = MULTI_SPINNER_STATE_TIMER_THEN_FALL;
    mSpinnerBlock.mSpinners[spinnerIndex].mTimer = 48;
}

void MultiDropBinScene::AdvanceSpinnerTimerThenFall(s32 spinnerIndex) {
    if (mSpinnerBlock.mSpinners[spinnerIndex].mTimer != 0) {
        mSpinnerBlock.mSpinners[spinnerIndex].mTimer--;
        return;
    }
    mSpinnerBlock.mSpinners[spinnerIndex].mState = MULTI_SPINNER_STATE_FALL;
    mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY = 0;
    mSpinnerBlock.mSpinners[spinnerIndex].mLandingsRemaining = 1;
    mSpinnerBlock.mSpinners[spinnerIndex].mCurrentRow = 0;
    InitDrops();
}

void MultiDropBinScene::AdvanceSpinnerFall(s32 spinnerIndex) {
    mSpinnerBlock.mSpinners[spinnerIndex].mPosX += mSpinnerBlock.mSpinners[spinnerIndex].mVelocityX;
    mSpinnerBlock.mSpinners[spinnerIndex].mPosY += mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY;
    mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY += 0x400;
    if (mSpinnerBlock.mSpinners[spinnerIndex].mVelocityX > 0) {
        mSpinnerBlock.mSpinners[spinnerIndex].mAngle += 0x400;
    } else {
        mSpinnerBlock.mSpinners[spinnerIndex].mAngle -= 0x400;
    }
    s32 pixelTop = mSpinnerBlock.mSpinners[spinnerIndex].mPosY >> 12;
    s32 rowIndex = mSpinnerBlock.mSpinners[spinnerIndex].mCurrentRow;
    if (rowIndex >= 6) {
        if (pixelTop >= 208) {
            mSpinnerBlock.mSpinners[spinnerIndex].mIsShown = 0;
            mSpinnerBlock.mSpinners[spinnerIndex].mIsActive = 0;
        }
        return;
    }
    if (mSpinnerBlock.mSpinners[spinnerIndex].mLandingsRemaining != 0) {
        if (pixelTop < gMultiSpinnerRowY[rowIndex] - gMultiSpinnerRowExtent[rowIndex]) {
            return;
        }
        mSpinnerBlock.mSpinners[spinnerIndex].mVelocityX =
            gMultiSpinnerVelocityChoicesX[((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 2 >> 15];
        mSpinnerBlock.mSpinners[spinnerIndex].mVelocityY = -0x3000;
        mSpinnerBlock.mSpinners[spinnerIndex].mLandingsRemaining--;
        StartSoundWithPanFromFixedX(NCS_SE_MGT_COIN_PUNCH, mSpinnerBlock.mSpinners[spinnerIndex].mPosX);
        if (mSpinnerBlock.mSpinners[spinnerIndex].mLandingsRemaining == 0) {
            mSpinnerBlock.mSpinners[spinnerIndex].mCurrentRow++;
        }
    } else {
        mSpinnerBlock.mSpinners[spinnerIndex].mLandingsRemaining = 1;
    }
}

void MultiDropBinScene::DrawSpinner() {
    if (mSpinnerBlock.mSpinners[0].mIsShown == 0) {
        return;
    }
    s32 drawLeft = mSpinnerBlock.mSpinners[0].mPosX >> 12;
    s32 drawTop = mSpinnerBlock.mSpinners[0].mPosY >> 12;
    s32 imageIndex = mSpinnerBlock.mSpinners[0].mImageIndex;
    s32 rotationMatrix[4];
    WriteScaledRotationMatrix(rotationMatrix, mSpinnerBlock.mSpinners[0].mAngle, 0x1000);
    DrawMatrixEntryOnBothPaletteOnly(gSpinnerImageEntries[imageIndex], drawLeft, drawTop, -1, rotationMatrix);
}

void MultiDropBinScene::ClearPenalties() {
    for (s32 i = 0; i < 16; i++) {
        mPenalties[i].mIsActive = 0;
        mPenalties[i].mIsShown = 0;
    }
}

void MultiDropBinScene::AddPenalty(s32 leftPos, s32 topPos, s32 playerIndex) {
    for (s32 i = 0; i < 16; i++) {
        if (mPenalties[i].mIsActive == 0) {
            mPenalties[i].mIsActive = 1;
            mPenalties[i].mIsShown = 1;
            mPenalties[i].mPosX = leftPos;
            mPenalties[i].mPosY = topPos;
            mPenalties[i].mUnk_08 = -4096;
            mPenalties[i].mPlayerIndex = playerIndex;
            mPenalties[i].mTimer = 16;
            mPenalties[i].mState = PENALTY_STATE_FIRST_TIMER;
            mPenalties[i].mRemovalsRemaining = PENALTY_REMOVAL_COUNT;
            mPenalties[i].mRemoveFrames = 0;
            return;
        }
    }
}

void MultiDropBinScene::AdvancePenalties() {
    for (s32 i = 0; i < 16; i++) {
        if (mPenalties[i].mIsActive != 0) {
            if (mPenalties[i].mState == PENALTY_STATE_FIRST_TIMER) {
                mPenalties[i].mTimer--;
                if ((s16) mPenalties[i].mTimer <= 0) {
                    mPenalties[i].mTimer = 48;
                    mPenalties[i].mState++;
                }
            } else if (mPenalties[i].mState == PENALTY_STATE_SECOND_TIMER) {
                mPenalties[i].mTimer--;
                if ((s16) mPenalties[i].mTimer <= 0) {
                    mPenalties[i].mTimer = 0;
                    mPenalties[i].mState++;
                }
            } else if (mPenalties[i].mRemovalsRemaining != 0) {
                mPenalties[i].mRemoveFrames++;
                if (mPenalties[i].mRemoveFrames >= 8) {
                    mPenalties[i].mRemovalsRemaining--;
                    RemoveFromCounterIfLive(mPenalties[i].mPlayerIndex, 1);
                    mPenalties[i].mRemoveFrames = 0;
                }
            } else {
                mPenalties[i].mIsActive = 0;
                mPenalties[i].mIsShown = 0;
            }
        }
    }
}

void MultiDropBinScene::DrawPenalties() {
    for (s32 i = 0; i < 16; i++) {
        if (mPenalties[i].mIsShown != 0) {
            s32 drawLeft = mPenalties[i].mPosX >> 12;
            s32 drawTop = mPenalties[i].mPosY >> 12;
            u8 playerIndex = mPenalties[i].mPlayerIndex;
            DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[playerIndex + 14], drawLeft - 8, drawTop, NULL);
            s32 imageBlockOffset;
            switch (playerIndex) {
                case 0:
                    imageBlockOffset = 20;
                    break;
                case 1:
                    imageBlockOffset = 80;
                    break;
                case 2:
                    imageBlockOffset = 0;
                    break;
                case 3:
                    imageBlockOffset = 40;
                    break;
                default:
                    imageBlockOffset = 60;
                    break;
            }
            DrawMatrixEntryOnLowerAsIs(gMultiDigitGlyphEntryLists[imageBlockOffset + 2], drawLeft + 8, drawTop, NULL);
        }
    }
}

void MultiDropBinScene::ClearButtons() {
    for (s32 i = 0; i < 4; i++) {
        mButtons[i].mIsEnabled = 0;
        mButtons[i].mIsShown = 0;
        gSubDispcntFlags = gSubDispcntFlags & ~1;
    }
    mButtonTouchCount = 0;
}

void MultiDropBinScene::ShowButtons() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mButtons[i].mIsEnabled = 1;
            mButtons[i].mIsShown = 1;
            mButtons[i].mIsTouched = 0;
            mButtons[i].mPosX = 224;
            if (gRegionCode == REGION_CODE_U) {
                mButtons[i].mPosX -= 16;
            }
            mButtons[i].mPosY = 16;
            if (i == gOwnParticipantIndex) {
                gSubDispcntFlags = gSubDispcntFlags | 1;
            }
        }
    }
}

void MultiDropBinScene::AdvanceButtons() {
    for (s32 i = 0; i < 4; i++) {
        if (mButtons[i].mIsEnabled != 0) {
            if (mButtons[i].mIsTouched == 0) {
                if (mButtons[i].mIsEnabled != 0 && mCurrentPlayer == i &&
                    mState == MULTI_DROP_BIN_STATE_UNTIL_ALL_TOUCHED && mStep == MULTI_DROP_BIN_STEP_WAIT_FOR_TOUCH) {
                    BOOL isPressed = FALSE;
                    if (gTouchRecords[mCurrentPlayer].mDown != 0 && gTouchRecords[mCurrentPlayer].mDownChanged != 0) {
                        isPressed = TRUE;
                    }
                    if (isPressed) {
                        s32 boxHalfWidth = 24;
                        if (gRegionCode == REGION_CODE_U) {
                            boxHalfWidth += 16;
                        }
                        s32 touchOffsetLeft = gTouchRecords[mCurrentPlayer].mX - mButtons[i].mPosX;
                        s32 touchOffsetTop = gTouchRecords[mCurrentPlayer].mY - mButtons[i].mPosY;
                        if (touchOffsetLeft > -boxHalfWidth && touchOffsetLeft < boxHalfWidth && touchOffsetTop > -12 &&
                            touchOffsetTop < 12) {
                            mButtonTouchCount++;
                            mCounterGroup.StopEntryBlinking(mCurrentPlayer);
                            RemoveButtonsOfKind(mCurrentPlayer + 28);
                            if (mButtonTouchCount < gPresentParticipantCount) {
                                OpenButton(TOUCH_BUTTON_KIND_PLAYER_PASS, 128, 80, 0, -1, 16);
                            }
                            mStep = MULTI_DROP_BIN_STEP_TOUCHED_UNTIL_DONE;
                            mButtons[i].mIsTouched++;
                            mButtons[i].mTouchedFrames = 0;
                        }
                    }
                }
            } else {
                mButtons[i].mTouchedFrames++;
                if (mButtons[i].mTouchedFrames >= 96) {
                    mButtons[i].mTouchedFrames = 0;
                    mButtons[i].mIsTouched = 0;
                    mButtons[i].mIsEnabled = 0;
                    mButtons[i].mIsShown = 0;
                    RemoveButtonsOfKind(21);
                    if (i == gOwnParticipantIndex) {
                        gSubDispcntFlags = gSubDispcntFlags & ~1;
                    }
                    mStep = MULTI_DROP_BIN_STEP_NEXT_PLAYER;
                }
            }
        }
    }
}

void MultiDropBinScene::RefreshLocalButtonFlag() {
    u8 localPlayer = gOwnParticipantIndex;
    if (mButtons[localPlayer].mIsEnabled == 0) {
        return;
    }
    if (localPlayer != mCurrentPlayer) {
        gSubDispcntFlags = gSubDispcntFlags & ~1;
    } else {
        gSubDispcntFlags = gSubDispcntFlags | 1;
    }
}

s32 MultiDropBinScene::NopAlwaysZero() {
    return 0;
}

void MultiDropBinScene::ResetCurrentPlayer() {
    mCurrentPlayer = mFirstPlayer;
    mStep = MULTI_DROP_BIN_STEP_WAIT_FOR_TOUCH;
}

void MultiDropBinScene::AdvanceNextPlayerAfterStepFrames() {
    if (mState != MULTI_DROP_BIN_STATE_UNTIL_ALL_TOUCHED) {
        return;
    }
    if (mStep == MULTI_DROP_BIN_STEP_TOUCHED_UNTIL_DONE) {
        mStepFrames = 0;
    }
    if (mStep != MULTI_DROP_BIN_STEP_NEXT_PLAYER) {
        return;
    }
    if (mStepFrames < 32) {
        mStepFrames++;
        return;
    }
    mStep = MULTI_DROP_BIN_STEP_WAIT_FOR_TOUCH;
    HideTouchMarker(mCurrentPlayer);
    do {
        mCurrentPlayer++;
        if (mCurrentPlayer >= 4) {
            mCurrentPlayer = 0;
        }
    } while ((gParticipantFlags[mCurrentPlayer] & 2) == 0);
    mCounterGroup.StartEntryBlinking(mCurrentPlayer);
    OpenButton(mCurrentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 80, 0, -1, 4);
}

void MultiDropBinScene::ClearTouchMarkers() {
    for (s32 i = 0; i < 4; i++) {
        mTouchMarkers[i].mIsEnabled = 0;
        mTouchMarkers[i].mIsShown = 0;
    }
}

void MultiDropBinScene::EnableTouchMarkers() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mTouchMarkers[i].mIsEnabled = 1;
        }
    }
}

void MultiDropBinScene::DrawTouchMarkers() {
    for (s32 i = 0; i < 4; i++) {
        if (mTouchMarkers[i].mIsShown != 0 && i != gOwnParticipantIndex) {
            DrawEntriesOnLower(gMarkerEntryTables[i], mTouchMarkers[i].mPosX, mTouchMarkers[i].mPosY, -1, -1);
        }
    }
}

void MultiDropBinScene::ShowTouchMarkerAtTouch(s32 markerIndex) {
    mTouchMarkers[markerIndex].mIsShown = 1;
    mTouchMarkers[markerIndex].mPosX = gTouchRecords[mCurrentPlayer].mX;
    mTouchMarkers[markerIndex].mPosY = gTouchRecords[mCurrentPlayer].mY;
    mTouchMarkers[markerIndex].mPosY -= 24;
}

void MultiDropBinScene::HideTouchMarker(s32 markerIndex) {
    mTouchMarkers[markerIndex].mIsShown = 0;
}

void MultiDropBinScene::WriteBinTiles(s32 binIndex) {
    s32 pixelLeft = mBins[binIndex].mPosX >> 12;
    s32 pixelTop = mBins[binIndex].mPosY >> 12;
    u8 imageIndex = mBins[binIndex].mImageIndex;
    u16 firstTile = 0xe380 + imageIndex * 4;
    if (imageIndex == 9) {
        firstTile = 512;
    }
    u32 screenOffset = (u16) ((pixelLeft >> 3) - 2 + ((pixelTop >> 3) - 2 << 5)) * 2;
    for (s32 i = 0; i < 4; i++) {
        u16 *screenRow = (u16 *) ((u8 *) (SUB_BG2_SCR_U16() + i * 32) + screenOffset);
        u16 tileValue = firstTile + i * 32;
        for (s32 j = 0; j < 4; j++) {
            if (firstTile == 512) {
                tileValue = firstTile;
            }
            MIi_CpuClear16(tileValue, screenRow, 2);
            screenRow++;
            tileValue++;
        }
    }
}

void MultiDropBinScene::WriteBinMarkerTiles(s32 binIndex) {
    s32 tileColumn;
    u16 *screenRow;
    s32 markerTile;
    u16 tileOffset;
    u16 tileValue;
    s32 tileRow;
    s32 i;
    s32 j;
    markerTile = gBinMarkerTileByPlayer[mBins[binIndex].mPlayerIndex];
    tileColumn = mBins[binIndex].mPosX >> 15;
    tileRow = mBins[binIndex].mPosY >> 15;
    tileOffset = (tileColumn - 2 + ((tileRow - 2) << 5));
    for (i = 0; i < 4; i++) {
        screenRow = SUB_BG2_SCR_U16() + i * 32 + tileOffset;
        tileValue = i * 32 + markerTile;
        for (j = 0; j < 4; j++) {
            MIi_CpuClear16(tileValue, screenRow, 2);
            screenRow++;
            tileValue++;
        }
    }
}

void MultiDropBinScene::AdvanceTimerAndAlternatingOffset() {
    if (mAlternatingOffsetTimer == 0) {
        return;
    }
    mAlternatingOffsetTimer--;
    s32 timerValue = mAlternatingOffsetTimer;
    s32 offsetAmount;
    if (timerValue == 0) {
        offsetAmount = 0;
    } else {
        s32 bitShift;
        if (timerValue >= 48) {
            offsetAmount = 2;
            bitShift = 3;
        } else if (timerValue >= 32) {
            offsetAmount = 1;
            bitShift = 3;
        } else {
            offsetAmount = 1;
            bitShift = 2;
        }
        if (((timerValue >> bitShift) & 1) == 0) {
            offsetAmount = -offsetAmount;
        }
    }
    SetMainBg3Scroll(0, offsetAmount);
}

