#include "ov128/find_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/common.h"
#include "ov128/jump_scene.h"
#include "ov128/ribbon_scene.h"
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
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov127/common.h"
#include "ov127/character.h"
#include "main/touch_record.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/line_rider.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov130/common.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "interrupt_control.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "dma_copy_fill_wait_5.h"
#include "ov128/oam_source_entries.h"
#include "fixed12.h"
#include "ov127/curtain_entries.h"
#include "ov127/entries_by_kind_and_rising_gain_entries.h"
#include "main/sub_oam_entries.h"

enum {
    HANDLER_ENTER_MOVEMENT_BY_PATTERN,
    HANDLER_ADVANCE_MOVE_VERTICAL,
    HANDLER_GROW_CIRCLE_WINDOW,
};

// FindRound.mState: start the curtains and refresh the target kind.
#define FIND_STATE_START_CURTAINS 0
// FindRound.mState: place the pieces while the curtains move.
#define FIND_STATE_PLACE_PIECES 1
// FindRound.mState: count the seconds down, advance the pieces, the touch and the popups.
#define FIND_STATE_ADVANCE_PIECES 2
// FindRound.mState: advance the result.
#define FIND_STATE_RESULT 3
// FindCurtain.mState: start the slide.
#define FIND_CURTAIN_STATE_START_SLIDE 0
// FindCurtain.mState: move one step.
#define FIND_CURTAIN_STATE_MOVE_STEP 1
// FindCurtain.mState: move to the center, counting mMoveFrames (sound at frame 26).
#define FIND_CURTAIN_STATE_TO_CENTER_TIMED 2
// FindRound.mPieceState: the piece enters the movement given by the pattern.
#define FIND_PIECE_STATE_ENTER_MOVEMENT 0
// FindRound.mPieceState: the piece blinks after a wrong touch.
#define FIND_PIECE_STATE_BLINK 9
// FindCircleWindow.mState: enable the circle window.
#define FIND_WINDOW_STATE_ENABLE 0
// FindPenaltyPopup.mStep: rise while the timer runs down.
#define FIND_PENALTY_POPUP_STEP_RISE_THEN_TIMER 0
// FindCorrectPopup.mStep: rise while the counter runs down.
#define FIND_CORRECT_POPUP_STEP_RISE_THEN_TIMER 0
// FindCorrectPopup.mStep: count down, then give the seconds.
#define FIND_CORRECT_POPUP_STEP_TIMER_THEN_GIVE 1

static inline BOOL IsConnectionStateNotEightOrStepZero() {
    return gConnectionState != CONNECTION_STATE_NOP_HANDLER || gConnectionStep == 0;
}

s32 gFindSceneArchiveSlotList[2] = {0x17, 0x2f};
FindSceneVoidNoArgFn gFindStateAdvanceFuncs[4] = {
    &FindScene::StartCurtainsAndRefreshTarget, &FindScene::PlacePiecesAndAdvanceCurtains,
    &FindScene::AdvanceSecondsPiecesTouchAndPopups, &FindScene::AdvanceResultState};
const s32 gKindAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
// Rows of 10: the row starts at 0, 10 or 20 by mSecondsRemaining; the entry is a random 0 to 9.
u8 gTargetKindTable[32] = {0, 3, 1, 2, 0, 3, 1, 2, 3, 0, 2, 0, 3, 1, 2, 0,
                           1, 3, 2, 1, 3, 1, 2, 1, 0, 1, 2, 1, 1, 0, 0, 0};
const s32 gVerticalSpeeds[4] = {0xe00, 0xe00, 0xe00, 0xe00};
// Per pattern index: 0 places the pieces on random cells; 1 to 4 pick one fixed layout of PlacePiecesInFixedLayout.
u8 gLayoutStyles[20] = {1, 2, 3, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
// Sound id base per round tier (mRoundIndex under 5, 5 to 9, 10 and up); the id is the base plus mTargetKind * 8.
const u16 gCorrectSoundIdsByTier[4] = {0x4b, 0x4c, 0x4d, 0x0};
const s32 gRandomAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
// Per pattern index: the piece count PlaceNextPiece reads for the patterns it places on random cells.
u16 gPatternPieceCounts[20] = {4, 16, 48, 80, 100, 48, 80, 100, 100, 8, 80, 80, 100, 80, 100, 90, 100, 110, 90, 110};
u16 gTargetKindTileIndices[4] = {0x308, 0x300, 0x318, 0x310};
const s32 gFixedAngleSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
const s32 gSideStartVelocitiesY[4] = {-0xe00, 0xa00, 0x800, 0xc00};
FindSceneIndexFn gFindPieceStateAdvanceFuncs[10] = {FindScene::HandlerFor(HANDLER_ENTER_MOVEMENT_BY_PATTERN),
                                                    &FindScene::ClearPieceVelocity,
                                                    &FindScene::AdvanceMoveAtFixedAngle,
                                                    &FindScene::AdvanceMoveAtKindAngle,
                                                    FindScene::HandlerFor(HANDLER_ADVANCE_MOVE_VERTICAL),
                                                    &FindScene::AdvanceMoveHorizontal,
                                                    &FindScene::AdvanceMoveAtRandomAngle,
                                                    &FindScene::AdvanceMoveSideToSide,
                                                    &FindScene::AdvanceMoveAndReflect,
                                                    &FindScene::AdvancePieceBlink};
const s32 gReflectSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
const s32 gCurtainStartXs[2] = {-0x40, 0x140};
const s32 gSideVelocityLimits[4] = {0x1000, 0xc00, 0x800, 0xe00};
inline FindSceneIndexFn FindScene::HandlerFor(s32 use) {
    return use == HANDLER_GROW_CIRCLE_WINDOW          ? &FindScene::GrowCircleWindow
           : use == HANDLER_ENTER_MOVEMENT_BY_PATTERN ? &FindScene::EnterMovementByPattern
                                                      : &FindScene::AdvanceMoveVertical;
}
KindTableRecord gFindSceneRecord = {{CreateFindScene, 341, 341}, 1, 10, gFindSceneArchiveSlotList};
const s32 gSideVelocityChanges[4] = {0xc0, 0x80, 0x40, 0xa0};
// Per pattern index, random-cell patterns only: 1 puts the target piece at piece 0, 0 at the last piece of the pattern.
u8 gTargetFirstFlags[20] = {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
FindSceneIndexFn gFindCurtainStateAdvanceFuncs[3] = {&FindScene::StartCurtainSlide, &FindScene::AdvanceCurtainMoveStep,
                                                     &FindScene::AdvanceCurtainToCenterTimed};
const s32 gHorizontalSpeeds[4] = {0xe00, 0xe00, 0xe00, 0xe00};
FindSceneIndexFn gFindCurtainMoveStepAdvanceFuncs[3] = {
    &FindScene::AdvanceCurtainToEdge, &FindScene::AdvanceCurtainBackToCenter, &FindScene::AdvanceCurtainToCenter};
// Per pattern index: the piece state value EnterMovementByPattern adds 1 to.
u8 gPatternPieceStates[20] = {0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 2, 6, 0, 7, 0, 2, 0, 0, 6, 0};
FindSceneIndexFn gFindWindowStateAdvanceFuncs[3] = {
    &FindScene::EnableCircleWindow, FindScene::HandlerFor(HANDLER_GROW_CIRCLE_WINDOW), &FindScene::DisableCircleWindow};
Process *CreateFindScene(void) {
    return new FindScene();
}

s32 FindScene::TryInitOnCreate() {
    void *bg3CharFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NCG_BIN);
    if (bg3CharFile == NULL) {
        return FALSE;
    }
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1218;
    UncompressToHalfwords(bg3CharFile, G2_GetBG3CharPtr());
    void *bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NCL_BIN);
    GX_LoadBGPltt(bgFile, 96, 416);
    FreeBlockIfNotNull(bgFile);
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI1_NSC_BIN);
    GX_LoadBG3Scr(bgFile, 0, 2048);
    FreeBlockIfNotNull(bgFile);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT &= ~3;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1410;
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCG_BIN);
    UncompressToHalfwords(bgFile, BG2_CHAR_U8() + 16384);
    FreeBlockIfNotNull(bgFile);
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GX_LoadBGPltt(bgFile, 64, 32);
    FreeBlockIfNotNull(bgFile);
    MIi_CpuClear16(0x23e1, G2_GetBG2ScrPtr(), 2048);
    void *objCharFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_LUIGI_NCG_BIN);
    void *objPaletteFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_LUIGI_NCL_BIN);
    UncompressToHalfwords(objCharFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteFile, 0, 256);
    reg_G2S_DB_BG2CNT &= ~3;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1210;
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCG_BIN);
    UncompressToHalfwords(bgFile, SUB_BG2_CHAR_U8() + 16384);
    FreeBlockIfNotNull(bgFile);
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GXS_LoadBGPltt(bgFile, 480, 32);
    FreeBlockIfNotNull(bgFile);
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_NSC_BIN);
    GXS_LoadBG2Scr(bgFile, 0, 2048);
    FreeBlockIfNotNull(bgFile);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT &= ~3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1410;
    bgFile = LoadFileToHeapAndStoreCache(FILE_MG_LUIGI_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN);
    MIi_CpuClear16(0xf3e1, G2S_GetBG3ScrPtr(), 2048);
    FreeBlockIfNotNull(bgFile);
    UncompressToHalfwords(objCharFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteFile, 0, 256);
    FreeBlockIfNotNull(objCharFile);
    FreeBlockIfNotNull(objPaletteFile);
    mRound.mCorrectRoundCount = 0;
    ResetRoundState();
    mRound.mPatternIndex = 255;
    RefreshPatternIndex();
    mRound.mState = FIND_STATE_START_CURTAINS;
    FreeBlockIfNotNull(bg3CharFile);
    SetScreenGap(48);
    mRound.mSecondsRemaining = FIND_ROUND_SECONDS_REMAINING_START;
    OpenButton(14, 128, 168, 1, -1, 16);
    gValueTableKindX = 128;
    gValueTableKindY = -28;
    mTallyCount = 0;
    return TRUE;
}

s32 FindScene::AdvanceOnExecute() {
    (this->*gFindStateAdvanceFuncs[mRound.mState])();
    return TRUE;
}

s32 FindScene::DrawObject() {
    DrawTally(224, 20, 1);
    DrawCurtains();
    DrawCorrectPopup();
    DrawPenaltyPopups();
    DrawTargetKind();
    DrawSecondsRemaining();
    DrawPieces();
    return TRUE;
}

void FindScene::ResetForStartCode(s32 startCode) {
    if (mRound.mIsCorrect != 0) {
        mRound.mCorrectRoundCount++;
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    }
    if (startCode == 18) {
        mRound.mSecondsRemaining = FIND_ROUND_SECONDS_REMAINING_START;
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
        if (gLiveObject != NULL) {
            gLiveObject->mTallyCount = 0;
        }
        SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTallyCount : 0);
    }
    RemoveButtonsOfKind(47);
    ResetRoundState();
    RefreshPatternIndex();
    mRound.mState = FIND_STATE_START_CURTAINS;
    gMainDispcntFlags |= 4;
    gSubDispcntFlags &= ~4;
    OpenButton(14, 128, 168, 1, -1, 16);
}

void FindScene::StartCurtainsAndRefreshTarget() {
    mRound.mIsTargetKindShown = 0;
    StartCurtains();
    mRound.mState = FIND_STATE_PLACE_PIECES;
    RefreshTargetKindAndTiles();
}

void FindScene::PlacePiecesAndAdvanceCurtains() {
    for (s32 placeCount = 0; placeCount < 8; placeCount++) {
        PlaceNextPiece();
    }
    if (!AdvanceCurtains()) {
        return;
    }
    if (mRound.mIsLayoutReady != 0) {
        mRound.mState = FIND_STATE_ADVANCE_PIECES;
        mRound.mUnk_c65 = 0;
    }
}

void FindScene::AdvanceSecondsPiecesTouchAndPopups() {
    AdvanceSecondsRemaining();
    if (mRound.mState == FIND_STATE_RESULT) {
        return;
    }
    AdvancePieces();
    AdvancePieceTouch();
    AdvancePenaltyPopups();
}

void FindScene::AdvanceResultState() {
    AdvanceCircleWindow();
    if (mRound.mIsCircleWindowEnabled == 0) {
        return;
    }
    AdvancePenaltyPopups();
    AdvanceCorrectPopup();
    s32 blinkingCount = 0;
    for (s32 pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        if (mRound.mIsActive[pieceIndex] != 0 && mRound.mPieceState[pieceIndex] == FIND_PIECE_STATE_BLINK) {
            blinkingCount++;
            (this->*gFindPieceStateAdvanceFuncs[mRound.mPieceState[pieceIndex]])(pieceIndex);
        }
    }
    if (blinkingCount != 0) {
        return;
    }
    for (s32 hidePieceIndex = 0; hidePieceIndex < 120; hidePieceIndex++) {
        if (mRound.mIsVisible[hidePieceIndex] == 1) {
            mRound.mIsVisible[hidePieceIndex] = 0;
        }
    }
    if (mRound.mResultTimer == 0) {
        return;
    }
    mRound.mIsTargetKindShown = 1;
    mRound.mResultTimer--;
    if ((s16) mRound.mResultTimer > 0) {
        return;
    }
    mRound.mResultTimer = 0;
    mRound.mIsTargetKindShown = 0;
    if (mRound.mIsCorrect != 0) {
        s32 roundRemainder = mRoundIndex;
        while (roundRemainder >= 5) {
            roundRemainder -= 5;
        }
        if (roundRemainder != 4) {
            ResetForStartCode(-1);
        } else {
            StartStateAndClearRevealIfLive(1);
        }
    } else {
        StartStateAndClearRevealIfLive(18);
    }
    mIsEntryEnabled = 0;
}

void FindScene::ResetRoundState() {
    s32 popupIndex;
    s32 pieceIndex;
    s32 cellX;
    s32 cellY;
    s32 curtainIndex;
    for (pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        mRound.mPosX[pieceIndex] = 0;
        mRound.mPosY[pieceIndex] = 0;
        mRound.mVelocityX[pieceIndex] = 0;
        mRound.mVelocityY[pieceIndex] = 0;
        mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
        mRound.mIsActive[pieceIndex] = 0;
        mRound.mKind[pieceIndex] = 0;
        mRound.mBlinkTimer[pieceIndex] = 0;
        mRound.mAngleOrStep[pieceIndex] = 0;
        mRound.mIsVisible[pieceIndex] = 0;
    }

    for (popupIndex = 0; popupIndex < 16; popupIndex++) {
        mPenaltyPopups[popupIndex].mPosX = 0;
        mPenaltyPopups[popupIndex].mPosY = 0;
        mPenaltyPopups[popupIndex].mTimer = 0;
        mPenaltyPopups[popupIndex].mIsActive = 0;
        mPenaltyPopups[popupIndex].mIsVisible = 0;
    }

    for (curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mIsVisible = 0;
    }

    mCorrectPopup.mIsActive = 0;
    mCorrectPopup.mIsVisible = 0;
    mCircleWindow[0].mIsActive = 0;
    mCircleCenterX = 0;
    mCircleCenterY = 0;
    mCircleWindow[0].mState = FIND_WINDOW_STATE_ENABLE;
    mCircleWindow[0].mRadius = 0;
    for (cellX = 0; cellX < 13; cellX++) {
        for (cellY = 0; cellY < 9; cellY++) {
            mRound.mIsCellTaken[cellX][cellY] = 0;
        }
    }

    mRound.mIsTargetKindShown = 0;
    mRound.mTargetX = 128;
    mRound.mTargetY = 96;
    mRound.mResultTimer = 0;
    mRound.mTargetNumberOrPlacedCount = 0;
    mRound.mUnk_c65 = 1;
    mRound.mIsCorrect = 0;
    mRound.mIsLayoutReady = 0;
    mRound.mIsCircleWindowEnabled = 0;
}

void FindScene::RefreshPatternIndex() {
    mRound.mPrevPatternIndex = mRound.mPatternIndex;
    s32 patternIndex = mRoundIndex;
    if (patternIndex >= 20) {
        s32 randomOffset = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 10 >> 15;
        if (randomOffset + 10 == mRound.mPrevPatternIndex) {
            randomOffset += ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 9 >> 15) + 1;
            if (randomOffset >= 10) {
                randomOffset -= 10;
            }
        }
        patternIndex = randomOffset + 10;
    }
    mRound.mPatternIndex = patternIndex;
}

void FindScene::RefreshTargetKindAndTiles() {
    s32 tableOffset = 0;
    if (mRound.mSecondsRemaining >= 20) {
        tableOffset = 20;
    } else if (mRound.mSecondsRemaining >= 10) {
        tableOffset = 10;
    }
    mRound.mTargetKind =
        gTargetKindTable[tableOffset +
                         ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 10 >> 15)];
    u16 patternIndex = mRound.mPatternIndex;
    if (patternIndex == 9) {
        mRound.mTargetKind = 1;
    }
    if (patternIndex == 14 || patternIndex == 16 || patternIndex == 17 || patternIndex == 19) {
        if (mRound.mTargetKind == 3) {
            mRound.mTargetKind = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15;
        }
    }
    for (s32 rowIndex = 0; rowIndex < 8; rowIndex++) {
        u16 *screenDest = BG3_SCR_U16() + 236 + rowIndex * 32;
        u16 sourceIndex = gTargetKindTileIndices[mRound.mTargetKind] + rowIndex * 32;
        for (s32 columnIndex = 0; columnIndex < 8; columnIndex++) {
            MIi_CpuClear16(BG3_SCR_U16()[sourceIndex], screenDest, 2);
            sourceIndex++;
            screenDest++;
        }
    }
}

void FindScene::PlaceNextPiece() {
    if (mRound.mIsLayoutReady != 0) {
        return;
    }
    u16 patternIndex = mRound.mPatternIndex;
    if (gLayoutStyles[patternIndex] != 0) {
        PlacePiecesInFixedLayout();
        return;
    }
    s32 pieceIndex;
    u16 pieceCount = gPatternPieceCounts[patternIndex];
    pieceIndex = mRound.mTargetNumberOrPlacedCount;
    u32 first = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
    mRound.mKind[pieceIndex] = (first >> 16 & 0x7fff) * 4 >> 15;
    if (mRound.mTargetKind == mRound.mKind[pieceIndex]) {
        mRound.mKind[pieceIndex] +=
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 1;
        mRound.mKind[pieceIndex] &= 3;
    }
    s32 cellX;
    s32 cellY;
    if (pieceIndex == 0) {
        do {
            cellX = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 13 >> 15;
            cellY = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 9 >> 15;
        } while (cellX >= 6 && cellX <= 10 && cellY >= 4 && cellY <= 8);
        s32 targetJitterX;
        s32 targetJitterY;
        targetJitterX = targetJitterY = -2;
        targetJitterX += (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15;
        targetJitterY += (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15;
        if (gTargetFirstFlags[patternIndex] != 0) {
            mRound.mPosX[0] = (cellX * 20 + (targetJitterX + 8)) << 12;
            mRound.mPosY[0] = (cellY * 20 + (targetJitterY + 16)) << 12;
            mRound.mIsActive[0] = 1;
            mRound.mPieceState[0] = FIND_PIECE_STATE_ENTER_MOVEMENT;
            mRound.mKind[0] = mRound.mTargetKind;
            mRound.mIsCellTaken[cellX][cellY] = 1;
            mRound.mTargetNumberOrPlacedCount++;
            return;
        }
        s32 targetPieceIndex = pieceCount - 1;
        mRound.mPosX[targetPieceIndex] = (cellX * 20 + 8) << 12;
        mRound.mPosY[targetPieceIndex] = (cellY * 20 + 16) << 12;
        mRound.mIsActive[targetPieceIndex] = 1;
        mRound.mPieceState[targetPieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
        mRound.mKind[targetPieceIndex] = mRound.mTargetKind;
        mRound.mIsCellTaken[cellX][cellY] = 1;
    }
    s32 attemptCount = 0;
    for (;;) {
        if (attemptCount >= 100) {
            cellX++;
            if (cellX >= 12) {
                cellY++;
                cellX = 0;
                if (cellY >= 11) {
                    cellY = 0;
                }
            }
        } else {
            cellX = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 13 >> 15;
            cellY = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 9 >> 15;
        }
        if (mRound.mIsCellTaken[cellX][cellY] == 0) {
            s32 jitterX;
            s32 jitterY;
            jitterX = jitterY = -2;
            jitterX += (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15;
            jitterY += (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15;
            mRound.mPosX[pieceIndex] = (cellX * 20 + (jitterX + 8)) << 12;
            mRound.mPosY[pieceIndex] = (cellY * 20 + (jitterY + 16)) << 12;
            mRound.mIsCellTaken[cellX][cellY] = 1;
            break;
        }
        attemptCount++;
    }
    mRound.mIsActive[pieceIndex] = 1;
    mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
    mRound.mTargetNumberOrPlacedCount++;
    s32 placeLimit;
    if (gTargetFirstFlags[patternIndex] != 0) {
        placeLimit = pieceCount;
    } else {
        placeLimit = pieceCount - 1;
    }
    if (mRound.mTargetNumberOrPlacedCount >= placeLimit) {
        if (patternIndex == 14 || patternIndex == 16 || patternIndex == 17 || patternIndex == 19) {
            mRound.mPosX[pieceIndex] = mRound.mPosX[pieceCount - 1];
            mRound.mPosY[pieceIndex] = mRound.mPosY[pieceCount - 1] - 0x14000;
        }
        mRound.mIsLayoutReady = 1;
        if (gTargetFirstFlags[patternIndex] != 0) {
            mRound.mTargetNumberOrPlacedCount = 1;
        } else {
            mRound.mTargetNumberOrPlacedCount = pieceCount;
        }
    }
    if (mRound.mIsLayoutReady == 0) {
        return;
    }
    mRound.mKindAngles[0] = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 12;
    mRound.mKindAngles[1] = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 12;
    mRound.mKindAngles[2] = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 12;
    mRound.mKindAngles[3] = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 12;
}

void FindScene::PlacePiecesInFixedLayout() {
    u8 layoutStyle = gLayoutStyles[mRound.mPatternIndex];
    if (layoutStyle == 1) {
        s32 pieceIndex = 0;
        s32 kindSeed = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        mRound.mTargetNumberOrPlacedCount =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        for (s32 rowIndex = 0; rowIndex < 2; rowIndex++) {
            for (s32 columnIndex = 0; columnIndex < 2; columnIndex++) {
                mRound.mPosX[pieceIndex] = (0x70 + columnIndex * 32) << 12;
                mRound.mPosY[pieceIndex] = (0x50 + rowIndex * 32) << 12;
                mRound.mIsActive[pieceIndex] = 1;
                mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
                mRound.mKind[pieceIndex] = (kindSeed + pieceIndex) & 3;
                if (mRound.mTargetKind == mRound.mKind[pieceIndex]) {
                    mRound.mTargetNumberOrPlacedCount = pieceIndex + 1;
                }
                pieceIndex++;
            }
        }
    } else if (layoutStyle == 2) {
        s32 pieceIndex = 0;
        mRound.mTargetNumberOrPlacedCount =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) + 1;
        for (s32 gridRowIndex = 0; gridRowIndex < 4; gridRowIndex++) {
            for (s32 columnIndex = 0; columnIndex < 4; columnIndex++) {
                mRound.mPosX[pieceIndex] = (0x50 + columnIndex * 32) << 12;
                mRound.mPosY[pieceIndex] = (0x30 + gridRowIndex * 32) << 12;
                mRound.mIsActive[pieceIndex] = 1;
                mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
                u32 first = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
                mRound.mKind[pieceIndex] = first;
                if (mRound.mTargetKind == mRound.mKind[pieceIndex]) {
                    u32 second = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff);
                    mRound.mKind[pieceIndex] += (u8) (second * 3 >> 15) + 1;
                    mRound.mKind[pieceIndex] &= 3;
                }
                if (pieceIndex == mRound.mTargetNumberOrPlacedCount - 1) {
                    mRound.mKind[pieceIndex] = mRound.mTargetKind;
                }
                pieceIndex++;
            }
        }
    } else if (layoutStyle == 3) {
        s32 pieceIndex = 0;
        mRound.mTargetNumberOrPlacedCount =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 48 >> 15) + 1;
        for (s32 gridRowIndex = 0; gridRowIndex < 6; gridRowIndex++) {
            for (s32 columnIndex = 0; columnIndex < 8; columnIndex++) {
                mRound.mPosX[pieceIndex] = (0x10 + columnIndex * 32) << 12;
                mRound.mPosY[pieceIndex] = (0x10 + gridRowIndex * 32) << 12;
                mRound.mIsActive[pieceIndex] = 1;
                mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
                u32 first = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
                mRound.mKind[pieceIndex] = first;
                if (mRound.mTargetKind == mRound.mKind[pieceIndex]) {
                    u32 second = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff);
                    mRound.mKind[pieceIndex] += (u8) (second * 3 >> 15) + 1;
                    mRound.mKind[pieceIndex] &= 3;
                }
                if (pieceIndex == mRound.mTargetNumberOrPlacedCount - 1) {
                    mRound.mKind[pieceIndex] = mRound.mTargetKind;
                }
                pieceIndex++;
            }
        }
    } else {
        s32 pieceIndex = 0;
        mRound.mTargetNumberOrPlacedCount =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) + 1;
        for (s32 columnSlot = 0; columnSlot < 8; columnSlot++) {
            mRound.mPosX[pieceIndex] = (0x10 + columnSlot * 32) << 12;
            mRound.mPosY[pieceIndex] = -0x5000;
            mRound.mIsActive[pieceIndex] = 1;
            mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
            u32 first = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            mRound.mKind[pieceIndex] = (first >> 16 & 0x7fff) * 3 >> 15;
            if (mRound.mTargetKind == mRound.mKind[pieceIndex]) {
                u32 second = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
                mRound.mKind[pieceIndex] += (u8) (((second >> 16 & 0x7fff) * 2 >> 15) + 1);
                if (mRound.mKind[pieceIndex] >= 3) {
                    mRound.mKind[pieceIndex] = 0;
                }
            }
            if (pieceIndex == mRound.mTargetNumberOrPlacedCount - 1) {
                mRound.mKind[pieceIndex] = mRound.mTargetKind;
            }
            pieceIndex++;
        }
    }
    for (s32 directionIndex = 0; directionIndex < 8; directionIndex++) {
        mRound.mColumnDirections[directionIndex] =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
    }
    for (s32 directionIndex = 0; directionIndex < 6; directionIndex++) {
        mRound.mRowDirections[directionIndex] =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
    }
    mRound.mIsLayoutReady++;
}

void FindScene::AdvancePieceTouch() {
    s32 touchIndex = gTouchRecordIndex;
    BOOL isNewTouch = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            isNewTouch = TRUE;
        }
    }
    if (isNewTouch == 0) {
        return;
    }
    s32 targetDeltaX = gTouchRecords[touchIndex].mX - (mRound.mPosX[mRound.mTargetNumberOrPlacedCount - 1] >> 12);
    s32 targetDeltaY = gTouchRecords[touchIndex].mY - (mRound.mPosY[mRound.mTargetNumberOrPlacedCount - 1] >> 12);
    if (targetDeltaX <= 16 && targetDeltaX >= -16 && targetDeltaY <= 16 && targetDeltaY >= -16) {
        StartResult(1);
        StartCorrectPopup(mRound.mTargetNumberOrPlacedCount - 1);
        s32 tierIndex = 0;
        if (mRoundIndex >= 10) {
            tierIndex = 2;
        } else if (mRoundIndex >= 5) {
            tierIndex = 1;
        }
        StartSound(NCS_SE_SYS_CORRECT_CHIME);
        StartSound(gCorrectSoundIdsByTier[tierIndex] + mRound.mTargetKind * 8);
        return;
    }
    for (s32 pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        if (mRound.mIsActive[pieceIndex] == 1 && mRound.mPieceState[pieceIndex] != FIND_PIECE_STATE_BLINK) {
            s32 pieceDeltaX = gTouchRecords[touchIndex].mX - (mRound.mPosX[pieceIndex] >> 12);
            s32 pieceDeltaY = gTouchRecords[touchIndex].mY - (mRound.mPosY[pieceIndex] >> 12);
            if (pieceDeltaX <= 16 && pieceDeltaX >= -16 && pieceDeltaY <= 16 && pieceDeltaY >= -16) {
                AddPenaltyPopup(pieceIndex);
                mRound.mIsCorrect = 0;
                mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_BLINK;
                mRound.mBlinkTimer[pieceIndex] = 64;
                if (mRound.mSecondsRemaining == 0) {
                    return;
                }
                s32 soundPan = ((mRound.mPosX[mRound.mTargetNumberOrPlacedCount - 1] >> 12) - 128) * 48 >> 7;
                if (soundPan >= 48) {
                    soundPan = 48;
                }
                if (soundPan <= -48) {
                    soundPan = -48;
                }
                StartSoundSeqArcAndSetTrackPan(1, mRound.mTargetKind * 8 + 78, 0xffff, soundPan);
                StartSound(NCS_SE_SYS_BUZZER);
                return;
            }
        }
    }
}

void FindScene::StartResult(s32 isCorrect) {
    mRound.mTargetX = mRound.mPosX[mRound.mTargetNumberOrPlacedCount - 1] >> 12;
    mRound.mTargetY = mRound.mPosY[mRound.mTargetNumberOrPlacedCount - 1] >> 12;
    mRound.mIsTargetKindShown = 96;
    mRound.mState = FIND_STATE_RESULT;
    mRound.mResultTimer = 200;
    s32 roundRemainder = mRoundIndex;
    while (roundRemainder >= 5) {
        roundRemainder -= 5;
    }
    if (roundRemainder != 4) {
        mRound.mResultTimer += 8;
    }
    if (isCorrect == 0) {
        mRound.mResultTimer = 128;
    }
    mRound.mIsCorrect = isCorrect;
    StartCircleWindow();
}

void FindScene::AdvancePieces() {
    for (s32 pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        if (mRound.mIsActive[pieceIndex] != 0) {
            (this->*gFindPieceStateAdvanceFuncs[mRound.mPieceState[pieceIndex]])(pieceIndex);
        }
    }
}

void FindScene::EnterMovementByPattern(s32 pieceIndex) {
    u16 patternIndex = mRound.mPatternIndex;
    mRound.mIsVisible[pieceIndex] = 1;
    mRound.mIsStarted[pieceIndex] = 0;
    mRound.mPieceState[pieceIndex] = gPatternPieceStates[patternIndex] + 1;
}

void FindScene::ClearPieceVelocity(s32 pieceIndex) {
    mRound.mVelocityX[pieceIndex] = 0;
    mRound.mVelocityY[pieceIndex] = 0;
}

void FindScene::WrapPiecePosition(s32 pieceIndex) {
    s32 pixelX = mRound.mPosX[pieceIndex] >> 12;
    s32 pixelY = mRound.mPosY[pieceIndex] >> 12;
    if (pixelX > 272) {
        mRound.mPosX[pieceIndex] = -0x10000;
    }
    if (pixelX < -16) {
        mRound.mPosX[pieceIndex] = 0x110000;
    }
    if (pixelY > 208) {
        mRound.mPosY[pieceIndex] = -0x10000;
    }
    if (pixelY < -16) {
        mRound.mPosY[pieceIndex] = 0xd0000;
    }
}

void FindScene::AdvanceMoveAtFixedAngle(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mAngleOrStep[pieceIndex] = 0x6000;
        mRound.mIsStarted[pieceIndex]++;
        return;
    }
    s32 angleIndexX = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaX =
        (((s64) FX_SinCosTable_[angleIndexX * 2 + 1] * gFixedAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosX[pieceIndex] += deltaX;
    s32 angleIndexY = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaY = (((s64) FX_SinCosTable_[angleIndexY * 2] * gFixedAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosY[pieceIndex] += deltaY;
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveAtKindAngle(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mAngleOrStep[pieceIndex] = mRound.mKindAngles[mRound.mKind[pieceIndex]];
        mRound.mIsStarted[pieceIndex]++;
        return;
    }
    s32 angleIndexX = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaX =
        (((s64) FX_SinCosTable_[angleIndexX * 2 + 1] * gKindAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosX[pieceIndex] += deltaX;
    s32 angleIndexY = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaY = (((s64) FX_SinCosTable_[angleIndexY * 2] * gKindAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosY[pieceIndex] += deltaY;
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveVertical(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mIsStarted[pieceIndex]++;
        if (mRound.mColumnDirections[pieceIndex & 7] != 0) {
            mRound.mAngleOrStep[pieceIndex] = 0x4000;
        } else {
            mRound.mAngleOrStep[pieceIndex] = 0xc000;
        }
        return;
    }
    s32 angleIndexX = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaX =
        (((s64) FX_SinCosTable_[angleIndexX * 2 + 1] * gVerticalSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosX[pieceIndex] += deltaX;
    s32 angleIndexY = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaY = (((s64) FX_SinCosTable_[angleIndexY * 2] * gVerticalSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosY[pieceIndex] += deltaY;
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveHorizontal(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mIsStarted[pieceIndex]++;
        s32 columnIndex = pieceIndex;
        s32 rowIndex = 0;
        while (columnIndex >= 8) {
            columnIndex -= 8;
            rowIndex++;
        }
        if (mRound.mRowDirections[rowIndex] != 0) {
            mRound.mAngleOrStep[pieceIndex] = 0x8000;
        } else {
            mRound.mAngleOrStep[pieceIndex] = 0;
        }
        return;
    }
    s32 angleIndexX = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaX =
        (((s64) FX_SinCosTable_[angleIndexX * 2 + 1] * gHorizontalSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosX[pieceIndex] += deltaX;
    s32 angleIndexY = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaY = (((s64) FX_SinCosTable_[angleIndexY * 2] * gHorizontalSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosY[pieceIndex] += deltaY;
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveAtRandomAngle(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mAngleOrStep[pieceIndex] =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) << 12;
        mRound.mIsStarted[pieceIndex]++;
        return;
    }
    s32 angleIndexX = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaX =
        (((s64) FX_SinCosTable_[angleIndexX * 2 + 1] * gRandomAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosX[pieceIndex] += deltaX;
    s32 angleIndexY = mRound.mAngleOrStep[pieceIndex] >> 4;
    s32 deltaY =
        (((s64) FX_SinCosTable_[angleIndexY * 2] * gRandomAngleSpeeds[mRound.mKind[pieceIndex]] + 0x800) >> 12);
    mRound.mPosY[pieceIndex] += deltaY;
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveSideToSide(s32 pieceIndex) {
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mAngleOrStep[pieceIndex] = 0;
        mRound.mIsStarted[pieceIndex]++;
        if (mRound.mKind[pieceIndex] == 0) {
            mRound.mVelocityX[pieceIndex] = gSideVelocityLimits[mRound.mKind[pieceIndex]];
        } else {
            mRound.mVelocityX[pieceIndex] = -gSideVelocityLimits[mRound.mKind[pieceIndex]];
        }
        mRound.mVelocityY[pieceIndex] = gSideStartVelocitiesY[mRound.mKind[pieceIndex]];
        return;
    }
    mRound.mPosX[pieceIndex] += mRound.mVelocityX[pieceIndex];
    mRound.mPosY[pieceIndex] += mRound.mVelocityY[pieceIndex];
    if (mRound.mAngleOrStep[pieceIndex] == 0) {
        if (mRound.mVelocityX[pieceIndex] > 0) {
            mRound.mVelocityX[pieceIndex] -= gSideVelocityChanges[mRound.mKind[pieceIndex]];
            if (mRound.mVelocityX[pieceIndex] <= 0) {
                mRound.mVelocityX[pieceIndex] = 0;
                mRound.mAngleOrStep[pieceIndex] = 2;
            }
        } else if (mRound.mVelocityX[pieceIndex] < 0) {
            mRound.mVelocityX[pieceIndex] += gSideVelocityChanges[mRound.mKind[pieceIndex]];
            if (mRound.mVelocityX[pieceIndex] >= 0) {
                mRound.mVelocityX[pieceIndex] = 0;
                mRound.mAngleOrStep[pieceIndex] = 1;
            }
        }
    } else if (mRound.mAngleOrStep[pieceIndex] == 1) {
        mRound.mVelocityX[pieceIndex] += gSideVelocityChanges[mRound.mKind[pieceIndex]];
        if (mRound.mVelocityX[pieceIndex] >= gSideVelocityLimits[mRound.mKind[pieceIndex]]) {
            mRound.mAngleOrStep[pieceIndex] = 0;
        }
    } else {
        mRound.mVelocityX[pieceIndex] -= gSideVelocityChanges[mRound.mKind[pieceIndex]];
        if (mRound.mVelocityX[pieceIndex] <= -gSideVelocityLimits[mRound.mKind[pieceIndex]]) {
            mRound.mAngleOrStep[pieceIndex] = 0;
        }
    }
    WrapPiecePosition(pieceIndex);
}

void FindScene::AdvanceMoveAndReflect(s32 pieceIndex) {
    s16 tableValueY;
    if (mRound.mIsStarted[pieceIndex] == 0) {
        mRound.mAngleOrStep[pieceIndex] =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15 << 12;
        mRound.mIsStarted[pieceIndex]++;
        return;
    }
    s32 angleIndex = mRound.mAngleOrStep[pieceIndex] >> 4;
    mRound.mPosX[pieceIndex] +=
        (s32) ((s64) FX_SinCosTable_[angleIndex * 2 + 1] * gReflectSpeeds[mRound.mKind[pieceIndex]] + 0x800 >> 12);
    tableValueY = FX_SinIdx(mRound.mAngleOrStep[pieceIndex]);
    mRound.mPosY[pieceIndex] += MUL_FIXED12_ROUNDED(tableValueY, gReflectSpeeds[mRound.mKind[pieceIndex]]);
    s32 pixelX = mRound.mPosX[pieceIndex] >> 12;
    s32 pixelY = mRound.mPosY[pieceIndex] >> 12;
    if (pixelX > 248) {
        mRound.mAngleOrStep[pieceIndex] = 0x8000 - mRound.mAngleOrStep[pieceIndex];
        mRound.mPosX[pieceIndex] = 0xf8000;
    } else if (pixelX < 8) {
        mRound.mAngleOrStep[pieceIndex] = 0x8000 - mRound.mAngleOrStep[pieceIndex];
        mRound.mPosX[pieceIndex] = 0x8000;
    }
    if (pixelY > 184) {
        mRound.mAngleOrStep[pieceIndex] = -mRound.mAngleOrStep[pieceIndex];
        mRound.mPosY[pieceIndex] = 0xb8000;
    } else if (pixelY < 8) {
        mRound.mAngleOrStep[pieceIndex] = -mRound.mAngleOrStep[pieceIndex];
        mRound.mPosY[pieceIndex] = 0x8000;
    }
}

void FindScene::AdvancePieceBlink(s32 pieceIndex) {
    mRound.mBlinkTimer[pieceIndex]--;
    if ((s16) mRound.mBlinkTimer[pieceIndex] < 0) {
        mRound.mBlinkTimer[pieceIndex] = 0;
    }
    if ((mRound.mBlinkTimer[pieceIndex] >> 2 & 1) != 0) {
        mRound.mIsVisible[pieceIndex] = 0;
    } else {
        mRound.mIsVisible[pieceIndex] = 1;
    }
    if (mRound.mBlinkTimer[pieceIndex] != 0) {
        return;
    }
    mRound.mPieceState[pieceIndex] = FIND_PIECE_STATE_ENTER_MOVEMENT;
    mRound.mIsVisible[pieceIndex] = 1;
}

void FindScene::DrawTargetKind() {
    if (mRound.mIsTargetKindShown == 0) {
        return;
    }
    DrawMatrixEntryOnLowerAsIs(gEntriesByKind[mRound.mTargetKind], mRound.mTargetX, mRound.mTargetY, NULL);
}

void FindScene::AddPenaltyPopup(s32 pieceIndex) {
    for (s32 popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mPenaltyPopups[popupIndex].mIsActive == 0) {
            mPenaltyPopups[popupIndex].mIsActive = 1;
            mPenaltyPopups[popupIndex].mIsVisible = 1;
            mPenaltyPopups[popupIndex].mTimer = 16;
            mPenaltyPopups[popupIndex].mPosX = mRound.mPosX[pieceIndex];
            mPenaltyPopups[popupIndex].mPosY = mRound.mPosY[pieceIndex];
            mPenaltyPopups[popupIndex].mVelocityY = 0x1100;
            mPenaltyPopups[popupIndex].mStep = FIND_PENALTY_POPUP_STEP_RISE_THEN_TIMER;
            mRound.mSecondsRemaining -= 10;
            if ((s16) mRound.mSecondsRemaining < 0) {
                mRound.mSecondsRemaining = 0;
            }
            return;
        }
    }
}

void FindScene::AdvancePenaltyPopups() {
    for (s32 popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mPenaltyPopups[popupIndex].mIsActive != 0) {
            if (mPenaltyPopups[popupIndex].mStep == FIND_PENALTY_POPUP_STEP_RISE_THEN_TIMER) {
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

void FindScene::DrawPenaltyPopups() {
    s32 *leftMatrix = NULL;
    s32 *middleMatrix = NULL;
    s32 *rightMatrix = NULL;
    for (s32 popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mPenaltyPopups[popupIndex].mIsVisible != 0) {
            s32 drawX = mPenaltyPopups[popupIndex].mPosX >> 12;
            s32 drawY = mPenaltyPopups[popupIndex].mPosY >> 12;
            if (drawX <= 16) {
                drawX = 16;
            }
            if (drawX >= 224) {
                drawX = 224;
            }
            if (drawY <= 8) {
                drawY = 8;
            }
            if (drawY >= 184) {
                drawY = 184;
            }
            DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[11], drawX - 16, drawY, leftMatrix);
            DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[41], drawX, drawY, middleMatrix);
            DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[40], drawX + 16, drawY, rightMatrix);
        }
    }
}

void FindScene::DrawPieces() {
    if (mRound.mState == FIND_STATE_START_CURTAINS) {
        return;
    }
    for (s32 pieceIndex = 0; pieceIndex < 120; pieceIndex++) {
        if (mRound.mIsVisible[pieceIndex] == 1) {
            DrawEntriesOnLower(gEntriesByKind[mRound.mKind[pieceIndex]], mRound.mPosX[pieceIndex] >> 12,
                               mRound.mPosY[pieceIndex] >> 12, -1, 0);
        }
    }
}

void FindScene::AdvanceSecondsRemaining() {
    if (mRound.mSecondsRemaining != 0) {
        mRound.mSecondFrames++;
        if (mRound.mSecondFrames < 60) {
            return;
        }
        mRound.mSecondFrames = 0;
        mRound.mSecondsRemaining--;
        if ((s16) mRound.mSecondsRemaining <= 0) {
            mRound.mSecondsRemaining = 0;
        }
        if (mRound.mSecondsRemaining <= 2) {
            StartSound2(NCS_SE_MGT_COUNT_TIMER_0);
        } else {
            StartSound2(NCS_SE_MGT_COUNT_TIMER_1);
        }
    } else {
        StartSound2(mRound.mTargetKind * 8 + 79);
        StartSound(NCS_SE_SYS_BUZZER);
        StartResult(0);
    }
}

void FindScene::DrawSecondsRemaining() {
    if (mRound.mState < FIND_STATE_ADVANCE_PIECES) {
        return;
    }
    DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[3], 128, 16, NULL);
    DrawNumberWithMatrix(128, 40, mRound.mSecondsRemaining, 1, -1, 0x800, 0);
}

void FindScene::StartCurtains() {
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        mCurtains[curtainIndex].mIsActive = 1;
        mCurtains[curtainIndex].mState = FIND_CURTAIN_STATE_START_SLIDE;
        mCurtains[curtainIndex].mTimer = 0;
        mCurtains[curtainIndex].mMoveFrames = 0;
        mCurtains[curtainIndex].mIsVisible = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
    }
}

BOOL FindScene::AdvanceCurtains() {
    s32 activeCurtainCount = 0;
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        if (mCurtains[curtainIndex].mIsActive != 0) {
            (this->*gFindCurtainStateAdvanceFuncs[mCurtains[curtainIndex].mState])(curtainIndex);
            activeCurtainCount++;
        }
    }
    return activeCurtainCount == 0;
}

void FindScene::StartCurtainSlide(s32 curtainIndex) {
    if (mCurtains[curtainIndex].mTimer != 0) {
        mCurtains[curtainIndex].mTimer--;
        if ((s16) mCurtains[curtainIndex].mTimer < 0) {
            mCurtains[curtainIndex].mTimer = 0;
        }
        return;
    }
    u32 windowOutBits = (reg_G2_WINOUT & ~0x3f00) | 0x1800;
    reg_G2_WINOUT = windowOutBits | 0x2000;
    reg_G2_WINOUT = (reg_G2_WINOUT & ~0x3f) | 0x14;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | 0x8000;
    gMainDispcntBits13to15 = 4;
    mCurtains[curtainIndex].mPosX = gCurtainStartXs[curtainIndex] << 12;
    mCurtains[curtainIndex].mPosY = 0x60000;
    mCurtains[curtainIndex].mIsVisible = 1;
    mCurtains[curtainIndex].mState = FIND_CURTAIN_STATE_MOVE_STEP;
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
        mCurtains[curtainIndex].mState = FIND_CURTAIN_STATE_TO_CENTER_TIMED;
        if (curtainIndex != 0) {
            mCurtains[curtainIndex].mVelocityX = -0x7000;
        } else {
            mCurtains[curtainIndex].mVelocityX = 0x7000;
        }
    }
    mCurtains[curtainIndex].mPlayingSoundId = 0;
}

void FindScene::AdvanceCurtainMoveStep(s32 curtainIndex) {
    (this->*gFindCurtainMoveStepAdvanceFuncs[mCurtains[curtainIndex].mMoveStep])(curtainIndex);
}

void FindScene::AdvanceCurtainToEdge(s32 curtainIndex) {
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 pixelX = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX -= 0x100;
        if (pixelX >= 320) {
            mCurtains[curtainIndex].mPosX = 0x140000;
            mCurtains[curtainIndex].mMoveStep++;
            mCurtains[curtainIndex].mTimer = 16;
            mCurtains[curtainIndex].mVelocityX = -0x6000;
        }
    } else {
        mCurtains[curtainIndex].mVelocityX += 0x100;
        if (pixelX <= -64) {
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

void FindScene::AdvanceCurtainBackToCenter(s32 curtainIndex) {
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
    s32 pixelX = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX += 0x140;
        if (pixelX > 128) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
        RemoveButtonsOfKind(47);
        if (mBlinkCycles == 0) {
            mIsEntryEnabled = 1;
            mBlinkCycles = 1;
            mEntryBlinkFrames = 0;
        }
    } else {
        mCurtains[curtainIndex].mVelocityX -= 0x140;
        if (pixelX < 128) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
        RemoveButtonsOfKind(47);
        if (mBlinkCycles == 0) {
            mIsEntryEnabled = 1;
            mBlinkCycles = 1;
            mEntryBlinkFrames = 0;
        }
    }
}

void FindScene::AdvanceCurtainToCenter(s32 curtainIndex) {
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 pixelX = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX += 0x140;
        if (pixelX >= 128 && mCurtains[curtainIndex].mVelocityX > 0) {
            mCurtains[curtainIndex].mPosX = 0x80000;
            mCurtains[curtainIndex].mIsActive = 0;
            mCurtains[curtainIndex].mMoveStep = 0;
            if (curtainIndex == 0) {
                StartSound2(NCS_SE_MGS_SNR1);
            }
            return;
        }
        if (curtainIndex == 0) {
            mCurtains[curtainIndex].mPlayingSoundId =
                StartOrRenewEntryId(mCurtains[curtainIndex].mPlayingSoundId, 1, 0x147, 0);
        }
    } else {
        mCurtains[curtainIndex].mVelocityX -= 0x140;
        if (pixelX <= 128 && mCurtains[curtainIndex].mVelocityX < 0) {
            mCurtains[curtainIndex].mPosX = 0x80000;
            mCurtains[curtainIndex].mIsActive = 0;
            mCurtains[curtainIndex].mMoveStep = 0;
            if (curtainIndex == 0) {
                StartSound2(NCS_SE_MGS_SNR1);
            }
            return;
        }
        if (curtainIndex == 0) {
            mCurtains[curtainIndex].mPlayingSoundId =
                StartOrRenewEntryId(mCurtains[curtainIndex].mPlayingSoundId, 1, 0x147, 0);
        }
    }
}

void FindScene::AdvanceCurtainToCenterTimed(s32 curtainIndex) {
    mCurtains[curtainIndex].mMoveFrames++;
    if (mCurtains[curtainIndex].mMoveFrames == 26) {
        StartSound2(NCS_SE_MGS_SNR1);
    }
    mCurtains[curtainIndex].mPosX += mCurtains[curtainIndex].mVelocityX;
    s32 pixelX = mCurtains[curtainIndex].mPosX >> 12;
    if (curtainIndex == 0) {
        mCurtains[curtainIndex].mVelocityX -= 0x140;
        if (pixelX < 128) {
            return;
        }
        if (mCurtains[curtainIndex].mVelocityX <= 0) {
            return;
        }
        mCurtains[curtainIndex].mPosX = 0x80000;
        mCurtains[curtainIndex].mIsActive = 0;
        mCurtains[curtainIndex].mMoveStep = 0;
        RemoveButtonsOfKind(14);
    } else {
        mCurtains[curtainIndex].mVelocityX += 0x140;
        if (pixelX > 128) {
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

void FindScene::DrawCurtains() {
    for (s32 curtainIndex = 0; curtainIndex < 2; curtainIndex++) {
        if (mCurtains[curtainIndex].mIsVisible != 0) {
            s32 drawX = mCurtains[curtainIndex].mPosX >> 12;
            s32 drawY = mCurtains[curtainIndex].mPosY >> 12;
            OamSourceEntry *entry = gCurtainEntriesPointer;
            for (;;) {
                OamRecord *drawnEntry = DrawScaledEntryOnUpper(entry, drawX, drawY, -1, 1, 0x1000, 0);
                if (drawnEntry != NULL) {
                    u32 highNibble = (drawnEntry->mTileAndMatrixBits << 16) >> 28;
                    drawnEntry->mPositionAndFlags = (drawnEntry->mPositionAndFlags & ~0xc00) | 0x800;
                    drawnEntry->mTileBits = (drawnEntry->mTileBits & ~TILE_BITS_PALETTE_MASK) | (highNibble << 12);
                }
                if (entry->mUnk_06 == 0xffff) {
                    break;
                }
                entry++;
            }
        }
    }
}

void FindScene::StartCorrectPopup(s32 pieceIndex) {
    mCorrectPopup.mIsActive = 1;
    mCorrectPopup.mPosX = mRound.mPosX[pieceIndex];
    mCorrectPopup.mPosY = mRound.mPosY[pieceIndex];
    mCorrectPopup.mCounter = 16;
    mCorrectPopup.mStep = FIND_CORRECT_POPUP_STEP_RISE_THEN_TIMER;
    mCorrectPopup.mIsVisible = 1;
    mCorrectPopup.mSecondsToGive = 5;
    mCorrectPopup.mVelocityY = -0xf00;
}

void FindScene::AdvanceCorrectPopup() {
    if (mCorrectPopup.mIsActive == 0) {
        return;
    }
    if (mCorrectPopup.mStep == FIND_CORRECT_POPUP_STEP_RISE_THEN_TIMER) {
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
    } else if (mCorrectPopup.mStep == FIND_CORRECT_POPUP_STEP_TIMER_THEN_GIVE) {
        if (mCorrectPopup.mCounter != 0) {
            mCorrectPopup.mCounter--;
            if ((s32) mCorrectPopup.mCounter < 0) {
                mCorrectPopup.mCounter = 0;
            }
        } else {
            mCorrectPopup.mIsVisible = 0;
            mCorrectPopup.mStep++;
            ValueTableScene *liveObject = gLiveObject;
            if (liveObject != NULL) {
                if (liveObject->mTallyCount < VALUE_TABLE_SCENE_TALLY_COUNT_MAX) {
                    liveObject->mTallyCount++;
                }
                if (liveObject->mTallyCount > liveObject->mHighestTallyCount) {
                    liveObject->mHighestTallyCount = liveObject->mTallyCount;
                }
            }
            SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTallyCount : 0);
        }
    } else if (mCorrectPopup.mSecondsToGive != 0) {
        mCorrectPopup.mCounter++;
        if (mCorrectPopup.mCounter >= 4) {
            StartSound2(NCS_SE_MGS_TOUCH2);
            mCorrectPopup.mCounter = 0;
            mCorrectPopup.mSecondsToGive--;
            mRound.mSecondsRemaining++;
            if (mRound.mSecondsRemaining >= FIND_ROUND_SECONDS_REMAINING_MAX) {
                mRound.mSecondsRemaining = FIND_ROUND_SECONDS_REMAINING_MAX;
                mRound.mSecondFrames = 0;
            }
        }
    } else {
        mCorrectPopup.mIsActive = 0;
    }
}

void FindScene::DrawCorrectPopup() {
    if (mCorrectPopup.mIsVisible == 0) {
        return;
    }
    s32 drawX = mCorrectPopup.mPosX >> 12;
    s32 drawY = mCorrectPopup.mPosY >> 12;
    if (drawX <= 8) {
        drawX = 8;
    }
    if (drawX >= 240) {
        drawX = 240;
    }
    if (drawY <= 8) {
        drawY = 8;
    }
    if (drawY >= 184) {
        drawY = 184;
    }
    DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[10], drawX - 8, drawY, NULL);
    DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[25], drawX + 8, drawY, NULL);
}

void FindScene::StartCircleWindow() {
    mCircleWindow[0].mIsActive = 1;
    mCircleCenterX = 0x80000;
    mCircleCenterY = 0x60000;
    mCircleWindow[0].mState = FIND_WINDOW_STATE_ENABLE;
    mCircleWindow[0].mRadius = 0x40000;
    mCircleWindow[0].mUnk_04 = 0x1000;
    gUnreadIsWindowActive = 1;
}

void FindScene::AdvanceCircleWindow() {
    if (mCircleWindow[0].mIsActive == 0) {
        return;
    }
    (this->*gFindWindowStateAdvanceFuncs[mCircleWindow[0].mState])(0);
}

void FindScene::EnableCircleWindow(s32 windowIndex) {
    if (!IsConnectionStateNotEightOrStepZero()) {
        return;
    }
    gShownWindowEdgeTableIndex = 0;
    RefreshCircleWindowEdges(windowIndex);
    gShownWindowEdgeTableIndex = 1;
    RefreshCircleWindowEdges(windowIndex);
    gShownWindowEdgeTableIndex = 0;
    u16 savedImeState = reg_OS_IME;
    reg_OS_IME = 0;
    OS_SetIrqFunction(2, (void (*)(u32)) WriteCircleWindowNextLine);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | 0x2000;
    gMainDispcntBits13to15 = 1;
    u32 windowInBits = (reg_G2_WININ & ~0x3f) | 0x18;
    reg_G2_WININ = windowInBits | 0x20;
    reg_G2_WINOUT = (reg_G2_WINOUT & ~0x3f) | 0x14;
    reg_G2_WIN0H = 0;
    reg_G2_WIN0V = 192;
    OS_EnableIrqMask(2);
    GX_HBlankIntr(1);
    if (savedImeState != 0) {
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    mCircleWindow[0].mState++;
    mRound.mIsCircleWindowEnabled++;
}

void FindScene::GrowCircleWindow(s32 windowIndex) {
    mCircleWindow[windowIndex].mRadius += 0x2000;
    RefreshCircleWindowEdges(windowIndex);
    if (mCircleWindow[windowIndex].mRadius >> 12 < 160) {
        return;
    }
    mCircleWindow[windowIndex].mState++;
    gMainDispcntFlags &= ~4;
}

void FindScene::DisableCircleWindow(s32 windowIndex) {
    mCircleWindow[windowIndex].mIsActive = 0;
    u16 savedImeState = reg_OS_IME;
    reg_OS_IME = 0;
    OS_DisableIrqMask(2);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(2, NULL);
    if (savedImeState != 0) {
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    reg_GX_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    gSubDispcntFlags |= 4;
    gUnreadIsWindowActive = 0;
}

void FindScene::RefreshCircleWindowEdges(s32 windowIndex) {
    s32 tableIndex;
    s32 radiusPixels;
    s32 lineIndex;
    s32 lineOffset;
    s32 halfWidth;
    s32 leftEdge;
    s32 rightEdge;
    s32 mirrorLine;
    s32 i;
    s32 diameter;
    tableIndex = (gShownWindowEdgeTableIndex == 0) ? (1) : (0);
    radiusPixels = mCircleWindow[windowIndex].mRadius >> 12;
    WindowEdgeRow *edgeRows = gWindowEdgeTables[tableIndex];
    for (lineIndex = 0; lineIndex < 96; lineIndex++) {
        i = 96 - radiusPixels;
        diameter = radiusPixels * 2;
        if (i <= lineIndex) {
            lineOffset = lineIndex - 96 + radiusPixels;
            halfWidth = ComputeSquareRoot((s64) ((diameter - lineOffset) * lineOffset));
            leftEdge = (mCircleCenterX >> 12) - halfWidth;
            rightEdge = halfWidth + (mCircleCenterX >> 12);
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (rightEdge >= 255) {
                rightEdge = 255;
            }
            edgeRows[lineIndex].mFirstLeftEdge = leftEdge;
            edgeRows[lineIndex].mFirstRightEdge = rightEdge;
        } else {
            edgeRows[lineIndex].mFirstRightEdge = 0;
            edgeRows[lineIndex].mFirstLeftEdge = 0;
        }
    }

    mirrorLine = 95;
    for (i = 0; i < 96; i++, mirrorLine--) {
        edgeRows[i + 96].mFirstLeftEdge = edgeRows[mirrorLine].mFirstLeftEdge;
        edgeRows[i + 96].mFirstRightEdge = edgeRows[mirrorLine].mFirstRightEdge;
    }

    FlushCacheRangeOrAll(gWindowEdgeTables, 1536);
    gBuiltWindowEdgeTableIndex = tableIndex;
}

void WriteCircleWindowFirstLine(void) {
    gShownWindowEdgeTableIndex = gBuiltWindowEdgeTableIndex;
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex], (u32 *) &reg_G2_WIN0H, 4);
}

void WriteCircleWindowNextLine(void) {
    u32 nextLine;
    u32 baseAddress;
    baseAddress = (u32) gWordBase;
    baseAddress = (s32) baseAddress;
    ((u32 *) (baseAddress + 0x3000))[0x3fe] = ((u32 *) ((u32) gWordBase + 0x3000))[0x3fe] | 2;
    nextLine = reg_GX_VCOUNT + 1;
    if ((s32) nextLine >= 192) {
        WriteCircleWindowFirstLine();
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

void FindScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2 && (void *) OS_GetIrqFunction(2) == (void *) WriteCircleWindowNextLine) {
        u16 imeState;
        do {
            imeState = reg_OS_IME;
            reg_OS_IME = 0;
        } while (imeState != 0);
        OS_DisableIrqMask(2);
        GX_HBlankIntr(0);
        OS_SetIrqFunction(2, NULL);
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    ValueTableScene::ProcessDeleteResult(deleteResult);
    gUnreadIsWindowActive = 0;
}
