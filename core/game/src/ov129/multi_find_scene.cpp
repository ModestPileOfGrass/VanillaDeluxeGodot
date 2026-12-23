#include "autoload_2/sine_table.h"
#include "ov129/multi_find_scene.h"
#include "main/course_table.h"
#include "ov129/multi_jump_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/live_pool.h"
#include "ov129/entries_and_counters.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "registers.h"
#include "main/connection_callback_queue.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/view_bounds_checks.h"
#include "main/textured_strip.h"
#include "main/emitter_managers.h"
#include "main/common.h"
#include "heap_block_free_and_resize.h"
#include "model_draw_state.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "ov129/multi_lives_indicator_icon_entries.h"
#include "ov129/multi_lives_scene.h"
#include "ov129/player_counter_tally.h"
#include "ov129/multi_character.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov127/common.h"
#include "ov129/pen_markers.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "ov127/matrix_entry.h"
#include "ov127/upper_entry_records.h"
#include "ov127/entries_by_kind_and_rising_gain_entries.h"
#include "ov127/curtain_entries.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/minigames_text_screen.h"
#include "ov129/live_scene.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov130/common.h"
#include "interrupt_control.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "dma_copy_fill_wait_5.h"

#define MULTI_FIND_STATE_START_CURTAINS 0
#define MULTI_FIND_STATE_PLACE_PIECES 1
#define MULTI_FIND_STATE_ADVANCE_PIECES 2
#define MULTI_FIND_STATE_RESULT 3
#define MULTI_FIND_WINDOW_STATE_RESET 0
#define MULTI_FIND_WINDOW_STATE_GROW 1
#define MULTI_FIND_PENALTY_POPUP_STEP_RISE 0
#define MULTI_FIND_CORRECT_POPUP_STEP_RISE 0
#define MULTI_FIND_CORRECT_POPUP_STEP_TIMER 1

enum {
    HANDLER_ADVANCE_PIECE_BLINK,
    HANDLER_ADVANCE_CURTAIN_MOVE_STEP,
    HANDLER_ADVANCE_MOVE_AT_RANDOM_ANGLE,
    HANDLER_DISABLE_CIRCLE_WINDOW,
    HANDLER_ADVANCE_CURTAIN_BACK_TO_CENTER,
    HANDLER_ADVANCE_MOVE_AND_REFLECT,
    HANDLER_CLEAR_PIECE_VELOCITY,
    HANDLER_ADVANCE_MOVE_VERTICAL,
    HANDLER_START_CURTAIN_SLIDE,
    HANDLER_ADVANCE_MOVE_HORIZONTAL,
    HANDLER_ADVANCE_MOVE_SIDE_TO_SIDE,
};

extern u8 gMultiLayoutStylesLevelTwo[12];

static inline BOOL IsTouchDownAndChanged(s32 participantIndex) {
    if (gTouchRecords[participantIndex].mDown != 0 && gTouchRecords[participantIndex].mDownChanged != 0) {
        return TRUE;
    }
    return FALSE;
}

static inline void StartFirstFreeSlotAtPosCopy(LivePool *livePool, PlaneVector *startPos, s16 playerIndex) {
    PlaneVector startPosCopy = *startPos;
    livePool->StartFirstFreeSlotAtPos(&startPosCopy, playerIndex);
}

u16 gMultiPatternPieceCountsLevelOne[10] = {0x19, 0x30, 0x50, 0x30, 0x64, 0x3c, 0x50, 0x50, 0x64, 0x64};
u16 gMultiPatternPieceCountsLevelTwo[10] = {0x50, 0x64, 0x50, 0x50, 0x64, 0x50, 0x6e, 0x50, 0x6e, 0x5a};
MultiFindSceneVoidNoArgFn gMultiFindStateAdvanceFuncs[4] = {
    &MultiFindScene::AdvanceStartTimerThenStartCurtains, &MultiFindScene::PlacePiecesAndAdvanceCurtains,
    &MultiFindScene::AdvanceSecondsPiecesTouchAndPopups, MultiFindScene::AdvanceResultStateFunc()};
u8 gMultiLayoutStylesLevelTwo[12];
const s32 gMultiFixedAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
u8 gMultiTargetFirstFlagsLevelTwo[12] = {1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const s32 gMultiKindAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
u8 gMultiLayoutStylesLevelOne[12] = {4, 3, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0};
const s32 gMultiVerticalSpeeds[4] = {0xe00, 0xe00, 0xe00, 0xe00};
s32 gMultiFindSceneArchiveSlotList[2] = {0x17, 0x2f};
u8 gMultiPatternPieceStatesLevelOne[12] = {0, 0, 0, 3, 0, 2, 0, 2, 0, 0, 0, 0};
u8 gMultiPatternPieceStatesLevelTwo[12] = {0, 0, 0, 2, 0, 6, 0, 7, 0, 7, 0, 0};
const s32 gMultiSideVelocityLimits[4] = {0x1000, 0xc00, 0x800, 0xe00};
const s32 gMultiSideVelocityChanges[4] = {0xc0, 0x80, 0x40, 0xa0};
KindTableRecord gMultiFindSceneRecord = {{CreateMultiFindScene, 0x180, 0x180}, 1, 0xa, gMultiFindSceneArchiveSlotList};
u8 gMultiTargetKindTable[32] = {0, 3, 1, 2, 0, 3, 1, 2, 3, 0, 2, 0, 3, 1, 2, 0,
                                1, 3, 2, 1, 3, 1, 2, 1, 0, 1, 2, 1, 1, 0, 0, 0};
u8 *gMultiLayoutStylesByLevel[3] = {gMultiLayoutStylesLevelZero, gMultiLayoutStylesLevelOne,
                                    gMultiLayoutStylesLevelTwo};
u16 gMultiTargetKindTileIndices[4] = {0x308, 0x300, 0x318, 0x310};
u8 gMultiPatternPieceStatesLevelZero[8] = {0, 0, 0, 0, 3, 0, 4, 0};
const s32 gMultiReflectSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
u16 *gMultiPatternPieceCountsByLevel[3] = {gMultiPatternPieceCountsLevelZero, gMultiPatternPieceCountsLevelOne,
                                           gMultiPatternPieceCountsLevelTwo};
u16 gMultiPatternPieceCountsLevelZero[8] = {4, 0x10, 0x19, 0x30, 0x30, 0x3c, 0x30, 0};
u8 gMultiTargetFirstFlagsLevelZero[8] = {0, 0, 0, 0, 0, 1, 0, 0};
MultiFindSceneIndexFn gMultiFindPieceStateAdvanceFuncs[10] = {
    &MultiFindScene::EnterMovementByPattern,
    MultiFindScene::HandlerFor(HANDLER_CLEAR_PIECE_VELOCITY),
    &MultiFindScene::AdvanceMoveAtFixedAngle,
    &MultiFindScene::AdvanceMoveAtKindAngle,
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_MOVE_VERTICAL),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_MOVE_HORIZONTAL),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_MOVE_AT_RANDOM_ANGLE),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_MOVE_SIDE_TO_SIDE),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_MOVE_AND_REFLECT),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_PIECE_BLINK)};
u8 gMultiLayoutStylesLevelZero[8] = {1, 2, 4, 3, 3, 0, 3, 0};
MultiFindSceneIndexFn gMultiFindCurtainStateAdvanceFuncs[3] = {
    MultiFindScene::HandlerFor(HANDLER_START_CURTAIN_SLIDE),
    MultiFindScene::HandlerFor(HANDLER_ADVANCE_CURTAIN_MOVE_STEP), &MultiFindScene::AdvanceCurtainToCenterTimed};
u8 gMultiTargetFirstFlagsLevelOne[12] = {0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0};
MultiFindSceneIndexFn gMultiCurtainMoveStepAdvanceFuncs[2] = {
    &MultiFindScene::AdvanceCurtainToEdge, MultiFindScene::HandlerFor(HANDLER_ADVANCE_CURTAIN_BACK_TO_CENTER)};
const s32 gMultiHorizontalSpeeds[4] = {0xe00, 0xe00, 0xe00, 0xe00};
const s32 gMultiRandomAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
const s32 gMultiSideStartVelocitiesY[4] = {-0xe00, 0xa00, 0x800, 0xc00};
inline MultiFindSceneIndexFn MultiFindScene::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_MOVE_SIDE_TO_SIDE        ? &MultiFindScene::AdvanceMoveSideToSide
           : use == HANDLER_ADVANCE_MOVE_HORIZONTAL        ? &MultiFindScene::AdvanceMoveHorizontal
           : use == HANDLER_START_CURTAIN_SLIDE            ? &MultiFindScene::StartCurtainSlide
           : use == HANDLER_ADVANCE_MOVE_VERTICAL          ? &MultiFindScene::AdvanceMoveVertical
           : use == HANDLER_CLEAR_PIECE_VELOCITY           ? &MultiFindScene::ClearPieceVelocity
           : use == HANDLER_ADVANCE_MOVE_AND_REFLECT       ? &MultiFindScene::AdvanceMoveAndReflect
           : use == HANDLER_ADVANCE_CURTAIN_BACK_TO_CENTER ? &MultiFindScene::AdvanceCurtainBackToCenter
           : use == HANDLER_DISABLE_CIRCLE_WINDOW          ? &MultiFindScene::DisableCircleWindow
           : use == HANDLER_ADVANCE_MOVE_AT_RANDOM_ANGLE   ? &MultiFindScene::AdvanceMoveAtRandomAngle
           : use == HANDLER_ADVANCE_PIECE_BLINK            ? &MultiFindScene::AdvancePieceBlink
                                                           : &MultiFindScene::AdvanceCurtainMoveStep;
}
const s32 gMultiCurtainStartXs[2] = {-0x40, 0x140};
MultiFindSceneIndexFn gMultiFindWindowStateAdvanceFuncs[3] = {
    &MultiFindScene::ResetCircleWindowStartValue, &MultiFindScene::GrowCircleWindow,
    MultiFindScene::HandlerFor(HANDLER_DISABLE_CIRCLE_WINDOW)};
inline MultiFindSceneVoidNoArgFn MultiFindScene::AdvanceResultStateFunc() {
    return &MultiFindScene::AdvanceResultState;
}
const u16 gMultiCorrectSoundIdsByTier[4] = {0x4b, 0x4c, 0x4d, 0};
u8 *gMultiPatternPieceStatesByLevel[3] = {gMultiPatternPieceStatesLevelZero, gMultiPatternPieceStatesLevelOne,
                                          gMultiPatternPieceStatesLevelTwo};
u8 *gMultiTargetFirstFlagsByLevel[3] = {gMultiTargetFirstFlagsLevelZero, gMultiTargetFirstFlagsLevelOne,
                                        gMultiTargetFirstFlagsLevelTwo};
MultiFindCounterAddToken::MultiFindCounterAddToken() {}

MultiFindCounterRemoveToken::MultiFindCounterRemoveToken() {}

Process *CreateMultiFindScene(void) {
    return new MultiFindScene();
}

s32 MultiFindScene::TryInitOnCreate() {
    void *bg3Chars = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NCG_BIN);
    if (bg3Chars == NULL) {
        return 0;
    }
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1218;
    UncompressToHalfwords(bg3Chars, G2_GetBG3CharPtr());
    void *bg3Palette = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NCL_BIN);
    GX_LoadBGPltt(bg3Palette, 96, 416);
    FreeBlockIfNotNull(bg3Palette);
    void *bg3Screen = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NSC_BIN);
    GX_LoadBG3Scr(bg3Screen, 0, 2048);
    FreeBlockIfNotNull(bg3Screen);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1410;
    void *bg2Chars = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCG_BIN);
    UncompressToHalfwords(bg2Chars, BG2_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(bg2Chars);
    void *bg2Palette = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GX_LoadBGPltt(bg2Palette, 64, 32);
    FreeBlockIfNotNull(bg2Palette);
    MIi_CpuClear16(0x23e1, G2_GetBG2ScrPtr(), 2048);
    void *objChars = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_LUIGI_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_LUIGI_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 256);
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1210;
    void *subBg2Chars = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCG_BIN);
    UncompressToHalfwords(subBg2Chars, SUB_BG2_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(subBg2Chars);
    void *subBg2Palette = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GXS_LoadBGPltt(subBg2Palette, 480, 32);
    FreeBlockIfNotNull(subBg2Palette);
    void *subBg2Screen = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NSC_BIN);
    GXS_LoadBG2Scr(subBg2Screen, 0, 2048);
    FreeBlockIfNotNull(subBg2Screen);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1410;
    void *subBg3Screen = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN);
    MIi_CpuClear16(0xf3e1, G2S_GetBG3ScrPtr(), 2048);
    FreeBlockIfNotNull(subBg3Screen);
    UncompressToHalfwords(objChars, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPalette, 0, 256);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    ResetRoundState();
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    mEntriesAndCounters.mIsSigned = 1;
    mPatternIndex = 255;
    RefreshPatternIndex();
    mState = MULTI_FIND_STATE_START_CURTAINS;
    FreeBlockIfNotNull(bg3Chars);
    SetScreenGap(48);
    mSecondsRemaining = 30;
    mSecondFrames = 0;
    mCounterAddTokenPool.InitSlots(mCounterAddTokens, 48, 4);
    mCounterRemoveTokenPool.InitSlots(mCounterRemoveTokens, 48, 4);
    gSlideSpeedPerCall = 8;
    return 1;
}

s32 MultiFindScene::AdvanceOnExecute() {
    (this->*gMultiFindStateAdvanceFuncs[mState])();
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mCounterAddTokenPool.UpdateLiveItems();
    mCounterRemoveTokenPool.UpdateLiveItems();
    return 1;
}

s32 MultiFindScene::DrawObject() {
    NopBeforeDraw();
    mCounterAddTokenPool.DrawLiveItems();
    mCounterRemoveTokenPool.DrawLiveItems();
    DrawCurtains();
    mEntriesAndCounters.DrawEntriesAndCounters();
    DrawTargetKind();
    DrawSecondsRemaining();
    DrawPieces();
    return 1;
}

void MultiFindScene::ResetForStartCode(s32 startCode) {
    if (mIsCorrect != 0) {
        mRoundIndex++;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
    }
    RemoveButtonsOfKind(47);
    ResetRoundState();
    RefreshPatternIndex();
    mState = MULTI_FIND_STATE_START_CURTAINS;
    mStartTimer = 2;
    gMainDispcntFlags |= 4;
    gSubDispcntFlags &= ~4;
}

void MultiFindScene::AdvanceStartTimerThenStartCurtains() {
    if (mStartTimer != 0) {
        mStartTimer--;
        return;
    }
    StartCurtains();
    mState = MULTI_FIND_STATE_PLACE_PIECES;
    RefreshTargetKindAndTiles();
}

void MultiFindScene::PlacePiecesAndAdvanceCurtains() {
    PlaceNextPiece();
    if (!AdvanceCurtains()) {
        return;
    }
    if (mIsLayoutReady != 0) {
        mState = MULTI_FIND_STATE_ADVANCE_PIECES;
        mUnk_1387 = 0;
    }
}

void MultiFindScene::AdvanceSecondsPiecesTouchAndPopups() {
    AdvanceSecondsRemaining();
    if (mSecondsRemaining == 0) {
        return;
    }
    AdvancePieces();
    AdvancePieceTouch();
    AdvancePenaltyPopups();
    AdvanceTouchLockouts();
}

void MultiFindScene::AdvanceResultState() {
    AdvanceTouchLockouts();
    AdvanceCircleWindow();
    AdvancePenaltyPopups();
    AdvanceCorrectPopup();
    s32 blinkingCount = 0;
    for (s32 i = 0; i < 120; i++) {
        if (mIsActive[i] != 0 && mPieceState[i] == 9) {
            blinkingCount++;
            (this->*gMultiFindPieceStateAdvanceFuncs[mPieceState[i]])(i);
        }
    }
    if (blinkingCount != 0) {
        return;
    }
    for (s32 i = 0; i < 120; i++) {
        if (mIsVisible[i] == 1) {
            mIsVisible[i] = 0;
        }
    }
    if (mResultTimer != 0) {
        mIsTargetKindShown = 1;
        mResultTimer--;
        if ((s16) mResultTimer > 0) {
            return;
        }
        mResultTimer = 0;
        mIsTargetKindShown = 0;
        ClearTouchLockouts();
        if (mIsCorrect != 0) {
            return;
        }
        mEntriesAndCounters.StartOffsetMove(163840);
        mResultFrames = 0;
        return;
    }
    if (mIsCorrect != 0) {
        s32 roundRemainder = mRoundIndex;
        while (roundRemainder >= 5) {
            roundRemainder -= 5;
        }
        if (roundRemainder != 4) {
            ResetForStartCode(-1);
            return;
        }
        if (mResultFrames != 0) {
            return;
        }
        StartLiveSceneState(0);
        mResultFrames++;
        return;
    }
    mResultFrames++;
    if (mResultFrames == 32) {
        u8 localPlayer = gOwnParticipantIndex;
        gThirdKindX = 128;
        gThirdKindY = 160;
        if (mEntriesAndCounters.DoCounterValuesMatch()) {
            StartLiveSceneState(12);
        } else {
            StartLiveSceneState(ComputeCounterRankIfLive(localPlayer) + 13);
        }
    }
    if (mResultFrames >= 128) {
        mResultFrames = 128;
    }
}

void MultiFindScene::ResetRoundState() {
    for (s32 i = 0; i < 120; i++) {
        mPosX[i] = 0;
        mPosY[i] = 0;
        mVelocityX[i] = 0;
        mVelocityY[i] = 0;
        mPieceState[i] = 0;
        mIsActive[i] = 0;
        mKind[i] = 0;
        mBlinkTimer[i] = 0;
        mAngleOrStep[i] = 0;
        mIsVisible[i] = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        mPenaltyPopups[i].mPosX = 0;
        mPenaltyPopups[i].mPosY = 0;
        mPenaltyPopups[i].mTimer = 0;
        mPenaltyPopups[i].mIsActive = 0;
        mPenaltyPopups[i].mIsVisible = 0;
    }
    for (s32 i = 0; i < 2; i++) {
        mCurtains[i].mIsActive = 0;
        mCurtains[i].mIsVisible = 0;
    }
    mCorrectPopup.mIsActive = 0;
    mCorrectPopup.mIsVisible = 0;
    mCircleWindow[0].mIsActive = 0;
    mCircleCenterX = 0;
    mCircleCenterY = 0;
    mCircleWindow[0].mState = MULTI_FIND_WINDOW_STATE_RESET;
    mCircleWindow[0].mRadius = 0;
    for (s32 i = 0; i < 13; i++) {
        for (s32 j = 0; j < 9; j++) {
            mIsCellTaken[i][j] = 0;
        }
    }
    ClearTouchLockouts();
    mIsTargetKindShown = 0;
    mTargetX = 128;
    mTargetY = 96;
    mResultTimer = 0;
    mTargetNumberOrPlacedCount = 0;
    mUnk_1387 = 1;
    mIsCorrect = 0;
    mIsLayoutReady = 0;
    mResultFrames = 0;
}

void MultiFindScene::RefreshPatternIndex() {
    mPrevPatternIndex = mPatternIndex;
    s32 patternIndex = mRoundIndex;
    if (gSelectedLevel == 0) {
        if (patternIndex >= 7) {
            patternIndex = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7) >> 15;
            if (patternIndex == mPrevPatternIndex) {
                patternIndex += (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 6) >> 15) + 1;
                if (patternIndex >= 7) {
                    patternIndex -= 7;
                }
            }
        }
    } else if (patternIndex >= 10) {
        patternIndex = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 10) >> 15;
        if (patternIndex == mPrevPatternIndex) {
            patternIndex += (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9) >> 15) + 1;
            if (patternIndex >= 10) {
                patternIndex -= 10;
            }
        }
    }
    mPatternIndex = patternIndex;
}

void MultiFindScene::RefreshTargetKindAndTiles() {
    s32 tableOffset = 0;
    s32 level = gSelectedLevel;
    if (mSecondsRemaining >= 20) {
        tableOffset = 20;
    } else if (mSecondsRemaining >= 10) {
        tableOffset = 10;
    }
    mTargetKind = gMultiTargetKindTable[tableOffset + (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 10) >> 15)];
    u16 patternIndex = mPatternIndex;
    s32 excludesKindThree = 0;
    if (level == 1) {
        if (patternIndex == 9) {
            excludesKindThree++;
        }
    } else if (level == 2) {
        if (patternIndex == 4 || patternIndex == 6 || patternIndex == 8) {
            excludesKindThree++;
        }
    }
    if (excludesKindThree != 0 && mTargetKind == 3) {
        mTargetKind = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3) >> 15;
    }
    for (s32 i = 0; i < 8; i++) {
        u16 *destTile = BG3_SCR_U16() + 236 + i * 32;
        u16 sourceTile = gMultiTargetKindTileIndices[mTargetKind] + i * 32;
        for (s32 j = 0; j < 8; j++) {
            MIi_CpuClear16(BG3_SCR_U16()[sourceTile], destTile, 2);
            sourceTile++;
            destTile++;
        }
    }
}

void MultiFindScene::PlaceNextPiece() {
    s32 level;
    u16 pieceCount;
    u16 patternIndex;
    if (mIsLayoutReady != 0) {
        return;
    }
    level = gSelectedLevel;
    patternIndex = mPatternIndex;
    if (gMultiLayoutStylesByLevel[level][patternIndex] != 0) {
        PlacePiecesInFixedLayout();
        return;
    }
    s32 pieceIndex;
    do {
        pieceIndex = mTargetNumberOrPlacedCount;
        pieceCount = gMultiPatternPieceCountsByLevel[level][patternIndex];
        mKind[pieceIndex] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        if (mTargetKind == mKind[pieceIndex]) {
            s32 kindOffset = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15) + 1;
            mKind[pieceIndex] += kindOffset;
            mKind[pieceIndex] &= 3;
        }
        s32 cellColumn;
        s32 cellRow;
        if (pieceIndex == 0) {
            do {
                cellColumn = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 13 >> 15;
                cellRow = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15;
            } while (cellColumn >= 6 && cellColumn <= 10 && cellRow >= 4 && cellRow <= 8);
            s32 jitterHorizontal;
            s32 jitterVertical;
            jitterHorizontal = jitterVertical = -2;
            jitterHorizontal += (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15;
            jitterVertical += (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15;
            if (gMultiTargetFirstFlagsByLevel[level][patternIndex] != 0) {
                mPosX[0] = (jitterHorizontal + 8 + cellColumn * 20) << 12;
                mPosY[0] = (jitterVertical + 16 + cellRow * 20) << 12;
                mIsActive[0] = 1;
                mPieceState[0] = 0;
                mKind[0] = mTargetKind;
                mIsCellTaken[cellColumn][cellRow] = 1;
                mTargetNumberOrPlacedCount++;
                return;
            }
            pieceIndex = pieceCount - 1;
            mPosX[pieceIndex] = (cellColumn * 20 + 8) << 12;
            mPosY[pieceIndex] = (cellRow * 20 + 16) << 12;
            mIsActive[pieceIndex] = 1;
            mPieceState[pieceIndex] = 0;
            mKind[pieceIndex] = mTargetKind;
            mIsCellTaken[cellColumn][cellRow] = 1;
        }
        s32 attempts = 0;
        while (1) {
            if (attempts >= 100) {
                cellColumn++;
                if (cellColumn >= 12) {
                    cellRow++;
                    cellColumn = 0;
                    if (cellRow >= 11) {
                        cellRow = 0;
                    }
                }
            } else {
                cellColumn = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 13 >> 15;
                cellRow = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15;
            }
            if (mIsCellTaken[cellColumn][cellRow] == 0) {
                s32 scanJitterHorizontal = -2;
                s32 scanJitterVertical = -2;
                scanJitterHorizontal += (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15;
                scanJitterVertical += (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15;
                mPosX[pieceIndex] = (scanJitterHorizontal + 8 + cellColumn * 20) << 12;
                mPosY[pieceIndex] = (scanJitterVertical + 16 + cellRow * 20) << 12;
                mIsCellTaken[cellColumn][cellRow] = 1;
                break;
            }
            attempts++;
        }
        mIsActive[pieceIndex] = 1;
        mPieceState[pieceIndex] = 0;
        mTargetNumberOrPlacedCount++;
    } while (mTargetNumberOrPlacedCount <
             (gMultiTargetFirstFlagsByLevel[level][patternIndex] != 0 ? pieceCount : pieceCount - 1));
    if (level == 1) {
        if (patternIndex == 9) {
            mPosX[pieceIndex] = mPosX[pieceCount - 1];
            mPosY[pieceIndex] = mPosY[pieceCount - 1] - 0x14000;
        }
    } else if (level == 2) {
        if (patternIndex == 4 || patternIndex == 6 || patternIndex == 9) {
            mPosX[pieceIndex] = mPosX[pieceCount - 1];
            mPosY[pieceIndex] = mPosY[pieceCount - 1] - 0x14000;
        }
    }
    mIsLayoutReady = 1;
    if (gMultiTargetFirstFlagsByLevel[level][patternIndex] != 0) {
        mTargetNumberOrPlacedCount = 1;
    } else {
        mTargetNumberOrPlacedCount = pieceCount;
    }
    mKindAngles[0] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
    mKindAngles[1] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
    mKindAngles[2] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
    mKindAngles[3] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
}

void MultiFindScene::PlacePiecesInFixedLayout() {
    u32 level = gSelectedLevel;
    if (gMultiLayoutStylesByLevel[level][mPatternIndex] == 1) {
        s32 i = 0;
        u32 kindSeed = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        mTargetNumberOrPlacedCount = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        for (s32 j = 0; j < 2; j++) {
            for (s32 k = 0; k < 2; k++) {
                mPosX[i] = (0x70 + k * 32) << 12;
                mPosY[i] = (0x50 + j * 32) << 12;
                mIsActive[i] = 1;
                mPieceState[i] = 0;
                mKind[i] = (kindSeed + i) & 3;
                if (mTargetKind == mKind[i]) {
                    mTargetNumberOrPlacedCount = i + 1;
                }
                i++;
            }
        }
    } else if (gMultiLayoutStylesByLevel[level][mPatternIndex] == 2) {
        s32 i = 0;
        mTargetNumberOrPlacedCount = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) + 1;
        for (s32 j = 0; j < 4; j++) {
            for (s32 k = 0; k < 4; k++) {
                mPosX[i] = (0x50 + k * 32) << 12;
                mPosY[i] = (0x30 + j * 32) << 12;
                mIsActive[i] = 1;
                mPieceState[i] = 0;
                mKind[i] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                if (mTargetKind == mKind[i]) {
                    mKind[i] += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15 & 0xff) + 1;
                    mKind[i] &= 3;
                }
                if (i == mTargetNumberOrPlacedCount - 1) {
                    mKind[i] = mTargetKind;
                }
                i++;
            }
        }
    } else if (gMultiLayoutStylesByLevel[level][mPatternIndex] == 3) {
        s32 i = 0;
        mTargetNumberOrPlacedCount = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 48 >> 15) + 1;
        for (s32 j = 0; j < 6; j++) {
            for (s32 k = 0; k < 8; k++) {
                mPosX[i] = (0x10 + k * 32) << 12;
                mPosY[i] = (0x10 + j * 32) << 12;
                mIsActive[i] = 1;
                mPieceState[i] = 0;
                mKind[i] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                if (mTargetKind == mKind[i]) {
                    mKind[i] += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15 & 0xff) + 1;
                    mKind[i] &= 3;
                }
                if (i == mTargetNumberOrPlacedCount - 1) {
                    mKind[i] = mTargetKind;
                }
                i++;
            }
        }
    } else {
        s32 i = 0;
        mTargetNumberOrPlacedCount = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 25 >> 15) + 1;
        for (s32 j = 0; j < 5; j++) {
            for (s32 k = 0; k < 5; k++) {
                mPosX[i] = (0x40 + k * 32) << 12;
                mPosY[i] = (0x20 + j * 32) << 12;
                mIsActive[i] = 1;
                mPieceState[i] = 0;
                mKind[i] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                if (mTargetKind == mKind[i]) {
                    mKind[i] += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15 & 0xff) + 1;
                    mKind[i] &= 3;
                }
                if (i == mTargetNumberOrPlacedCount - 1) {
                    mKind[i] = mTargetKind;
                }
                i++;
            }
        }
    }
    for (s32 i = 0; i < 8; i++) {
        mColumnDirections[i] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    }
    for (s32 i = 0; i < 6; i++) {
        mRowDirections[i] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    }
    mIsLayoutReady++;
}

void MultiFindScene::AdvancePieceTouch() {
    for (s32 i = 0; i < 4; i++) {
        s32 playerIndex = GetPlayerInOrder(i);
        if (mLockouts[playerIndex].mTimer != 0) {
            continue;
        }
        if (!IsTouchDownAndChanged(playerIndex) || (gParticipantFlags[playerIndex] & 2) == 0) {
            continue;
        }
        s32 targetOffsetHorizontal = gTouchRecords[playerIndex].mX - (mPosX[mTargetNumberOrPlacedCount - 1] >> 12);
        s32 targetOffsetVertical = gTouchRecords[playerIndex].mY - (mPosY[mTargetNumberOrPlacedCount - 1] >> 12);
        if (targetOffsetHorizontal <= 16 && targetOffsetHorizontal >= -16 && targetOffsetVertical <= 16 &&
            targetOffsetVertical >= -16) {
            StartResult(1);
            s32 soundTier = 0;
            if (mRoundIndex >= 10) {
                soundTier = 2;
            } else if (mRoundIndex >= 5) {
                soundTier = 1;
            }
            if (playerIndex == gOwnParticipantIndex) {
                StartSound(NCS_SE_SYS_CORRECT_CHIME);
            } else {
                StartSound(NCS_SE_VS_RIVAL_POINT);
            }
            StartSound(gMultiCorrectSoundIdsByTier[soundTier] + mTargetKind * 8);
            PlaneVector targetPos(mPosX[mTargetNumberOrPlacedCount - 1], mPosY[mTargetNumberOrPlacedCount - 1]);
            StartFirstFreeSlotAtPosCopy(&mCounterAddTokenPool, &targetPos, playerIndex);
            return;
        }
        for (s32 j = 0; j < 120; j++) {
            if (mIsActive[j] != 1 || mPieceState[j] == 9) {
                continue;
            }
            s32 offsetHorizontal = gTouchRecords[playerIndex].mX - (mPosX[j] >> 12);
            s32 offsetVertical = gTouchRecords[playerIndex].mY - (mPosY[j] >> 12);
            if (offsetHorizontal > 16 || offsetHorizontal < -16 || offsetVertical > 16 || offsetVertical < -16) {
                continue;
            }
            mIsCorrect = 0;
            mPieceState[j] = 9;
            mBlinkTimer[j] = 64;
            if (mSecondsRemaining == 0) {
                break;
            }
            s32 soundPan = ((mPosX[mTargetNumberOrPlacedCount - 1] >> 12) - 128) * 48 >> 7;
            if (soundPan >= 48) {
                soundPan = 48;
            }
            if (soundPan <= -48) {
                soundPan = -48;
            }
            StartSoundSeqArcAndSetTrackPan(1, mTargetKind * 8 + 78, 0xffff, soundPan);
            StartSound(NCS_SE_SYS_BUZZER);
            StartTouchLockout(gTouchRecords[playerIndex].mX, gTouchRecords[playerIndex].mY, playerIndex);
            PlaneVector piecePos(mPosX[j], mPosY[j]);
            StartFirstFreeSlotAtPosCopy(&mCounterRemoveTokenPool, &piecePos, playerIndex);
            break;
        }
    }
}

void MultiFindScene::StartResult(s32 isCorrect) {
    mTargetX = mPosX[mTargetNumberOrPlacedCount - 1] >> 12;
    mTargetY = mPosY[mTargetNumberOrPlacedCount - 1] >> 12;
    mIsTargetKindShown = 1;
    mState = MULTI_FIND_STATE_RESULT;
    mResultTimer = 128;
    s32 roundRemainder = mRoundIndex;
    while (roundRemainder >= 5) {
        roundRemainder -= 5;
    }
    if (roundRemainder != 4) {
        mResultTimer += 8;
    }
    if (isCorrect == 0) {
        mResultTimer = 128;
    }
    mIsCorrect = isCorrect;
    StartAndEnableCircleWindow();
    mCircleWindow[0].mState = MULTI_FIND_WINDOW_STATE_GROW;
}

void MultiFindScene::AdvancePieces() {
    for (s32 i = 0; i < 120; i++) {
        if (mIsActive[i] != 0) {
            (this->*gMultiFindPieceStateAdvanceFuncs[mPieceState[i]])(i);
        }
    }
}

void MultiFindScene::EnterMovementByPattern(s32 pieceIndex) {
    u16 patternIndex = mPatternIndex;
    mIsVisible[pieceIndex] = 1;
    mIsStarted[pieceIndex] = 0;
    mPieceState[pieceIndex] = gMultiPatternPieceStatesByLevel[gSelectedLevel][patternIndex] + 1;
}

void MultiFindScene::ClearPieceVelocity(s32 pieceIndex) {
    mVelocityX[pieceIndex] = 0;
    mVelocityY[pieceIndex] = 0;
}

void MultiFindScene::WrapPiecePosition(s32 pieceIndex) {
    s32 pieceHorizontal = mPosX[pieceIndex] >> 12;
    s32 pieceVertical = mPosY[pieceIndex] >> 12;
    if (pieceHorizontal > 272) {
        mPosX[pieceIndex] = -0x10000;
    }
    if (pieceHorizontal < -16) {
        mPosX[pieceIndex] = 0x110000;
    }
    if (pieceVertical > 208) {
        mPosY[pieceIndex] = -0x10000;
    }
    if (pieceVertical < -16) {
        mPosY[pieceIndex] = 0xd0000;
    }
}

void MultiFindScene::AdvanceMoveAtFixedAngle(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mAngleOrStep[pieceIndex] = 0x6000;
        mIsStarted[pieceIndex]++;
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiFixedAngleSpeeds[mKind[pieceIndex]] + 0x800) >>
               12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiFixedAngleSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveAtKindAngle(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mAngleOrStep[pieceIndex] = mKindAngles[mKind[pieceIndex]];
        mIsStarted[pieceIndex]++;
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiKindAngleSpeeds[mKind[pieceIndex]] + 0x800) >>
               12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiKindAngleSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveVertical(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mIsStarted[pieceIndex]++;
        if (mColumnDirections[pieceIndex & 7] != 0) {
            mAngleOrStep[pieceIndex] = 0x4000;
        } else {
            mAngleOrStep[pieceIndex] = 0xc000;
        }
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiVerticalSpeeds[mKind[pieceIndex]] + 0x800) >>
               12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiVerticalSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveHorizontal(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mIsStarted[pieceIndex]++;
        s32 columnIndex = pieceIndex;
        s32 rowIndex = 0;
        while (columnIndex >= 8) {
            columnIndex -= 8;
            rowIndex++;
        }
        if (mRowDirections[rowIndex] != 0) {
            mAngleOrStep[pieceIndex] = 0x8000;
        } else {
            mAngleOrStep[pieceIndex] = 0;
        }
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiHorizontalSpeeds[mKind[pieceIndex]] + 0x800) >>
               12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiHorizontalSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveAtRandomAngle(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mAngleOrStep[pieceIndex] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
        mIsStarted[pieceIndex]++;
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiRandomAngleSpeeds[mKind[pieceIndex]] + 0x800) >>
               12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiRandomAngleSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveSideToSide(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mAngleOrStep[pieceIndex] = 0;
        mIsStarted[pieceIndex]++;
        if (mKind[pieceIndex] == 0) {
            mVelocityX[pieceIndex] = gMultiSideVelocityLimits[mKind[pieceIndex]];
        } else {
            mVelocityX[pieceIndex] = -gMultiSideVelocityLimits[mKind[pieceIndex]];
        }
        mVelocityY[pieceIndex] = gMultiSideStartVelocitiesY[mKind[pieceIndex]];
        return;
    }
    mPosX[pieceIndex] += mVelocityX[pieceIndex];
    mPosY[pieceIndex] += mVelocityY[pieceIndex];
    if (mAngleOrStep[pieceIndex] == 0) {
        if (mVelocityX[pieceIndex] > 0) {
            mVelocityX[pieceIndex] -= gMultiSideVelocityChanges[mKind[pieceIndex]];
            if (mVelocityX[pieceIndex] <= 0) {
                mVelocityX[pieceIndex] = 0;
                mAngleOrStep[pieceIndex] = 2;
            }
        } else if (mVelocityX[pieceIndex] < 0) {
            mVelocityX[pieceIndex] += gMultiSideVelocityChanges[mKind[pieceIndex]];
            if (mVelocityX[pieceIndex] >= 0) {
                mVelocityX[pieceIndex] = 0;
                mAngleOrStep[pieceIndex] = 1;
            }
        }
    } else if (mAngleOrStep[pieceIndex] == 1) {
        mVelocityX[pieceIndex] += gMultiSideVelocityChanges[mKind[pieceIndex]];
        if (mVelocityX[pieceIndex] >= gMultiSideVelocityLimits[mKind[pieceIndex]]) {
            mAngleOrStep[pieceIndex] = 0;
        }
    } else {
        mVelocityX[pieceIndex] -= gMultiSideVelocityChanges[mKind[pieceIndex]];
        if (mVelocityX[pieceIndex] <= -gMultiSideVelocityLimits[mKind[pieceIndex]]) {
            mAngleOrStep[pieceIndex] = 0;
        }
    }
    WrapPiecePosition(pieceIndex);
}

void MultiFindScene::AdvanceMoveAndReflect(s32 pieceIndex) {
    if (mIsStarted[pieceIndex] == 0) {
        mAngleOrStep[pieceIndex] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
        mIsStarted[pieceIndex]++;
        return;
    }
    s32 horizontalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 horizontalMove =
        (s32) (((s64) FX_SinCosTable_[horizontalIndex * 2 + 1] * gMultiReflectSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosX[pieceIndex] += horizontalMove;
    s32 verticalIndex = mAngleOrStep[pieceIndex] >> 4;
    s32 verticalMove =
        (s32) (((s64) FX_SinCosTable_[verticalIndex * 2] * gMultiReflectSpeeds[mKind[pieceIndex]] + 0x800) >> 12);
    mPosY[pieceIndex] += verticalMove;
    s32 pieceHorizontal = mPosX[pieceIndex] >> 12;
    s32 pieceVertical = mPosY[pieceIndex] >> 12;
    if (pieceHorizontal > 248) {
        mAngleOrStep[pieceIndex] = 0x8000 - mAngleOrStep[pieceIndex];
        mPosX[pieceIndex] = 0xf8000;
    } else if (pieceHorizontal < 8) {
        mAngleOrStep[pieceIndex] = 0x8000 - mAngleOrStep[pieceIndex];
        mPosX[pieceIndex] = 0x8000;
    }
    if (pieceVertical > 184) {
        mAngleOrStep[pieceIndex] = -mAngleOrStep[pieceIndex];
        mPosY[pieceIndex] = 0xb8000;
    } else if (pieceVertical < 8) {
        mAngleOrStep[pieceIndex] = -mAngleOrStep[pieceIndex];
        mPosY[pieceIndex] = 0x8000;
    }
}

void MultiFindScene::AdvancePieceBlink(s32 pieceIndex) {
    mBlinkTimer[pieceIndex]--;
    if ((s16) mBlinkTimer[pieceIndex] < 0) {
        mBlinkTimer[pieceIndex] = 0;
    }
    if ((mBlinkTimer[pieceIndex] >> 2 & 1) != 0) {
        mIsVisible[pieceIndex] = 0;
    } else {
        mIsVisible[pieceIndex] = 1;
    }
    if (mBlinkTimer[pieceIndex] != 0) {
        return;
    }
    mPieceState[pieceIndex] = 0;
    mIsVisible[pieceIndex] = 1;
}

void MultiFindScene::DrawTargetKind() {
    if (mIsTargetKindShown == 0) {
        return;
    }
    DrawMatrixEntryOnLowerAsIs(gEntriesByKind[mTargetKind], mTargetX, mTargetY, NULL);
}

void MultiFindScene::AdvancePenaltyPopups() {
    for (s32 popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mPenaltyPopups[popupIndex].mIsActive != 0) {
            if (mPenaltyPopups[popupIndex].mStep == MULTI_FIND_PENALTY_POPUP_STEP_RISE) {
                if (mPenaltyPopups[popupIndex].mTimer != 0) {
                    mPenaltyPopups[popupIndex].mTimer--;
                    if ((s16) mPenaltyPopups[popupIndex].mTimer < 0) {
                        mPenaltyPopups[popupIndex].mTimer = 0;
                    }
                    mPenaltyPopups[popupIndex].mPosY += mPenaltyPopups[popupIndex].mVelocityY;
                    mPenaltyPopups[popupIndex].mVelocityY += 0x100;
                } else {
                    mPenaltyPopups[popupIndex].mTimer = 64;
                    mPenaltyPopups[popupIndex].mStep++;
                }
            } else if (mPenaltyPopups[popupIndex].mTimer != 0) {
                mPenaltyPopups[popupIndex].mTimer--;
                if ((s16) mPenaltyPopups[popupIndex].mTimer < 0) {
                    mPenaltyPopups[popupIndex].mTimer = 0;
                }
            } else {
                mPenaltyPopups[popupIndex].mTimer = 0;
                mPenaltyPopups[popupIndex].mIsActive = 0;
                mPenaltyPopups[popupIndex].mIsVisible = 0;
            }
        }
    }
}

void MultiFindScene::DrawPieces() {
    if (mState == MULTI_FIND_STATE_START_CURTAINS) {
        return;
    }
    for (s32 pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        if (mIsVisible[pieceIndex] == 1) {
            DrawEntriesOnLower(gEntriesByKind[mKind[pieceIndex]], mPosX[pieceIndex] >> 12, mPosY[pieceIndex] >> 12, -1,
                               0);
        }
    }
}

void MultiFindScene::AdvanceSecondsRemaining() {
    if (mSecondsRemaining != 0) {
        mSecondFrames++;
        if (mSecondFrames < 60) {
            return;
        }
        mSecondFrames = 0;
        mSecondsRemaining--;
        if ((s16) mSecondsRemaining <= 0) {
            mSecondsRemaining = 0;
        }
        if ((s16) mSecondsRemaining < 11) {
            if ((s16) mSecondsRemaining >= 7) {
                StartSound2(NCS_SE_VS_COUNT_B2);
            } else if ((s16) mSecondsRemaining >= 4) {
                StartSound2(NCS_SE_VS_COUNT_B1);
            } else if ((s16) mSecondsRemaining >= 1) {
                StartSound2(NCS_SE_VS_COUNT_B0);
            }
        }
    } else {
        SetLowMusicTargetBigStepFlagOn();
        StartSound2(NCS_SE_VS_TIMEUP_B);
        StartSound2(mTargetKind * 8 + 80);
        StartSound(NCS_SE_SYS_BUZZER);
        StartResult(0);
    }
}

void MultiFindScene::DrawSecondsRemaining() {
    if (mState < MULTI_FIND_STATE_ADVANCE_PIECES) {
        return;
    }
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 128, 16, NULL);
    DrawFourDigitNumberWithMatrix(128, 40, mSecondsRemaining, 1, 0, 0x800, 0, 0);
}

void MultiFindScene::StartCurtains() {
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        mCurtains[curtainIndex].mIsActive = 1;
        mCurtains[curtainIndex].mState = MULTI_FIND_CURTAIN_STATE_START_SLIDE;
        mCurtains[curtainIndex].mTimer = 0;
        mCurtains[curtainIndex].mMoveFrames = 0;
        mCurtains[curtainIndex].mIsVisible = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
    }
}

BOOL MultiFindScene::AdvanceCurtains() {
    s32 activeCount = 0;
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        if (mCurtains[curtainIndex].mIsActive != 0) {
            (this->*gMultiFindCurtainStateAdvanceFuncs[mCurtains[curtainIndex].mState])(curtainIndex);
            activeCount++;
        }
    }
    return activeCount == 0;
}

void MultiFindScene::StartCurtainSlide(s32 curtainIndex) {
    if (mCurtains[curtainIndex].mTimer != 0) {
        mCurtains[curtainIndex].mTimer--;
        if ((s16) mCurtains[curtainIndex].mTimer < 0) {
            mCurtains[curtainIndex].mTimer = 0;
        }
        return;
    }
    u32 windowBits = (reg_G2_WINOUT & ~0x3f00) | 0x1800;
    reg_G2_WINOUT = windowBits | 0x2000;
    reg_G2_WINOUT = (reg_G2_WINOUT & ~0x3f) | 0x14;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | 0x8000;
    gMainDispcntBits13to15 = 4;
    mCurtains[curtainIndex].mPosX = gMultiCurtainStartXs[curtainIndex] << 12;
    mCurtains[curtainIndex].mPosY = 0x60000;
    mCurtains[curtainIndex].mIsVisible = 1;
    mCurtains[curtainIndex].mState = MULTI_FIND_CURTAIN_STATE_MOVE_STEP;
    if (curtainIndex != 0) {
        mCurtains[curtainIndex].mVelocityX = -0x8000;
    } else {
        mCurtains[curtainIndex].mVelocityX = 0x8000;
    }
    s32 roundRemainder = mRoundIndex;
    while (roundRemainder >= 5) {
        roundRemainder -= 5;
    }
    if (roundRemainder != 0) {
        mCurtains[curtainIndex].mState = MULTI_FIND_CURTAIN_STATE_TO_CENTER_TIMED;
        if (curtainIndex != 0) {
            mCurtains[curtainIndex].mVelocityX = -0x7000;
        } else {
            mCurtains[curtainIndex].mVelocityX = 0x7000;
        }
    }
    mCurtains[curtainIndex].mPlayingSoundId = 0;
}

void MultiFindScene::AdvanceCurtainMoveStep(s32 curtainIndex) {
    (this->*gMultiCurtainMoveStepAdvanceFuncs[mCurtains[curtainIndex].mMoveStep])(curtainIndex);
}

void MultiFindScene::AdvanceCurtainToEdge(s32 curtainIndex) {
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 curtainHorizontal = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX -= 0x100;
        if (curtainHorizontal >= 320) {
            mCurtains[curtainIndex].mPosX = 0x140000;
            mCurtains[curtainIndex].mMoveStep++;
            mCurtains[curtainIndex].mTimer = 16;
            mCurtains[curtainIndex].mVelocityX = -0x6000;
        }
    } else {
        mCurtains[curtainIndex].mVelocityX += 0x100;
        if (curtainHorizontal <= -64) {
            mCurtains[curtainIndex].mPosX = -0x40000;
            mCurtains[curtainIndex].mMoveStep++;
            mCurtains[curtainIndex].mTimer = 16;
            mCurtains[curtainIndex].mVelocityX = 0x6000;
        }
    }
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mPlayingSoundId =
            StartOrRenewEntryId(mCurtains[curtainIndex].mPlayingSoundId, 1, 0x147, 0);
    }
}

void MultiFindScene::AdvanceCurtainBackToCenter(s32 curtainIndex) {
    mCurtains[curtainIndex].mMoveFrames++;
    if (mCurtains[curtainIndex].mMoveFrames == 53) {
        StartSound2(NCS_SE_MGS_SNR1);
    }
    if (curtainIndex == 0 && mCurtains[curtainIndex].mMoveFrames <= 53) {
        mCurtains[curtainIndex].mPlayingSoundId =
            StartOrRenewEntryId(mCurtains[curtainIndex].mPlayingSoundId, 1, 0x147, 0);
    }
    if (mCurtains[curtainIndex].mTimer != 0) {
        mCurtains[curtainIndex].mTimer--;
        if ((s16) mCurtains[curtainIndex].mTimer < 0) {
            mCurtains[curtainIndex].mTimer = 0;
        }
        return;
    }
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 curtainHorizontal = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX += 0x140;
        if (curtainHorizontal > 128) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
        RemoveButtonsOfKind(47);
    } else {
        mCurtains[curtainIndex].mVelocityX -= 0x140;
        if (curtainHorizontal < 128) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
        RemoveButtonsOfKind(47);
    }
}

void MultiFindScene::AdvanceCurtainToCenterTimed(s32 curtainIndex) {
    mCurtains[curtainIndex].mMoveFrames++;
    if (mCurtains[curtainIndex].mMoveFrames == 26) {
        StartSound2(NCS_SE_MGS_SNR1);
    }
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 curtainHorizontal = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX -= 0x140;
        if (curtainHorizontal < 128) {
            return;
        }
        if (mCurtains[curtainIndex].mVelocityX <= 0) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
    } else {
        mCurtains[curtainIndex].mVelocityX += 0x140;
        if (curtainHorizontal > 128) {
            return;
        }
        if (mCurtains[curtainIndex].mVelocityX >= 0) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
    }
}

void MultiFindScene::DrawCurtains() {
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        if (mCurtains[curtainIndex].mIsVisible != 0) {
            s32 curtainHorizontal = mCurtains[curtainIndex].mPosX >> 12;
            s32 curtainVertical = mCurtains[curtainIndex].mPosY >> 12;
            OamSourceEntry *imageList = gCurtainEntriesPointer;
            for (;;) {
                OamRecord *drawnImage =
                    DrawScaledEntryOnUpper(imageList, curtainHorizontal, curtainVertical, -1, 1, 0x1000, 0);
                if (drawnImage != NULL) {
                    u32 topNibble = (drawnImage->mTileAndMatrixBits << 16) >> 28;
                    drawnImage->mPositionAndFlags = (drawnImage->mPositionAndFlags & ~0xc00) | 0x800;
                    drawnImage->mTileBits = (drawnImage->mTileBits & ~TILE_BITS_PALETTE_MASK) | (topNibble << 12);
                }
                if (imageList->mUnk_06 == 0xffff) {
                    break;
                }
                imageList++;
            }
        }
    }
}

void MultiFindScene::AdvanceCorrectPopup() {
    if (mCorrectPopup.mIsActive == 0) {
        return;
    }
    if (mCorrectPopup.mStep == MULTI_FIND_CORRECT_POPUP_STEP_RISE) {
        mCorrectPopup.mPosY += mCorrectPopup.mVelocityY;
        mCorrectPopup.mVelocityY -= 0x100;
        if (mCorrectPopup.mCounter != 0) {
            mCorrectPopup.mCounter--;
            if ((s32) mCorrectPopup.mCounter < 0) {
                mCorrectPopup.mCounter = 0;
            }
        } else {
            mCorrectPopup.mCounter = 64;
            mCorrectPopup.mStep++;
        }
    } else if (mCorrectPopup.mStep == MULTI_FIND_CORRECT_POPUP_STEP_TIMER) {
        if (mCorrectPopup.mCounter != 0) {
            mCorrectPopup.mCounter--;
            if ((s32) mCorrectPopup.mCounter < 0) {
                mCorrectPopup.mCounter = 0;
            }
        } else {
            mCorrectPopup.mIsVisible = 0;
            mCorrectPopup.mStep++;
        }
    } else if (mCorrectPopup.mSecondsToGive != 0) {
        mCorrectPopup.mCounter++;
        if (mCorrectPopup.mCounter >= 4) {
            StartSound2(NCS_SE_MGS_TOUCH2);
            mCorrectPopup.mCounter = 0;
            mCorrectPopup.mSecondsToGive--;
            mSecondsRemaining++;
            if (mSecondsRemaining >= 50) {
                mSecondsRemaining = 50;
                mSecondFrames = 0;
            }
        }
    } else {
        mCorrectPopup.mIsActive = 0;
    }
}

void MultiFindScene::StartAndEnableCircleWindow() {
    mCircleWindow[0].mIsActive = 1;
    mCircleCenterX = 0x80000;
    mCircleCenterY = 0x60000;
    mCircleWindow[0].mState = MULTI_FIND_WINDOW_STATE_RESET;
    mCircleWindow[0].mRadius = 0x40000;
    mCircleWindow[0].mUnk_04 = 0x1000;
    gShownWindowEdgeTableIndex = 0;
    RefreshCircleWindowEdges(0);
    gShownWindowEdgeTableIndex = 1;
    RefreshCircleWindowEdges(0);
    gShownWindowEdgeTableIndex = 0;
    u16 savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    OS_SetIrqFunction(2, (void (*)(u32)) WriteMultiCircleWindowNextLine);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | 0x2000;
    gMainDispcntBits13to15 = 1;
    u32 windowInBits = (reg_G2_WININ & ~0x3f) | 0x18;
    reg_G2_WININ = windowInBits | 0x20;
    reg_G2_WINOUT = (reg_G2_WINOUT & ~0x3f) | 0x14;
    reg_G2_WIN0H = 0;
    reg_G2_WIN0V = 192;
    OS_EnableIrqMask(2);
    GX_HBlankIntr(1);
    if (savedMasterEnable != 0) {
        reg_OS_IME;
        reg_OS_IME = 1;
    }
}

void MultiFindScene::AdvanceCircleWindow() {
    if (mCircleWindow[0].mIsActive == 0) {
        return;
    }
    (this->*gMultiFindWindowStateAdvanceFuncs[mCircleWindow[0].mState])(0);
}

void MultiFindScene::ResetCircleWindowStartValue(s32 windowIndex) {
    mCircleWindow[windowIndex].mUnk_04 = 0x1000;
}

void MultiFindScene::GrowCircleWindow(s32 windowIndex) {
    mCircleWindow[windowIndex].mRadius += 0x2000;
    RefreshCircleWindowEdges(windowIndex);
    if (mCircleWindow[windowIndex].mRadius >> 12 < 160) {
        return;
    }
    mCircleWindow[windowIndex].mState++;
    gMainDispcntFlags &= ~4;
}

void MultiFindScene::DisableCircleWindow(s32 windowIndex) {
    mCircleWindow[windowIndex].mIsActive = 0;
    u16 savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    OS_DisableIrqMask(2);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(2, NULL);
    if (savedMasterEnable != 0) {
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    reg_GX_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    gSubDispcntFlags |= 4;
}

void MultiFindScene::RefreshCircleWindowEdges(s32 windowIndex) {
    s32 bufferIndex;
    s32 radius;
    s32 line;
    s32 halfWidth;
    s32 leftEdge;
    s32 rightEdge;
    s32 mirrorLine;
    s32 mirrorIndex;
    s32 squareRoot;
    s32 firstLine;
    s32 firstLineStored;
    s32 diameter;
    bufferIndex = (gShownWindowEdgeTableIndex == 0) ? (1) : (0);
    radius = mCircleWindow[windowIndex].mRadius >> 12;
    WindowEdgeRow *edges = gWindowEdgeTables[bufferIndex];
    for (line = 0; line < 96; line++) {
        firstLineStored = 96 - radius;
        firstLine = firstLineStored;
        diameter = radius * 2;
        if (firstLine <= line) {
            squareRoot = ComputeSquareRoot((s64) ((line - 96 + radius) * (diameter - (line - 96 + radius))));
            halfWidth = squareRoot;
            leftEdge = (mCircleCenterX >> 12) - halfWidth;
            rightEdge = halfWidth + (mCircleCenterX >> 12);
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (rightEdge >= 255) {
                rightEdge = 255;
            }
            edges[line].mFirstLeftEdge = leftEdge;
            edges[line].mFirstRightEdge = rightEdge;
        } else {
            edges[line].mFirstRightEdge = 0;
            edges[line].mFirstLeftEdge = 0;
        }
    }

    mirrorLine = 95;
    for (mirrorIndex = 0; mirrorIndex < 96; mirrorIndex++, mirrorLine--) {
        edges[mirrorIndex + 96].mFirstLeftEdge = edges[mirrorLine].mFirstLeftEdge;
        edges[mirrorIndex + 96].mFirstRightEdge = edges[mirrorLine].mFirstRightEdge;
    }

    FlushCacheRangeOrAll(gWindowEdgeTables, 1536);
    gBuiltWindowEdgeTableIndex = bufferIndex;
}

void WriteMultiCircleWindowFirstLine(void) {
    gShownWindowEdgeTableIndex = gBuiltWindowEdgeTableIndex;
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex], (u32 *) &reg_G2_WIN0H, 4);
}

void WriteMultiCircleWindowNextLine(void) {
    u32 nextLine;
    u32 baseAddress;
    baseAddress = (u32) gWordBase;
    baseAddress = (s32) baseAddress;
    ((u32 *) (baseAddress + 0x3000))[0x3fe] = ((u32 *) ((u32) gWordBase + 0x3000))[0x3fe] | 2;
    nextLine = reg_GX_VCOUNT + 1;
    if ((s32) nextLine >= 192) {
        WriteMultiCircleWindowFirstLine();
        return;
    }
    if ((s32) nextLine > 192) {
        return;
    }
    if ((reg_GX_DISPSTAT & 2) == 0) {
        return;
    }
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex] + nextLine, (u32 *) &reg_G2_WIN0H, 4);
}

void MultiFindScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2 && (void *) OS_GetIrqFunction(2) == (void *) WriteMultiCircleWindowNextLine) {
        u16 savedMasterEnable;
        do {
            savedMasterEnable = reg_OS_IME;
            reg_OS_IME = 0;
        } while (savedMasterEnable != 0);
        OS_DisableIrqMask(2);
        GX_HBlankIntr(0);
        OS_SetIrqFunction(2, NULL);
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    LiveScene::ProcessDeleteResult(deleteResult);
}

void MultiFindScene::ClearTouchLockouts() {
    for (s32 i = 0; i < 4; i++) {
        mLockouts[i].mTimer = 0;
    }
}

void MultiFindScene::StartTouchLockout(s32 touchHorizontal, s32 touchVertical, s32 playerIndex) {
    mLockouts[playerIndex].mTouchPosX = touchHorizontal;
    mLockouts[playerIndex].mTouchPosY = touchVertical;
    mLockouts[playerIndex].mTimer = 64;
}

void MultiFindScene::AdvanceTouchLockouts() {
    for (s32 i = 0; i < 4; i++) {
        if (mLockouts[i].mTimer != 0) {
            mLockouts[i].mTimer--;
        }
    }
}

void MultiFindScene::NopBeforeDraw() {}

void MultiFindCounterAddToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 131072;
    mPlayerIndex = playerIndex;
    mIsActive = 1;
    mTimer = 64;
}

void MultiFindCounterAddToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        AddToCounterIfLive(mPlayerIndex, 1);
        StartBlinkingIfLive(mPlayerIndex, 3);
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void MultiFindCounterAddToken::DrawLiveItem() {
    s32 positionHorizontal = mPos.mX >> 12;
    s32 markerVertical = (mTargetPos.mY + 65536) >> 12;
    if (mPlayerIndex != gOwnParticipantIndex) {
        DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[30], positionHorizontal, markerVertical, NULL);
    }
    s32 clampedHorizontal;
    s32 clampedVertical;
    s32 positionFixed = mPos.mX;
    clampedVertical = mPos.mY >> 12;
    if (clampedVertical <= 8) {
        clampedVertical = 8;
    }
    clampedHorizontal = positionFixed >> 12;
    if (clampedHorizontal >= 248) {
        clampedHorizontal = 248;
    }
    if (clampedHorizontal <= 8) {
        clampedHorizontal = 8;
    }
    DrawEntryByIndex(mPlayerIndex, clampedHorizontal, clampedVertical, -1, -1);
    DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mPlayerIndex + 8], clampedHorizontal - 8, clampedVertical + 16, NULL);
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
    DrawMatrixEntryOnLowerAsIs(gMultiDigitGlyphEntryLists[glyphBase + 1], clampedHorizontal + 8, clampedVertical + 16,
                               NULL);
}

void MultiFindCounterRemoveToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY += 131072;
    mPlayerIndex = playerIndex;
    mIsActive = 1;
    mTimer = 64;
}

void MultiFindCounterRemoveToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromCounterIfLive(mPlayerIndex, 1);
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void MultiFindCounterRemoveToken::DrawLiveItem() {
    s32 positionHorizontal = mPos.mX >> 12;
    s32 markerVertical = (mTargetPos.mY - 196608) >> 12;
    if (mPlayerIndex != gOwnParticipantIndex) {
        DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[30], positionHorizontal, markerVertical, NULL);
    }
    s32 clampedHorizontal;
    s32 clampedVertical;
    s32 positionFixed = mPos.mX;
    clampedVertical = mPos.mY >> 12;
    if (clampedVertical >= 240) {
        clampedVertical = 240;
    }
    clampedHorizontal = positionFixed >> 12;
    if (clampedHorizontal >= 240) {
        clampedHorizontal = 240;
    }
    if (clampedHorizontal <= 16) {
        clampedHorizontal = 16;
    }
    DrawEntryByIndex(mPlayerIndex, clampedHorizontal, clampedVertical - 8, -1, -1);
    DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mPlayerIndex + 14], clampedHorizontal - 8, clampedVertical + 8, NULL);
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
    DrawMatrixEntryOnLowerAsIs(gMultiDigitGlyphEntryLists[glyphBase + 1], clampedHorizontal + 8, clampedVertical + 8,
                               NULL);
}

MultiFindCounterRemoveToken::~MultiFindCounterRemoveToken() {}

MultiFindCounterAddToken::~MultiFindCounterAddToken() {}
