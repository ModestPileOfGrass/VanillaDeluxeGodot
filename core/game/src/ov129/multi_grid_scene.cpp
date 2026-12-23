#include "ov129/multi_grid_scene.h"
#include "main/course_table.h"
#include "ov129/live_scene.h"
#include "ov129/multi_find_scene.h"
#include "types.h"
#include "ov127/matrix_entry.h"
#include "ov127/upper_entry_records.h"
#include "ov127/cell_zero_entries.h"
#include "ov127/cell_one_touches_remaining_entries.h"
#include "ov129/multi_jump_scene.h"
#include "main/wireless_connection_stages.h"
#include "main/nameplate_screen.h"
#include "autoload_2/approach_target_values.h"
#include "linked_list_ops.h"
#include "ov129/board_non_highest_piece_images.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_frame_sequence_entries.h"
#include "ov129/board_placed_cell_marker_images.h"
#include "ov129/board_piece_kind_images.h"
#include "ov129/board_hint_marker_image.h"
#include "ov129/board_queue_piece_images_by_kind.h"
#include "main/connection_callback_queue.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "main/common.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"

enum {
    HANDLER_ADVANCE_SOLVED_BLINK_STATE,
    HANDLER_ADVANCE_SHOW_CELLS_STATE,
    HANDLER_ENTER_SHOW_CELLS_STATE,
    HANDLER_ADVANCE_SYNC_THEN_MESSAGE_OR_SCROLL,
    HANDLER_ADVANCE_TOUCH_STATE,
    HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT,
    HANDLER_NOP_TOUCH_COUNTER_STEP_HANDLER,
};

static inline void StartFirstFreeSlotAtPosCopy(LivePool *livePool, PlaneVector *startPos, s16 playerIndex) {
    PlaneVector startPosCopy = *startPos;
    livePool->StartFirstFreeSlotAtPos(&startPosCopy, playerIndex);
}

u16 gMultiCellPosYGridSix[36] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
                                 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
                                 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0xb0, 0xb0, 0xb0, 0xb0, 0xb0, 0xb0};
OamSourceEntry *gMultiCellEntries[6] = {gCellZeroEntries.mStillEntries,      gCellZeroEntries.mSecondFrameEntries,
                                        gCellZeroEntries.mThirdFrameEntries, gCellOneEntries.mStillEntries,
                                        gCellOneEntries.mSecondFrameEntries, gCellOneEntries.mThirdFrameEntries};
s32 gMultiGridSceneArchiveSlots[2] = {0x1e, 0x2f};
u8 gMultiLevelNewPatternValues[28] = {1, 1, 1, 1, 1, 2, 0, 2, 0, 2, 1, 0, 0, 1,
                                      0, 2, 0, 0, 2, 0, 1, 0, 2, 0, 0, 0, 0, 0};
u16 gMultiCellPosYGridFive[26] = {0x20, 0x20, 0x20, 0x20, 0x20, 0x40, 0x40, 0x40, 0x40, 0x40, 0x60, 0x60, 0x60,
                                  0x60, 0x60, 0x80, 0x80, 0x80, 0x80, 0x80, 0xa0, 0xa0, 0xa0, 0xa0, 0xa0, 0};
OamSourceEntry gMultiParticleEntry3[2] = {{0x1f000ee, 0x20b9}, {0x1fc00fc, 0xffff2079}};
OamSourceEntry gMultiParticleEntry4[5] = {
    {0x41f100f2, 0x20ba}, {0x41f500f3, 0x2019}, {0x580f3, 0x201b}, {0x1f54003, 0x2059}, {0x50003, 0xffff205b}};
OamSourceEntry gMultiParticleEntry6[2] = {{0x41f800f8, 0x20ba}, {0x600f3, 0xffff2099}};
u8 gMultiGridSideByLevel[28] = {4, 4, 5, 5, 4, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 4, 4, 5, 5, 5, 0, 0, 0};
OamSourceEntry gMultiParticleEntry1[5] = {
    {0x41ed00ee, 0x20ba}, {0x1f00003, 0x2079}, {0x90001, 0x2099}, {0x41f800f8, 0x207a}, {0x700500ee, 0xffff20ba}};
u16 gMultiCellPosXGridFour[16] = {0x50, 0x70, 0x90, 0xb0, 0x50, 0x70, 0x90, 0xb0,
                                  0x50, 0x70, 0x90, 0xb0, 0x50, 0x70, 0x90, 0xb0};
const s32 gMultiSmallStepOffsets[5] = {1, -1, 1, -1, 1};
const s32 gMultiLargeStepOffsets[5] = {2, -2, 2, -2, 2};
u8 gMultiPatternCellsOfIndex2[16] = {0, 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1};
u8 gMultiPatternCellsOfIndex8[28] = {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1,
                                     0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
u16 gMultiCellPosXGridSix[36] = {0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0, 0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0,
                                 0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0, 0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0,
                                 0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0, 0x30, 0x50, 0x70, 0x90, 0xb0, 0xd0};
u16 gMultiCellPosYGridFour[16] = {0x30, 0x30, 0x30, 0x30, 0x50, 0x50, 0x50, 0x50,
                                  0x70, 0x70, 0x70, 0x70, 0x90, 0x90, 0x90, 0x90};
u8 gMultiPatternCellsOfIndex11[28] = {1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0, 1, 0,
                                      1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0};
u8 gMultiPatternCellsOfIndex4[16] = {1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 0, 1};
OamSourceEntry gMultiParticleEntry0[8] = {{0x500f5, 0x2079},    {0x41f400f4, 0x2019},    {0x480f4, 0x201b},
                                          {0x1f44004, 0x2059},  {0x40004, 0x205b},       {0x41ed00ef, 0x207a},
                                          {0x41ee0003, 0x20ba}, {0x40020001, 0xffff20ba}};
u8 gMultiPatternCellsOfIndex12[28] = {0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
                                      0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0};
u8 gMultiPatternCellsOfIndex1[16];
u8 gMultiPatternCellsOfIndex13[28] = {1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1,
                                      1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0};
OamSourceEntry gMultiParticleEntry2[5] = {
    {0x900ef, 0x20b9}, {0x1ed00fc, 0x20b9}, {0x1f400f1, 0x2079}, {0x800ff, 0x20b9}, {0x41f800f8, 0xffff20ba}};
u8 gMultiPatternCellsOfIndex15[28] = {0, 0, 1, 0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1,
                                      1, 0, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0};
u16 gMultiCellPosXGridFive[26] = {0x40, 0x60, 0x80, 0xa0, 0xc0, 0x40, 0x60, 0x80, 0xa0, 0xc0, 0x40, 0x60, 0x80,
                                  0xa0, 0xc0, 0x40, 0x60, 0x80, 0xa0, 0xc0, 0x40, 0x60, 0x80, 0xa0, 0xc0, 0};
u8 gMultiPatternCellsOfIndex5[16] = {1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1};
u8 gMultiPatternCellsOfIndex6[16] = {0, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1};
MultiGridSceneVoidNoArgFn gMultiGridStateAdvanceFuncs[10] = {
    MultiGridScene::HandlerFor(HANDLER_ENTER_SHOW_CELLS_STATE),
    MultiGridScene::HandlerFor(HANDLER_ADVANCE_SHOW_CELLS_STATE),
    MultiGridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_STATE),
    &MultiGridScene::AdvanceMismatchThenEnterUndoState,
    &MultiGridScene::AdvanceUndoState,
    &MultiGridScene::AdvanceRoundEndState,
    &MultiGridScene::AdvanceHintState,
    MultiGridScene::HandlerFor(HANDLER_ADVANCE_SOLVED_BLINK_STATE),
    MultiGridScene::HandlerFor(HANDLER_ADVANCE_SYNC_THEN_MESSAGE_OR_SCROLL),
    &MultiGridScene::AdvanceScrollThenShowRank};
KindTableRecord gMultiGridSceneRecord = {{CreateMultiGridScene, 0x177, 0x177}, 2, 5, gMultiGridSceneArchiveSlots};
u8 gMultiPatternCellsOfIndex7[16] = {1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1};
u8 gMultiPatternCellsOfIndex0[16] = {0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0};
u16 *gMultiCellPosXTables[3] = {gMultiCellPosXGridFour, gMultiCellPosXGridFive, gMultiCellPosXGridSix};
u8 gMultiCellFlipEntryIndices[12] = {3, 4, 5, 1, 0, 0, 1, 2, 4, 3, 0, 0};
MultiGridSceneIndexFn gMultiGridCellStateAdvanceFuncs[4] = {
    &MultiGridScene::AdvanceCellNoneState, &MultiGridScene::AdvanceCellFlip, &MultiGridScene::AdvanceCellBlink,
    &MultiGridScene::AdvanceCellSlide};
u8 gMultiPatternCellsOfIndex10[28];
OamSourceEntry gMultiParticleEntry5[3] = {{0x500f5, 0x2079}, {0x41f800f8, 0x207a}, {0x1f500f5, 0xffff2099}};
u8 gMultiPatternCellsOfIndex3[16] = {0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0};
u8 gMultiPatternCellsOfIndex14[28] = {0, 0, 1, 0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1,
                                      1, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0};
MultiGridSceneVoidNoArgFn gMultiTouchCounterStepAdvanceFuncs[5] = {
    &MultiGridScene::StartTouchCounterSlideIn, &MultiGridScene::AdvanceTouchCounterSlideIn,
    &MultiGridScene::AdvanceTouchCounterHold, MultiGridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT),
    MultiGridScene::HandlerFor(HANDLER_NOP_TOUCH_COUNTER_STEP_HANDLER)};
OamSourceEntry gMultiParticleEntry7[1] = {{0x1fc00fc, 0xffff2099}};
MultiGridSceneIndexFn gMultiGridOffsetStepAdvanceFuncs[3] = {&MultiGridScene::NopOffsetStepHandler,
                                                             &MultiGridScene::AdvanceLargeOffsetStep,
                                                             &MultiGridScene::AdvanceSmallOffsetStepThenFinish};
inline MultiGridSceneVoidNoArgFn MultiGridScene::HandlerFor(s32 use) {
    return use == HANDLER_NOP_TOUCH_COUNTER_STEP_HANDLER        ? &MultiGridScene::NopTouchCounterStepHandler
           : use == HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT     ? &MultiGridScene::AdvanceTouchCounterSlideOut
           : use == HANDLER_ADVANCE_TOUCH_STATE                 ? &MultiGridScene::AdvanceTouchState
           : use == HANDLER_ADVANCE_SYNC_THEN_MESSAGE_OR_SCROLL ? &MultiGridScene::AdvanceSyncThenMessageOrScroll
           : use == HANDLER_ENTER_SHOW_CELLS_STATE              ? &MultiGridScene::EnterShowCellsState
           : use == HANDLER_ADVANCE_SOLVED_BLINK_STATE          ? &MultiGridScene::AdvanceSolvedBlinkState
                                                                : &MultiGridScene::AdvanceShowCellsState;
}
u8 gMultiScrambleTouchCountByLevel[28] = {1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 3, 3, 3, 3,
                                          3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 0, 0, 0};
u8 gMultiPatternCellsOfIndex9[28] = {1, 0, 0, 0, 1, 1, 1, 0, 0, 1, 1, 0, 1, 0,
                                     1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0};
u8 *gMultiPatternCells[16] = {
    gMultiPatternCellsOfIndex0,  gMultiPatternCellsOfIndex1,  gMultiPatternCellsOfIndex2,  gMultiPatternCellsOfIndex3,
    gMultiPatternCellsOfIndex4,  gMultiPatternCellsOfIndex5,  gMultiPatternCellsOfIndex6,  gMultiPatternCellsOfIndex7,
    gMultiPatternCellsOfIndex8,  gMultiPatternCellsOfIndex9,  gMultiPatternCellsOfIndex10, gMultiPatternCellsOfIndex11,
    gMultiPatternCellsOfIndex12, gMultiPatternCellsOfIndex13, gMultiPatternCellsOfIndex14, gMultiPatternCellsOfIndex15};
OamSourceEntry *gMultiParticleEntries[8] = {gMultiParticleEntry0, gMultiParticleEntry1, gMultiParticleEntry2,
                                            gMultiParticleEntry3, gMultiParticleEntry4, gMultiParticleEntry5,
                                            gMultiParticleEntry6, gMultiParticleEntry7};
u16 *gMultiCellPosYTables[3] = {gMultiCellPosYGridFour, gMultiCellPosYGridFive, gMultiCellPosYGridSix};
RisingToken::RisingToken() {}

SinkingToken::SinkingToken() {}

Process *CreateMultiGridScene(void) {
    return new MultiGridScene();
}

s32 MultiGridScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
    UncompressToHalfwords(fileBlock, BG3_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(fileBlock);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
    GX_LoadBGPltt(fileBlock, 416, 96);
    FreeBlockIfNotNull(fileBlock);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_UP_NSC_BIN);
    GX_LoadBG3Scr(fileBlock, 0, 0x800);
    FreeBlockIfNotNull(fileBlock);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x9410;
    MIi_CpuClear16(0xf361, G2_GetBG2ScrPtr(), 0x1000);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GX_LoadBG2Scr(fileBlock, 0x800, 0x800);
    FreeBlockIfNotNull(fileBlock);
    void *objCharBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_US_D_2D_MG_PAZZLE_PANEL_NCG_BIN);
    void *objPlttBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_PAZZLE_PANEL_NCL_BIN);
    UncompressToHalfwords(objCharBlock, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPlttBlock, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x210;
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
    UncompressToHalfwords(fileBlock, SUB_BG3_CHAR_U8() + 0x4000);
    FreeBlockIfNotNull(fileBlock);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
    GXS_LoadBGPltt(fileBlock, 416, 96);
    FreeBlockIfNotNull(fileBlock);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_MG_BG_PAZZLE_PANEL_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(fileBlock, 0, 0x800);
    FreeBlockIfNotNull(fileBlock);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x8410;
    MIi_CpuClear16(0xf361, G2S_GetBG2ScrPtr(), 0x1000);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GXS_LoadBG2Scr(fileBlock, 0, 0x800);
    FreeBlockIfNotNull(fileBlock);
    reg_G2S_DB_BG0CNT &= ~3;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x610;
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_BIKKURI_NSC_BIN);
    GXS_LoadBG0Scr(fileBlock, 0, 0x800);
    FreeBlockIfNotNull(fileBlock);
    UncompressToHalfwords(objCharBlock, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPlttBlock, 0, 256);
    FreeBlockIfNotNull(objCharBlock);
    FreeBlockIfNotNull(objPlttBlock);
    RemoveButtonsOfKind(47);
    mPenMarkers.ResetMarkers();
    mPenMarkers.SetKindForAllPlayers(2);
    mRisingTokenPool.InitSlots(mRisingTokens, 48, 4);
    mSinkingTokenPool.InitSlots(mSinkingTokens, 48, 4);
    ResetRoundState();
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    mEntriesAndCounters.mIsSigned = TRUE;
    ResetScrambleHistory();
    mHasPattern = FALSE;
    mUnk_f4d = 0;
    mPatternIndex = 255;
    RefreshLevelAndPattern();
    RefreshCellsAndScramble();
    EnableOffsetSteps();
    mState = MULTI_GRID_STATE_SHOW_CELLS;
    mShowCellsStep = 0;
    SetScreenGap(32);
    ResetCountdown();
    return 1;
}

s32 MultiGridScene::AdvanceOnExecute() {
    StopCountdownWhenAnySolved();
    ClearCellOwnersByReleaseByte();
    ClaimCellAtTouchAndToggleIfLocal();
    StartSinkingTokensByPenaltyByte();
    (this->*gMultiGridStateAdvanceFuncs[mState])();
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPenMarkers.AdvanceFollowPensWrapper();
    mRisingTokenPool.UpdateLiveItems();
    mSinkingTokenPool.UpdateLiveItems();
    AdvanceOffsetStep();
    AdvanceParticles();
    AdvanceSecondsRemaining();
    return 1;
}

s32 MultiGridScene::DrawObject() {
    DrawSecondsRemaining();
    mRisingTokenPool.DrawLiveItems();
    mSinkingTokenPool.DrawLiveItems();
    mEntriesAndCounters.DrawEntriesAndCounters();
    mPenMarkers.DrawMarkers();
    DrawParticles();
    DrawCells();
    return 1;
}

void MultiGridScene::ResetForStartCode(s32 startCode) {
    InitByteExchangeRandomState();
    ResetRoundState();
    RefreshLevelAndPattern();
    RefreshCellsAndScramble();
    EnableOffsetSteps();
    mState = MULTI_GRID_STATE_ENTER_SHOW_CELLS;
    SetSubBg0Scroll(0, 0);
    gSubDispcntFlags &= ~1;
}

void MultiGridScene::EnterShowCellsState() {
    mState = MULTI_GRID_STATE_SHOW_CELLS;
    mShowCellsStep = 0;
}

void MultiGridScene::AdvanceShowCellsState() {
    if (mShowCellsStep == 0) {
        mStateCounter++;
        if (mStateCounter < 32) {
            return;
        }
        mStateCounter = 0;
        mShowCellsStep++;
        SetAllCellsVisible();
        StartSound2(NCS_SE_MGS_PNLBACK);
        mTargetImageShownFrames = 0;
        mTargetImageIndex = 2;
        return;
    }
    mTargetImageShownFrames++;
    if (mTargetImageShownFrames >= 8) {
        mTargetImageShownFrames = 0;
        mTargetImageIndex--;
    }
    if (mTargetImageIndex != 0) {
        return;
    }
    mState = MULTI_GRID_STATE_TOUCH;
    StartCountdown();
}

void MultiGridScene::AdvanceTouchState() {
    if (TryEnterRoundEndAndStartToken()) {
        return;
    }
    AdvanceTouchCounter();
    mBusyCellCount = 0;
    for (s32 cell = 0; cell < mCellCount; cell++) {
        (this->*gMultiGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
    AdvanceSolvedSoundTimer();
    FlagSolvedWhenBoardMatches();
    StartMismatchWhenTouchesUsed();
}

void MultiGridScene::AdvanceMismatchThenEnterUndoState() {
    mBusyCellCount = 1;
    u8 cellState;
    s32 activeCount = 0;
    for (s32 i = 0; i < mCellCount; i++) {
        cellState = mCellStates[i];
        (this->*gMultiGridCellStateAdvanceFuncs[cellState])(i);
        if (cellState != MULTI_GRID_CELL_STATE_NONE) {
            activeCount++;
        }
    }
    if (activeCount != 0) {
        return;
    }
    mState = MULTI_GRID_STATE_UNDO;
    mUnk_f43 = 1;
    mSequenceTimer = 64;
    SetByte(mPenaltyByte.mReservedByteIndex, 1);
}

void MultiGridScene::AdvanceUndoState() {
    mBusyCellCount = 1;
    SetByte(mPenaltyByte.mReservedByteIndex, 0);
    UndoNextTouchOrEnterTouchState();
    if (mState == MULTI_GRID_STATE_TOUCH) {
        SetByte(mReleaseByte.mReservedByteIndex, 1);
        return;
    }
    for (s32 cell = 0; cell < mCellCount; cell++) {
        (this->*gMultiGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
}

void MultiGridScene::AdvanceRoundEndState() {
    s32 activeCount = 0;
    for (s32 i = 0; i < mCellCount; i++) {
        (this->*gMultiGridCellStateAdvanceFuncs[mCellStates[i]])(i);
        if (mCellStates[i] != MULTI_GRID_CELL_STATE_NONE) {
            activeCount++;
        }
    }
    if (activeCount != 0) {
        return;
    }
    SetOwnSyncBitWrapper(0);
    if (DoesAllHaveSyncBitWrapper(0) == 0) {
        return;
    }
    if (mStateCounter == 0) {
        return;
    }
    mStateCounter--;
    if ((s16) mStateCounter > 0) {
        return;
    }
    mStateCounter = 64;
    ClearOwnSyncBitWrapper(0);
    if (mIsSolvedByLocalPlayer != 0) {
        mState = MULTI_GRID_STATE_SOLVED_BLINK;
        mPenMarkers.HideMarkers(-1);
    } else {
        mState = MULTI_GRID_STATE_HINT;
        StartHintFlipThenSlideIfTimeUp();
    }
}

void MultiGridScene::AdvanceHintState() {
    for (s32 cell = 0; cell < mCellCount; cell++) {
        (this->*gMultiGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
    if (mStateCounter != 0) {
        mStateCounter--;
        return;
    }
    SetOwnSyncBitWrapper(0);
    mState = MULTI_GRID_STATE_SYNC;
    mStateCounter = 0;
}

void MultiGridScene::AdvanceSolvedBlinkState() {
    mBlinkFrames++;
    if (mStateCounter != 0) {
        mStateCounter--;
        return;
    }
    SetOwnSyncBitWrapper(0);
    mState = MULTI_GRID_STATE_SYNC;
    mStateCounter = 0;
}

void MultiGridScene::AdvanceSyncThenMessageOrScroll() {
    if (DoesAllHaveSyncBitWrapper(0) == 0) {
        return;
    }
    if (mSecondsRemaining != 0) {
        if (mStateCounter != 0) {
            return;
        }
        mStateCounter++;
        StartLiveSceneState(4);
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    } else {
        mState = MULTI_GRID_STATE_SCROLL;
        mStateCounter = 0;
        ClearOwnSyncBitWrapper(0);
        mEntriesAndCounters.StartOffsetMove(0x28000);
        if (mEntriesAndCounters.DoCounterValuesMatch()) {
            return;
        }
        if (mEntriesAndCounters.IsCounterHighest(gOwnParticipantIndex)) {
            StartScroll();
        }
    }
}

void MultiGridScene::AdvanceScrollThenShowRank() {
    AdvanceAlternatingOffsetThenScroll();
    mStateCounter++;
    if (mStateCounter >= 128) {
        mStateCounter = 128;
    }
    if (mStateCounter != 48) {
        return;
    }
    u8 localPlayerIndex = gOwnParticipantIndex;
    if (mEntriesAndCounters.DoCounterValuesMatch()) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(ComputeCounterRankIfLive(localPlayerIndex) + 13);
    }
}

void MultiGridScene::AdvanceCellNoneState(s32 cell) {
    mIsBelowCellHandled[cell] = 0;
}

void MultiGridScene::AdvanceCellFlip(s32 cell) {
    mBusyCellCount++;
    if (mCellTimer[cell] != 0) {
        mCellTimer[cell]--;
        if ((s16) mCellTimer[cell] < 0) {
            mCellTimer[cell] = 0;
        }
        return;
    }
    mCellFrames[cell]++;
    u32 framesPerStep = mIsFastFlip[cell] != 0 ? 4 : 8;
    if (mCellFrames[cell] < framesPerStep) {
        return;
    }
    mCellFrames[cell] = 0;
    mCellSequenceIndex[cell]++;
    if (mCellSequenceIndex[cell] >= 5) {
        mCellSequenceIndex[cell] = 0;
        mCellStates[cell] = MULTI_GRID_CELL_STATE_NONE;
    }
}

void MultiGridScene::AdvanceCellBlink(s32 cell) {
    mCellFrames[cell]++;
    if ((mCellFrames[cell] >> 3 & 1) != 0) {
        mIsCellVisible[cell] = TRUE;
    } else {
        mIsCellVisible[cell] = FALSE;
    }
    if (mCellFrames[cell] < 64) {
        return;
    }
    mCellFrames[cell] = 0;
    mCellStates[cell] = MULTI_GRID_CELL_STATE_NONE;
    mIsCellVisible[cell] = TRUE;
}

void MultiGridScene::AdvanceCellSlide(s32 cell) {
    mCellPosY[cell] += 0x10000;
    if (mCellPosY[cell] >> 12 >= 208) {
        mCellStates[cell] = MULTI_GRID_CELL_STATE_NONE;
        mIsCellVisible[cell] = FALSE;
    }
    if (mIsBelowCellHandled[cell] != 0) {
        return;
    }
    s32 row = 0;
    s32 column = cell;
    s32 gridSide = mGridSide;
    while (column >= gridSide) {
        column -= gridSide;
        row++;
    }
    if (row == gridSide - 1) {
        mIsBelowCellHandled[cell] = 1;
        return;
    }
    s32 cellBelow = (row + 1) * gridSide + column;
    if ((mCellPosY[cellBelow] - mCellPosY[cell]) >> 12 <= 0) {
        mIsBelowCellHandled[cell] = 1;
        mCellStates[cellBelow] = MULTI_GRID_CELL_STATE_SLIDE;
    }
}

void MultiGridScene::StartHintFlipThenSlideIfTimeUp() {
    mPenMarkers.HideMarkers(-1);
    s32 rowCount = 3;
    s32 columnCount = 3;
    s32 scrambleCell = mScrambleCells[0];
    s32 gridSide = mGridSide;
    s32 blockColumn = scrambleCell % gridSide;
    s32 blockRow = scrambleCell / gridSide;
    if (blockColumn == 0 || blockColumn == gridSide - 1) {
        columnCount = 2;
    }
    if (blockRow == 0 || blockRow == gridSide - 1) {
        rowCount = 2;
    }
    blockColumn--;
    if (blockColumn < 0) {
        blockColumn = 0;
    }
    blockRow--;
    if (blockRow < 0) {
        blockRow = 0;
    }
    for (s32 i = 0; i < rowCount; i++) {
        for (s32 j = 0; j < columnCount; j++) {
            s32 blockCell = blockColumn + j + (blockRow + i) * mGridSide;
            mCellStates[blockCell] = MULTI_GRID_CELL_STATE_FLIP;
            mCellValues[blockCell] ^= 1;
            mCellTimer[blockCell] = 8;
        }
    }
    if (mSecondsRemaining == 0) {
        for (s32 k = 0; k < mGridSide; k++) {
            mCellStates[k] = MULTI_GRID_CELL_STATE_SLIDE;
        }
    } else {
        StartSound2(NCS_SE_MGS_PNLTURN);
    }
}

void MultiGridScene::ResetRoundState() {
    for (s32 i = 0; i < 36; i++) {
        mCellPosX[i] = 0;
        mCellPosY[i] = 0;
        mCellSequenceIndex[i] = 0;
        mCellFrames[i] = 0;
        mCellTimer[i] = 0;
        mCellValues[i] = 0;
        mCellStates[i] = MULTI_GRID_CELL_STATE_NONE;
        mTargetValues[i] = 0;
        mIsCellVisible[i] = FALSE;
        mIsFastFlip[i] = 0;
    }
    mState = MULTI_GRID_STATE_ENTER_SHOW_CELLS;
    mBusyCellCount = 0;
    mStateCounter = 0;
    mUnk_dfe = 0;
    mScrambleCellCount = 0;
    mTouchesMade = 0;
    for (s32 i = 0; i < 32; i++) {
        mScrambleCells[i] = 255;
    }
    for (s32 i = 0; i < 16; i++) {
        mTouchedCells[i] = 0;
    }
    mTouchedCellCount = 0;
    mUnk_f44 = 0;
    mTouchCounterPosX = 0;
    mTouchCounterPosY = 0;
    mTouchCounterVelocityX = 0;
    mUnk_5b8 = 0;
    mTouchCounterTimer = 0;
    mTouchCounterStep = MULTI_TOUCH_COUNTER_STEP_START;
    mIsTouchCounterShown = FALSE;
    mIsTouchCounterActive = FALSE;
    mIsSolvedByLocalPlayer = FALSE;
    mBlinkFrames = 0;
    mIsSolved = FALSE;
    DisableOffsetSteps();
    ClearScrollState();
    ClearParticles();
    SetByte(mSolvedByte.mReservedByteIndex, 0);
    SetByte(mReleaseByte.mReservedByteIndex, 0);
    SetByte(mPenaltyByte.mReservedByteIndex, 0);
    ClearOwnSyncBitWrapper(0);
    mIsScrollStarted = FALSE;
    mPenMarkers.HideMarkers(-1);
}

void MultiGridScene::ResetScrambleHistory() {
    for (s32 historyRow = 0; historyRow < 5; historyRow++) {
        for (s32 position = 0; position < 10; position++) {
            mScrambleHistory[historyRow][position] = 255;
        }
    }
}

BOOL MultiGridScene::TryAddScrambleToHistory() {
    for (s32 i = 0; i < 5; i++) {
        BOOL isDifferent = FALSE;
        for (s32 j = 0; j < 10; j++) {
            if (mScrambleCells[j] != mScrambleHistory[i][j]) {
                isDifferent = TRUE;
                break;
            }
        }
        if (isDifferent == 0) {
            return FALSE;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 10; j++) {
            mScrambleHistory[i + 1][j] = mScrambleHistory[i][j];
        }
    }
    for (s32 i = 0; i < 10; i++) {
        mScrambleHistory[0][i] = mScrambleCells[i];
    }
    return TRUE;
}

void MultiGridScene::RefreshLevelAndPattern() {
    s32 level = mRoundIndex;
    if (level >= 4) {
        level = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 2 >> 15;
    }
    if (gMultiLevelNewPatternValues[level] != 0 || mHasPattern == 0) {
        s32 patternIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15;
        if (level >= 2) {
            patternIndex += 8;
        }
        if (patternIndex == mPatternIndex) {
            patternIndex += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) + 1;
            if (level >= 2) {
                if (patternIndex >= 16) {
                    patternIndex -= 8;
                }
            } else if (patternIndex >= 8) {
                patternIndex -= 8;
            }
        }
        mPatternIndex = patternIndex;
    }
    mGridSide = gMultiGridSideByLevel[level];
    mCellCount = mGridSide * mGridSide;
    mScrambleTouchCount = gMultiScrambleTouchCountByLevel[level];
}

void MultiGridScene::RefreshCellsAndScramble() {
    s32 hasDifference;
    s32 scrambleCell;
    s32 touchCount;
    s32 k;
    s32 cellCount;
    do {
        mScrambleCellCount = 0;
        cellCount = mCellCount;
        for (s32 i = 0; i < cellCount; i++) {
            s32 gridTableIndex = mGridSide - 4;
            s32 patternIndex = mPatternIndex;
            mCellPosX[i] = gMultiCellPosXTables[gridTableIndex][i] << 12;
            mCellPosY[i] = gMultiCellPosYTables[gridTableIndex][i] << 12;
            mCellValues[i] = gMultiPatternCells[patternIndex][i];
            mTargetValues[i] = gMultiPatternCells[patternIndex][i];
            mCellOwnerNumbers[i] = 0;
            cellCount = mCellCount;
        }
        touchCount = mScrambleTouchCount;
        for (k = 0; k < touchCount; k++) {
            scrambleCell = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * cellCount >> 15;
            ToggleCellAndNeighbourValues(scrambleCell);
            mScrambleCells[mScrambleCellCount] = scrambleCell;
            mScrambleCellCount++;
        }
        hasDifference = 0;
        for (s32 i = 0; i < mCellCount; i++) {
            if (mCellValues[i] != mTargetValues[i]) {
                hasDifference++;
                break;
            }
        }
        s32 duplicateCount = 0;
        for (s32 i = 0; i < touchCount; i++) {
            for (s32 j = i + 1; j < touchCount; j++) {
                if (mScrambleCells[i] == mScrambleCells[j]) {
                    duplicateCount++;
                    break;
                }
            }
        }
        if (duplicateCount != 0) {
            hasDifference = 0;
        }
    } while (!TryAddScrambleToHistory() || hasDifference == 0);
}

void MultiGridScene::ToggleCellAndNeighbourValues(s32 cell) {
    s32 gridSide = mGridSide;
    s32 columnCount = 3;
    s32 rowCount = 3;
    s32 blockColumn = cell % gridSide;
    s32 blockRow = cell / gridSide;
    if (blockColumn == 0 || blockColumn == gridSide - 1) {
        columnCount = 2;
    }
    if (blockRow == 0 || blockRow == gridSide - 1) {
        rowCount = 2;
    }
    blockColumn--;
    if (blockColumn < 0) {
        blockColumn = 0;
    }
    blockRow--;
    if (blockRow < 0) {
        blockRow = 0;
    }
    for (s32 i = 0; i < rowCount; i++) {
        for (s32 j = 0; j < columnCount; j++) {
            mCellValues[mGridSide * (blockRow + i) + (blockColumn + j)] ^= 1;
        }
    }
}

void MultiGridScene::SetAllCellsVisible() {
    for (s32 cell = 0; cell < mCellCount; cell++) {
        mIsCellVisible[cell] = TRUE;
    }
}

void MultiGridScene::ClaimCellAtTouchAndToggleIfLocal() {
    if (mState < MULTI_GRID_STATE_TOUCH) {
        return;
    }
    if (mState >= MULTI_GRID_STATE_ROUND_END) {
        return;
    }
    if (mSecondsRemaining == 0) {
        return;
    }
    for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
        BOOL isTouchStarted = FALSE;
        if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0) {
            isTouchStarted = TRUE;
        }
        if (isTouchStarted == 0) {
            continue;
        }
        for (s32 cell = 0; cell < mCellCount; cell++) {
            if (mCellOwnerNumbers[cell] != 0) {
                continue;
            }
            s32 horizontalFromCell = gTouchRecords[playerIndex].mX - (mCellPosX[cell] >> 12);
            s32 verticalFromCell = gTouchRecords[playerIndex].mY - (mCellPosY[cell] >> 12);
            if (horizontalFromCell < -16 || horizontalFromCell > 16 || verticalFromCell < -16 ||
                verticalFromCell > 16) {
                continue;
            }
            s32 ownedCount = 0;
            for (s32 k = 0; k < mCellCount; k++) {
                if (playerIndex + 1 == mCellOwnerNumbers[k]) {
                    ownedCount++;
                    break;
                }
            }
            if (ownedCount != 0) {
                continue;
            }
            mCellOwnerNumbers[cell] = playerIndex + 1;
            if (playerIndex != gOwnParticipantIndex) {
                StartSound2(NCS_SE_VS_PANEL_OTHER_TOUCH);
                mPenMarkers.PlaceMarker(playerIndex, mCellPosX[cell] >> 12, mCellPosY[cell] >> 12);
            }
            if (playerIndex == gOwnParticipantIndex && mBusyCellCount == 0) {
                mPenMarkers.PlaceMarker(playerIndex, mCellPosX[cell] >> 12, mCellPosY[cell] >> 12);
                s32 columnCount = 3;
                mTouchedCells[mTouchedCellCount] = cell;
                s32 rowCount = columnCount;
                mTouchedCellCount++;
                s32 gridSide = mGridSide;
                s32 blockColumn = cell % gridSide;
                s32 blockRow = cell / gridSide;
                if (blockColumn == 0 || blockColumn == gridSide - 1) {
                    columnCount = 2;
                }
                if (blockRow == 0 || blockRow == gridSide - 1) {
                    rowCount = 2;
                }
                blockColumn--;
                if (blockColumn < 0) {
                    blockColumn = 0;
                }
                blockRow--;
                if (blockRow < 0) {
                    blockRow = 0;
                }
                for (s32 blockRowIndex = 0; blockRowIndex < rowCount; blockRowIndex++) {
                    for (s32 blockColumnIndex = 0; blockColumnIndex < columnCount; blockColumnIndex++) {
                        s32 blockCell = mGridSide * (blockRow + blockRowIndex) + (blockColumn + blockColumnIndex);
                        mCellStates[blockCell] = MULTI_GRID_CELL_STATE_FLIP;
                        mCellValues[blockCell] ^= 1;
                        mCellTimer[blockCell] = 8;
                    }
                }
                mCellTimer[cell] = 0;
                mSolvedSoundTimer = 40;
                mTouchesMade++;
                StartSound2(NCS_SE_MGS_PNLTURN);
                DecrementTouchesRemaining();
                break;
            }
        }
    }
}

void MultiGridScene::AdvanceSolvedSoundTimer() {
    if (mBusyCellCount == 0) {
        return;
    }
    if (mSolvedSoundTimer == 0) {
        return;
    }
    mSolvedSoundTimer--;
    if (mSolvedSoundTimer != 0) {
        return;
    }
    s32 hasMismatch = 0;
    for (s32 cell = 0; cell < mCellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            hasMismatch++;
            break;
        }
    }
    if (hasMismatch != 0) {
        return;
    }
    StartSound(NCS_SE_SYS_CORRECT_CHIME);
}

void MultiGridScene::FlagSolvedWhenBoardMatches() {
    s32 hasMismatch = 0;
    if (mBusyCellCount != 0) {
        return;
    }
    for (s32 cell = 0; cell < mCellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            hasMismatch++;
            break;
        }
    }
    if (hasMismatch != 0) {
        return;
    }
    SetByte(mSolvedByte.mReservedByteIndex, 1);
    mIsSolved = TRUE;
}

void MultiGridScene::StartBlinkingMismatchedCells() {
    for (s32 cell = 0; cell < mCellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            mCellStates[cell] = MULTI_GRID_CELL_STATE_BLINK;
            mCellFrames[cell] = 0;
        }
    }
}

void MultiGridScene::DrawCells() {
    BOOL isBoardShown = TRUE;
    if (mState == MULTI_GRID_STATE_SOLVED_BLINK) {
        if ((mBlinkFrames >> 3) & 1) {
            isBoardShown = FALSE;
        }
    }
    if (isBoardShown == 0) {
        return;
    }
    s32 horizontal;
    s32 vertical;
    for (s32 cell = 0; cell < mCellCount; cell++) {
        if (mIsCellVisible[cell] == 0) {
            continue;
        }
        s32 isRoundEnd = 0;
        if (mState == MULTI_GRID_STATE_ROUND_END) {
            isRoundEnd = 1;
        }
        horizontal = mCellPosX[cell] >> 12;
        vertical = mCellPosY[cell] >> 12;
        s32 entryIndex = mCellValues[cell] * 3;
        if (mCellStates[cell] == MULTI_GRID_CELL_STATE_FLIP) {
            entryIndex = gMultiCellFlipEntryIndices[mCellValues[cell] * 5 + mCellSequenceIndex[cell]];
        }
        DrawMatrixEntryOnLower(gMultiCellEntries[entryIndex], horizontal, vertical, -1, isRoundEnd, NULL);
        if (mState == MULTI_GRID_STATE_SHOW_CELLS) {
            DrawMatrixEntryOnUpperAsIs(gMultiCellEntries[mTargetValues[cell] * 3 + mTargetImageIndex], horizontal,
                                       vertical, NULL);
        } else {
            DrawMatrixEntryOnUpperAsIs(gMultiCellEntries[mTargetValues[cell] * 3], horizontal, vertical, NULL);
        }
    }
}

void MultiGridScene::UndoNextTouchOrEnterTouchState() {
    if (mSequenceTimer != 0) {
        mSequenceTimer--;
        if ((s16) mSequenceTimer < 0) {
            mSequenceTimer = 0;
        }
        return;
    }
    s32 hasActive = 0;
    for (s32 i = 0; i < mCellCount; i++) {
        if (mCellStates[i] != MULTI_GRID_CELL_STATE_NONE) {
            hasActive++;
            break;
        }
    }
    if (hasActive != 0) {
        return;
    }
    if (mTouchedCellCount == 255) {
        mTouchedCellCount = 0;
        mState = MULTI_GRID_STATE_TOUCH;
        SetTouchCounterShown();
        ResetTouchesRemaining();
        return;
    }
    mTouchedCellCount--;
    if (mTouchedCellCount == 255) {
        mTouchedCellCount = 0;
        mState = MULTI_GRID_STATE_TOUCH;
        mTouchesMade = 0;
        SetTouchCounterShown();
        ResetTouchesRemaining();
        return;
    }
    s32 touchedCell = mTouchedCells[mTouchedCellCount];
    s32 gridSide = mGridSide;
    s32 rowCount = 3;
    s32 columnCount = 3;
    s32 blockColumn = touchedCell % gridSide;
    s32 blockRow = touchedCell / gridSide;
    if (blockColumn == 0 || blockColumn == gridSide - 1) {
        columnCount = 2;
    }
    if (blockRow == 0 || blockRow == gridSide - 1) {
        rowCount = 2;
    }
    blockColumn--;
    if (blockColumn < 0) {
        blockColumn = 0;
    }
    blockRow--;
    if (blockRow < 0) {
        blockRow = 0;
    }
    for (s32 i = 0; i < rowCount; i++) {
        for (s32 j = 0; j < columnCount; j++) {
            s32 blockCell = mGridSide * (blockRow + i) + (blockColumn + j);
            mCellStates[blockCell] = MULTI_GRID_CELL_STATE_FLIP;
            mCellValues[blockCell] ^= 1;
            mCellTimer[blockCell] = 8;
            mIsFastFlip[blockCell] = 1;
        }
    }
    mCellTimer[touchedCell] = 0;
    StartSound2(NCS_SE_MGS_PNLBACK);
}

void MultiGridScene::StartMismatchWhenTouchesUsed() {
    if (mBusyCellCount != 0) {
        return;
    }
    if (mIsSolved != 0) {
        return;
    }
    if (mState == MULTI_GRID_STATE_ROUND_END) {
        return;
    }
    if (mTouchesMade < mScrambleCellCount) {
        return;
    }
    StartSound(NCS_SE_SYS_BUZZER);
    StartOffsetStepIfStopped();
    mState = MULTI_GRID_STATE_MISMATCH;
    StartBlinkingMismatchedCells();
}

void MultiGridScene::AdvanceTouchCounter() {
    if (mIsTouchCounterActive == 0) {
        return;
    }
    (this->*gMultiTouchCounterStepAdvanceFuncs[mTouchCounterStep])();
}

void MultiGridScene::StartTouchCounterSlideIn() {
    mTouchCounterPosX = 1114112;
    mTouchCounterPosY = 393216;
    mTouchCounterVelocityX = -12288;
    mIsTouchCounterShown = TRUE;
    mTouchCounterStep = MULTI_TOUCH_COUNTER_STEP_SLIDE_IN;
}

void MultiGridScene::AdvanceTouchCounterSlideIn() {
    mTouchCounterPosX += mTouchCounterVelocityX;
    mTouchCounterVelocityX -= 1024;
    if (mTouchCounterPosX >> 12 > 88) {
        return;
    }
    mTouchCounterPosX = 360448;
    mTouchCounterStep = MULTI_TOUCH_COUNTER_STEP_HOLD;
    mTouchCounterTimer = 128;
}

void MultiGridScene::AdvanceTouchCounterHold() {
    if (mTouchCounterTimer != 0) {
        mTouchCounterTimer--;
        if ((s16) mTouchCounterTimer < 0) {
            mTouchCounterTimer = 0;
        }
        return;
    }
    mTouchCounterVelocityX = -12288;
    mTouchCounterStep = MULTI_TOUCH_COUNTER_STEP_SLIDE_OUT;
}

void MultiGridScene::AdvanceTouchCounterSlideOut() {
    mTouchCounterPosX += mTouchCounterVelocityX;
    mTouchCounterVelocityX -= 1024;
    if (mTouchCounterPosX >> 12 > -64) {
        return;
    }
    mShowCellsStep++;
    mIsTouchCounterActive = FALSE;
    mIsTouchCounterShown = FALSE;
    mTouchesRemaining = mScrambleCellCount;
    mTouchCounterTimer = 0;
    SetAllCellsVisible();
    StartSound2(NCS_SE_MGS_PNLBACK);
}

void MultiGridScene::NopTouchCounterStepHandler() {}

void MultiGridScene::SetTouchCounterShown() {
    mIsTouchCounterShown = TRUE;
}

void MultiGridScene::DecrementTouchesRemaining() {
    if (mTouchesRemaining != 0) {
        mTouchesRemaining--;
    }
}

void MultiGridScene::ResetTouchesRemaining() {
    mTouchesRemaining = mScrambleCellCount;
}

void MultiGridScene::DisableOffsetSteps() {
    mOffsetSteps[0].mIsActive = FALSE;
}

void MultiGridScene::EnableOffsetSteps() {
    mOffsetSteps[0].mIsActive = TRUE;
    mOffsetSteps[0].mUnk_00 = 0;
    mOffsetSteps[0].mOffsetY = 0;
    mOffsetSteps[0].mStepFrames = 0;
    mOffsetSteps[0].mStep = MULTI_GRID_OFFSET_STEP_STOPPED;
}

void MultiGridScene::AdvanceOffsetStep() {
    if (mOffsetSteps[0].mIsActive == 0) {
        return;
    }
    (this->*gMultiGridOffsetStepAdvanceFuncs[mOffsetSteps[0].mStep])(0);
}

void MultiGridScene::NopOffsetStepHandler(s32 offsetIndex) {}

void MultiGridScene::AdvanceLargeOffsetStep(s32 offsetIndex) {
    mOffsetSteps[offsetIndex].mStepFrames++;
    if (mOffsetSteps[offsetIndex].mStepFrames >= 32) {
        mOffsetSteps[offsetIndex].mStepFrames = 0;
        mOffsetSteps[offsetIndex].mStep = MULTI_GRID_OFFSET_STEP_SMALL;
        return;
    }
    mOffsetSteps[offsetIndex].mOffsetY = gMultiLargeStepOffsets[mOffsetSteps[offsetIndex].mStepFrames >> 3];
    if (mOffsetSteps[offsetIndex].mStepFrames == 1 || mOffsetSteps[offsetIndex].mStepFrames == 17) {
        StartSound2(NCS_SE_MGS_PNLYOSI);
    }
    SetSubBg0Scroll(0, mOffsetSteps[offsetIndex].mOffsetY);
}

void MultiGridScene::AdvanceSmallOffsetStepThenFinish(s32 offsetIndex) {
    mOffsetSteps[offsetIndex].mStepFrames++;
    if (mOffsetSteps[offsetIndex].mStepFrames >= 32) {
        mOffsetSteps[offsetIndex].mStepFrames = 0;
        mOffsetSteps[offsetIndex].mStep = MULTI_GRID_OFFSET_STEP_STOPPED;
        SetSubBg0Scroll(0, 0);
        gSubDispcntFlags &= ~1;
        StartSound(NCS_SE_MGM_HERU_HEART);
        return;
    }
    mOffsetSteps[offsetIndex].mOffsetY = gMultiSmallStepOffsets[mOffsetSteps[offsetIndex].mStepFrames >> 3];
    if (mOffsetSteps[offsetIndex].mStepFrames == 1 || mOffsetSteps[offsetIndex].mStepFrames == 17) {
        StartSound2(NCS_SE_MGS_PNLYOSI);
    }
    SetSubBg0Scroll(0, mOffsetSteps[offsetIndex].mOffsetY);
}

void MultiGridScene::StartOffsetStepIfStopped() {
    if (mOffsetSteps[0].mStep != MULTI_GRID_OFFSET_STEP_STOPPED) {
        return;
    }
    mOffsetSteps[0].mStep = MULTI_GRID_OFFSET_STEP_LARGE;
    mOffsetSteps[0].mStepFrames = 0;
    gSubDispcntFlags |= 1;
}

void MultiGridScene::ClearScrollState() {
    mIsScrollStarted = FALSE;
    SetMainBg2Scroll(0, 0);
    SetSubBg2Scroll(0, 0);
}

void MultiGridScene::StartScroll() {
    mIsScrollStarted = TRUE;
    mScrollX = 0;
    mScrollY = 0;
    mUnk_5d8 = 0;
    mScrollVelocityY = 0;
    mScrollFrames = 0;
    mParticleTimer = 0;
    mScrollStep = 0;
    StartSound2(NCS_SE_MGS_PNLYOSI2);
}

void MultiGridScene::AdvanceAlternatingOffsetThenScroll() {
    if (mIsScrollStarted == 0) {
        return;
    }
    if (mScrollStep == 0) {
        mScrollFrames++;
        if (mScrollFrames >> 1 & 1) {
            mScrollX = 8192;
        } else {
            mScrollX = -8192;
        }
        if (mParticleTimer != 0) {
            mParticleTimer--;
        } else {
            s32 leftHorizontal = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) * 5;
            s32 leftVerticalJitter = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 4 >> 15;
            AddParticle(leftHorizontal << 12, leftVerticalJitter + 176 << 12, 0);
            s32 rightHorizontal = 256 - ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) * 5;
            s32 rightVerticalJitter = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 4 >> 15;
            AddParticle(rightHorizontal << 12, rightVerticalJitter + 176 << 12, 0);
            mParticleTimer = 3;
        }
        if (mScrollFrames >= 60) {
            mScrollStep++;
            mScrollFrames = 0;
            mParticleTimer = 0;
            mScrollX = 0;
            mScrollVelocityY = 4096;
        }
    } else if (mScrollY < 2097152) {
        mScrollY += mScrollVelocityY;
        mScrollVelocityY += 512;
        if (mScrollY >= 2097152) {
            mScrollY = 2097152;
        }
        if (mParticleTimer != 0) {
            mParticleTimer--;
        } else {
            s32 particleVertical = mScrollY >> 12;
            if (particleVertical >= 0 && particleVertical <= 192) {
                particleVertical = 192 - particleVertical << 12;
            } else if (particleVertical >= 256) {
                particleVertical = -32 - (particleVertical - 256) << 12;
            }
            s32 leftSlideHorizontal = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) * 5;
            AddParticle(leftSlideHorizontal << 12, particleVertical, 1);
            s32 rightSlideHorizontal = 256 - ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) * 5;
            AddParticle(rightSlideHorizontal << 12, particleVertical, 1);
            mParticleTimer = 2;
        }
    }
    u32 scrollHorizontal = mScrollX >> 12;
    s32 scrollVertical = mScrollY >> 12;
    SetMainBg2Scroll(scrollHorizontal, scrollVertical);
    if (scrollVertical >= 256) {
        scrollVertical = 256;
    }
    SetSubBg2Scroll(scrollHorizontal, scrollVertical);
}

void MultiGridScene::ClearParticles() {
    for (s32 particleIndex = 0; particleIndex < MULTI_GRID_PARTICLE_COUNT; particleIndex++) {
        mParticles[particleIndex].mIsActive = FALSE;
        mParticles[particleIndex].mIsVisible = FALSE;
    }
}

void MultiGridScene::AddParticle(s32 startHorizontal, s32 startVertical, s32 isFixed) {
    for (s32 particleIndex = 0; particleIndex < MULTI_GRID_PARTICLE_COUNT; particleIndex++) {
        if (mParticles[particleIndex].mIsActive != 0) {
            continue;
        }
        mParticles[particleIndex].mIsActive = TRUE;
        mParticles[particleIndex].mIsVisible = TRUE;
        mParticles[particleIndex].mAgeFrames = 0;
        mParticles[particleIndex].mEntryIndex = 0;
        mParticles[particleIndex].mEndFrames = 0;
        mParticles[particleIndex].mIsFixed = isFixed;
        mParticles[particleIndex].mVelocityX = 0;
        mParticles[particleIndex].mVelocityY = 0;
        mParticles[particleIndex].mPosX = startHorizontal;
        mParticles[particleIndex].mPosY = startVertical;
        if (isFixed != 0) {
            mParticles[particleIndex].mRandomPick = 0;
        } else {
            mParticles[particleIndex].mRandomPick = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
        }
        if (startHorizontal >= 0x80000) {
            mParticles[particleIndex].mVelocityX = -256;
        } else {
            mParticles[particleIndex].mVelocityX = 256;
        }
        return;
    }
}

void MultiGridScene::AdvanceParticles() {
    for (s32 particleIndex = 0; particleIndex < MULTI_GRID_PARTICLE_COUNT; particleIndex++) {
        if (mParticles[particleIndex].mIsActive == 0) {
            continue;
        }
        if (mParticles[particleIndex].mIsFixed == 0) {
            mParticles[particleIndex].mPosX += mParticles[particleIndex].mVelocityX;
            mParticles[particleIndex].mPosY += mParticles[particleIndex].mVelocityY;
            mParticles[particleIndex].mVelocityY -= 768;
            if (mParticles[particleIndex].mVelocityX > 0) {
                mParticles[particleIndex].mVelocityX += 3072;
            } else {
                mParticles[particleIndex].mVelocityX -= 3072;
            }
        }
        mParticles[particleIndex].mAgeFrames++;
        if (mParticles[particleIndex].mAgeFrames >= 4) {
            mParticles[particleIndex].mEndFrames++;
            if (mParticles[particleIndex].mEndFrames >= 5) {
                mParticles[particleIndex].mIsActive = FALSE;
                mParticles[particleIndex].mIsVisible = FALSE;
            }
        }
    }
}

void MultiGridScene::DrawParticles() {
    for (s32 particleIndex = 0; particleIndex < MULTI_GRID_PARTICLE_COUNT; particleIndex++) {
        if (mParticles[particleIndex].mIsVisible != 0) {
            DrawEntriesOnBoth(gMultiParticleEntries[mParticles[particleIndex].mEntryIndex],
                              mParticles[particleIndex].mPosX >> 12, mParticles[particleIndex].mPosY >> 12, -1, -1);
        }
    }
}

void MultiGridScene::ResetCountdown() {
    mIsCountdownShown = TRUE;
    mSecondsRemaining = 60;
    mSecondFrames = 0;
}

void MultiGridScene::StopCountdown() {
    mIsCountdownStarted = FALSE;
}

void MultiGridScene::StartCountdown() {
    mIsCountdownStarted = TRUE;
}

void MultiGridScene::AdvanceSecondsRemaining() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    if (mState >= MULTI_GRID_STATE_ROUND_END) {
        return;
    }
    if (mState < MULTI_GRID_STATE_TOUCH) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames < 60) {
        return;
    }
    mSecondFrames = 0;
    mSecondsRemaining--;
    s32 secondsRemaining = mSecondsRemaining;
    if (secondsRemaining < 11) {
        if (secondsRemaining >= 7) {
            StartSound2(NCS_SE_VS_COUNT_B2);
        } else if (secondsRemaining >= 4) {
            StartSound2(NCS_SE_VS_COUNT_B1);
        } else if (secondsRemaining >= 1) {
            StartSound2(NCS_SE_VS_COUNT_B0);
        } else {
            StartSound2(NCS_SE_VS_PANEL_TIMEUP);
        }
    }
    if ((s16) mSecondsRemaining <= 0) {
        mSecondsRemaining = 0;
        mIsCountdownStarted = FALSE;
    }
}

void MultiGridScene::DrawSecondsRemaining() {
    if (mIsCountdownShown == 0) {
        return;
    }
    DrawNumberByDivision(128, 24, mSecondsRemaining, 1, 0, NUMBER_ALIGNMENT_CENTERED_ON_X, 0);
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 128, 8, NULL);
}

BOOL MultiGridScene::TryEnterRoundEndAndStartToken() {
    if (mSecondsRemaining == 0) {
        SetLowMusicTargetBigStepFlagOn();
        mState = MULTI_GRID_STATE_ROUND_END;
        mIsSolvedByLocalPlayer = FALSE;
        StartBlinkingMismatchedCells();
        mStateCounter = 16;
        return TRUE;
    }
    s32 hasSolver = 0;
    s32 solverIndex = 0;
    for (s32 orderIndex = 0; orderIndex < 4; orderIndex++) {
        s32 playerIndex = GetPlayerInOrder(orderIndex);
        if (GetParticipantByte(playerIndex, mSolvedByte.mReservedByteIndex)) {
            solverIndex = playerIndex;
            hasSolver++;
            AddToCounterIfLive(playerIndex, 1);
            StartBlinkingIfLive(playerIndex, 3);
            break;
        }
    }
    if (hasSolver == 0) {
        return FALSE;
    }
    if (GetParticipantByte(gOwnParticipantIndex, mSolvedByte.mReservedByteIndex)) {
        mIsSolvedByLocalPlayer = TRUE;
        mStateCounter = 16;
    } else {
        mIsSolvedByLocalPlayer = FALSE;
        StartBlinkingMismatchedCells();
        mStateCounter = 16;
    }
    mPenMarkers.HideMarkers(-1);
    mState = MULTI_GRID_STATE_ROUND_END;
    PlaneVector tokenStart(mPenMarkers.mMarkers[solverIndex].mPosX << 12,
                           mPenMarkers.mMarkers[solverIndex].mPosY << 12);
    StartFirstFreeSlotAtPosCopy(&mRisingTokenPool, &tokenStart, solverIndex);
    return TRUE;
}

void MultiGridScene::StopCountdownWhenAnySolved() {
    if (mState < MULTI_GRID_STATE_TOUCH) {
        return;
    }
    s32 solvedCount = 0;
    for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (GetParticipantByte(playerIndex, mSolvedByte.mReservedByteIndex)) {
            solvedCount++;
        }
    }
    if (solvedCount != 0) {
        StopCountdown();
    }
}

void MultiGridScene::ClearCellOwnersByReleaseByte() {
    for (s32 cell = 0; cell < mCellCount; cell++) {
        s32 releasedCount = 0;
        if (mCellOwnerNumbers[cell] != 0) {
            for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
                if (GetParticipantByte(playerIndex, mReleaseByte.mReservedByteIndex) &&
                    playerIndex + 1 == mCellOwnerNumbers[cell]) {
                    mPenMarkers.HideMarkers(playerIndex);
                    if (playerIndex == gOwnParticipantIndex) {
                        SetByte(mReleaseByte.mReservedByteIndex, 0);
                    }
                    releasedCount++;
                }
            }
            if (releasedCount != 0) {
                mCellOwnerNumbers[cell] = 0;
            }
        }
    }
}

void MultiGridScene::StartSinkingTokensByPenaltyByte() {
    for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
        if (GetParticipantByte(playerIndex, mPenaltyByte.mReservedByteIndex)) {
            PlaneVector tokenStart(mPenMarkers.mMarkers[playerIndex].mPosX << 12,
                                   mPenMarkers.mMarkers[playerIndex].mPosY << 12);
            StartFirstFreeSlotAtPosCopy(&mSinkingTokenPool, &tokenStart, playerIndex);
            mPenMarkers.HideMarkers(playerIndex);
            RemoveFromCounterIfLive(playerIndex, 1);
        }
    }
}

void RisingToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 131072;
    mPlayerIndex = playerIndex;
    mIsActive = TRUE;
    mTimer = 64;
}

void RisingToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        StartBlinkingIfLive(mPlayerIndex, 3);
        RemoveFromOwnerList();
        mIsActive = FALSE;
    } else {
        ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
    }
}

void RisingToken::DrawLiveItem() {
    s32 screenHorizontal = mPos.mX >> 12;
    s32 screenVertical = mPos.mY >> 12;
    if (screenVertical <= 8) {
        screenVertical = 8;
    }
    if (screenHorizontal >= 248) {
        screenHorizontal = 248;
    }
    if (screenHorizontal <= 8) {
        screenHorizontal = 8;
    }
    DrawEntryByIndex(mPlayerIndex, screenHorizontal, screenVertical, -1, -1);
    DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mPlayerIndex + 8], screenHorizontal - 8, screenVertical + 16, NULL);
    s32 playerEntryOffset;
    switch (mPlayerIndex) {
        case 0:
            playerEntryOffset = 20;
            break;

        case 1:
            playerEntryOffset = 80;
            break;

        case 2:
            playerEntryOffset = 0;
            break;

        case 3:
            playerEntryOffset = 40;
            break;

        default:
            playerEntryOffset = 60;
            break;
    }
    DrawMatrixEntryOnLowerAsIs(gMultiDigitGlyphEntryLists[playerEntryOffset + 1], screenHorizontal + 8,
                               screenVertical + 16, NULL);
}

void SinkingToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY += 131072;
    mPlayerIndex = playerIndex;
    mIsActive = TRUE;
    mTimer = 64;
}

void SinkingToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = FALSE;
    } else {
        ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
    }
}

void SinkingToken::DrawLiveItem() {
    s32 screenHorizontal = mPos.mX >> 12;
    s32 screenVertical = mPos.mY >> 12;
    if (screenVertical <= 8) {
        screenVertical = 8;
    }
    if (screenHorizontal >= 248) {
        screenHorizontal = 248;
    }
    if (screenHorizontal <= 8) {
        screenHorizontal = 8;
    }
    DrawEntryByIndex(mPlayerIndex, screenHorizontal, screenVertical, -1, -1);
    DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mPlayerIndex + 14], screenHorizontal - 8, screenVertical + 16, NULL);
    s32 playerEntryOffset;
    switch (mPlayerIndex) {
        case 0:
            playerEntryOffset = 20;
            break;

        case 1:
            playerEntryOffset = 80;
            break;

        case 2:
            playerEntryOffset = 0;
            break;

        case 3:
            playerEntryOffset = 40;
            break;

        default:
            playerEntryOffset = 60;
            break;
    }
    DrawMatrixEntryOnLowerAsIs(gMultiDigitGlyphEntryLists[playerEntryOffset + 1], screenHorizontal + 8,
                               screenVertical + 16, NULL);
}

SinkingToken::~SinkingToken() {}

RisingToken::~RisingToken() {}
