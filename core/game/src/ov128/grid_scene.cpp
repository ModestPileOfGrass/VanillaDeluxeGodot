#include "ov128/grid_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "types.h"
#include "ov128/digit_glyph_entries.h"
#include "ov128/attempts_remaining_entries.h"
#include "ov128/common.h"
#include "ov127/upper_entry_records.h"
#include "ov127/cell_zero_entries.h"
#include "ov127/cell_one_touches_remaining_entries.h"
#include "ov127/touch_counter_beside_number_entries.h"
#include "ov128/shot_scene_catchers.h"
#include "ov128/shot_scene.h"
#include "autoload_2/sine_table.h"
#include "ov128/thrown_shot_piece_frame_entries.h"
#include "ov128/shot_scene_target_oam_entries.h"
#include "ov128/shot_scene_burst_image_entries.h"
#include "ov128/shot_scene_shot_oam_entries.h"
#include "ov128/piece_scene.h"
#include "ov128/shot_scene_catcher_oam_entries.h"
#include "ov128/ribbon_scene.h"
#include "ov128/roamer_trap_scene.h"
#include "ov128/roamer_start_kind_by_pattern.h"
#include "ov128/ribbon_scene_side_blink_oam_entries.h"
#include "ov128/ribbon.h"
#include "ov128/ribbon_set.h"
#include "ov128/ribbon_character.h"
#include "ov128/jump_scene.h"
#include "ov128/find_scene.h"
#include "ov128/chain.h"
#include "ov128/dasher_image_entries.h"
#include "ov128/roamer_trap_scene_dasher_end_pose_images.h"
#include "autoload_2/vector.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/common.h"
#include "main/file_loading.h"
#include "main/connection_callback_queue.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"

enum {
    HANDLER_ADVANCE_UNDO_STATE,
    HANDLER_ADVANCE_TOUCH_STATE,
    HANDLER_ADVANCE_SLIDE_OUT_STATE,
    HANDLER_ADVANCE_NEXT_SCRAMBLE_TOUCH,
    HANDLER_START_SOLUTION_ON_BUTTON_TOUCH,
    HANDLER_ADVANCE_TOUCH_COUNTER_STATE,
    HANDLER_START_TOUCH_COUNTER_AND_ENTER_NEXT_STATE,
    HANDLER_ADVANCE_REBUILD_SCRAMBLED_CELLS,
    HANDLER_NOP_MARKER_STEP_HANDLER,
    HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT,
    HANDLER_ADVANCE_TOUCH_COUNTER_HOLD,
};

static inline s32 MultiplyFx32Rounded(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

static inline s32 GetTouchRecordYForThrownShot(s32 k) {
    return gTouchRecords[k].mY;
}

static inline s32 GetTouchRecordYForShot(s32 recordIndex) {
    return gTouchRecords[recordIndex].mY;
}

static inline BOOL IsTouchDownAndChanged(s32 recordIndex) {
    if (gTouchRecords[recordIndex].mDown != 0) {
        if (gTouchRecords[recordIndex].mDownChanged != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsTouchJustPressed(u8 recordIndex) {
    BOOL isPressed = FALSE;
    if (gTouchRecords[recordIndex].mDown != 0) {
        isPressed = gTouchRecords[recordIndex].mDownChanged != 0;
    }
    return isPressed;
}

u8 gPattern13Cells[36] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 0,
                          0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0};
OamSourceEntry gGridParticleEntry7[1] = {{0x1fc00fc, 0xffff2099}};
OamSourceEntry gGridParticleEntry6[2] = {{0x41f800f8, 0x20ba}, {0x600f3, 0xffff2099}};
u8 gPattern14Cells[36] = {1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 1,
                          1, 0, 1, 1, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1};
u8 gLevelNewPatternValues[32] = {1, 0, 1, 0, 1, 2, 0, 2, 0, 2, 1, 0, 1, 0, 0, 2,
                                 0, 0, 2, 0, 1, 0, 0, 2, 0, 2, 0, 0, 2, 0, 0, 0};
u8 gPattern7Cells[28];
u16 gCellPosXGridSix[36] = {48, 80, 112, 144, 176, 208, 48, 80, 112, 144, 176, 208, 48, 80, 112, 144, 176, 208,
                            48, 80, 112, 144, 176, 208, 48, 80, 112, 144, 176, 208, 48, 80, 112, 144, 176, 208};
OamSourceEntry gGridParticleEntry2[5] = {
    {0x900ef, 0x20b9}, {0x1ed00fc, 0x20b9}, {0x1f400f1, 0x2079}, {0x800ff, 0x20b9}, {0x41f800f8, 0xffff20ba}};
OamSourceEntry *gCellEntries[6] = {gCellZeroEntries.mStillEntries,      gCellZeroEntries.mSecondFrameEntries,
                                   gCellZeroEntries.mThirdFrameEntries, gCellOneEntries.mStillEntries,
                                   gCellOneEntries.mSecondFrameEntries, gCellOneEntries.mThirdFrameEntries};
GridSceneVoidNoArgFn gGridStateAdvanceFuncs[8] = {
    GridScene::HandlerFor(HANDLER_START_TOUCH_COUNTER_AND_ENTER_NEXT_STATE),
    GridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_COUNTER_STATE),
    GridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_STATE),
    &GridScene::AdvanceMismatchThenEnterUndoState,
    GridScene::HandlerFor(HANDLER_ADVANCE_UNDO_STATE),
    &GridScene::AdvanceSolutionState,
    &GridScene::AdvanceResultState,
    GridScene::HandlerFor(HANDLER_ADVANCE_SLIDE_OUT_STATE)};
OamSourceEntry gGridParticleEntry4[5] = {
    {0x41f100f2, 0x20ba}, {0x41f500f3, 0x2019}, {0x580f3, 0x201b}, {0x1f54003, 0x2059}, {0x50003, 0xffff205b}};
u16 gCellPosXGridFour[16] = {80, 112, 144, 176, 80, 112, 144, 176, 80, 112, 144, 176, 80, 112, 144, 176};
OamSourceEntry gGridParticleEntry1[5] = {
    {0x41ed00ee, 0x20ba}, {0x1f00003, 0x2079}, {0x90001, 0x2099}, {0x41f800f8, 0x207a}, {0x700500ee, 0xffff20ba}};
u8 gPattern4Cells[28] = {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
OamSourceEntry gGridParticleEntry0[8] = {{0x500f5, 0x2079},    {0x41f400f4, 0x2019},    {0x480f4, 0x201b},
                                         {0x1f44004, 0x2059},  {0x40004, 0x205b},       {0x41ed00ef, 0x207a},
                                         {0x41ee0003, 0x20ba}, {0x40020001, 0xffff20ba}};
u16 gCellPosXGridFive[26] = {64,  96,  128, 160, 192, 64,  96,  128, 160, 192, 64,  96,  128,
                             160, 192, 64,  96,  128, 160, 192, 64,  96,  128, 160, 192, 0};
const s32 gSmallStepOffsets[5] = {0x1, -0x1, 0x1, -0x1, 0x1};
u8 gPattern5Cells[28] = {1, 0, 0, 0, 1, 1, 1, 0, 0, 1, 1, 0, 1, 0, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0};
OamSourceEntry gGridParticleEntry3[2] = {{0x1f000ee, 0x20b9}, {0x1fc00fc, 0xffff2079}};
u8 gPattern6Cells[28] = {0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0};
u8 gCellFlipEntryIndices[12] = {3, 4, 5, 1, 0, 0, 1, 2, 4, 3, 0, 0};
inline GridSceneVoidNoArgFn GridScene::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_TOUCH_COUNTER_HOLD                 ? &GridScene::AdvanceTouchCounterHold
           : use == HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT          ? &GridScene::AdvanceTouchCounterSlideOut
           : use == HANDLER_NOP_MARKER_STEP_HANDLER                  ? &GridScene::NopMarkerStepHandler
           : use == HANDLER_ADVANCE_REBUILD_SCRAMBLED_CELLS          ? &GridScene::AdvanceRebuildScrambledCells
           : use == HANDLER_START_TOUCH_COUNTER_AND_ENTER_NEXT_STATE ? &GridScene::StartTouchCounterAndEnterNextState
           : use == HANDLER_ADVANCE_TOUCH_COUNTER_STATE              ? &GridScene::AdvanceTouchCounterState
           : use == HANDLER_START_SOLUTION_ON_BUTTON_TOUCH           ? &GridScene::StartSolutionOnButtonTouch
           : use == HANDLER_ADVANCE_NEXT_SCRAMBLE_TOUCH              ? &GridScene::AdvanceNextScrambleTouch
           : use == HANDLER_ADVANCE_SLIDE_OUT_STATE                  ? &GridScene::AdvanceSlideOutState
           : use == HANDLER_ADVANCE_UNDO_STATE                       ? &GridScene::AdvanceUndoState
                                                                     : &GridScene::AdvanceTouchState;
}
u8 gPattern8Cells[28] = {1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0};
u8 gPattern12Cells[36] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0,
                          0, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0};
OamSourceEntry gGridParticleEntry5[3] = {{0x500f5, 0x2079}, {0x41f800f8, 0x207a}, {0x1f500f5, 0xffff2099}};
s32 gGridSceneArchiveSlots[2] = {0x1e, 0x2f};
u8 gGridSideByLevel[32] = {4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 4,
                           4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 0, 0};
u8 gPattern2Cells[16] = {1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1};
u16 gCellPosYGridFour[16] = {48, 48, 48, 48, 80, 80, 80, 80, 112, 112, 112, 112, 144, 144, 144, 144};
u8 gPattern15Cells[36] = {0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1,
                          1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0, 0};
u16 gCellPosYGridSix[36] = {16,  16,  16,  16,  16,  16,  48,  48,  48,  48,  48,  48,  80,  80,  80,  80,  80,  80,
                            112, 112, 112, 112, 112, 112, 144, 144, 144, 144, 144, 144, 176, 176, 176, 176, 176, 176};
KindTableRecord gGridSceneRecord = {{CreateGridScene, 350, 350}, 2, 5, gGridSceneArchiveSlots};
u16 gCellPosYGridFive[26] = {32, 32, 32,  32,  32,  64,  64,  64,  64,  64,  96,  96,  96,
                             96, 96, 128, 128, 128, 128, 128, 160, 160, 160, 160, 160, 0};
u8 gPattern16Cells[36] = {0, 0, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1,
                          0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0};
GridSceneIndexFn gGridCellStateAdvanceFuncs[4] = {&GridScene::AdvanceCellNoneState, &GridScene::AdvanceCellFlip,
                                                  &GridScene::AdvanceCellBlink, &GridScene::AdvanceCellSlide};
u8 gPattern0Cells[16] = {0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0};
u8 gPattern10Cells[36] = {1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 0, 1, 0, 0, 1,
                          1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1};
GridSceneVoidNoArgFn gGridSolutionStepAdvanceFuncs[4] = {GridScene::HandlerFor(HANDLER_START_SOLUTION_ON_BUTTON_TOUCH),
                                                         &GridScene::AdvanceToggleAllCells,
                                                         GridScene::HandlerFor(HANDLER_ADVANCE_REBUILD_SCRAMBLED_CELLS),
                                                         GridScene::HandlerFor(HANDLER_ADVANCE_NEXT_SCRAMBLE_TOUCH)};
u8 gPattern11Cells[36] = {0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1,
                          1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0};
u16 *gCellPosYTables[3] = {gCellPosYGridFour, gCellPosYGridFive, gCellPosYGridSix};
u16 *gCellPosXTables[3] = {gCellPosXGridFour, gCellPosXGridFive, gCellPosXGridSix};
GridSceneVoidNoArgFn gGridTouchCounterStepAdvanceFuncs[5] = {
    &GridScene::StartTouchCounterSlideIn, &GridScene::AdvanceTouchCounterSlideIn,
    GridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_COUNTER_HOLD),
    GridScene::HandlerFor(HANDLER_ADVANCE_TOUCH_COUNTER_SLIDE_OUT), &GridScene::NopTouchCounterStepHandler};
u8 gPattern1Cells[16] = {1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 0, 1};
u8 gScrambleTouchCountByLevel[32] = {1, 1, 1, 2, 2, 1, 1, 1, 2, 2, 1, 1, 1, 2, 2, 3,
                                     3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0};
u8 gPattern9Cells[36] = {0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0,
                         0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
const s32 gLargeStepOffsets[5] = {0x2, -0x2, 0x2, -0x2, 0x2};
u8 gPattern3Cells[16];
GridSceneVoidNoArgFn gGridMarkerStepAdvanceFuncs[3] = {&GridScene::AdvanceMarkerRise, &GridScene::AdvanceMarkerLower,
                                                       GridScene::HandlerFor(HANDLER_NOP_MARKER_STEP_HANDLER)};
u8 *gPatternCells[17] = {gPattern0Cells,  gPattern1Cells,  gPattern2Cells,  gPattern3Cells,  gPattern4Cells,
                         gPattern5Cells,  gPattern6Cells,  gPattern7Cells,  gPattern8Cells,  gPattern9Cells,
                         gPattern10Cells, gPattern11Cells, gPattern12Cells, gPattern13Cells, gPattern14Cells,
                         gPattern15Cells, gPattern16Cells};
GridSceneIndexFn gGridOffsetStepAdvanceFuncs[3] = {&GridScene::NopOffsetStepHandler, &GridScene::AdvanceLargeOffsetStep,
                                                   &GridScene::AdvanceSmallOffsetStepThenFinish};
OamSourceEntry *gParticleEntries[8] = {gGridParticleEntry0, gGridParticleEntry1, gGridParticleEntry2,
                                       gGridParticleEntry3, gGridParticleEntry4, gGridParticleEntry5,
                                       gGridParticleEntry6, gGridParticleEntry7};
Process *CreateGridScene(void) {
    return new GridScene();
}

s32 GridScene::TryInitOnCreate() {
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
    GX_LoadBG3Scr(fileBlock, 0, 2048);
    FreeBlockIfNotNull(fileBlock);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x9410;
    MIi_CpuClear16(0xf361, G2_GetBG2ScrPtr(), 4096);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GX_LoadBG2Scr(fileBlock, 2048, 2048);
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
    GXS_LoadBG3Scr(fileBlock, 0, 2048);
    FreeBlockIfNotNull(fileBlock);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x8410;
    MIi_CpuClear16(0xf361, G2S_GetBG2ScrPtr(), 4096);
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GXS_LoadBG2Scr(fileBlock, 0, 2048);
    FreeBlockIfNotNull(fileBlock);
    reg_G2S_DB_BG0CNT &= ~3;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x610;
    fileBlock = LoadFileToHeapAndStoreCache(FILE_PAZZLE_PANEL_D_2D_YOSIFINX_BIKKURI_NSC_BIN);
    GXS_LoadBG0Scr(fileBlock, 0, 2048);
    FreeBlockIfNotNull(fileBlock);
    UncompressToHalfwords(objCharBlock, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPlttBlock, 0, 256);
    FreeBlockIfNotNull(objCharBlock);
    FreeBlockIfNotNull(objPlttBlock);
    RemoveButtonsOfKind(47);
    ResetRoundState();
    ResetScrambleHistory();
    mHasPattern = 0;
    mPatternIndex = 255;
    RefreshLevelAndPattern();
    RefreshCellsAndScramble();
    StartTouchCounter();
    EnableOffsetSteps();
    mState = GRID_STATE_TOUCH_COUNTER;
    mTouchCounterSlideOutCount = 0;
    mAttemptsRemaining = 3;
    SetScreenGap(32);
    OpenButton(14, 128, 64, 0, -1, 16);
    mTallyCount = 0;
    return 1;
}

s32 GridScene::AdvanceOnExecute() {
    (this->*gGridStateAdvanceFuncs[mState])();
    AdvanceOffsetStep();
    AdvanceParticles();
    return TRUE;
}

s32 GridScene::DrawObject() {
    DrawTally(224, 20, 1);
    DrawAttemptsRemaining();
    DrawTouchCounter();
    DrawParticles();
    DrawMarker();
    DrawCells();
    return TRUE;
}

void GridScene::ResetForStartCode(s32 isReset) {
    if (isReset == 0) {
        mRoundIndex = mRoundIndex + 1;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
    } else {
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
        if (gLiveObject != NULL) {
            gLiveObject->mTallyCount = 0;
        }
        SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTallyCount : 0);
    }
    RemoveButtonsOfKind(47);
    ResetRoundState();
    RefreshLevelAndPattern();
    RefreshCellsAndScramble();
    EnableOffsetSteps();
    mAttemptsRemaining = 3;
    mState = GRID_STATE_START_TOUCH_COUNTER;
    OpenButton(14, 128, 64, 0, -1, 16);
    SetSubBg0Scroll(0, 0);
    gSubDispcntFlags &= ~1;
}

void GridScene::StartTouchCounterAndEnterNextState() {
    StartTouchCounter();
    mState = GRID_STATE_TOUCH_COUNTER;
    mTouchCounterSlideOutCount = 0;
}

void GridScene::AdvanceTouchCounterState() {
    if (mTouchCounterSlideOutCount == 0) {
        AdvanceTouchCounter();
        mTargetImageShownFrames = 0;
        mTargetImageIndex = 2;
        return;
    }
    mTargetImageShownFrames = mTargetImageShownFrames + 1;
    if (mTargetImageShownFrames >= 8) {
        mTargetImageShownFrames = 0;
        mTargetImageIndex = mTargetImageIndex - 1;
    }
    if (mTargetImageIndex == 0) {
        mState = GRID_STATE_TOUCH;
    }
}

void GridScene::AdvanceTouchState() {
    s32 cell;
    ToggleCellAndNeighboursAtTouch();
    AdvanceTouchCounter();
    mBusyCellCount = 0;
    for (cell = 0; cell < mCellCount; cell++) {
        (this->*gGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
    AdvanceSolvedSoundTimer();
    EnterResultStateWhenSolved();
    StartMismatchWhenTouchesUsed();
}

void GridScene::AdvanceMismatchThenEnterUndoState() {
    s32 cellState;
    s32 activeCount;
    s32 cell;
    AdvanceTouchCounter();
    activeCount = 0;
    mBusyCellCount = 1;
    for (cell = 0; cell < mCellCount; cell++) {
        cellState = mCellStates[cell];
        (this->*gGridCellStateAdvanceFuncs[cellState])(cell);
        if (cellState != GRID_CELL_STATE_NONE) {
            activeCount++;
        }
    }
    if (activeCount != 0) {
        return;
    }
    mState = GRID_STATE_UNDO;
    mSequenceTimer = 64;
}

void GridScene::AdvanceUndoState() {
    s32 cell;
    AdvanceTouchCounter();
    mBusyCellCount = 1;
    UndoNextTouchOrEnterTouchState();
    for (cell = 0; cell < mCellCount; cell++) {
        (this->*gGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
}

void GridScene::AdvanceSolutionState() {
    s32 cell;
    AdvanceTouchCounter();
    AdvanceSolutionStep();
    for (cell = 0; cell < mCellCount; cell++) {
        (this->*gGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
}

void GridScene::AdvanceResultState() {
    s32 activeCount;
    s32 cell;
    BOOL isTouchStarted;
    ValueTableScene *tallyOwner;
    AdvanceTouchCounter();
    activeCount = 0;
    for (cell = 0; cell < mCellCount; cell++) {
        (this->*gGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
        if (mCellStates[cell] != GRID_CELL_STATE_NONE) {
            activeCount++;
        }
    }
    if (activeCount != 0) {
        return;
    }
    if (mStateTimer != 0) {
        mStateTimer--;
        if (mIsSolved == 0) {
            isTouchStarted = FALSE;
            if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
                if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
                    isTouchStarted = TRUE;
                }
            }
            if (isTouchStarted != FALSE) {
                mStateTimer = 0;
            }
        }
        if ((s16) mStateTimer > 0) {
            return;
        }
        mStateTimer = 0;
        if (mIsSolved != 0) {
            StartScroll();
            StartStateAndClearRevealIfLive(0);
            ClearTouchCounterShown();
            mIsAttemptsShown = 0;
            mIsEntryEnabled = 0;
            tallyOwner = gLiveObject;
            if (tallyOwner != NULL) {
                if (tallyOwner->mTallyCount < VALUE_TABLE_SCENE_TALLY_COUNT_MAX) {
                    tallyOwner->mTallyCount = tallyOwner->mTallyCount + 1;
                }
                if (tallyOwner->mTallyCount > tallyOwner->mHighestTallyCount) {
                    tallyOwner->mHighestTallyCount = tallyOwner->mTallyCount;
                }
            }
            SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTallyCount : 0);
        } else {
            mStateTimer = 16;
            mState = GRID_STATE_SLIDE_OUT;
            StartFirstRowSliding();
        }
    } else {
        AdvanceAlternatingOffsetThenScroll();
        mResultScrollFrames++;
    }
}

void GridScene::AdvanceSlideOutState() {
    s32 cell;
    for (cell = 0; cell < mCellCount; cell++) {
        (this->*gGridCellStateAdvanceFuncs[mCellStates[cell]])(cell);
    }
    if (mStateTimer == 0) {
        return;
    }
    mStateTimer = mStateTimer - 1;
    if ((s16) mStateTimer > 0) {
        return;
    }
    mStateTimer = 0;
    StartStateAndClearRevealIfLive(18);
    mIsEntryEnabled = 0;
    mIsAttemptsShown = 0;
    ClearTouchCounterShown();
}

void GridScene::AdvanceCellNoneState(s32 cell) {
    mIsBelowCellHandled[cell] = 0;
}

void GridScene::AdvanceCellFlip(s32 cell) {
    u32 framesPerStep;
    mBusyCellCount = mBusyCellCount + 1;
    if (mCellTimer[cell] != 0) {
        mCellTimer[cell]--;
        if ((s16) mCellTimer[cell] < 0) {
            mCellTimer[cell] = 0;
        }
        return;
    }
    mCellFrames[cell]++;
    if (mIsFastFlip[cell] != 0) {
        framesPerStep = 4;
    } else {
        framesPerStep = 8;
    }
    if (mCellFrames[cell] < framesPerStep) {
        return;
    }
    mCellFrames[cell] = 0;
    mCellSequenceIndex[cell]++;
    if (mCellSequenceIndex[cell] >= 5) {
        mCellSequenceIndex[cell] = 0;
        mCellStates[cell] = GRID_CELL_STATE_NONE;
    }
}

void GridScene::AdvanceCellBlink(s32 cell) {
    mCellFrames[cell]++;
    if ((mCellFrames[cell] >> 3 & 1) != 0) {
        mIsCellVisible[cell] = 1;
    } else {
        mIsCellVisible[cell] = 0;
    }
    if (mCellFrames[cell] >= 64) {
        mCellFrames[cell] = 0;
        mCellStates[cell] = GRID_CELL_STATE_NONE;
        mIsCellVisible[cell] = 1;
    }
}

void GridScene::AdvanceCellSlide(s32 cell) {
    s32 row;
    s32 column;
    s32 gridSide;
    s32 cellBelow;
    mCellPosY[cell] += 0x10000;
    if (mCellPosY[cell] >> 12 >= 208) {
        mCellStates[cell] = GRID_CELL_STATE_NONE;
        mIsCellVisible[cell] = 0;
    }
    if (mIsBelowCellHandled[cell] != 0) {
        return;
    }
    gridSide = mGridSide;
    column = cell;
    row = 0;
    while (column >= gridSide) {
        column -= gridSide;
        row++;
    }
    if (row == gridSide - 1) {
        mIsBelowCellHandled[cell] = 1;
        return;
    }
    cellBelow = (row + 1) * gridSide + column;
    if ((mCellPosY[cellBelow] - mCellPosY[cell]) >> 12 > 0) {
        return;
    }
    mIsBelowCellHandled[cell] = 1;
    mCellStates[cellBelow] = GRID_CELL_STATE_SLIDE;
}

void GridScene::StartFirstRowSliding() {
    s32 cell;
    for (cell = 0; cell < mGridSide; cell++) {
        mCellStates[cell] = GRID_CELL_STATE_SLIDE;
    }
}

void GridScene::ResetRoundState() {
    s32 index;
    for (index = 0; index < 36; index++) {
        mCellPosX[index] = 0;
        mCellPosY[index] = 0;
        mCellSequenceIndex[index] = 0;
        mCellFrames[index] = 0;
        mCellTimer[index] = 0;
        mCellValues[index] = 0;
        mCellStates[index] = 0;
        mTargetValues[index] = 0;
        mIsCellVisible[index] = 0;
        mIsFastFlip[index] = 0;
    }
    mState = GRID_STATE_START_TOUCH_COUNTER;
    mBusyCellCount = 0;
    mStateTimer = 0;
    mUnk_2d82 = 0;
    mScrambleCellCount = 0;
    mTouchesMade = 0;
    mAttemptsRemaining = 0;
    for (index = 0; index < 32; index++) {
        mScrambleCells[index] = 0xff;
    }
    for (index = 0; index < 16; index++) {
        mTouchedCells[index] = 0;
    }
    mTouchedCellCount = 0;
    mSolutionStep = 0;
    mTouchCounterPosX = 0;
    mTouchCounterPosY = 0;
    mTouchCounterVelocityX = 0;
    mUnk_252c = 0;
    mTouchCounterTimer = 0;
    mTouchCounterStep = 0;
    mIsTouchCounterShown = 0;
    mIsTouchCounterActive = 0;
    mMarkerPosX = 0;
    mMarkerPosY = 0;
    mMarkerTimer = 0;
    mIsMarkerActive = 0;
    mIsMarkerShown = 0;
    mMarkerStep = GRID_MARKER_STEP_RISE;
    mIsSolved = 0;
    mResultScrollFrames = 0;
    DisableOffsetSteps();
    ClearScrollState();
    ClearParticles();
}

void GridScene::ResetScrambleHistory() {
    s32 historyRow;
    s32 position;
    for (historyRow = 0; historyRow < 5; historyRow++) {
        for (position = 0; position < 10; position++) {
            mScrambleHistory[historyRow][position] = 0xff;
        }
    }
}

BOOL GridScene::TryAddScrambleToHistory() {
    s32 historyRow;
    BOOL isDifferent;
    s32 position;
    s32 shiftRow;
    s32 copyPosition;
    for (historyRow = 0; historyRow < 5; historyRow++) {
        isDifferent = FALSE;
        for (position = 0; position < 10; position++) {
            if (mScrambleCells[position] != mScrambleHistory[historyRow][position]) {
                isDifferent = TRUE;
                break;
            }
        }
        if (isDifferent == FALSE) {
            return FALSE;
        }
    }
    for (shiftRow = 0; shiftRow < 4; shiftRow++) {
        for (copyPosition = 0; copyPosition < 10; copyPosition++) {
            mScrambleHistory[shiftRow + 1][copyPosition] = mScrambleHistory[shiftRow][copyPosition];
        }
    }
    for (position = 0; position < 10; position++) {
        mScrambleHistory[0][position] = mScrambleCells[position];
    }
    return TRUE;
}

void GridScene::RefreshLevelAndPattern() {
    s32 level;
    s32 patternIndex;
    u8 *sideEntry;
    level = mRoundIndex;
    while (level >= 30) {
        level = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 30 >> 15;
        if (level == mLevelIndex) {
            level += ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 29 >> 15) + 1;
            if (level >= 30) {
                level -= 30;
            }
        }
        mHasPattern = 0;
    }
    if (gLevelNewPatternValues[level] != 0 || mHasPattern == 0) {
        if (mHasPattern == 0) {
            mHasPattern = mHasPattern + 1;
        }
        patternIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        sideEntry = &gGridSideByLevel[level];
        if (gGridSideByLevel[level] == 5) {
            patternIndex = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15) + 4;
        }
        if (*sideEntry == 6) {
            patternIndex = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) << 3 >> 15) + 9;
        }
        if (patternIndex == mPatternIndex) {
            if (*sideEntry == 4) {
                patternIndex =
                    patternIndex +
                        (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 1) &
                    3;
            } else if (*sideEntry == 6) {
                patternIndex += ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 7 >> 15) + 1;
                if (patternIndex >= 17) {
                    patternIndex -= 8;
                }
            } else {
                patternIndex +=
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) << 2 >> 15) + 1;
                if (patternIndex >= 9) {
                    patternIndex -= 5;
                }
            }
        }
        mPatternIndex = patternIndex;
    }
    mGridSide = gGridSideByLevel[level];
    mCellCount = mGridSide * mGridSide;
    mScrambleTouchCount = gScrambleTouchCountByLevel[level];
    mLevelIndex = level;
}

void GridScene::RefreshCellsAndScramble() {
    s32 scrambleCell;
    s32 duplicateCount;
    s32 touchCount;
    s32 firstTouch;
    s32 secondTouch;
    s32 cell;
    s32 hasDifference;
    s32 scanCell;
    s32 touch;
    u32 gridTableIndex;
    s32 patternIndex;
    s32 cellCount;
    do {
        mScrambleCellCount = 0;
        for (cell = 0, cellCount = mCellCount; cell < cellCount; cell++, cellCount = mCellCount) {
            gridTableIndex = mGridSide - 4;
            patternIndex = mPatternIndex;
            mCellPosX[cell] = gCellPosXTables[gridTableIndex][cell] << 12;
            mCellPosY[cell] = gCellPosYTables[gridTableIndex][cell] << 12;
            mCellValues[cell] = gPatternCells[patternIndex][cell];
            mTargetValues[cell] = gPatternCells[patternIndex][cell];
        }
        for (touch = 0, touchCount = mScrambleTouchCount; touch < touchCount; touch++) {
            scrambleCell = cellCount * (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) >> 15;
            ToggleCellAndNeighbourValues(scrambleCell);
            mScrambleCells[mScrambleCellCount] = scrambleCell;
            mScrambleCellCount++;
        }
        hasDifference = 0;
        for (scanCell = 0; scanCell < mCellCount; scanCell++) {
            if (mCellValues[scanCell] != mTargetValues[scanCell]) {
                hasDifference++;
                break;
            }
        }
        duplicateCount = 0;
        for (firstTouch = 0; firstTouch < touchCount; firstTouch++) {
            for (secondTouch = firstTouch + 1; secondTouch < touchCount; secondTouch++) {
                if (mScrambleCells[firstTouch] == mScrambleCells[secondTouch]) {
                    duplicateCount++;
                    break;
                }
            }
        }
        if (duplicateCount != 0) {
            hasDifference = 0;
        }
    } while (TryAddScrambleToHistory() == 0 || hasDifference == 0);
}

void GridScene::ToggleCellAndNeighbourValues(s32 cell) {
    s32 gridSide;
    s32 columnCount;
    s32 rowCount;
    s32 blockColumn;
    s32 blockRow;
    s32 rowIndex;
    s32 columnIndex;
    s32 blockCell;
    gridSide = mGridSide;
    columnCount = 3;
    rowCount = 3;
    blockColumn = cell % gridSide;
    blockRow = cell / gridSide;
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
    for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
        for (columnIndex = 0; columnIndex < columnCount; columnIndex++) {
            blockCell = blockColumn + columnIndex + mGridSide * (blockRow + rowIndex);
            mCellValues[blockCell] ^= 1;
        }
    }
}

void GridScene::SetAllCellsVisible(s32 unusedArg) {
    s32 cell;
    for (cell = 0; cell < mCellCount; cell++) {
        mIsCellVisible[cell] = 1;
    }
}

void GridScene::ToggleCellAndNeighboursAtTouch() {
    s32 cell;
    s32 penHorizontal;
    s32 penVertical;
    s32 penHorizontalOffset;
    s32 blockCellIndex;
    s32 penVerticalOffset;
    s32 gridSide;
    s32 columnCount;
    s32 rowCount;
    s32 blockColumn;
    s32 cellCount;
    s32 blockRow;
    s32 rowIndex;
    BOOL isTouchStarted;
    TouchRecord *touchRecord;
    s32 columnIndex;
    if (mBusyCellCount != 0) {
        return;
    }
    isTouchStarted = FALSE;
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
            isTouchStarted = TRUE;
        }
    }
    if (isTouchStarted == FALSE) {
        return;
    }
    cell = 0;
    cellCount = mCellCount;
    if (cellCount <= 0) {
        return;
    }
    touchRecord = &gTouchRecords[gTouchRecordIndex];
    penHorizontal = touchRecord->mX;
    penVertical = touchRecord->mY;
    do {
        penHorizontalOffset = penHorizontal - (mCellPosX[cell] >> 12);
        penVerticalOffset = penVertical - (mCellPosY[cell] >> 12);
        if (penHorizontalOffset < -16 || penHorizontalOffset > 16 || penVerticalOffset < -16 ||
            penVerticalOffset > 16) {
            continue;
        }
        mTouchedCells[mTouchedCellCount] = cell;
        mTouchedCellCount = mTouchedCellCount + 1;
        gridSide = mGridSide;
        columnCount = 3;
        rowCount = 3;
        blockColumn = cell % gridSide;
        blockRow = cell / gridSide;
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
        for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
            for (columnIndex = 0; columnIndex < columnCount; columnIndex++) {
                blockCellIndex = blockColumn + columnIndex + mGridSide * (blockRow + rowIndex);
                mCellStates[blockCellIndex] = GRID_CELL_STATE_FLIP;
                mCellValues[blockCellIndex] ^= 1;
                mCellTimer[blockCellIndex] = 8;
            }
        }

        mCellTimer[cell] = 0;
        mSolvedSoundTimer = 40;
        mTouchesMade = mTouchesMade + 1;
        StartSound2(NCS_SE_MGS_PNLTURN);
        DecrementTouchesRemaining();
        return;
    } while (++cell < cellCount);
}

void GridScene::AdvanceSolvedSoundTimer() {
    s32 hasMismatch;
    s32 cell;
    s32 cellCount;
    if (mBusyCellCount == 0) {
        return;
    }
    if (mSolvedSoundTimer == 0) {
        return;
    }
    mSolvedSoundTimer = mSolvedSoundTimer - 1;
    if (mSolvedSoundTimer != 0) {
        return;
    }
    cellCount = mCellCount;
    hasMismatch = 0;
    for (cell = 0; cell < cellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            hasMismatch++;
            break;
        }
    }
    if (hasMismatch != 0) {
        return;
    }
    StartSound2(NCS_SE_MGS_SITAHIT);
}

void GridScene::EnterResultStateWhenSolved() {
    s32 hasMismatch;
    s32 cell;
    hasMismatch = 0;
    if (mBusyCellCount != 0) {
        return;
    }
    for (cell = 0; cell < mCellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            hasMismatch++;
            break;
        }
    }
    if (hasMismatch != 0) {
        return;
    }
    mState = GRID_STATE_RESULT;
    mIsSolved = 1;
    mStateTimer = 64;
}

void GridScene::StartBlinkingMismatchedCells() {
    s32 cell;
    for (cell = 0; cell < mCellCount; cell++) {
        if (mCellValues[cell] != mTargetValues[cell]) {
            mCellStates[cell] = GRID_CELL_STATE_BLINK;
            mCellFrames[cell] = 0;
        }
    }
}

void GridScene::DrawCells() {
    s32 horizontal;
    s32 vertical;
    s32 cell;
    s32 isResult;
    s32 entryIndex;
    cell = 0;
    if (mCellCount <= 0) {
        return;
    }
    do {
        if (mIsCellVisible[cell] != 0) {
            isResult = 0;
            if (mState == GRID_STATE_RESULT) {
                isResult = 1;
            }
            horizontal = mCellPosX[cell] >> 12;
            vertical = mCellPosY[cell] >> 12;
            entryIndex = mCellValues[cell] * 3;
            if (mCellStates[cell] == GRID_CELL_STATE_FLIP) {
                entryIndex = gCellFlipEntryIndices[mCellSequenceIndex[cell] + mCellValues[cell] * 5];
            }
            DrawMatrixEntryOnLower(gCellEntries[entryIndex], horizontal, vertical, -1, isResult, NULL);
            if (mState == GRID_STATE_TOUCH_COUNTER) {
                DrawMatrixEntryOnUpperAsIs(gCellEntries[mTargetValues[cell] * 3 + mTargetImageIndex], horizontal,
                                           vertical, NULL);
            } else {
                DrawMatrixEntryOnUpperAsIs(gCellEntries[mTargetValues[cell] * 3], horizontal, vertical, NULL);
            }
        }
        cell++;
    } while (cell < mCellCount);
}

void GridScene::UndoNextTouchOrEnterTouchState() {
    s32 hasActive;
    s32 cell;
    s32 touchedCell;
    s32 gridSide;
    s32 rowCount;
    s32 columnCount;
    s32 blockColumn;
    s32 blockRow;
    s32 blockCell;
    s32 rowIndex;
    s32 columnIndex;
    if (mSequenceTimer != 0) {
        mSequenceTimer--;
        if ((s16) mSequenceTimer < 0) {
            mSequenceTimer = 0;
        }
        return;
    }
    hasActive = 0;
    for (cell = 0; cell < mCellCount; cell++) {
        if (mCellStates[cell] != GRID_CELL_STATE_NONE) {
            hasActive++;
            break;
        }
    }
    if (hasActive != 0) {
        return;
    }
    if (mTouchedCellCount == 255) {
        mTouchedCellCount = 0;
        mState = GRID_STATE_TOUCH;
        SetTouchCounterShown();
        ResetTouchesRemaining();
        return;
    }
    mTouchedCellCount--;
    if (mTouchedCellCount == 255) {
        mTouchedCellCount = 0;
        mState = GRID_STATE_TOUCH;
        mTouchesMade = 0;
        SetTouchCounterShown();
        ResetTouchesRemaining();
        return;
    }
    touchedCell = mTouchedCells[mTouchedCellCount];
    gridSide = mGridSide;
    rowCount = 3;
    columnCount = 3;
    blockColumn = touchedCell % gridSide;
    blockRow = touchedCell / gridSide;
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
    for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
        for (columnIndex = 0; columnIndex < columnCount; columnIndex++) {
            blockCell = mGridSide * (blockRow + rowIndex) + (blockColumn + columnIndex);
            mCellStates[blockCell] = GRID_CELL_STATE_FLIP;
            mCellValues[blockCell] ^= 1;
            mCellTimer[blockCell] = 8;
            mIsFastFlip[blockCell] = 1;
        }
    }
    mCellTimer[touchedCell] = 0;
    StartSound2(NCS_SE_MGS_PNLBACK);
}

void GridScene::AdvanceSolutionStep() {
    (this->*gGridSolutionStepAdvanceFuncs[mSolutionStep])();
    AdvanceMarker();
}

void GridScene::StartSolutionOnButtonTouch() {
    s32 touchIndex;
    BOOL isTouchStarted;
    s32 horizontalFromButton;
    s32 verticalFromButton;
    if (mBusyCellCount != 0) {
        return;
    }
    touchIndex = gTouchRecordIndex;
    isTouchStarted = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            isTouchStarted = TRUE;
        }
    }
    if (isTouchStarted == FALSE) {
        return;
    }
    horizontalFromButton = gTouchRecords[touchIndex].mX - 232;
    verticalFromButton = gTouchRecords[touchIndex].mY - 16;
    if (horizontalFromButton < -15) {
        return;
    }
    if (horizontalFromButton > 15) {
        return;
    }
    if (verticalFromButton < -12) {
        return;
    }
    if (verticalFromButton > 12) {
        return;
    }
    mSolutionStep = GRID_SOLUTION_STEP_TOGGLE_ALL_CELLS;
    mState = GRID_STATE_SOLUTION;
    mSequenceTimer = 32;
}

void GridScene::AdvanceToggleAllCells() {
    s32 cell;
    if (mSequenceTimer != 0) {
        mSequenceTimer--;
        if ((s16) mSequenceTimer < 0) {
            mSequenceTimer = 0;
        }
        return;
    }
    for (cell = 0; cell < mCellCount; cell++) {
        mCellStates[cell] = GRID_CELL_STATE_FLIP;
        mCellValues[cell] ^= 1;
        mIsFastFlip[cell] = 1;
    }
    mSolutionStep = GRID_SOLUTION_STEP_REBUILD_SCRAMBLED;
    mSequenceTimer = 32;
}

void GridScene::AdvanceRebuildScrambledCells() {
    s32 scrambledValues[36];
    s32 cellCount;
    s32 j;
    s32 scrambleCellCount;
    s32 activeCellCount;
    s32 blockColumn;
    s32 i;
    s32 blockRow;
    s32 valueIndex;
    s32 scrambleIndex;
    s32 scrambleCell;
    s32 columnCount;
    s32 rowCount;
    s32 rowIndex;
    s32 gridSide;
    s32 columnIndex;
    u8 *patternCells;
    if (mSequenceTimer != 0) {
        mSequenceTimer--;
        if ((s16) mSequenceTimer < 0) {
            mSequenceTimer = 0;
        }
        return;
    }
    cellCount = mCellCount;
    cellCount = (u32) cellCount;
    activeCellCount = 0;
    for (i = 0; i < cellCount; i++) {
        if (mCellStates[i] != GRID_CELL_STATE_NONE) {
            activeCellCount++;
            break;
        }
    }

    if (activeCellCount != 0) {
        return;
    }
    for (i = 0; i < 36; i++) {
        scrambledValues[i] = 0;
    }

    if (cellCount > 0) {
        patternCells = gPatternCells[mPatternIndex];
        valueIndex = 0;
        do {
            scrambledValues[valueIndex] = *(patternCells++);
            valueIndex++;
        } while (valueIndex < cellCount);
    }
    scrambleCellCount = mScrambleCellCount;
    scrambleIndex = 0;
    if (scrambleCellCount > 0) {
        do {
            gridSide = mGridSide;
            scrambleCell = mScrambleCells[scrambleIndex];
            columnCount = 3;
            rowCount = 3;
            blockColumn = scrambleCell % gridSide;
            blockRow = scrambleCell / gridSide;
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
            for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
                for (columnIndex = 0; columnIndex < columnCount; columnIndex++) {
                    scrambledValues[blockColumn + columnIndex + gridSide * (blockRow + rowIndex)] ^= 1;
                }
            }

            scrambleIndex++;
        } while (scrambleIndex < scrambleCellCount);
    }
    for (j = 0; j < mCellCount; j++) {
        if (mCellValues[j] != scrambledValues[j]) {
            mCellStates[j] = GRID_CELL_STATE_FLIP;
            mCellValues[j] ^= 1;
            mIsFastFlip[j] = 1;
        }
    }

    mSequenceTimer = 64;
    mSolutionStep = GRID_SOLUTION_STEP_NEXT_SCRAMBLE_TOUCH;
    mScrambleCellIndex = 0;
}

void GridScene::AdvanceNextScrambleTouch() {
    s32 scrambleCell;
    s32 gridSide;
    s32 rowCount;
    s32 columnCount;
    s32 blockColumn;
    s32 blockRow;
    s32 rowIndex;
    s32 columnIndex;
    s32 blockCell;
    if (mSequenceTimer != 0) {
        mSequenceTimer--;
        if ((s16) mSequenceTimer < 0) {
            mSequenceTimer = 0;
        }
        return;
    }
    if (mScrambleCellIndex >= mScrambleCellCount) {
        mStateTimer = 80;
        mState = GRID_STATE_RESULT;
        mIsSolved = 0;
        return;
    }
    scrambleCell = mScrambleCells[mScrambleCellIndex];
    gridSide = mGridSide;
    rowCount = 3;
    columnCount = 3;
    blockColumn = scrambleCell % gridSide;
    blockRow = scrambleCell / gridSide;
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
    for (rowIndex = 0; rowIndex < rowCount; rowIndex++) {
        for (columnIndex = 0; columnIndex < columnCount; columnIndex++) {
            blockCell = mGridSide * (blockRow + rowIndex) + (blockColumn + columnIndex);
            mCellStates[blockCell] = GRID_CELL_STATE_FLIP;
            mCellValues[blockCell] ^= 1;
            mCellTimer[blockCell] = 8;
        }
    }
    StartMarkerAtCell(scrambleCell);
    mCellTimer[scrambleCell] = 0;
    mSequenceTimer = 48;
    mScrambleCellIndex++;
}

void GridScene::StartMismatchWhenTouchesUsed() {
    if (mBusyCellCount != 0) {
        return;
    }
    if (mState == GRID_STATE_RESULT) {
        return;
    }
    if (mTouchesMade < mScrambleCellCount) {
        return;
    }
    StartSound(NCS_SE_SYS_BUZZER);
    StartOffsetStepIfStopped();
    if (mAttemptsRemaining > 1) {
        mState = GRID_STATE_MISMATCH_THEN_UNDO;
        StartBlinkingMismatchedCells();
    } else {
        mIsSolved = 0;
        StartBlinkingMismatchedCells();
        mState = GRID_STATE_RESULT;
        mStateTimer = 80;
    }
}

void GridScene::StartTouchCounter() {
    mIsTouchCounterActive = 1;
    mTouchCounterStep = GRID_TOUCH_COUNTER_STEP_START_SLIDE_IN;
    mTouchesRemaining = 0;
}

void GridScene::AdvanceTouchCounter() {
    if (mIsTouchCounterActive == 0) {
        return;
    }
    (this->*gGridTouchCounterStepAdvanceFuncs[mTouchCounterStep])();
}

void GridScene::StartTouchCounterSlideIn() {
    mTouchCounterPosX = 0x110000;
    mTouchCounterPosY = 0x60000;
    mTouchCounterVelocityX = -0x3000;
    mIsTouchCounterShown = 1;
    mTouchCounterStep = GRID_TOUCH_COUNTER_STEP_SLIDE_IN;
}

void GridScene::AdvanceTouchCounterSlideIn() {
    s32 stopPoint;
    s32 pixelHorizontal;
    mTouchCounterPosX += mTouchCounterVelocityX;
    mTouchCounterVelocityX -= 1024;
    stopPoint = 88;
    pixelHorizontal = mTouchCounterPosX >> 12;
    if (gRegionCode == REGION_CODE_U) {
        stopPoint = 100;
    }
    if (pixelHorizontal > stopPoint) {
        return;
    }
    mTouchCounterPosX = stopPoint << 12;
    mTouchCounterStep = GRID_TOUCH_COUNTER_STEP_HOLD;
    mTouchCounterTimer = 128;
}

void GridScene::AdvanceTouchCounterHold() {
    if (mTouchCounterTimer != 0) {
        mTouchCounterTimer--;
        if ((s16) mTouchCounterTimer < 0) {
            mTouchCounterTimer = 0;
        }
    } else {
        mTouchCounterVelocityX = -0x3000;
        mTouchCounterStep = GRID_TOUCH_COUNTER_STEP_SLIDE_OUT;
    }
}

void GridScene::AdvanceTouchCounterSlideOut() {
    mTouchCounterPosX += mTouchCounterVelocityX;
    mTouchCounterVelocityX -= 1024;
    if ((mTouchCounterPosX >> 12) > -64) {
        return;
    }
    mTouchCounterSlideOutCount++;
    mTouchCounterStep = 4;
    mTouchCounterPosX = 0x10000;
    mTouchCounterPosY = 0x24000;
    RemoveButtonsOfKind(47);
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    mIsAttemptsShown = 1;
    mTouchesRemaining = mScrambleCellCount;
    mTouchCounterTimer = 0;
    SetAllCellsVisible(0);
    StartSound2(NCS_SE_MGS_PNLBACK);
}

void GridScene::NopTouchCounterStepHandler() {}

void GridScene::SetTouchCounterShown() {
    mIsTouchCounterShown = 1;
}

void GridScene::ClearTouchCounterShown() {
    mIsTouchCounterShown = 0;
}

void GridScene::DecrementTouchesRemaining() {
    if (mTouchesRemaining != 0) {
        mTouchesRemaining--;
    }
}

void GridScene::ResetTouchesRemaining() {
    mTouchesRemaining = mScrambleCellCount;
}

void GridScene::DrawTouchCounter() {
    s32 drawHorizontal;
    s32 drawVertical;
    s32 entryIndex;
    if (mIsTouchCounterShown == 0) {
        return;
    }
    if (mTouchCounterStep != 4) {
        drawHorizontal = mTouchCounterPosX >> 12;
        drawVertical = mTouchCounterPosY >> 12;
        DrawNumberUncapped(drawHorizontal, drawVertical, mScrambleCellCount, -1, -1, 0, 0);
        entryIndex = 1;
        if (mScrambleCellCount >= 2) {
            entryIndex = 0;
        }
        DrawEntriesOnBoth(gTouchCounterBesideNumberEntries[entryIndex], drawHorizontal + 44, drawVertical, -1, -1);
    } else {
        DrawEntriesOnLower(gTouchesRemainingEntries[mTouchesRemaining], mTouchCounterPosX >> 12,
                           mTouchCounterPosY >> 12, -1, -1);
    }
}

void GridScene::DrawAttemptsRemaining() {
    if (mIsAttemptsShown == 0) {
        return;
    }
    DrawEntriesOnLower(gAttemptsRemainingEntryTable[mAttemptsRemaining], 240, 36, -1, -1);
}

void GridScene::StartMarkerAtCell(s32 cell) {
    mIsMarkerActive = 1;
    mIsMarkerShown = 1;
    mMarkerPosX = mCellPosX[cell];
    mMarkerPosY = mCellPosY[cell] + 0x8000;
    mMarkerTimer = 48;
    mMarkerFrames = 0;
    mMarkerStep = GRID_MARKER_STEP_RISE;
}

void GridScene::AdvanceMarker() {
    if (mIsMarkerActive == 0) {
        return;
    }
    mMarkerTimer--;
    if ((s16) mMarkerTimer <= 0) {
        mMarkerTimer = 0;
        mIsMarkerActive = 0;
        mIsMarkerShown = 0;
        return;
    }
    (this->*gGridMarkerStepAdvanceFuncs[mMarkerStep])();
}

void GridScene::AdvanceMarkerRise() {
    mMarkerFrames++;
    if (mMarkerFrames < 4) {
        return;
    }
    mMarkerFrames = 0;
    mMarkerPosY -= 0x4000;
    mMarkerStep = GRID_MARKER_STEP_LOWER;
}

void GridScene::AdvanceMarkerLower() {
    mMarkerFrames++;
    if (mMarkerFrames < 8) {
        return;
    }
    mMarkerFrames = 0;
    mMarkerPosY += 0x4000;
    mMarkerStep = GRID_MARKER_STEP_NOP;
}

void GridScene::NopMarkerStepHandler() {}

void GridScene::DrawMarker() {
    if (mIsMarkerShown == 0) {
        return;
    }
    DrawMatrixEntryOnLowerAsIs(gMarkerEntry, mMarkerPosX >> 12, mMarkerPosY >> 12, NULL);
}

void GridScene::DisableOffsetSteps() {
    mOffsetSteps[0].mIsActive = 0;
}

void GridScene::EnableOffsetSteps() {
    mOffsetSteps[0].mIsActive = 1;
    mUnk_2548 = 0;
    mOffsetSteps[0].mOffsetY = 0;
    mOffsetSteps[0].mStepFrames = 0;
    mOffsetSteps[0].mStep = GRID_OFFSET_STEP_NOP;
}

void GridScene::AdvanceOffsetStep() {
    if (mOffsetSteps[0].mIsActive == 0) {
        return;
    }
    (this->*gGridOffsetStepAdvanceFuncs[mOffsetSteps[0].mStep])(0);
}

void GridScene::NopOffsetStepHandler(s32 offsetIndex) {}

void GridScene::AdvanceLargeOffsetStep(s32 offsetIndex) {
    mOffsetSteps[offsetIndex].mStepFrames++;
    if (mOffsetSteps[offsetIndex].mStepFrames >= 32) {
        mOffsetSteps[offsetIndex].mStepFrames = 0;
        mOffsetSteps[offsetIndex].mStep = GRID_OFFSET_STEP_SMALL_THEN_FINISH;
        return;
    }
    mOffsetSteps[offsetIndex].mOffsetY = gLargeStepOffsets[mOffsetSteps[offsetIndex].mStepFrames >> 3];
    if (mOffsetSteps[offsetIndex].mStepFrames == 1 || mOffsetSteps[offsetIndex].mStepFrames == 17) {
        StartSound2(NCS_SE_MGS_PNLYOSI);
    }
    SetSubBg0Scroll(0, mOffsetSteps[offsetIndex].mOffsetY);
}

void GridScene::AdvanceSmallOffsetStepThenFinish(s32 offsetIndex) {
    mOffsetSteps[offsetIndex].mStepFrames++;
    if (mOffsetSteps[offsetIndex].mStepFrames >= 32) {
        mOffsetSteps[offsetIndex].mStepFrames = 0;
        mOffsetSteps[offsetIndex].mStep = GRID_OFFSET_STEP_NOP;
        SetSubBg0Scroll(0, 0);
        gSubDispcntFlags &= ~1;
        StartSound(NCS_SE_MGM_HERU_HEART);
        mAttemptsRemaining--;
        return;
    }
    mOffsetSteps[offsetIndex].mOffsetY = gSmallStepOffsets[mOffsetSteps[offsetIndex].mStepFrames >> 3];
    if (mOffsetSteps[offsetIndex].mStepFrames == 1 || mOffsetSteps[offsetIndex].mStepFrames == 17) {
        StartSound2(NCS_SE_MGS_PNLYOSI);
    }
    SetSubBg0Scroll(0, mOffsetSteps[offsetIndex].mOffsetY);
}

void GridScene::StartOffsetStepIfStopped() {
    if (mOffsetSteps[0].mStep != GRID_OFFSET_STEP_NOP) {
        return;
    }
    mOffsetSteps[0].mStep = GRID_OFFSET_STEP_LARGE;
    mOffsetSteps[0].mStepFrames = 0;
    gSubDispcntFlags |= 1;
}

void GridScene::ClearScrollState() {
    mIsScrollStarted = 0;
    SetMainBg2Scroll(0, 0);
    SetSubBg2Scroll(0, 0);
}

void GridScene::StartScroll() {
    mIsScrollStarted = 1;
    mOffsetSteps[0].mOffsetX = 0;
    mScrollY = 0;
    mUnk_255c = 0;
    mScrollVelocityY = 0;
    mScrollFrames = 0;
    mParticleTimer = 0;
    mScrollStep = 0;
    StartSound2(NCS_SE_MGS_PNLYOSI2);
}

void GridScene::AdvanceAlternatingOffsetThenScroll() {
    u32 firstRandom;
    u32 secondRandom;
    s32 spawnY;
    s32 pixelX;
    s32 scrollPixelY;
    s32 particleY;
    if (mScrollStep == 0) {
        mScrollFrames++;
        if (mScrollFrames >> 1 & 1) {
            mOffsetSteps[0].mOffsetX = 8192;
        } else {
            mOffsetSteps[0].mOffsetX = -8192;
        }
        if (mParticleTimer != 0) {
            mParticleTimer--;
        } else {
            pixelX = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 7 >> 15) * 5;
            spawnY = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) << 4 >> 15) + 176;
            AddParticle(pixelX << 12, spawnY << 12, 0);
            firstRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            secondRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            AddParticle(256 - ((firstRandom >> 16 & 0x7fff) * 7 >> 15) * 5 << 12,
                        ((secondRandom >> 16 & 0x7fff) << 4 >> 15) + 176 << 12, 0);
            mParticleTimer = 3;
        }
        if (mScrollFrames >= 60) {
            mScrollStep++;
            mScrollFrames = 0;
            mParticleTimer = 0;
            mOffsetSteps[0].mOffsetX = 0;
            mScrollVelocityY = 0x1000;
        }
    } else if (mScrollY < 0x200000) {
        mScrollY += mScrollVelocityY;
        mScrollVelocityY += 512;
        if (mScrollY >= 0x200000) {
            mScrollY = 0x200000;
        }
        if (mParticleTimer != 0) {
            mParticleTimer--;
        } else {
            scrollPixelY = mScrollY >> 12;
            particleY = scrollPixelY;
            if (scrollPixelY >= 0 && scrollPixelY <= 192) {
                particleY = 192 - scrollPixelY << 12;
            } else if (scrollPixelY >= 256) {
                particleY = -32 - (scrollPixelY - 256) << 12;
            }
            pixelX = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 7 >> 15) * 5;
            AddParticle(pixelX << 12, particleY, 1);
            pixelX = 256 - ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 7 >> 15) * 5;
            AddParticle(pixelX << 12, particleY, 1);
            mParticleTimer = 2;
        }
    }
    pixelX = mOffsetSteps[0].mOffsetX >> 12;
    pixelX = (s32) pixelX;
    scrollPixelY = mScrollY >> 12;
    SetMainBg2Scroll(pixelX, scrollPixelY);
    if (scrollPixelY >= 256) {
        scrollPixelY = 256;
    }
    SetSubBg2Scroll(pixelX, scrollPixelY);
}

void GridScene::ClearParticles() {
    s32 particleIndex;
    for (particleIndex = 0; particleIndex < 64; particleIndex++) {
        mParticles[particleIndex].mIsActive = 0;
        mParticles[particleIndex].mIsVisible = 0;
    }
}

void GridScene::AddParticle(s32 startHorizontal, s32 startVertical, s32 isFixed) {
    s32 particleIndex;
    for (particleIndex = 0; particleIndex < 64; particleIndex++) {
        if (mParticles[particleIndex].mIsActive == 0) {
            mParticles[particleIndex].mIsActive = 1;
            mParticles[particleIndex].mIsVisible = 1;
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
                mParticles[particleIndex].mRandomPick =
                    (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
            }
            if (startHorizontal >= 0x80000) {
                mParticles[particleIndex].mVelocityX = -256;
            } else {
                mParticles[particleIndex].mVelocityX = 256;
            }
            return;
        }
    }
}

void GridScene::AdvanceParticles() {
    s32 particleIndex;
    for (particleIndex = 0; particleIndex < 64; particleIndex++) {
        if (mParticles[particleIndex].mIsActive != 0) {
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
                    mParticles[particleIndex].mIsActive = 0;
                    mParticles[particleIndex].mIsVisible = 0;
                }
            }
        }
    }
}

void GridScene::DrawParticles() {
    s32 particleIndex;
    for (particleIndex = 0; particleIndex < 64; particleIndex++) {
        if (mParticles[particleIndex].mIsVisible != 0) {
            DrawEntriesOnBoth(gParticleEntries[mParticles[particleIndex].mEntryIndex],
                              mParticles[particleIndex].mPosX >> 12, mParticles[particleIndex].mPosY >> 12, -1, -1);
        }
    }
}
