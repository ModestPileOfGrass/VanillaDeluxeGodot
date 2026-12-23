#include "ov128/shot_scene_catchers.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/grid_scene.h"
#include "types.h"
#include "ov128/digit_glyph_entries.h"
#include "ov128/attempts_remaining_entries.h"
#include "ov128/common.h"
#include "ov127/upper_entry_records.h"
#include "ov127/mover_runner_images.h"
#include "ov127/catch_burst_image_entries.h"
#include "ov128/shot_scene.h"
#include "autoload_2/sine_table.h"
#include "ov128/thrown_shot_piece_frame_entries.h"
#include "ov128/shot_scene_target_oam_entries.h"
#include "ov128/shot_scene_burst_image_entries.h"
#include "ov128/shot_scene_shot_oam_entries.h"
#include "ov128/piece_scene.h"
#include "ov128/shot_scene_catcher_oam_entries.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/file_loading.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "fixed12.h"

enum {
    HANDLER_ADVANCE_RUN_RIGHT,
    HANDLER_ADVANCE_DRAG_THEN_LAUNCH_ON_RELEASE,
    HANDLER_ADVANCE_TIMER_THEN_FLY_UP_AND_OUT,
    HANDLER_ADVANCE_GROUND_MOVE_THEN_ENTER_REMOVE,
    HANDLER_ADVANCE_FLIGHT_THEN_ENTER_FALL,
    HANDLER_ADVANCE_TIMER_THEN_ENTER_FROM_SIDE,
};

static inline s32 GetTouchRecordXForThrownShot(s32 k) {
    return gTouchRecords[k].mX;
}

static inline s32 GetTouchRecordYForThrownShot(s32 k) {
    return gTouchRecords[k].mY;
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

const s32 gCatcherSpeedLimitsX1[2] = {0xc00, 0xc00};
const s32 gCatcherEndRowsY1[2] = {-0x50, -0x90};
const u8 gRunnerReverseImagesFromLeft[4] = {0x4, 0x5, 0x6, 0x0};
const u16 gRunnerStandImages1[8] = {0x10, 0x11, 0x12, 0x11, 0x12, 0x11, 0x10, 0x0};
const u16 gRunnerStandImageShownFrames[8] = {0x5, 0x5, 0x50, 0x8, 0x50, 0x5, 0x4b, 0x0};
Process *CreateCatcherScene(void) {
    return new CatcherScene();
}

s32 CatcherScene::TryInitOnCreate() {
    void *fileData;
    void *objGraphics;
    void *objPalette;
    s32 entryValue;
    s32 entryRow;
    s32 entryColumn;
    u16 *entryPtr;
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3 | 1;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = reg_G2_BG3CNT & 0x43 | 0x1210;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    const u16 *gRunnerStandImages[2] = {gRunnerStandImages0, gRunnerStandImages1};
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    objGraphics = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCG_BIN);
    objPalette = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCL_BIN);
    UncompressToHalfwords(objGraphics, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 256);
    gSubDispcntFlags |= 13;
    reg_G2S_DB_BG2CNT &= ~3;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & 0x43 | 0x418;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    entryValue = 0;
    for (entryRow = 0; entryRow < 24; entryRow++) {
        for (entryColumn = 0; entryColumn < 32; entryValue++, entryColumn++) {
            entryPtr = SUB_BG2_SCR_U16() + entryColumn;
            MIi_CpuClear16(entryValue, entryPtr + entryRow * 32, 2);
        }
    }

    ResetDrawingBg(0, 2, 0);
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~3 | 2;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & 0x43 | 0x208;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3 | 1;
    reg_G2S_DB_BG0CNT &= ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & 0x43 | 0x608;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_HEI_TOP_DOWN_NSC_BIN);
    GXS_LoadBG0Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    UncompressToHalfwords(objGraphics, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPalette, 0, 256);
    FreeBlockIfNotNull(objGraphics);
    FreeBlockIfNotNull(objPalette);
    ClearShotsBurstsAndLatestValue();
    RefreshLayoutIndex();
    ResetCatchersByLayout();
    ResetRunners();
    SetScreenGap(32);
    mIsFadeClearSkipped = 1;
    mNextShotTimer = 16;
    mStep = SHOT_STEP_PLAY;
    return 1;
}

CatcherSceneFn gThrownShotStateAdvanceFuncs[8] = {
    &CatcherScene::AdvanceUntilGrabbedThenEnterDrag,
    CatcherScene::HandlerFor(HANDLER_ADVANCE_DRAG_THEN_LAUNCH_ON_RELEASE),
    CatcherScene::HandlerFor(HANDLER_ADVANCE_FLIGHT_THEN_ENTER_FALL),
    &CatcherScene::AdvanceFallUntilGround,
    &CatcherScene::AdvanceLandedThenEnterGroundMove,
    CatcherScene::HandlerFor(HANDLER_ADVANCE_GROUND_MOVE_THEN_ENTER_REMOVE),
    &CatcherScene::RemoveShot,
    &CatcherScene::AdvanceFallAndAddValue};
s32 gCatcherSceneArchiveSlots[3] = {29, 43, 47};
const s32 gCatcherSweepRowsY[2] = {-0x68, -0x98};
const s32 gCatcherSpeedLimitsX4[2] = {0xc00, 0xc00};
CatcherSceneFn gCatcherStateAdvanceFuncs[15] = {CatcherScene::HandlerFor(HANDLER_ADVANCE_TIMER_THEN_ENTER_FROM_SIDE),
                                                &CatcherScene::AdvanceDescentThenEnterLayoutMove,
                                                &CatcherScene::AdvanceSweepBetweenLimits,
                                                &CatcherScene::AdvanceRectangleCycle,
                                                &CatcherScene::AdvanceOrbit,
                                                &CatcherScene::AdvanceZigzagSweep,
                                                &CatcherScene::AdvanceSweepAndMoveToRow,
                                                &CatcherScene::AdvanceTimerThenResumeMove,
                                                &CatcherScene::AdvanceLowerThenEnterRise,
                                                &CatcherScene::AdvanceFallThenEnterSideToSide,
                                                &CatcherScene::AdvanceSideToSideUntilAtSavedX,
                                                &CatcherScene::AdvanceTimerThenRiseToSavedY,
                                                &CatcherScene::AdvanceTimerThenFlyToCenter,
                                                &CatcherScene::AdvanceDropCaughtShots,
                                                CatcherScene::HandlerFor(HANDLER_ADVANCE_TIMER_THEN_FLY_UP_AND_OUT)};
const s32 gCatcherDescentRowsY1[2] = {-0x80, -0x80};
const u16 gRunnerStandImages0[8] = {0x10, 0x13, 0x14, 0x13, 0x14, 0x13, 0x10, 0x0};
const s32 gCatcherSpeedLimitsX3[2] = {0xc00, 0xc00};
const s32 gCatcherDescentRowsY4[2] = {-0x68, -0x98};
const s32 gCatcherDescentRowsY5[2] = {-0x68, -0x98};
const u8 gRunnerEndPoseImages[8] = {0xb, 0xc, 0xd, 0xe, 0xf, 0xe, 0xd, 0xc};
const u8 gRunnerEndPoseImageShownFrames[8] = {0x4, 0x2, 0x3, 0x2, 0x4, 0x2, 0x3, 0x2};
const s32 gCatcherSpeedLimitsX2[2] = {0x2000, 0x800};
inline CatcherSceneFn CatcherScene::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_TIMER_THEN_ENTER_FROM_SIDE      ? &CatcherScene::AdvanceTimerThenEnterFromSide
           : use == HANDLER_ADVANCE_FLIGHT_THEN_ENTER_FALL        ? &CatcherScene::AdvanceFlightThenEnterFall
           : use == HANDLER_ADVANCE_GROUND_MOVE_THEN_ENTER_REMOVE ? &CatcherScene::AdvanceGroundMoveThenEnterRemove
           : use == HANDLER_ADVANCE_TIMER_THEN_FLY_UP_AND_OUT     ? &CatcherScene::AdvanceTimerThenFlyUpAndOut
           : use == HANDLER_ADVANCE_RUN_RIGHT                     ? &CatcherScene::AdvanceRunRight
                                                                  : &CatcherScene::AdvanceDragThenLaunchOnRelease;
}
KindTableRecord gCatcherSceneRecord = {{CreateCatcherScene, 343, 343}, 1, 7, gCatcherSceneArchiveSlots};
const s32 gCatcherExitVelocityX[3] = {0x400, -0x400, 0x0};
const s32 gCatcherEndRowsY0[2] = {-0x50, -0x90};
const s32 gCatcherEndRowsY2[2] = {-0x50, -0x90};
const s32 gCatcherEndRowsY3[2] = {-0x50, -0x90};
const s32 gCatcherEndRowsY5[2] = {-0x50, -0x90};
const u8 gRunnerRunRightImages[8] = {0x7, 0x8, 0x9, 0xa, 0x9, 0x8, 0x0, 0x0};
const s32 gCatcherDescentRowsY3[2] = {-0x80, -0x80};
const s32 gCatcherDescentRowsY0[2] = {-0x48, -0xa8};
const s32 gCatcherDescentRowsY2[2] = {-0x48, -0xa8};
const s32 gRunnerLeftLimitsX[6] = {0x20, 0xa0, 0x28, 0xa8, 0x40, 0xc0};
const s32 gRunnerStartX[2] = {0x40, 0xc0};
CatcherSceneFn gRunnerStateAdvanceFuncs[5] = {
    &CatcherScene::ShowAndEnterStand, &CatcherScene::AdvanceStandOrEndPoseImages, &CatcherScene::AdvanceRunLeft,
    CatcherScene::HandlerFor(HANDLER_ADVANCE_RUN_RIGHT), &CatcherScene::EnterRandomEndMove};
const s32 gCatcherEndRowsY4[2] = {-0x50, -0x90};
const u8 gShotGroundImages[4] = {0x1, 0x2, 0x3, 0x4};
const s32 gCatcherSpeedLimitsX0[2] = {0xc00, 0xc00};
const s32 gRunnerRightLimitsX[6] = {0x60, 0xe0, 0x58, 0xd8, 0x40, 0xc0};
const u8 gRunnerRunLeftImages[8] = {0x0, 0x1, 0x2, 0x3, 0x2, 0x1, 0x0, 0x0};
const s32 gCatcherSpeedLimitsX5[2] = {0xc00, 0xc00};
const u8 gRunnerReverseImagesFromRight[4] = {0x6, 0x5, 0x4, 0x0};
const u8 gCatcherCountByLayout[8] = {0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0x0, 0x0};
const u16 *gRunnerStandImages[2] = {gRunnerStandImages0, gRunnerStandImages1};
const s32 *gCatcherDescentRowsY[6] = {gCatcherDescentRowsY0, gCatcherDescentRowsY1, gCatcherDescentRowsY2,
                                      gCatcherDescentRowsY3, gCatcherDescentRowsY4, gCatcherDescentRowsY5};
const s32 *gCatcherSpeedLimitsX[6] = {gCatcherSpeedLimitsX0, gCatcherSpeedLimitsX1, gCatcherSpeedLimitsX2,
                                      gCatcherSpeedLimitsX3, gCatcherSpeedLimitsX4, gCatcherSpeedLimitsX5};
const s32 *gCatcherEndRowsY[6] = {gCatcherEndRowsY0, gCatcherEndRowsY1, gCatcherEndRowsY2,
                                  gCatcherEndRowsY3, gCatcherEndRowsY4, gCatcherEndRowsY5};
s32 CatcherScene::AdvanceOnExecute() {
    switch (mStep) {
        case SHOT_STEP_SETUP_THEN_PLAY:
            RefreshLayoutIndex();
            ResetCatchersByLayout();
            ResetRunners();
            mNextShotTimer = 16;
            mStep = SHOT_STEP_PLAY;
            break;
        case SHOT_STEP_PLAY:
            if (mBlinkCycles == 0) {
                mIsEntryEnabled = 1;
                mBlinkCycles = 1;
                mEntryBlinkFrames = 0;
            }
            AdvanceSecondsRemaining();
            StartCountdownOnce();
            AddShotWhenTimerEnds();
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceCatchBursts();
            EnterDropStepWhenSecondsRunOut();
            break;
        case SHOT_STEP_DROP:
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceCatchBursts();
            FinishWhenAllCaughtShotsDropped();
            AdvanceValuePopups();
            break;
        case SHOT_STEP_RESULT:
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceValuePopups();
            if (mEndTimer != 0) {
                mEndTimer--;
                if ((s16) mEndTimer <= 0) {
                    StartStateAndClearRevealIfLive(16);
                    mIsEntryEnabled = 0;
                }
            }
            break;
    }
    return 1;
}

s32 CatcherScene::DrawObject() {
    DrawTopValueAtEnd();
    DrawLatestValueAtEnd();
    DrawSecondsRemaining();
    DrawCatchBursts();
    DrawValuePopups();
    DrawThrownShots();
    DrawCatchers();
    DrawRunners();
    return 1;
}

void CatcherScene::ResetForStartCode(s32 startCode) {
    mStep = SHOT_STEP_SETUP_THEN_PLAY;
    if (startCode == 16) {
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    } else {
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    }
    RemoveButtonsOfKind(47);
    ClearShotsBurstsAndLatestValue();
}

void CatcherScene::ClearShotsBurstsAndLatestValue() {
    s32 shotIndex;
    s32 burstIndex;
    mStep = SHOT_STEP_SETUP_THEN_PLAY;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        mThrownShots[shotIndex].mPosX = 0;
        mThrownShots[shotIndex].mPosY = 0;
        mThrownShots[shotIndex].mPrevPosX = 0;
        mThrownShots[shotIndex].mPrevPosY = 0;
        mThrownShots[shotIndex].mSpeed = 0;
        mThrownShots[shotIndex].mAcceleration = 0;
        mThrownShots[shotIndex].mAimAngle = 0;
        mThrownShots[shotIndex].mCounter = 0;
        mThrownShots[shotIndex].mIsActive = 0;
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_UNTIL_GRABBED;
        mThrownShots[shotIndex].mIsShown = 0;
    }
    for (burstIndex = 0; burstIndex < 16; burstIndex++) {
        mCatchBursts[burstIndex].mIsActive = 0;
        mCatchBursts[burstIndex].mIsShown = 0;
    }
    mEndTimer = 0;
    mUnk_3532 = 0;
    mIsTopValueBeaten = 0;
    mIsCountdownStarted = 0;
    mSecondFrames = 0;
    mIsCountdownShown = 0;
    mHasAddedShot = 0;
    SetLatestValueAndBeatBestIfLive(0);
    ClearCatchers();
    ClearRunners();
}

void CatcherScene::AddShotWhenTimerEnds() {
    s32 shotIndex;
    if (mNextShotTimer == 0) {
        return;
    }
    mNextShotTimer--;
    if ((s16) mNextShotTimer > 0) {
        return;
    }
    mNextShotTimer = 0;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive == 0) {
            mThrownShots[shotIndex].mIsActive = 1;
            mThrownShots[shotIndex].mIsShown = 1;
            mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_UNTIL_GRABBED;
            mThrownShots[shotIndex].mAcceleration = 0;
            mThrownShots[shotIndex].mPosX = 0x80000;
            mThrownShots[shotIndex].mPosY = 0x28000;
            mThrownShots[shotIndex].mGrabOffsetX = 0;
            mThrownShots[shotIndex].mGrabOffsetY = 0;
            mThrownShots[shotIndex].mUnk_3b = 0;
            mThrownShots[shotIndex].mVelocityX = 0;
            mThrownShots[shotIndex].mVelocityY = 0;
            mThrownShots[shotIndex].mCounter = 0;
            mThrownShots[shotIndex].mAngle = 0;
            mThrownShots[shotIndex].mAngleStep = 0;
            mThrownShots[shotIndex].mImageIndex = 0;
            mThrownShots[shotIndex].mSequenceIndex = 0;
            mThrownShots[shotIndex].mIsMovingRight = 0;
            mThrownShots[shotIndex].mPlayingSoundId = 0;
            mThrownShots[shotIndex].mDragDistance = 4;
            mBandShotNumber = shotIndex + 1;
            if (mHasAddedShot == 0) {
                mHasAddedShot++;
                return;
            }
            StartSound2(NCS_SE_MGM_TAMAIRE_LOAD_BALL);
            return;
        }
    }
}

void CatcherScene::AdvanceFallAndAddValue(s32 shotIndex) {
    mThrownShots[shotIndex].mPosX += mThrownShots[shotIndex].mVelocityX;
    mThrownShots[shotIndex].mPosY += mThrownShots[shotIndex].mVelocityY;
    mThrownShots[shotIndex].mAcceleration += 16;
    mThrownShots[shotIndex].mVelocityY += mThrownShots[shotIndex].mAcceleration;
    if (mThrownShots[shotIndex].mVelocityY >= 32768) {
        mThrownShots[shotIndex].mVelocityY = 32768;
    }
    if (mThrownShots[shotIndex].mCounter != 0) {
        mThrownShots[shotIndex].mCounter--;
        if (mThrownShots[shotIndex].mCounter == 32) {
            AddValuePopup(mThrownShots[shotIndex].mPosX, mThrownShots[shotIndex].mPosY, GetLatestValueIfLive() + 1);
            SetLatestValueAndBeatBestIfLive(GetLatestValueIfLive() + 1);
        }
    }
    if ((mThrownShots[shotIndex].mPosY >> 12) < 168) {
        return;
    }
    StartLanding(shotIndex);
}

void CatcherScene::RemoveShot(s32 shotIndex) {
    mThrownShots[shotIndex].mIsActive = 0;
    mThrownShots[shotIndex].mIsShown = 0;
}

void CatcherScene::AdvanceGroundMoveThenEnterRemove(s32 shotIndex) {
    s32 column;
    mThrownShots[shotIndex].mCounter++;
    if (mThrownShots[shotIndex].mCounter >= 4) {
        mThrownShots[shotIndex].mCounter = 0;
        mThrownShots[shotIndex].mSequenceIndex++;
        if (mThrownShots[shotIndex].mSequenceIndex >= 4) {
            mThrownShots[shotIndex].mSequenceIndex = 0;
        }
    }
    mThrownShots[shotIndex].mImageIndex = gShotGroundImages[mThrownShots[shotIndex].mSequenceIndex];
    if (mThrownShots[shotIndex].mIsMovingRight != 0) {
        mThrownShots[shotIndex].mImageIndex += 4;
    }
    mThrownShots[shotIndex].mPosX += mThrownShots[shotIndex].mVelocityX;
    column = mThrownShots[shotIndex].mPosX >> 12;
    if (column < 272 && column > -16) {
        return;
    }
    mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_REMOVE_SHOT;
}

void CatcherScene::AdvanceLandedThenEnterGroundMove(s32 shotIndex) {
    s32 velocityBefore;
    mThrownShots[shotIndex].mPosY += mThrownShots[shotIndex].mVelocityY;
    velocityBefore = mThrownShots[shotIndex].mVelocityY;
    mThrownShots[shotIndex].mVelocityY += 512;
    if (velocityBefore < 0 && mThrownShots[shotIndex].mVelocityY >= 0) {
        mThrownShots[shotIndex].mAngle = 0;
        if ((mThrownShots[shotIndex].mPosX >> 12) > 128) {
            mThrownShots[shotIndex].mIsMovingRight = 1;
            mThrownShots[shotIndex].mImageIndex = 5;
            mThrownShots[shotIndex].mVelocityX = 4096;
        } else if ((mThrownShots[shotIndex].mPosX >> 12) < 128) {
            mThrownShots[shotIndex].mIsMovingRight = 0;
            mThrownShots[shotIndex].mImageIndex = 1;
            mThrownShots[shotIndex].mVelocityX = -4096;
        } else if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) != 0) {
            mThrownShots[shotIndex].mIsMovingRight = 1;
            mThrownShots[shotIndex].mImageIndex = 5;
            mThrownShots[shotIndex].mVelocityX = 4096;
        } else {
            mThrownShots[shotIndex].mIsMovingRight = 0;
            mThrownShots[shotIndex].mImageIndex = 1;
            mThrownShots[shotIndex].mVelocityX = -4096;
        }
    }
    if ((mThrownShots[shotIndex].mPosY >> 12) >= 168) {
        mThrownShots[shotIndex].mPosY = 0xA8000;
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_GROUND_MOVE;
    }
}

void CatcherScene::AdvanceFallUntilGround(s32 shotIndex) {
    s32 column;
    s32 row;
    mThrownShots[shotIndex].mPosX += mThrownShots[shotIndex].mVelocityX;
    mThrownShots[shotIndex].mPosY += mThrownShots[shotIndex].mVelocityY;
    mThrownShots[shotIndex].mAcceleration += 32;
    mThrownShots[shotIndex].mVelocityY += mThrownShots[shotIndex].mAcceleration;
    mThrownShots[shotIndex].mAngle += mThrownShots[shotIndex].mAngleStep;
    if (mThrownShots[shotIndex].mVelocityY >= 32768) {
        mThrownShots[shotIndex].mVelocityY = 32768;
    }
    column = mThrownShots[shotIndex].mPosX >> 12;
    row = mThrownShots[shotIndex].mPosY >> 12;
    if (row <= -320) {
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (column >= 320 || column <= -64) {
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (row < 168) {
        return;
    }
    StartLanding(shotIndex);
}

void CatcherScene::AdvanceFlightThenEnterFall(s32 shotIndex) {
    s32 column;
    s32 row;
    s32 nextVelocityX;
    s16 sineValue;
    s32 tableIndex;
    if (FX_SinCosTable_[(mThrownShots[shotIndex].mAimAngle >> 4) * 2] <= 0) {
        tableIndex = (mThrownShots[shotIndex].mAimAngle >> 4) * 2 + 1;
        mThrownShots[shotIndex].mPosX +=
            MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], mThrownShots[shotIndex].mSpeed);
        sineValue = FX_SinIdx(mThrownShots[shotIndex].mAimAngle);
        mThrownShots[shotIndex].mPosY += MUL_FIXED12_ROUNDED(sineValue, mThrownShots[shotIndex].mSpeed);
        mThrownShots[shotIndex].mAcceleration += 16;
        mThrownShots[shotIndex].mSpeed -= mThrownShots[shotIndex].mAcceleration;
        if (mThrownShots[shotIndex].mAcceleration >= 1536) {
            mThrownShots[shotIndex].mAcceleration = 1536;
        }
        if (mThrownShots[shotIndex].mSpeed < 0) {
            mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_FALL_TO_GROUND;
            mThrownShots[shotIndex].mSpeed = 0;
            mThrownShots[shotIndex].mAcceleration = 0;
            mThrownShots[shotIndex].mVelocityY = 0;
            mThrownShots[shotIndex].mVelocityX = 0;
        }
    } else {
        mThrownShots[shotIndex].mPosX += mThrownShots[shotIndex].mVelocityX;
        mThrownShots[shotIndex].mPosY += mThrownShots[shotIndex].mVelocityY;
        mThrownShots[shotIndex].mAcceleration += 16;
        mThrownShots[shotIndex].mVelocityY += mThrownShots[shotIndex].mAcceleration;
        if (mThrownShots[shotIndex].mVelocityX > 0) {
            nextVelocityX = mThrownShots[shotIndex].mVelocityX - 512;
            if (nextVelocityX <= 0) {
                nextVelocityX = 0;
            }
        } else if (mThrownShots[shotIndex].mVelocityX < 0) {
            nextVelocityX = mThrownShots[shotIndex].mVelocityX + 512;
            if (nextVelocityX >= 0) {
                nextVelocityX = 0;
            }
        } else {
            mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_FALL_TO_GROUND;
            mThrownShots[shotIndex].mSpeed = 0;
            mThrownShots[shotIndex].mAcceleration = 0;
            mThrownShots[shotIndex].mVelocityX = 0;
            return;
        }
        mThrownShots[shotIndex].mVelocityX = nextVelocityX;
    }
    column = mThrownShots[shotIndex].mPosX >> 12;
    row = mThrownShots[shotIndex].mPosY >> 12;
    mThrownShots[shotIndex].mAngle += mThrownShots[shotIndex].mAngleStep;
    if (row <= -320 || row >= 208) {
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (column >= 320 || column <= -64) {
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    ClearBandWhenShotNearFixedPoint();
    if (mBandShotNumber == 0) {
        return;
    }
    RefreshBandLines();
}

void CatcherScene::AdvanceDragThenLaunchOnRelease(s32 shotIndex) {
    s32 pixelX;
    s32 pixelY;
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        s32 x = gTouchRecords[gTouchRecordIndex].mX;
        s32 y = gTouchRecords[gTouchRecordIndex].mY;
        x = mThrownShots[shotIndex].mGrabOffsetX + (x << 12);
        mThrownShots[shotIndex].mPosX = x;
        y = mThrownShots[shotIndex].mGrabOffsetY + (y << 12);
        mThrownShots[shotIndex].mPosY = y;
        pixelX = mThrownShots[shotIndex].mPosX >> 12;
        pixelY = mThrownShots[shotIndex].mPosY >> 12;
        if (pixelX >= 248) {
            mThrownShots[shotIndex].mPosX = 0xF8000;
        }
        if (pixelX <= 8) {
            mThrownShots[shotIndex].mPosX = 0x8000;
        }
        if (pixelY >= 184) {
            mThrownShots[shotIndex].mPosY = 0xB8000;
        }
        if (pixelY <= 8) {
            mThrownShots[shotIndex].mPosY = 0x8000;
        }
        pixelX = (mThrownShots[shotIndex].mPosX >> 12) - GetTouchRecordXForThrownShot(gTouchRecordIndex);
        pixelY = (mThrownShots[shotIndex].mPosY >> 12) - GetTouchRecordYForThrownShot(gTouchRecordIndex);
        mThrownShots[shotIndex].mGrabOffsetX = pixelX << 12;
        mThrownShots[shotIndex].mGrabOffsetY = pixelY << 12;
        pixelY = 128 - (mThrownShots[shotIndex].mPosX >> 12);
        pixelX = 32 - (mThrownShots[shotIndex].mPosY >> 12);
        pixelX = ComputeSquareRoot(pixelY * pixelY + pixelX * pixelX);
        pixelY = mThrownShots[shotIndex].mDragDistance;
        mThrownShots[shotIndex].mDragDistance = pixelX;
        if (pixelX > pixelY) {
            if (pixelX > pixelY + 10) {
                mThrownShots[shotIndex].mPlayingSoundId =
                    StartOrRenewEntryId(mThrownShots[shotIndex].mPlayingSoundId, 1, 0x122, 0);
            } else {
                mThrownShots[shotIndex].mPlayingSoundId =
                    StartOrRenewEntryId(mThrownShots[shotIndex].mPlayingSoundId, 1, 0x123, 0);
            }
        }
    } else {
        s32 dx;
        s32 dy;
        s32 rootZ;
        s32 z;
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_FLIGHT;
        dx = 128 - (mThrownShots[shotIndex].mPosX >> 12);
        dy = 32 - (mThrownShots[shotIndex].mPosY >> 12);
        z = dx * dx + dy * dy;
        rootZ = ComputeSquareRoot(z);
        if (rootZ >= 16) {
            mThrownShots[shotIndex].mAimAngle = ComputeAngleFromComponents(dy, dx);
            mThrownShots[shotIndex].mSpeed = ComputeSquareRoot(z) << 8;
            mThrownShots[shotIndex].mSpeed += mThrownShots[shotIndex].mSpeed >> 3;
            mThrownShots[shotIndex].mSpeed += 6144;
            if (mThrownShots[shotIndex].mSpeed >= 37888) {
                mThrownShots[shotIndex].mSpeed = 37888;
            }
            mNextShotTimer = mThrownShots[shotIndex].mSpeed >> 11;
            mNextShotTimer += mNextShotTimer >> 1;
            if (mNextShotTimer == 0) {
                mNextShotTimer = 1;
            }
            mThrownShots[shotIndex].mVelocityX = ComputeFixed12ProductForSineTable(
                LookupCosine(mThrownShots[shotIndex].mAimAngle), mThrownShots[shotIndex].mSpeed);
            mThrownShots[shotIndex].mVelocityY = ComputeFixed12ProductForSineTable(
                LookupSine(mThrownShots[shotIndex].mAimAngle), mThrownShots[shotIndex].mSpeed);
            mThrownShots[shotIndex].mCounter = 0;
            mThrownShots[shotIndex].mAngleStep = mThrownShots[shotIndex].mVelocityX >> 2;
            if (rootZ >= 64) {
                StartSound2(NCS_SE_MGM_PCH_BALL2);
            } else {
                StartSound2(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            mThrownShots[shotIndex].mPosX = 0x80000;
            mThrownShots[shotIndex].mPosY = 0x28000;
            mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_UNTIL_GRABBED;
        }
    }
    RefreshBandLines();
}

void CatcherScene::AdvanceUntilGrabbedThenEnterDrag(s32 shotIndex) {
    BOOL isPointerDown = FALSE;
    u8 pointerIndex = gTouchRecordIndex;
    s32 grabColumnOffset;
    u32 grabRowOffset;
    if (gTouchRecords[pointerIndex].mDown != 0 && gTouchRecords[pointerIndex].mDownChanged != 0) {
        isPointerDown = TRUE;
    }
    if (isPointerDown != 0) {
        grabColumnOffset = ((mThrownShots[shotIndex].mPosX >> 12) - gTouchRecords[pointerIndex].mX) * 0x1000;
        grabRowOffset = (mThrownShots[shotIndex].mPosY >> 12) - gTouchRecords[pointerIndex].mY << 12;
        mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_DRAG_TO_LAUNCH;
        mThrownShots[shotIndex].mGrabOffsetX = grabColumnOffset;
        mThrownShots[shotIndex].mGrabOffsetY = grabRowOffset;
        mThrownShots[shotIndex].mUnk_3b = 0;
    }
    RefreshBandLines();
}

void CatcherScene::StartCountdownOnce() {
    if (mIsCountdownStarted != 0) {
        return;
    }
    mSecondsRemaining = 30;
    mSecondFrames = 0;
    mIsCountdownShown = 1;
    mIsCountdownStarted++;
}

void CatcherScene::AdvanceThrownShots() {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive != 0) {
            (this->*gThrownShotStateAdvanceFuncs[mThrownShots[shotIndex].mState])(shotIndex);
        }
    }
}

void CatcherScene::DrawThrownShots() {
    s32 shotIndex;
    s32 column;
    s32 row;
    s32 imageIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsShown != 0) {
            column = mThrownShots[shotIndex].mPosX >> 12;
            row = mThrownShots[shotIndex].mPosY >> 12;
            imageIndex = mThrownShots[shotIndex].mImageIndex;
            if (imageIndex != 0) {
                DrawEntriesOnBoth(gThrownShotOamEntriesByImage[imageIndex - 1], column, row, -1, -1);
            } else {
                DrawScaledEntryByRow(gThrownShotOamEntry, column, row, -1, -1, 0x1000, mThrownShots[shotIndex].mAngle);
            }
        }
    }
}

void CatcherScene::ClearShotFlags() {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        mThrownShots[shotIndex].mIsShown = 0;
        mThrownShots[shotIndex].mIsActive = 0;
    }
}

void CatcherScene::StartLanding(s32 shotIndex) {
    mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_LANDED;
    mThrownShots[shotIndex].mVelocityY = -mThrownShots[shotIndex].mVelocityY >> 2;
    mThrownShots[shotIndex].mVelocityX = 0;
    mThrownShots[shotIndex].mCounter = 0;
    mThrownShots[shotIndex].mSequenceIndex = 0;
    mThrownShots[shotIndex].mPosY = 0xa8000;
    StartSoundWithPanFromFixedX(NCS_SE_MGM_BALL_GRND, mThrownShots[shotIndex].mPosX);
}

void CatcherScene::AddDroppedShot(s32 startColumn, s32 startRow, s32 isOddCount) {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive == 0) {
            mThrownShots[shotIndex].mIsActive = 1;
            mThrownShots[shotIndex].mState = THROWN_SHOT_STATE_FALL_ADD_VALUE;
            mThrownShots[shotIndex].mCounter = 64;
            mThrownShots[shotIndex].mIsShown = 1;
            mThrownShots[shotIndex].mImageIndex = 0;
            if (isOddCount != 0) {
                mThrownShots[shotIndex].mAimAngle = 0xd000;
            } else {
                mThrownShots[shotIndex].mAimAngle = 0xb000;
            }
            mThrownShots[shotIndex].mPosX = startColumn << 12;
            mThrownShots[shotIndex].mPosY = (startRow - 18) << 12;
            mThrownShots[shotIndex].mVelocityX =
                (((s64) FX_CosIdx(mThrownShots[shotIndex].mAimAngle) * 0x2000 + 0x800) >> 12);
            mThrownShots[shotIndex].mVelocityY =
                (((s64) FX_SinIdx(mThrownShots[shotIndex].mAimAngle) * 0x2000 + 0x800) >> 12);
            mThrownShots[shotIndex].mAcceleration = 0;
            StartSound2(NCS_SE_MGM_BALL_COUNT);
            return;
        }
    }
}

void CatcherScene::RefreshBandLines() {
    s32 bandIndex;
    s32 cursorColumn;
    s32 endColumn;
    s32 pixelY;
    s32 endRow;
    s32 cursorRow;
    s32 deltaColumn;
    s32 absDeltaColumn;
    s32 deltaRow;
    s32 shotIndex;
    if (mBandShotNumber == 0) {
        return;
    }
    shotIndex = mBandShotNumber - 1;
    if (mThrownShots[shotIndex].mPosX != mThrownShots[shotIndex].mPrevPosX ||
        mThrownShots[shotIndex].mPosY != mThrownShots[shotIndex].mPrevPosY) {
        MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
        bandIndex = 0;
        do {
            if (bandIndex == 0) {
                cursorColumn = 108;
                cursorRow = 34;
                endColumn = mThrownShots[shotIndex].mPosX >> 12;
                pixelY = mThrownShots[shotIndex].mPosY >> 12;
                if (pixelY >= 34) {
                    endRow = pixelY + 4;
                } else {
                    endRow = pixelY - 4;
                }
                endColumn = endColumn - 4;
            } else {
                cursorColumn = 148;
                cursorRow = 34;
                endColumn = mThrownShots[shotIndex].mPosX >> 12;
                pixelY = mThrownShots[shotIndex].mPosY >> 12;
                if (pixelY >= 34) {
                    endRow = pixelY + 4;
                } else {
                    endRow = pixelY - 4;
                }
                endColumn = endColumn + 4;
            }
            deltaColumn = endColumn - cursorColumn;
            absDeltaColumn = deltaColumn;
            if (deltaColumn < 0) {
                absDeltaColumn = -deltaColumn;
            }
            deltaRow = endRow - cursorRow;
            pixelY = deltaRow;
            if (deltaRow < 0) {
                pixelY = -deltaRow;
            }
            if (absDeltaColumn >= pixelY) {
                mBandLineError = absDeltaColumn / 2;
                while (1) {
                    if (deltaColumn == 0) {
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        break;
                    }
                    if (deltaColumn > 0) {
                        cursorColumn++;
                        mBandLineError += pixelY;
                        if (mBandLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mBandLineError -= absDeltaColumn;
                        }
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    } else {
                        cursorColumn--;
                        mBandLineError += pixelY;
                        if (mBandLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mBandLineError -= absDeltaColumn;
                        }
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    }
                }

            } else {
                mBandLineError = pixelY / 2;
                while (1) {
                    if (deltaRow == 0) {
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        break;
                    }
                    if (deltaRow > 0) {
                        cursorRow++;
                        mBandLineError += absDeltaColumn;
                        if (mBandLineError > pixelY) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mBandLineError -= pixelY;
                        }
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        if (cursorRow == endRow) {
                            break;
                        }
                    } else {
                        cursorRow--;
                        mBandLineError += absDeltaColumn;
                        if (mBandLineError > pixelY) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mBandLineError -= pixelY;
                        }
                        PlotBg2Block2(cursorColumn, cursorRow, 2);
                        if (cursorRow == endRow) {
                            break;
                        }
                    }
                }
            }
            bandIndex++;
        } while (bandIndex < 2);
    }
    mThrownShots[shotIndex].mPrevPosX = mThrownShots[shotIndex].mPosX;
    mThrownShots[shotIndex].mPrevPosY = mThrownShots[shotIndex].mPosY;
}

void CatcherScene::PlotBg2Block2(s32 column, s32 centerRow, s32 color) {
    s32 i;
    s32 j;
    s32 rowByteOffset;
    s32 tileRowOffset;
    s32 centerColumn = column;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            s32 pixelRow = centerRow - 1 + i;
            column = centerColumn - 1 + j;
            rowByteOffset = (pixelRow & 7) << 2;
            tileRowOffset = pixelRow >> 3;
            tileRowOffset <<= 5;
            u8 *tilePtr = SUB_BG2_CHAR_U8() + ((tileRowOffset + (column >> 3)) << 5);
            *(u32 *) (tilePtr + rowByteOffset) |= color << ((column & 7) << 2);
        }
    }
}

void CatcherScene::ClearBandWhenShotNearFixedPoint() {
    s32 shotIndex;
    s32 deltaColumn;
    s32 deltaRow;
    s32 unusedWord;
    if (mBandShotNumber == 0) {
        return;
    }
    shotIndex = mBandShotNumber - 1;
    deltaColumn = 128 - (mThrownShots[shotIndex].mPosX >> 12);
    deltaRow = 32 - (mThrownShots[shotIndex].mPosY >> 12);
    if (deltaColumn < -6) {
        return;
    }
    if (deltaColumn > 6) {
        return;
    }
    if (deltaRow < -6) {
        return;
    }
    if (deltaRow > 6) {
        return;
    }
    if (mThrownShots[shotIndex].mState != THROWN_SHOT_STATE_FLIGHT) {
        return;
    }
    mBandShotNumber = 0;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
}

void CatcherScene::AdvanceSecondsRemaining() {
    if (mSecondsRemaining == 0) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames < 60) {
        return;
    }
    mSecondFrames = 0;
    mSecondsRemaining--;
    if (mSecondsRemaining > 10) {
        StartSound2(NCS_SE_MGT_COUNT_TIMER_2);
    } else if (mSecondsRemaining > 3) {
        StartSound2(NCS_SE_MGT_COUNT_TIMER_1);
    } else {
        StartSound2(NCS_SE_MGT_COUNT_TIMER_0);
    }
    if (mSecondsRemaining == 0) {
        mIsCountdownShown = 0;
    }
}

void CatcherScene::DrawSecondsRemaining() {
    if (mIsCountdownShown == 0) {
        return;
    }
    DrawCenteredNumberAndEntry(mSecondsRemaining);
}

void CatcherScene::EnterDropStepWhenSecondsRunOut() {
    if (mSecondsRemaining != 0) {
        return;
    }
    EnterFlyToCenter(0);
    EnterFlyToCenter(1);
    EnterFlyToCenter(2);
    mStep = SHOT_STEP_DROP;
    mEndTimer = 64;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    mIsTopValueBeaten = 0;
    ClearShotFlags();
}

void CatcherScene::ClearCatchers() {
    s32 catcherIndex;
    for (catcherIndex = 0; catcherIndex < 3; catcherIndex++) {
        mCatchers[catcherIndex].mIsActive = 0;
        mCatchers[catcherIndex].mIsShown = 0;
    }
}

void CatcherScene::ResetCatchersByLayout() {
    s32 catcherCount = gCatcherCountByLayout[mLayoutIndex];
    s32 catcherIndex;
    for (catcherIndex = 0; catcherIndex < catcherCount; catcherIndex++) {
        mCatchers[catcherIndex].mIsActive = 1;
        mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_ENTER_FROM_SIDE;
        mCatchers[catcherIndex].mStepOrDirection = 0;
        mCatchers[catcherIndex].mTimer = 32;
        mCatchers[catcherIndex].mPlayingSoundId = 0;
        mCatchers[catcherIndex].mUnk_14 = 0;
        mCatchers[catcherIndex].mUnk_18 = 0;
        mCatchers[catcherIndex].mCatchesSinceReaction = 0;
        mCatchers[catcherIndex].mIsFallNext = 0;
    }
}

void CatcherScene::AdvanceCatchers() {
    s32 catcherIndex;
    for (catcherIndex = 0; catcherIndex < 3; catcherIndex++) {
        if (mCatchers[catcherIndex].mIsActive != 0) {
            (this->*gCatcherStateAdvanceFuncs[mCatchers[catcherIndex].mState])(catcherIndex);
            CatchOrDeflectShots(catcherIndex);
        }
    }
}

void CatcherScene::AdvanceTimerThenEnterFromSide(s32 catcherIndex) {
    s32 startsMovingRight;
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    mCatchers[catcherIndex].mState = CATCHER_STATE_DESCENT_THEN_LAYOUT_MOVE;
    startsMovingRight = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
    if ((catcherIndex & 1) != 0) {
        startsMovingRight = mCatchers[0].mIsMovingRightOrExitSlot ^ 1;
    }
    mCatchers[catcherIndex].mIsMovingRightOrExitSlot = startsMovingRight;
    if (startsMovingRight != 0) {
        mCatchers[catcherIndex].mIsShown = 1;
        mCatchers[catcherIndex].mPosX = -0x10000;
        mCatchers[catcherIndex].mVelocityX = 512;
        if (mLayoutIndex == 1) {
            mCatchers[catcherIndex].mVelocityX = 3840;
            if (catcherIndex != 0) {
                mCatchers[catcherIndex].mStepOrDirection = mCatchers[0].mStepOrDirection;
            } else {
                mCatchers[catcherIndex].mStepOrDirection =
                    (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
            }
        }
    } else {
        mCatchers[catcherIndex].mIsShown = 1;
        mCatchers[catcherIndex].mPosX = 0x110000;
        mCatchers[catcherIndex].mVelocityX = -512;
        if (mLayoutIndex == 1) {
            mCatchers[catcherIndex].mVelocityX = -3840;
            if (catcherIndex != 0) {
                mCatchers[catcherIndex].mStepOrDirection = mCatchers[0].mStepOrDirection;
            } else {
                mCatchers[catcherIndex].mStepOrDirection =
                    (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
            }
        }
    }
    mCatchers[catcherIndex].mPosY = -0xf8000;
    mCatchers[catcherIndex].mCaughtCount = 0;
    mCatchers[catcherIndex].mVelocityY = 8192;
    mCatchers[catcherIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 4, 0, 0,
                                          ComputeSoundPanFromFixedX(mCatchers[catcherIndex].mPosX), 0);
}

void CatcherScene::AdvanceDescentThenEnterLayoutMove(s32 catcherIndex) {
    s32 descentRow;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    descentRow = gCatcherDescentRowsY[mLayoutIndex][catcherIndex];
    if ((mCatchers[catcherIndex].mPosY >> 12) >= descentRow) {
        mCatchers[catcherIndex].mPosY = descentRow << 12;
        mCatchers[catcherIndex].mVelocityY = 0;
        if ((catcherIndex & 2) != 0) {
            if (mCatchers[catcherIndex].mVelocityX > 0) {
                mCatchers[catcherIndex].mVelocityX = 3200;
            } else {
                mCatchers[catcherIndex].mVelocityX = -3200;
            }
        }
        if (mLayoutIndex == 1) {
            mCatchers[catcherIndex].mState = CATCHER_STATE_ORBIT;
            if (mCatchers[catcherIndex].mVelocityX > 0) {
                mCatchers[catcherIndex].mAngle = 0x8000;
            } else {
                mCatchers[catcherIndex].mAngle = 0;
            }
        }
        if (mLayoutIndex == 3) {
            mCatchers[catcherIndex].mState = CATCHER_STATE_RECTANGLE_CYCLE;
            mCatchers[catcherIndex].mVelocityX = 0;
            if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot != 0) {
                mCatchers[catcherIndex].mVelocityY = 3072;
                mCatchers[catcherIndex].mStepOrDirection = 0;
            } else {
                mCatchers[catcherIndex].mVelocityY = -3072;
                mCatchers[catcherIndex].mStepOrDirection = 2;
            }
            return;
        }
        if (mLayoutIndex == 4) {
            mCatchers[catcherIndex].mState = CATCHER_STATE_ZIGZAG_SWEEP;
            if (catcherIndex == 0) {
                mCatchers[catcherIndex].mStepOrDirection = 0;
            } else {
                mCatchers[catcherIndex].mStepOrDirection = 1;
            }
        }
        if (mLayoutIndex == 5) {
            mCatchers[catcherIndex].mState = CATCHER_STATE_SWEEP_AND_MOVE_TO_ROW;
            if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot != 0) {
                mCatchers[catcherIndex].mStepOrDirection = 0;
            } else {
                mCatchers[catcherIndex].mStepOrDirection = 1;
            }
            return;
        }
    } else {
        mCatchers[catcherIndex].mVelocityY -= 32;
    }
    AdvanceSweepBetweenLimits(catcherIndex);
}

void CatcherScene::AdvanceSweepBetweenLimits(s32 catcherIndex) {
    s32 column;
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    column = mCatchers[catcherIndex].mPosX >> 12;
    if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot != 0) {
        if (column >= 128) {
            if (mCatchers[catcherIndex].mVelocityX >= 1024) {
                mCatchers[catcherIndex].mVelocityX -= 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX <= gCatcherSpeedLimitsX[mLayoutIndex][catcherIndex]) {
                mCatchers[catcherIndex].mVelocityX += 128;
            }
        }
        if (column >= 224) {
            mCatchers[catcherIndex].mPosX = 0xe0000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mIsMovingRightOrExitSlot ^= 1;
            mCatchers[catcherIndex].mTimer =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 3 + 64;
            mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_RESUME_MOVE;
        }
    } else {
        if (column <= 128) {
            if (mCatchers[catcherIndex].mVelocityX <= -1024) {
                mCatchers[catcherIndex].mVelocityX += 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX >= -gCatcherSpeedLimitsX[mLayoutIndex][catcherIndex]) {
                mCatchers[catcherIndex].mVelocityX -= 128;
            }
        }
        if (column <= 32) {
            mCatchers[catcherIndex].mPosX = 0x20000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mIsMovingRightOrExitSlot ^= 1;
            mCatchers[catcherIndex].mTimer =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 3 + 64;
            mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_RESUME_MOVE;
        }
    }
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
}

void CatcherScene::AdvanceRectangleCycle(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        return;
    }
    if (mCatchers[catcherIndex].mStepOrDirection == 0) {
        s32 row;
        mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
        row = mCatchers[catcherIndex].mPosY >> 12;
        if (row >= -96) {
            if (mCatchers[catcherIndex].mVelocityY >= 1024) {
                mCatchers[catcherIndex].mVelocityY -= 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityY <= 4096) {
                mCatchers[catcherIndex].mVelocityY += 128;
            }
        }
        if (row >= -64) {
            mCatchers[catcherIndex].mPosY = -0x40000;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mTimer = 0;
            mCatchers[catcherIndex].mStepOrDirection++;
            return;
        }
    } else if (mCatchers[catcherIndex].mStepOrDirection == 1) {
        s32 column;
        mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
        column = mCatchers[catcherIndex].mPosX >> 12;
        if (column >= 128) {
            if (mCatchers[catcherIndex].mVelocityX >= 1024) {
                mCatchers[catcherIndex].mVelocityX -= 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX <= 4096) {
                mCatchers[catcherIndex].mVelocityX += 128;
            }
        }
        if (column >= 224) {
            mCatchers[catcherIndex].mPosX = 0xe0000;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mTimer = 0;
            mCatchers[catcherIndex].mStepOrDirection++;
            return;
        }
    } else if (mCatchers[catcherIndex].mStepOrDirection == 2) {
        s32 row;
        mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
        row = mCatchers[catcherIndex].mPosY >> 12;
        if (row <= -160) {
            if (mCatchers[catcherIndex].mVelocityY <= -1024) {
                mCatchers[catcherIndex].mVelocityY += 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityY >= -4096) {
                mCatchers[catcherIndex].mVelocityY -= 128;
            }
        }
        if (row <= -192) {
            mCatchers[catcherIndex].mPosY = -0xc0000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mTimer = 0;
            mCatchers[catcherIndex].mStepOrDirection++;
        }
    } else {
        s32 column;
        mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
        column = mCatchers[catcherIndex].mPosX >> 12;
        if (column <= 128) {
            if (mCatchers[catcherIndex].mVelocityX <= -1024) {
                mCatchers[catcherIndex].mVelocityX += 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX >= -4096) {
                mCatchers[catcherIndex].mVelocityX -= 128;
            }
        }
        if (column <= 32) {
            mCatchers[catcherIndex].mPosX = 0x20000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mTimer = 0;
            mCatchers[catcherIndex].mStepOrDirection = 0;
        }
    }
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
}

void CatcherScene::AdvanceOrbit(s32 catcherIndex) {
    mCatchers[catcherIndex].mPosX =
        (s32) (((s64) FX_CosIdx(mCatchers[catcherIndex].mAngle) * 0x50000 + 0x800) >> 12) + 0x80000;
    mCatchers[catcherIndex].mPosY =
        (s32) (((s64) FX_SinIdx(mCatchers[catcherIndex].mAngle) * 0x50000 + 0x800) >> 12) - 0x80000;
    if (mCatchers[catcherIndex].mStepOrDirection != 0) {
        mCatchers[catcherIndex].mAngle -= 64;
    } else {
        mCatchers[catcherIndex].mAngle += 64;
    }
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
}

void CatcherScene::AdvanceZigzagSweep(s32 catcherIndex) {
    s32 column;
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    column = mCatchers[catcherIndex].mPosX >> 12;
    if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot != 0) {
        if (column >= 128) {
            if (mCatchers[catcherIndex].mVelocityX >= 1024) {
                mCatchers[catcherIndex].mVelocityX -= 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX <= 4096) {
                mCatchers[catcherIndex].mVelocityX += 128;
            }
            if (mCatchers[catcherIndex].mStepOrDirection == 0) {
                if (mCatchers[catcherIndex].mVelocityY <= 4096) {
                    mCatchers[catcherIndex].mVelocityY += 12;
                }
            } else {
                if (mCatchers[catcherIndex].mVelocityY >= -4096) {
                    mCatchers[catcherIndex].mVelocityY -= 12;
                }
            }
        }
        if (column >= 224) {
            mCatchers[catcherIndex].mPosX = 0xe0000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mIsMovingRightOrExitSlot ^= 1;
            mCatchers[catcherIndex].mStepOrDirection ^= 1;
            mCatchers[catcherIndex].mTimer = 64;
        }
    } else {
        if (column <= 128) {
            if (mCatchers[catcherIndex].mVelocityX <= -1024) {
                mCatchers[catcherIndex].mVelocityX += 8;
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX >= -4096) {
                mCatchers[catcherIndex].mVelocityX -= 128;
            }
            if (mCatchers[catcherIndex].mStepOrDirection == 0) {
                if (mCatchers[catcherIndex].mVelocityY <= 4096) {
                    mCatchers[catcherIndex].mVelocityY += 12;
                }
            } else {
                if (mCatchers[catcherIndex].mVelocityY >= -4096) {
                    mCatchers[catcherIndex].mVelocityY -= 12;
                }
            }
        }
        if (column <= 32) {
            mCatchers[catcherIndex].mPosX = 0x20000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mIsMovingRightOrExitSlot ^= 1;
            mCatchers[catcherIndex].mStepOrDirection ^= 1;
            mCatchers[catcherIndex].mTimer = 64;
        }
    }
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
}

void CatcherScene::AdvanceSweepAndMoveToRow(s32 catcherIndex) {
    s32 stepNumber;
    s32 column;
    s32 row;
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    column = mCatchers[catcherIndex].mPosX >> 12;
    stepNumber = mCatchers[catcherIndex].mStepOrDirection;
    row = mCatchers[catcherIndex].mPosY >> 12;
    if (stepNumber == 0) {
        if (column >= 224) {
            mCatchers[catcherIndex].mTimer = 64;
            mCatchers[catcherIndex].mStepOrDirection++;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            return;
        } else if (column >= 128) {
            if (mCatchers[catcherIndex].mVelocityX >= 1024) {
                mCatchers[catcherIndex].mVelocityX -= 8;
            }
            if (catcherIndex == 0) {
                if (mCatchers[catcherIndex].mVelocityY <= 3072) {
                    mCatchers[catcherIndex].mVelocityY += 16;
                }
            } else {
                if (mCatchers[catcherIndex].mVelocityY >= -3072) {
                    mCatchers[catcherIndex].mVelocityY -= 16;
                }
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX <= 3072) {
                mCatchers[catcherIndex].mVelocityX += 32;
            }
            if (catcherIndex == 0) {
                if (row != gCatcherSweepRowsY[catcherIndex]) {
                    if (mCatchers[catcherIndex].mVelocityY >= -3072) {
                        mCatchers[catcherIndex].mVelocityY -= 48;
                    }
                } else {
                    mCatchers[catcherIndex].mVelocityY = 0;
                }
            } else {
                if (row != gCatcherSweepRowsY[catcherIndex]) {
                    if (mCatchers[catcherIndex].mVelocityY <= 3072) {
                        mCatchers[catcherIndex].mVelocityY += 48;
                    }
                } else {
                    mCatchers[catcherIndex].mVelocityY = 0;
                }
            }
        }
    } else if (stepNumber == 1) {
        if (column <= 32) {
            mCatchers[catcherIndex].mTimer = 64;
            mCatchers[catcherIndex].mStepOrDirection = 0;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            return;
        } else if (column <= 128) {
            if (mCatchers[catcherIndex].mVelocityX <= -1024) {
                mCatchers[catcherIndex].mVelocityX += 8;
            }
            if (catcherIndex == 0) {
                if (mCatchers[catcherIndex].mVelocityY <= 3072) {
                    mCatchers[catcherIndex].mVelocityY += 16;
                }
            } else {
                if (mCatchers[catcherIndex].mVelocityY >= -3072) {
                    mCatchers[catcherIndex].mVelocityY -= 16;
                }
            }
        } else {
            if (mCatchers[catcherIndex].mVelocityX >= -3072) {
                mCatchers[catcherIndex].mVelocityX -= 32;
            }
            if (catcherIndex == 0) {
                if (row != gCatcherSweepRowsY[catcherIndex]) {
                    if (mCatchers[catcherIndex].mVelocityY >= -3072) {
                        mCatchers[catcherIndex].mVelocityY -= 48;
                    }
                } else {
                    mCatchers[catcherIndex].mVelocityY = 0;
                }
            } else {
                if (row != gCatcherSweepRowsY[catcherIndex]) {
                    if (mCatchers[catcherIndex].mVelocityY <= 3072) {
                        mCatchers[catcherIndex].mVelocityY += 48;
                    }
                } else {
                    mCatchers[catcherIndex].mVelocityY = 0;
                }
            }
        }
    }
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
}

void CatcherScene::AdvanceTimerThenResumeMove(s32 catcherIndex) {
    mCatchers[catcherIndex].mPlayingSoundId = StartOrRenewEntryId(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 0);
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    if (mLayoutIndex == 3) {
        mCatchers[catcherIndex].mState = CATCHER_STATE_RECTANGLE_CYCLE;
    } else {
        mCatchers[catcherIndex].mState = CATCHER_STATE_SWEEP_BETWEEN_LIMITS;
    }
}

void CatcherScene::CountCatchAndStartReaction(s32 catcherIndex) {
    s32 currentState = mCatchers[catcherIndex].mState;
    if (currentState >= CATCHER_STATE_LOWER_THEN_RISE) {
        return;
    }
    mCatchers[catcherIndex].mCatchesSinceReaction++;
    if (mCatchers[catcherIndex].mCatchesSinceReaction < CATCHER_CATCHES_SINCE_REACTION_LIMIT) {
        return;
    }
    mCatchers[catcherIndex].mSavedPosX = mCatchers[catcherIndex].mPosX;
    mCatchers[catcherIndex].mSavedPosY = mCatchers[catcherIndex].mPosY;
    mCatchers[catcherIndex].mSavedState = mCatchers[catcherIndex].mState;
    mCatchers[catcherIndex].mSavedVelocityX = mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mSavedVelocityY = mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVelocityX = 0;
    mCatchers[catcherIndex].mVelocityX = 0;
    mCatchers[catcherIndex].mVelocityY = 0x2000;
    if (mCatchers[catcherIndex].mIsFallNext != 0) {
        mCatchers[catcherIndex].mState = CATCHER_STATE_FALL_THEN_SIDE_TO_SIDE;
    } else {
        mCatchers[catcherIndex].mState = CATCHER_STATE_LOWER_THEN_RISE;
    }
    mCatchers[catcherIndex].mCatchesSinceReaction = 0;
    mCatchers[catcherIndex].mIsFallNext ^= 1;
}

void CatcherScene::AdvanceLowerThenEnterRise(s32 catcherIndex) {
    s32 distanceBelowSaved;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    distanceBelowSaved = (mCatchers[catcherIndex].mPosY - mCatchers[catcherIndex].mSavedPosY) >> 12;
    if (distanceBelowSaved >= 64) {
        if (mCatchers[catcherIndex].mVelocityY >= 4096) {
            mCatchers[catcherIndex].mVelocityY -= 256;
        }
    } else {
        if (mCatchers[catcherIndex].mVelocityY <= 16384) {
            mCatchers[catcherIndex].mVelocityY += 512;
        }
    }
    if (distanceBelowSaved < 96) {
        return;
    }
    mCatchers[catcherIndex].mTimer = 16;
    mCatchers[catcherIndex].mVelocityY = 0;
    mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_RISE_TO_SAVED_Y;
}

void CatcherScene::AdvanceFallThenEnterSideToSide(s32 catcherIndex) {
    s32 row;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    row = mCatchers[catcherIndex].mPosY >> 12;
    if (mCatchers[catcherIndex].mVelocityY <= 16384) {
        mCatchers[catcherIndex].mVelocityY += 512;
    }
    if (row < 160) {
        return;
    }
    mCatchers[catcherIndex].mPosY = 0xa0000;
    mCatchers[catcherIndex].mState = CATCHER_STATE_SIDE_TO_SIDE_UNTIL_SAVED_X;
    mCatchers[catcherIndex].mVelocityY = 0;
    mCatchers[catcherIndex].mTimer = 64;
    if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) != 0) {
        mCatchers[catcherIndex].mVelocityX = 4096;
        mCatchers[catcherIndex].mIsAcceleratingLeft = 0;
    } else {
        mCatchers[catcherIndex].mVelocityX = -4096;
        mCatchers[catcherIndex].mIsAcceleratingLeft = 1;
    }
}

void CatcherScene::AdvanceSideToSideUntilAtSavedX(s32 catcherIndex) {
    s32 distanceFromSaved;
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    if (mCatchers[catcherIndex].mIsAcceleratingLeft == 0) {
        mCatchers[catcherIndex].mVelocityX += 512;
        if (mCatchers[catcherIndex].mVelocityX >= 6144) {
            mCatchers[catcherIndex].mIsAcceleratingLeft = 1;
        }
    } else if (mCatchers[catcherIndex].mIsAcceleratingLeft == 1) {
        mCatchers[catcherIndex].mVelocityX -= 512;
        if (mCatchers[catcherIndex].mVelocityX <= -6144) {
            mCatchers[catcherIndex].mIsAcceleratingLeft = 0;
        }
    }
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        return;
    }
    distanceFromSaved = (mCatchers[catcherIndex].mPosX - mCatchers[catcherIndex].mSavedPosX) >> 12;
    if (distanceFromSaved < -2 || distanceFromSaved > 2) {
        return;
    }
    mCatchers[catcherIndex].mTimer = 16;
    mCatchers[catcherIndex].mVelocityY = 0;
    mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_RISE_TO_SAVED_Y;
    mCatchers[catcherIndex].mPosX = mCatchers[catcherIndex].mSavedPosX;
    mCatchers[catcherIndex].mVelocityX = 0;
}

void CatcherScene::AdvanceTimerThenRiseToSavedY(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        return;
    }
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVelocityY -= 256;
    if (mCatchers[catcherIndex].mSavedPosY < mCatchers[catcherIndex].mPosY) {
        return;
    }
    mCatchers[catcherIndex].mPosY = mCatchers[catcherIndex].mSavedPosY;
    mCatchers[catcherIndex].mState = mCatchers[catcherIndex].mSavedState;
    mCatchers[catcherIndex].mVelocityX = mCatchers[catcherIndex].mSavedVelocityX;
    mCatchers[catcherIndex].mVelocityY = mCatchers[catcherIndex].mSavedVelocityY;
}

void CatcherScene::AdvanceTimerThenFlyToCenter(s32 catcherIndex) {
    s32 endRow;
    s32 columnDelta;
    s32 rowDelta;
    s16 sineValue;
    u32 tableIndex;
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    endRow = gCatcherEndRowsY[mLayoutIndex][catcherIndex];
    columnDelta = 128 - (mCatchers[catcherIndex].mPosX >> 12);
    mCatchers[catcherIndex].mAngle =
        ComputeAngleFromComponents(endRow - (mCatchers[catcherIndex].mPosY >> 12), columnDelta);
    tableIndex = (mCatchers[catcherIndex].mAngle >> 4) * 2;
    mCatchers[catcherIndex].mPosX +=
        (s32) ((s64) FX_SinCosTable_[tableIndex + 1] * mCatchers[catcherIndex].mApproachSpeed + 0x800 >> 12);
    sineValue = FX_SinIdx(mCatchers[catcherIndex].mAngle);
    mCatchers[catcherIndex].mPosY += MUL_FIXED12_ROUNDED(sineValue, mCatchers[catcherIndex].mApproachSpeed);
    mCatchers[catcherIndex].mApproachSpeed += 256;
    columnDelta = (mCatchers[catcherIndex].mPosX >> 12) - 128;
    rowDelta = (mCatchers[catcherIndex].mPosY >> 12) - endRow;
    if (columnDelta < -3 || columnDelta > 3 || rowDelta < -3 || rowDelta > 3) {
        return;
    }
    mCatchers[catcherIndex].mPosX = 0x80000;
    mCatchers[catcherIndex].mPosY = endRow << 12;
    mCatchers[catcherIndex].mState = CATCHER_STATE_DROP_CAUGHT_SHOTS;
    SetRunnersEndPose();
    mCatchers[catcherIndex].mTimer = 64;
    if (catcherIndex & 1) {
        mCatchers[catcherIndex].mTimer += 32;
    }
}

void CatcherScene::AdvanceDropCaughtShots(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    if (mCatchers[catcherIndex].mCaughtCount == 0) {
        return;
    }
    mCatchers[catcherIndex].mCaughtCount--;
    mCatchers[catcherIndex].mTimer = 48;
    AddDroppedShot(mCatchers[catcherIndex].mPosX >> 12, mCatchers[catcherIndex].mPosY >> 12,
                   mCatchers[catcherIndex].mCaughtCount & 1);
}

void CatcherScene::AdvanceTimerThenFlyUpAndOut(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer > 0) {
            return;
        }
        mCatchers[catcherIndex].mVelocityY = 0;
        mCatchers[catcherIndex].mVelocityX = gCatcherExitVelocityX[catcherIndex];
        mCatchers[catcherIndex].mIsMovingRightOrExitSlot = catcherIndex;
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVelocityY -= 32;
    if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot == 0) {
        if (mCatchers[catcherIndex].mVelocityX <= 3072) {
            mCatchers[catcherIndex].mVelocityX += 128;
        }
    } else if (mCatchers[catcherIndex].mIsMovingRightOrExitSlot == 1) {
        if (mCatchers[catcherIndex].mVelocityX >= -3072) {
            mCatchers[catcherIndex].mVelocityX -= 128;
        }
    }
    if ((mCatchers[catcherIndex].mPosY >> 12) <= -288) {
        mCatchers[catcherIndex].mIsActive = 0;
        mCatchers[catcherIndex].mIsShown = 0;
    }
}

void CatcherScene::CatchOrDeflectShots(s32 catcherIndex) {
    s32 shotIndex;
    s32 deltaColumn;
    s32 deltaRow;
    if (mCatchers[catcherIndex].mState == CATCHER_STATE_TIMER_ENTER_FROM_SIDE ||
        mCatchers[catcherIndex].mState >= CATCHER_STATE_TIMER_FLY_TO_CENTER) {
        return;
    }
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive != 0 && mThrownShots[shotIndex].mState >= THROWN_SHOT_STATE_FLIGHT &&
            mThrownShots[shotIndex].mVelocityY > 0x2000) {
            deltaColumn = (mCatchers[catcherIndex].mPosX - mThrownShots[shotIndex].mPosX) >> 12;
            deltaRow = (mCatchers[catcherIndex].mPosY - mThrownShots[shotIndex].mPosY) >> 12;
            if (deltaColumn >= -48 && deltaColumn <= 48 && deltaRow >= 0 && deltaRow <= 8) {
                if (deltaColumn >= -16 && deltaColumn <= 16) {
                    mCatchers[catcherIndex].mCaughtCount++;
                    mThrownShots[shotIndex].mIsShown = 0;
                    mThrownShots[shotIndex].mIsActive = 0;
                    AddCatchBurst(mThrownShots[shotIndex].mPosX, mThrownShots[shotIndex].mPosY);
                    StartSoundWithPanFromFixedX(NCS_SE_MGM_BALL_IN, mThrownShots[shotIndex].mPosX);
                    CountCatchAndStartReaction(catcherIndex);
                } else if (deltaColumn >= -32 && deltaColumn <= 32) {
                    if (deltaColumn < 0) {
                        mThrownShots[shotIndex].mVelocityX = mCatchers[catcherIndex].mVelocityX - 6144;
                    } else {
                        mThrownShots[shotIndex].mVelocityX = mCatchers[catcherIndex].mVelocityX + 6144;
                    }
                    mThrownShots[shotIndex].mVelocityY = -8192;
                    StartSound2(NCS_SE_MGM_BALL_FLICK);
                } else {
                    if (deltaColumn < 0) {
                        mThrownShots[shotIndex].mVelocityX = 6144;
                    } else {
                        mThrownShots[shotIndex].mVelocityX = -6144;
                    }
                    mThrownShots[shotIndex].mVelocityY = -10240;
                    StartSound2(NCS_SE_MGM_BALL_FLICK);
                }
            }
        }
    }
}

void CatcherScene::EnterFlyToCenter(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mIsActive == 0) {
        return;
    }
    mCatchers[catcherIndex].mAngle = 0;
    mCatchers[catcherIndex].mApproachSpeed = 0;
    mCatchers[catcherIndex].mTimer = 64;
    mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_FLY_TO_CENTER;
}

void CatcherScene::EnterFlyUpAndOutAll() {
    s32 catcherIndex;
    for (catcherIndex = 0; catcherIndex < 3; catcherIndex++) {
        if (mCatchers[catcherIndex].mIsActive != 0) {
            mCatchers[catcherIndex].mState = CATCHER_STATE_TIMER_FLY_UP_AND_OUT;
            mCatchers[catcherIndex].mTimer = 136;
        }
    }
}

void CatcherScene::DrawCatchers() {
    s32 catcherIndex;
    for (catcherIndex = 0; catcherIndex < 3; catcherIndex++) {
        if (mCatchers[catcherIndex].mIsShown != 0) {
            DrawEntriesOnBoth(gCatcherOamEntry, mCatchers[catcherIndex].mPosX >> 12,
                              mCatchers[catcherIndex].mPosY >> 12, -1, -1);
        }
    }
}

void CatcherScene::FinishWhenAllCaughtShotsDropped() {
    s32 hasActiveShot;
    s32 shotIndex;
    if (mCatchers[0].mCaughtCount != 0 && mCatchers[0].mIsActive != 0) {
        return;
    }
    if (mCatchers[1].mCaughtCount != 0 && mCatchers[1].mIsActive != 0) {
        return;
    }
    if (mCatchers[2].mCaughtCount != 0 && mCatchers[2].mIsActive != 0) {
        return;
    }
    if (mCatchers[0].mState != CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[0].mIsActive != 0) {
        return;
    }
    if (mCatchers[1].mState != CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[1].mIsActive != 0) {
        return;
    }
    if (mCatchers[2].mState != CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[2].mIsActive != 0) {
        return;
    }
    hasActiveShot = 0;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive != 0) {
            hasActiveShot++;
            break;
        }
    }
    if (hasActiveShot != 0) {
        return;
    }
    if (IsTopValueBeatenIfLive()) {
        EnterResultStep(1);
    } else {
        EnterResultStep(0);
    }
    EnterFlyUpAndOutAll();
}

void CatcherScene::EnterResultStep(s32 isTopValueBeaten) {
    mStep = SHOT_STEP_RESULT;
    mEndTimer = 64;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    mIsTopValueBeaten = isTopValueBeaten;
    ClearShotFlags();
}

void CatcherScene::DrawTopValueAtEnd() {
    if (mStep < SHOT_STEP_DROP) {
        return;
    }
    DrawEntryAndNumber(GetTopValueIfLive());
}

void CatcherScene::DrawLatestValueAtEnd() {
    if (mStep < SHOT_STEP_DROP) {
        return;
    }
    DrawNumberAndEntry(GetLatestValueIfLive(), 6);
}

void CatcherScene::AddCatchBurst(s32 fixedColumn, s32 fixedRow) {
    s32 burstIndex;
    for (burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mCatchBursts[burstIndex].mIsActive == 0) {
            mCatchBursts[burstIndex].mPosX = fixedColumn;
            mCatchBursts[burstIndex].mPosY = fixedRow;
            mCatchBursts[burstIndex].mIsActive = 1;
            mCatchBursts[burstIndex].mAgeFrames = 0;
            mCatchBursts[burstIndex].mUnk_08 = 0;
            mCatchBursts[burstIndex].mUnk_0c = 0;
            mCatchBursts[burstIndex].mIsShown = 1;
            mCatchBursts[burstIndex].mImageIndex = 0;
            return;
        }
    }
}

void CatcherScene::AdvanceCatchBursts() {
    s32 burstIndex;
    for (burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mCatchBursts[burstIndex].mIsActive != 0) {
            mCatchBursts[burstIndex].mAgeFrames++;
            if (mCatchBursts[burstIndex].mAgeFrames >= 8) {
                mCatchBursts[burstIndex].mImageIndex++;
                if (mCatchBursts[burstIndex].mImageIndex >= 4) {
                    mCatchBursts[burstIndex].mIsActive = 0;
                    mCatchBursts[burstIndex].mImageIndex = 0;
                    mCatchBursts[burstIndex].mIsShown = 0;
                }
            }
        }
    }
}

void CatcherScene::DrawCatchBursts() {
    s32 burstIndex;
    for (burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mCatchBursts[burstIndex].mIsShown != 0) {
            DrawEntriesOnBoth(gCatchBurstImageEntries[mCatchBursts[burstIndex].mImageIndex],
                              mCatchBursts[burstIndex].mPosX >> 12, mCatchBursts[burstIndex].mPosY >> 12, -1, -1);
        }
    }
}

void CatcherScene::AddValuePopup(s32 fixedColumn, s32 fixedRow, s32 shownValue) {
    s32 popupIndex;
    for (popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mValuePopups[popupIndex].mIsActive == 0) {
            mValuePopups[popupIndex].mIsActive = 1;
            mValuePopups[popupIndex].mIsShown = 1;
            if (fixedColumn >= 0x80000) {
                mValuePopups[popupIndex].mPosX = 0xa4000;
            } else {
                mValuePopups[popupIndex].mPosX = 0x5c000;
            }
            mValuePopups[popupIndex].mPosY = fixedRow + 0x48000;
            mValuePopups[popupIndex].mUnk_0c = 0;
            mValuePopups[popupIndex].mVelocityY = 0;
            mValuePopups[popupIndex].mValue = shownValue;
            mValuePopups[popupIndex].mIsRiseDone = 0;
            mValuePopups[popupIndex].mTimer = 64;
            return;
        }
    }
}

void CatcherScene::AdvanceValuePopups() {
    s32 popupIndex;
    for (popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mValuePopups[popupIndex].mIsActive != 0) {
            if (mValuePopups[popupIndex].mIsRiseDone == 0) {
                mValuePopups[popupIndex].mPosY += mValuePopups[popupIndex].mVelocityY;
                mValuePopups[popupIndex].mVelocityY -= 512;
                if (mValuePopups[popupIndex].mTimer == 48) {
                    mValuePopups[popupIndex].mIsRiseDone++;
                }
            }
            if (mValuePopups[popupIndex].mTimer != 0) {
                mValuePopups[popupIndex].mTimer--;
            } else {
                mValuePopups[popupIndex].mIsShown = 0;
                mValuePopups[popupIndex].mIsActive = 0;
                mValuePopups[popupIndex].mTimer = 0;
            }
        }
    }
}

void CatcherScene::DrawValuePopups() {
    s32 popupIndex;
    for (popupIndex = 0; popupIndex < 16; popupIndex++) {
        if (mValuePopups[popupIndex].mIsShown != 0) {
            DrawNumberUncapped(mValuePopups[popupIndex].mPosX >> 12, mValuePopups[popupIndex].mPosY >> 12,
                               mValuePopups[popupIndex].mValue, -1, -1, 0, 0);
        }
    }
}

void CatcherScene::RefreshLayoutIndex() {
    s32 randomLayout;
    if (mRoundIndex != 0) {
        randomLayout = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 6 >> 15;
        if (mLayoutIndex == randomLayout) {
            randomLayout += ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15) + 1;
            if (randomLayout >= 6) {
                randomLayout -= 6;
            }
        }
        mLayoutIndex = randomLayout;
    } else {
        mLayoutIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 6 >> 15;
    }
}

void CatcherScene::ClearRunners() {
    s32 runnerIndex;
    for (runnerIndex = 0; runnerIndex < 2; runnerIndex++) {
        mRunners[runnerIndex].mIsActive = 0;
        mRunners[runnerIndex].mIsShown = 0;
        mRunners[runnerIndex].mIsEndPose = 0;
    }
}

void CatcherScene::ResetRunners() {
    s32 runnerIndex;
    for (runnerIndex = 0; runnerIndex < 2; runnerIndex++) {
        mRunners[runnerIndex].mIsActive = 1;
        mRunners[runnerIndex].mIsShown = 0;
        mRunners[runnerIndex].mState = RUNNER_STATE_SHOW_AND_ENTER_STAND;
        mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
        mRunners[runnerIndex].mImageIndex = 0;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mUnk_1a = 0;
        mRunners[runnerIndex].mPosX = gRunnerStartX[runnerIndex] << 12;
        mRunners[runnerIndex].mPosY = 0x68000;
    }
}

void CatcherScene::AdvanceRunners() {
    s32 runnerIndex;
    for (runnerIndex = 0; runnerIndex < 2; runnerIndex++) {
        if (mRunners[runnerIndex].mIsActive != 0) {
            (this->*gRunnerStateAdvanceFuncs[mRunners[runnerIndex].mState])(runnerIndex);
        }
    }
}

void CatcherScene::ShowAndEnterStand(s32 runnerIndex) {
    mRunners[runnerIndex].mImageIndex = 16;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mIsShown = 1;
    mRunners[runnerIndex].mState = RUNNER_STATE_STAND_OR_END_POSE;
}

void CatcherScene::AdvanceStandOrEndPoseImages(s32 runnerIndex) {
    if (mRunners[runnerIndex].mIsEndPose != 0) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >=
            gRunnerEndPoseImageShownFrames[mRunners[runnerIndex].mSequenceIndex]) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 8) {
                mRunners[runnerIndex].mSequenceIndex = 0;
                if (mRunners[runnerIndex].mCyclesRemaining == 0) {
                    mRunners[runnerIndex].mState = RUNNER_STATE_ENTER_RANDOM_END_MOVE;
                    mRunners[runnerIndex].mImageIndex = 16;
                    return;
                }
                mRunners[runnerIndex].mCyclesRemaining--;
            }
        }
        mRunners[runnerIndex].mImageIndex = gRunnerEndPoseImages[mRunners[runnerIndex].mSequenceIndex];
    } else {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >=
            gRunnerStandImageShownFrames[mRunners[runnerIndex].mSequenceIndex]) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 7) {
                mRunners[runnerIndex].mSequenceIndex = 0;
            }
            mRunners[runnerIndex].mImageIndex = gRunnerStandImages[runnerIndex][mRunners[runnerIndex].mSequenceIndex];
        }
        StartRunIfShotBelow(runnerIndex);
    }
}

void CatcherScene::AdvanceRunLeft(s32 runnerIndex) {
    s32 column;
    if (mRunners[runnerIndex].mStep == RUNNER_STEP_TURN_AROUND) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames < 4) {
            return;
        }
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex++;
        if (mRunners[runnerIndex].mSequenceIndex >= 3) {
            mRunners[runnerIndex].mSequenceIndex = 0;
            mRunners[runnerIndex].mState = RUNNER_STATE_RUN_RIGHT;
            if (mRunners[runnerIndex].mIsEndPose != 0 && mRunners[runnerIndex].mCyclesRemaining != 0) {
                mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
                mRunners[runnerIndex].mCyclesRemaining--;
            } else {
                mRunners[runnerIndex].mStep = RUNNER_STEP_RUN_TO_FINAL_LIMIT;
            }
        } else {
            mRunners[runnerIndex].mImageIndex = gRunnerReverseImagesFromLeft[mRunners[runnerIndex].mSequenceIndex];
        }
        return;
    }
    mRunners[runnerIndex].mImageShownFrames++;
    if (mRunners[runnerIndex].mImageShownFrames >= 4) {
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex++;
        if (mRunners[runnerIndex].mSequenceIndex >= 6) {
            mRunners[runnerIndex].mSequenceIndex = 0;
        }
        mRunners[runnerIndex].mImageIndex = gRunnerRunLeftImages[mRunners[runnerIndex].mSequenceIndex];
    }
    mRunners[runnerIndex].mPosX += mRunners[runnerIndex].mVelocityX;
    column = mRunners[runnerIndex].mPosX >> 12;
    if (mRunners[runnerIndex].mStep == RUNNER_STEP_RUN_TO_FINAL_LIMIT) {
        if (column <= gRunnerLeftLimitsX[runnerIndex + 4]) {
            mRunners[runnerIndex].mPosX = gRunnerLeftLimitsX[runnerIndex + 4] << 12;
            mRunners[runnerIndex].mVelocityX = 0;
            mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
            mRunners[runnerIndex].mState = RUNNER_STATE_SHOW_AND_ENTER_STAND;
            return;
        }
    }
    if (column <= gRunnerLeftLimitsX[runnerIndex + 2]) {
        if (mRunners[runnerIndex].mVelocityX <= -2048) {
            mRunners[runnerIndex].mVelocityX += 128;
        }
    } else {
        mRunners[runnerIndex].mVelocityX -= 128;
    }
    if (column <= gRunnerLeftLimitsX[runnerIndex]) {
        mRunners[runnerIndex].mPosX = gRunnerLeftLimitsX[runnerIndex] << 12;
        mRunners[runnerIndex].mVelocityX = 4096;
        mRunners[runnerIndex].mStep++;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageIndex = gRunnerReverseImagesFromLeft[0];
    }
}

void CatcherScene::AdvanceRunRight(s32 runnerIndex) {
    s32 column;
    if (mRunners[runnerIndex].mStep == RUNNER_STEP_TURN_AROUND) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames < 4) {
            return;
        }
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex++;
        if (mRunners[runnerIndex].mSequenceIndex >= 3) {
            mRunners[runnerIndex].mSequenceIndex = 0;
            mRunners[runnerIndex].mState = RUNNER_STATE_RUN_LEFT;
            if (mRunners[runnerIndex].mIsEndPose != 0 && mRunners[runnerIndex].mCyclesRemaining != 0) {
                mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
                mRunners[runnerIndex].mCyclesRemaining--;
            } else {
                mRunners[runnerIndex].mStep = RUNNER_STEP_RUN_TO_FINAL_LIMIT;
            }
        } else {
            mRunners[runnerIndex].mImageIndex = gRunnerReverseImagesFromRight[mRunners[runnerIndex].mSequenceIndex];
        }
        return;
    }
    mRunners[runnerIndex].mImageShownFrames++;
    if (mRunners[runnerIndex].mImageShownFrames >= 4) {
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex++;
        if (mRunners[runnerIndex].mSequenceIndex >= 6) {
            mRunners[runnerIndex].mSequenceIndex = 0;
        }
        mRunners[runnerIndex].mImageIndex = gRunnerRunRightImages[mRunners[runnerIndex].mSequenceIndex];
    }
    mRunners[runnerIndex].mPosX += mRunners[runnerIndex].mVelocityX;
    column = mRunners[runnerIndex].mPosX >> 12;
    if (mRunners[runnerIndex].mStep == RUNNER_STEP_RUN_TO_FINAL_LIMIT) {
        if (column >= gRunnerRightLimitsX[runnerIndex + 4]) {
            mRunners[runnerIndex].mPosX = gRunnerRightLimitsX[runnerIndex + 4] << 12;
            mRunners[runnerIndex].mVelocityX = 0;
            mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
            mRunners[runnerIndex].mState = RUNNER_STATE_SHOW_AND_ENTER_STAND;
            return;
        }
    }
    if (column >= gRunnerRightLimitsX[runnerIndex + 2]) {
        if (mRunners[runnerIndex].mVelocityX >= 2048) {
            mRunners[runnerIndex].mVelocityX -= 128;
        }
    } else {
        mRunners[runnerIndex].mVelocityX += 128;
    }
    if (column >= gRunnerRightLimitsX[runnerIndex]) {
        mRunners[runnerIndex].mPosX = gRunnerRightLimitsX[runnerIndex] << 12;
        mRunners[runnerIndex].mVelocityX = -4096;
        mRunners[runnerIndex].mStep++;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageIndex = gRunnerReverseImagesFromRight[0];
    }
}

void CatcherScene::EnterRandomEndMove(s32 runnerIndex) {
    s32 isRunning;
    isRunning = 0;
    if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) != 0) {
        isRunning = 1;
        if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15) != 0) {
            mRunners[runnerIndex].mState = RUNNER_STATE_RUN_RIGHT;
            mRunners[runnerIndex].mVelocityX = 0x1800;
        } else {
            mRunners[runnerIndex].mState = RUNNER_STATE_RUN_LEFT;
            mRunners[runnerIndex].mVelocityX = -0x1800;
        }
        mRunners[runnerIndex].mCyclesRemaining =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 6 >> 15) + 1;
    } else {
        mRunners[runnerIndex].mState = RUNNER_STATE_STAND_OR_END_POSE;
        mRunners[runnerIndex].mCyclesRemaining =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
    }
    if (mRunners[runnerIndex].mLastMoveKind != RUNNER_LAST_MOVE_KIND_NONE) {
        if (isRunning == mRunners[runnerIndex].mLastMoveKind) {
            mRunners[runnerIndex].mSameKindCount++;
            if (mRunners[runnerIndex].mSameKindCount >= RUNNER_SAME_KIND_COUNT_LIMIT) {
                if (isRunning != 0) {
                    mRunners[runnerIndex].mState = RUNNER_STATE_STAND_OR_END_POSE;
                    mRunners[runnerIndex].mCyclesRemaining =
                        (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
                    isRunning = 0;
                } else {
                    if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) != 0) {
                        mRunners[runnerIndex].mState = RUNNER_STATE_RUN_RIGHT;
                        mRunners[runnerIndex].mVelocityX = 0x1800;
                    } else {
                        mRunners[runnerIndex].mState = RUNNER_STATE_RUN_LEFT;
                        mRunners[runnerIndex].mVelocityX = -0x1800;
                    }
                    mRunners[runnerIndex].mCyclesRemaining =
                        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 6 >> 15) + 1;
                    isRunning = 1;
                }
            }
        } else {
            mRunners[runnerIndex].mSameKindCount = 0;
        }
    }
    mRunners[runnerIndex].mLastMoveKind = isRunning;
    mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
    mRunners[runnerIndex].mImageIndex = 16;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mUnk_1a = 1;
}

void CatcherScene::StartRunIfShotBelow(s32 runnerIndex) {
    s32 isShotBelow;
    s32 shotIndex;
    s32 deltaColumn;
    s32 deltaRow;
    isShotBelow = 0;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mThrownShots[shotIndex].mIsActive != 0 &&
            mThrownShots[shotIndex].mState >= THROWN_SHOT_STATE_FALL_TO_GROUND) {
            deltaColumn = (mThrownShots[shotIndex].mPosX - mRunners[runnerIndex].mPosX) >> 12;
            deltaRow = (mThrownShots[shotIndex].mPosY - mRunners[runnerIndex].mPosY) >> 12;
            if (deltaColumn >= -24 && deltaColumn <= 24 && deltaRow >= 0 && deltaRow <= 64) {
                isShotBelow++;
                break;
            }
        }
    }
    if (isShotBelow == 0) {
        return;
    }
    if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) != 0) {
        mRunners[runnerIndex].mState = RUNNER_STATE_RUN_RIGHT;
        mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
        mRunners[runnerIndex].mVelocityX = 0x1800;
        mRunners[runnerIndex].mImageIndex = 16;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mUnk_1a = 1;
    } else {
        mRunners[runnerIndex].mState = RUNNER_STATE_RUN_LEFT;
        mRunners[runnerIndex].mStep = RUNNER_STEP_RUN;
        mRunners[runnerIndex].mVelocityX = -0x1800;
        mRunners[runnerIndex].mImageIndex = 16;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mUnk_1a = 0;
    }
}

void CatcherScene::SetRunnersEndPose() {
    s32 runnerIndex;
    for (runnerIndex = 0; runnerIndex < 2; runnerIndex++) {
        mRunners[runnerIndex].mIsEndPose = 1;
        mRunners[runnerIndex].mLastMoveKind = RUNNER_LAST_MOVE_KIND_NONE;
        mRunners[runnerIndex].mCyclesRemaining = 0;
        mRunners[runnerIndex].mSameKindCount = 0;
    }
}

void CatcherScene::DrawRunners() {
    s32 runnerIndex;
    for (runnerIndex = 0; runnerIndex < 2; runnerIndex++) {
        if (mRunners[runnerIndex].mIsShown != 0) {
            DrawEntriesOnBoth(gMoverRunnerImages[mRunners[runnerIndex].mImageIndex], mRunners[runnerIndex].mPosX >> 12,
                              mRunners[runnerIndex].mPosY >> 12, -1, 2);
        }
    }
}
