#include "ov128/shot_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/grid_scene.h"
#include "types.h"
#include "ov128/digit_glyph_entries.h"
#include "ov128/attempts_remaining_entries.h"
#include "ov128/common.h"
#include "ov127/upper_entry_records.h"
#include "ov127/flyer_entries_for_index.h"
#include "ov127/piece_burst_entries.h"
#include "ov127/mover_runner_images.h"
#include "ov128/shot_scene_catchers.h"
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
#include "fixed12.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
// declarations kept out of the headers of the cpps that define these objects (the cpps define them as pointers)
extern OamSourceEntry *gFallerOamEntry[];

enum {
    HANDLER_ADVANCE_FALLER_ACCELERATING_FALL,
    HANDLER_ADVANCE_SCROLL_UNTIL_TOP,
    HANDLER_ADVANCE_SHOT_UNTIL_GRABBED,
    HANDLER_ADVANCE_FLYER_DESCEND_AND_SWEEP,
    HANDLER_ADVANCE_FLYER_TIMER_THEN_SWEEP,
    HANDLER_ADVANCE_FLYER_SWEEP,
    HANDLER_ADVANCE_SCROLL_DOWN_THEN_RESTART,
    HANDLER_ADVANCE_FLYER_TIMER_THEN_ENTER,
    HANDLER_ADVANCE_MOVER_CYCLE_THEN_RESTART,
    HANDLER_ADVANCE_SHOT_ALONG_ANGLE_THEN_CLEAR,
    HANDLER_ADVANCE_MOVER_LEFT_THEN_RIGHT,
    HANDLER_ADVANCE_FALLER_STRAIGHT_FALL,
    HANDLER_ADVANCE_SCROLL_UNTIL_X_LIMIT,
    HANDLER_CLEAR_SHOT_ACTIVE_AND_SHOWN,
    HANDLER_ADVANCE_FLYER_UNTIL_OFFSCREEN,
    HANDLER_ADVANCE_FALLER_TIMER_THEN_START_FALL,
    HANDLER_ADVANCE_SHOT_FLIGHT,
    HANDLER_ADVANCE_FALLER_SIDEWAYS_FALL,
    HANDLER_ADVANCE_FALLER_SPINNING_AWAY,
    HANDLER_ADVANCE_FALLER_TIMER_THEN_BURST,
    HANDLER_START_MOVER_IN_RANDOM_DIRECTION,
    HANDLER_ADVANCE_SHOT_DRAG_THEN_LAUNCH,
    HANDLER_ADVANCE_MOVER_RIGHT_THEN_LEFT,
    HANDLER_ADVANCE_SCROLL_TIMER_THEN_START,
    HANDLER_ADVANCE_FALLER_ANGLE_TOWARD_MOVE_ANGLE,
};

static inline s32 GetTouchRecordXForShot(s32 recordIndex) {
    return gTouchRecords[recordIndex].mX;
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

Process *CreateShotScene(void) {
    return new ShotScene();
}

inline ShotSceneFn ShotScene::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_FALLER_ANGLE_TOWARD_MOVE_ANGLE ? &ShotScene::AdvanceFallerAngleTowardMoveAngle
           : use == HANDLER_ADVANCE_SCROLL_TIMER_THEN_START      ? &ShotScene::AdvanceScrollTimerThenStart
           : use == HANDLER_ADVANCE_MOVER_RIGHT_THEN_LEFT        ? &ShotScene::AdvanceMoverRightThenLeft
           : use == HANDLER_ADVANCE_SHOT_DRAG_THEN_LAUNCH        ? &ShotScene::AdvanceShotDragThenLaunch
           : use == HANDLER_START_MOVER_IN_RANDOM_DIRECTION      ? &ShotScene::StartMoverInRandomDirection
           : use == HANDLER_ADVANCE_FALLER_TIMER_THEN_BURST      ? &ShotScene::AdvanceFallerTimerThenBurst
           : use == HANDLER_ADVANCE_FALLER_SPINNING_AWAY         ? &ShotScene::AdvanceFallerSpinningAway
           : use == HANDLER_ADVANCE_FALLER_SIDEWAYS_FALL         ? &ShotScene::AdvanceFallerSidewaysFall
           : use == HANDLER_ADVANCE_SHOT_FLIGHT                  ? &ShotScene::AdvanceShotFlight
           : use == HANDLER_ADVANCE_FALLER_TIMER_THEN_START_FALL ? &ShotScene::AdvanceFallerTimerThenStartFall
           : use == HANDLER_ADVANCE_FLYER_UNTIL_OFFSCREEN        ? &ShotScene::AdvanceFlyerUntilOffscreen
           : use == HANDLER_CLEAR_SHOT_ACTIVE_AND_SHOWN          ? &ShotScene::ClearShotActiveAndShown
           : use == HANDLER_ADVANCE_SCROLL_UNTIL_X_LIMIT         ? &ShotScene::AdvanceScrollUntilXLimit
           : use == HANDLER_ADVANCE_FALLER_STRAIGHT_FALL         ? &ShotScene::AdvanceFallerStraightFall
           : use == HANDLER_ADVANCE_MOVER_LEFT_THEN_RIGHT        ? &ShotScene::AdvanceMoverLeftThenRight
           : use == HANDLER_ADVANCE_SHOT_ALONG_ANGLE_THEN_CLEAR  ? &ShotScene::AdvanceShotAlongAngleThenClear
           : use == HANDLER_ADVANCE_MOVER_CYCLE_THEN_RESTART     ? &ShotScene::AdvanceMoverCycleThenRestart
           : use == HANDLER_ADVANCE_FLYER_TIMER_THEN_ENTER       ? &ShotScene::AdvanceFlyerTimerThenEnter
           : use == HANDLER_ADVANCE_SCROLL_DOWN_THEN_RESTART     ? &ShotScene::AdvanceScrollDownThenRestart
           : use == HANDLER_ADVANCE_FLYER_SWEEP                  ? &ShotScene::AdvanceFlyerSweep
           : use == HANDLER_ADVANCE_FLYER_TIMER_THEN_SWEEP       ? &ShotScene::AdvanceFlyerTimerThenSweep
           : use == HANDLER_ADVANCE_FLYER_DESCEND_AND_SWEEP      ? &ShotScene::AdvanceFlyerDescendAndSweep
           : use == HANDLER_ADVANCE_SHOT_UNTIL_GRABBED           ? &ShotScene::AdvanceShotUntilGrabbed
           : use == HANDLER_ADVANCE_FALLER_ACCELERATING_FALL     ? &ShotScene::AdvanceFallerAcceleratingFall
                                                                 : &ShotScene::AdvanceScrollUntilTop;
}

const u8 gMoverCycleFrameCounts[8] = {0x4, 0x2, 0x3, 0x2, 0x4, 0x2, 0x3, 0x2};
const s32 gFallerColumnX[5] = {0x18, 0x50, 0x80, 0xb0, 0xe0};
const s32 gMoverStartX[2] = {0x38, 0xc8};
const u8 gMoverCycleImages[8] = {0xb, 0xc, 0xd, 0xe, 0xf, 0xe, 0xd, 0xc};
const s32 gMoverDirectionStates[2] = {0x1, 0x2};
const s32 gMoverRightLimits[4] = {0x6c, 0xf0, 0x5c, 0xe0};
const s32 gSoundIdBySentAwayCount[6] = {0x126, 0x127, 0x128, 0x129, 0x12a, 0x12a};
u16 gScoreBySentAwayCount[6] = {100, 200, 400, 800, 1600, 3200};
u8 gSideEntryFlagsByLevel[80] = {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0,
                                 0, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0,
                                 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 0};
const s32 gTargetX[4] = {0x38, 0x68, 0x98, 0xc8};
const u8 gMoverRightLimitImages[4] = {0x6, 0x5, 0x4, 0x0};
const u8 gMoverRightImages[8] = {0x7, 0x8, 0x9, 0xa, 0x9, 0x8, 0x0, 0x0};
s32 gShotSceneArchiveSlots[3] = {29, 43, 47};
KindTableRecord gShotSceneRecord = {{CreateShotScene, 342, 342}, 1, 8, gShotSceneArchiveSlots};
const s32 gMoverLeftLimits[4] = {0x10, 0x94, 0x20, 0xa4};
const u8 gMoverLeftLimitImages[4] = {0x4, 0x5, 0x6, 0x0};
const s32 gRockerX[3] = {0x30, 0x70, 0xb0};
const u8 gMoverLeftImages[8] = {0x0, 0x1, 0x2, 0x3, 0x2, 0x1, 0x0, 0x0};

s32 ShotScene::TryInitOnCreate() {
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
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3 | 1;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & 0x43 | 0x5418;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_KOOPA_SHIP_UP_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    MIi_CpuClear16(0x3073, G2_GetBG2ScrPtr(), 0x1000);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_KOOPA_SHIP_UP_NSC_BIN);
    GX_LoadBG2Scr(fileData, 0, 2048);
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
    ResetDrawingBg(0, 2, 0);
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    entryValue = 0;
    for (entryRow = 0; entryRow < 24; entryRow++) {
        for (entryColumn = 0; entryColumn < 32; entryValue++, entryColumn++) {
            entryPtr = SUB_BG2_SCR_U16() + entryColumn + entryRow * 32;
            MIi_CpuClear16(entryValue, entryPtr, 2);
        }
    }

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
    ResetPoolsAndCounters();
    ResetMovers();
    ResetTargets();
    SetScreenGap(32);
    mIsFadeClearSkipped = 1;
    mShotDelayTimer = 16;
    mFallerTimer = 96;
    mState = SHOT_SCENE_STATE_SHOTS_FALLERS_AND_FLYER;
    mIsFadeClearSkipped = 1;
    return 1;
}

s32 ShotScene::AdvanceOnExecute() {
    switch (mState) {
        case SHOT_SCENE_STATE_RESET_THEN_ENTER_SHOTS:
            RemoveButtonsOfKind(47);
            ResetPoolsAndCounters();
            ResetMovers();
            ResetTargets();
            mState = SHOT_SCENE_STATE_SHOTS_FALLERS_AND_FLYER;
            mShotDelayTimer = 16;
            mFallerTimer = 96;
            break;
        case SHOT_SCENE_STATE_SHOTS_FALLERS_AND_FLYER:
            if (mBlinkCycles == 0) {
                mIsEntryEnabled = 1;
                mBlinkCycles = 1;
                mEntryBlinkFrames = 0;
            }
            if (mFreezeTimer != 0) {
                AdvanceBursts();
                mFreezeTimer--;
            } else {
                AdvanceFallerTimerAndAddFaller();
                IncrementIfZero();
                AddShotAfterDelay();
                AdvanceShots();
                AdvanceFallers();
                StartFlyerIfNoneStarted();
                AdvanceFlyer();
                AdvanceMovers();
                AdvanceScorePopups();
                StartEndStateIfNoTargetAlive();
                AdvanceBursts();
            }
            break;
        case SHOT_SCENE_STATE_TIMER_THEN_START_STATE:
            if (mStateTimer != 0) {
                mStateTimer--;
                if ((s16) mStateTimer <= 0) {
                    StartStateAndClearRevealIfLive(16);
                    mIsEntryEnabled = 0;
                }
            }
            AdvanceBursts();
            AdvanceFallers();
            AdvanceFlyer();
            AdvanceMovers();
            AdvanceScorePopups();
            break;
    }
    AdvanceScrollAndRockers();
    return 1;
}

s32 ShotScene::DrawObject() {
    DrawTopValue();
    DrawLatestValue();
    DrawBursts();
    DrawScorePopups();
    DrawShots();
    DrawFlyer();
    DrawFallers();
    DrawTargets();
    DrawMovers();
    DrawRockers();
    return 1;
}

void ShotScene::ResetForStartCode(s32 startCode) {
    mState = SHOT_SCENE_STATE_RESET_THEN_ENTER_SHOTS;
    if (startCode == 9) {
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
    ClearScrollActive();
    ResetScroll();
}

void ShotScene::ResetPoolsAndCounters() {
    s32 popupIndex;
    s32 rockerIndex;
    s32 fallerIndex;
    s32 burstIndex;
    s32 moverIndex;
    s32 shotIndex;
    mState = SHOT_SCENE_STATE_RESET_THEN_ENTER_SHOTS;
    for (popupIndex = 0; popupIndex < 30; popupIndex++) {
        mScorePopups[popupIndex].mPosX = 0;
        mScorePopups[popupIndex].mPosY = 0;
        mScorePopups[popupIndex].mScore = 0;
        mScorePopups[popupIndex].mTimer = 0;
    }

    for (rockerIndex = 0; rockerIndex < 3; rockerIndex++) {
        mRockers[rockerIndex].mIsActive = 0;
        mRockers[rockerIndex].mIsShown = 0;
    }

    for (moverIndex = 0; moverIndex < 2; moverIndex++) {
        mMovers[moverIndex].mPosX = 0;
        mMovers[moverIndex].mPosY = 0;
        mMovers[moverIndex].mVelocityX = 0;
        mMovers[moverIndex].mUnk_0c = 0;
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mImageIndex = 0;
        mMovers[moverIndex].mState = MOVER_STATE_START_IN_RANDOM_DIRECTION;
        mMovers[moverIndex].mUnk_12 = 0;
        mMovers[moverIndex].mIsActive = 0;
        mMovers[moverIndex].mIsShown = 0;
    }

    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        mShots[shotIndex].mPosX = 0;
        mShots[shotIndex].mPosY = 0;
        mShots[shotIndex].mPrevPosX = 0;
        mShots[shotIndex].mPrevPosY = 0;
        mShots[shotIndex].mSpeed = 0;
        mShots[shotIndex].mAcceleration = 0;
        mShots[shotIndex].mAngle = 0;
        mShots[shotIndex].mTimer = 0;
        mShots[shotIndex].mIsActive = 0;
        mShots[shotIndex].mState = DRAG_SHOT_STATE_UNTIL_GRABBED;
        mShots[shotIndex].mIsShown = 0;
    }

    for (fallerIndex = 0; fallerIndex < 30; fallerIndex++) {
        mFallers[fallerIndex].mIsActive = 0;
        mFallers[fallerIndex].mIsShown = 0;
        mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_TIMER_THEN_START_FALL;
    }

    for (burstIndex = 0; burstIndex < 30; burstIndex++) {
        mBursts[burstIndex].mIsActive = 0;
        mBursts[burstIndex].mIsShown = 0;
    }

    mFlyers[0].mIsActive = 0;
    mFlyers[0].mState = FLYER_STATE_TIMER_THEN_ENTER;
    mFlyers[0].mIsShown = 0;
    mStateTimer = 0;
    mUnk_3ae2 = 0;
    mUnk_3ade = 0;
    mUnk_3af0 = 0;
    mUnk_3af1 = 0;
    mUnk_3af2 = 0;
    mFallerTimer = 0;
    mIsFlyerStarted = 0;
    mAddedFallerCount = 0;
    mLevel = 0;
    mFreezeTimer = 0;
    mHasAddedFirstShot = 0;
    SetLatestValueAndBeatBestIfLive(0);
    ClearTargets();
    ClearScrollActive();
    ResetScroll();
}

void ShotScene::AddShotAfterDelay() {
    s32 shotIndex;
    if (mShotDelayTimer == 0) {
        return;
    }
    mShotDelayTimer--;
    if ((s16) mShotDelayTimer > 0) {
        return;
    }
    mShotDelayTimer = 0;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mShots[shotIndex].mIsActive == 0) {
            mShots[shotIndex].mIsActive = 1;
            mShots[shotIndex].mIsShown = 1;
            mShots[shotIndex].mState = DRAG_SHOT_STATE_UNTIL_GRABBED;
            mShots[shotIndex].mAcceleration = 0;
            mShots[shotIndex].mPosX = 0x80000;
            mShots[shotIndex].mPosY = 0x28000;
            mShots[shotIndex].mGrabOffsetX = 0;
            mShots[shotIndex].mGrabOffsetY = 0;
            mShots[shotIndex].mSentAwayCount = 0;
            mShots[shotIndex].mVelocityX = 0;
            mShots[shotIndex].mVelocityY = 0;
            mShots[shotIndex].mTimer = 0;
            mShots[shotIndex].mPlayingSoundId = 0;
            mShots[shotIndex].mDragDistance = 4;
            mLineShotNumber = shotIndex + 1;
            if (mHasAddedFirstShot == 0) {
                mHasAddedFirstShot++;
                return;
            }
            StartSound2(NCS_SE_MGM_BOMB_LOAD_BALL);
            return;
        }
    }
}

void ShotScene::ClearShotActiveAndShown(s32 shotIndex) {
    mShots[shotIndex].mIsActive = 0;
    mShots[shotIndex].mIsShown = 0;
}

void ShotScene::AdvanceShotAlongAngleThenClear(s32 shotIndex) {
    s16 sineValue;
    mShots[shotIndex].mSpeed += mShots[shotIndex].mAcceleration;
    mShots[shotIndex].mAcceleration += 16;
    mShots[shotIndex].mPosX += (s32) ((s64) FX_CosIdx(mShots[shotIndex].mAngle) * 0x800 + 0x800 >> 12);
    sineValue = FX_SinIdx(mShots[shotIndex].mAngle);
    mShots[shotIndex].mPosY += MUL_FIXED12_ROUNDED(mShots[shotIndex].mSpeed, sineValue);
    if (mShots[shotIndex].mTimer != 0) {
        mShots[shotIndex].mTimer--;
        if ((s16) mShots[shotIndex].mTimer < 0) {
            mShots[shotIndex].mTimer = 0;
        }
    } else {
        mShots[shotIndex].mState = DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN;
    }
}

void ShotScene::AdvanceShotFlight(s32 shotIndex) {
    s32 row;
    s32 column;
    s32 velocityYBefore;
    mShots[shotIndex].mPosX += mShots[shotIndex].mVelocityX;
    mShots[shotIndex].mPosY += mShots[shotIndex].mVelocityY;
    mShots[shotIndex].mAcceleration += 16;
    velocityYBefore = mShots[shotIndex].mVelocityY;
    mShots[shotIndex].mVelocityY = velocityYBefore + mShots[shotIndex].mAcceleration;
    if (mShots[shotIndex].mVelocityY >= 0x8000) {
        mShots[shotIndex].mVelocityY = 0x8000;
    }
    mShots[shotIndex].mAngle =
        ComputeAngleFromComponents(mShots[shotIndex].mVelocityY >> 12, mShots[shotIndex].mVelocityX >> 12);
    if (velocityYBefore < 0) {
        if (mShots[shotIndex].mVelocityY >= 0) {
            mShots[shotIndex].mTimer = 64;
        }
    }
    if (mShots[shotIndex].mTimer != 0) {
        mShots[shotIndex].mTimer--;
        if ((s16) mShots[shotIndex].mTimer <= 0) {
            mShots[shotIndex].mState = DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN;
        }
    }
    column = mShots[shotIndex].mPosX >> 12;
    row = mShots[shotIndex].mPosY >> 12;
    if (row <= -288) {
        mShots[shotIndex].mState = DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN;
    }
    if (row >= 208) {
        mShots[shotIndex].mState = DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN;
    }
    if (column >= 320 || column <= -64) {
        mShots[shotIndex].mState = DRAG_SHOT_STATE_CLEAR_ACTIVE_AND_SHOWN;
    }
    ClearLineShotIfNearFixedPoint();
    if (mLineShotNumber != 0) {
        DrawLinesToShot();
    }
}

void ShotScene::AdvanceShotDragThenLaunch(s32 shotIndex) {
    u8 pointerIndex;
    s32 offsetX;
    s32 launchColumnDelta;
    s32 previousDragDistance;
    s32 dragDistance;
    s32 offsetY;
    s32 launchRowDelta;
    pointerIndex = gTouchRecordIndex;
    if (gTouchRecords[pointerIndex].mDown != 0) {
        s32 x = gTouchRecords[gTouchRecordIndex].mX;
        s32 y = gTouchRecords[gTouchRecordIndex].mY;
        x = mShots[shotIndex].mGrabOffsetX + (x << 12);
        mShots[shotIndex].mPosX = x;
        y = mShots[shotIndex].mGrabOffsetY + (y << 12);
        mShots[shotIndex].mPosY = y;
        x = mShots[shotIndex].mPosX >> 12;
        y = mShots[shotIndex].mPosY >> 12;
        if (x >= 248) {
            mShots[shotIndex].mPosX = 0xf8000;
        }
        if (x <= 8) {
            mShots[shotIndex].mPosX = 0x8000;
        }
        if (y >= 184) {
            mShots[shotIndex].mPosY = 0xb8000;
        }
        if (y <= 8) {
            mShots[shotIndex].mPosY = 0x8000;
        }
        offsetX = (mShots[shotIndex].mPosX >> 12) - GetTouchRecordXForShot(gTouchRecordIndex);
        offsetY = (mShots[shotIndex].mPosY >> 12) - GetTouchRecordYForShot(gTouchRecordIndex);
        mShots[shotIndex].mGrabOffsetX = offsetX << 12;
        mShots[shotIndex].mGrabOffsetY = offsetY << 12;
        offsetY = 128 - (mShots[shotIndex].mPosX >> 12);
        offsetX = 32 - (mShots[shotIndex].mPosY >> 12);
        dragDistance = ComputeSquareRoot(offsetY * offsetY + offsetX * offsetX);
        previousDragDistance = mShots[shotIndex].mDragDistance;
        mShots[shotIndex].mDragDistance = dragDistance;
        if (dragDistance > previousDragDistance) {
            if (dragDistance > previousDragDistance + 10) {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x122, 0);
            } else {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x123, 0);
            }
        }
    } else {
        s32 launchDistance;
        s32 squaredDistance;
        mShots[shotIndex].mState = DRAG_SHOT_STATE_FLIGHT;
        launchColumnDelta = 128 - (mShots[shotIndex].mPosX >> 12);
        launchRowDelta = 32 - (mShots[shotIndex].mPosY >> 12);
        squaredDistance = launchColumnDelta * launchColumnDelta + launchRowDelta * launchRowDelta;
        launchDistance = ComputeSquareRoot(squaredDistance);
        if (launchDistance >= 16) {
            mShots[shotIndex].mAngle = ComputeAngleFromComponents(launchRowDelta, launchColumnDelta);
            mShots[shotIndex].mSpeed = ComputeSquareRoot(squaredDistance) << 8;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            if (mShots[shotIndex].mSpeed >= 0xa000) {
                mShots[shotIndex].mSpeed = 0xa000;
            }
            mShotDelayTimer = mShots[shotIndex].mSpeed >> 10;
            if (mShotDelayTimer == 0) {
                mShotDelayTimer = 1;
            }
            mUnk_3af1 = 0;
            mShots[shotIndex].mVelocityX =
                ComputeFixed12ProductForSineTable(LookupCosine(mShots[shotIndex].mAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mVelocityY =
                ComputeFixed12ProductForSineTable(LookupSine(mShots[shotIndex].mAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mTimer = 0;
            if (launchDistance >= 64) {
                StartSound2(NCS_SE_MGM_PCH_BALL2);
            } else {
                StartSound2(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            mShots[shotIndex].mPosX = 0x80000;
            mShots[shotIndex].mPosY = 0x28000;
            mShots[shotIndex].mState = DRAG_SHOT_STATE_UNTIL_GRABBED;
        }
    }
    DrawLinesToShot();
}

void ShotScene::AdvanceShotUntilGrabbed(s32 shotIndex) {
    u8 pointerIndex;
    BOOL isPointerDown;
    pointerIndex = gTouchRecordIndex;
    isPointerDown = FALSE;
    if (gTouchRecords[pointerIndex].mDown != 0) {
        isPointerDown = gTouchRecords[pointerIndex].mDownChanged != 0;
    }
    if (isPointerDown != 0) {
        s32 grabColumnOffset = (mShots[shotIndex].mPosX >> 12) - gTouchRecords[pointerIndex].mX;
        s32 grabRowOffset = (mShots[shotIndex].mPosY >> 12) - gTouchRecords[pointerIndex].mY;
        mShots[shotIndex].mState = DRAG_SHOT_STATE_DRAG_THEN_LAUNCH;
        mShots[shotIndex].mGrabOffsetX = grabColumnOffset << 12;
        mShots[shotIndex].mGrabOffsetY = grabRowOffset << 12;
        mShots[shotIndex].mSentAwayCount = 0;
    }
    DrawLinesToShot();
}

void ShotScene::IncrementIfZero() {
    if (mUnk_3af2 == 0) {
        mUnk_3af2++;
    }
}

void ShotScene::AdvanceShots() {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mShots[shotIndex].mIsActive != 0) {
            (this->*gShotStateAdvanceFuncs[mShots[shotIndex].mState])(shotIndex);
        }
    }
}

void ShotScene::DrawShots() {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mShots[shotIndex].mIsShown != 0) {
            DrawScaledEntryByRow(gShotOamEntry, mShots[shotIndex].mPosX >> 12, mShots[shotIndex].mPosY >> 12, -1, -1,
                                 0x1000, 0);
        }
    }
}

void ShotScene::ClearAllShots() {
    s32 shotIndex;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        mShots[shotIndex].mIsActive = 0;
        mShots[shotIndex].mIsShown = 0;
    }
}

void ShotScene::AdvanceFallerTimerAndAddFaller() {
    s32 fallerIndex;
    s32 addedCountRemainder;
    u32 offsetRandom;
    u32 columnRandom;
    s32 sideEntryIndex;
    s32 tensCount;
    s32 levelGroup;
    u32 timerRandom;
    if (mFallerTimer != 0) {
        mFallerTimer--;
        if ((s16) mFallerTimer < 0) {
            mFallerTimer = 0;
        }
        return;
    }
    mFallerTimer = 80;
    for (fallerIndex = 0; fallerIndex < 30; fallerIndex++) {
        if (mFallers[fallerIndex].mIsActive == 0) {
            mFallers[fallerIndex].mIsActive = 1;
            offsetRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            columnRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            mFallers[fallerIndex].mPosX =
                gFallerColumnX[(columnRandom >> 16 & 0x7fff) * 5 >> 15] + ((offsetRandom >> 16 & 0x7fff) * 4 >> 15) * 8
                << 12;
            mFallers[fallerIndex].mPosY = -0x100000;
            mFallers[fallerIndex].mVelocityX = 0;
            mFallers[fallerIndex].mVelocityY = 0;
            mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_TIMER_THEN_START_FALL;
            mFallers[fallerIndex].mHasStarted = 0;
            timerRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16;
            mFallers[fallerIndex].mTimer = ((timerRandom & 0x7fff) * 8 >> 15) * 16;
            mFallers[fallerIndex].mAngle = 0;
            mFallers[fallerIndex].mPlayingSoundId = 0;
            mFallers[fallerIndex].mLevel = mLevel;
            mAddedFallerCount++;
            if (mLevel != 0) {
                sideEntryIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15;
                levelGroup = mLevel >> 1;
                if (levelGroup >= 4) {
                    levelGroup = 4;
                }
                if (gSideEntryFlagsByLevel[sideEntryIndex + levelGroup * 4] != 0) {
                    if ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15 != 0) {
                        mFallers[fallerIndex].mPosX = 0x100000;
                        mFallers[fallerIndex].mMoveAngle =
                            0xc000 -
                            (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 12 >> 15) + 1
                             << 9);
                    } else {
                        mFallers[fallerIndex].mPosX = 0;
                        mFallers[fallerIndex].mMoveAngle =
                            0xc000 +
                            (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 12 >> 15) + 1
                             << 9);
                    }
                    mFallers[fallerIndex].mDrawOffsetLength = 0;
                    mFallers[fallerIndex].mDrawOffsetX = 0;
                    mFallers[fallerIndex].mDrawOffsetY = 0;
                    mFallers[fallerIndex].mAngle = mFallers[fallerIndex].mMoveAngle - 0x4000;
                    mFallers[fallerIndex].mPosY = -0x60000;
                    mFallers[fallerIndex].mVelocityX =
                        ((s64) FX_CosIdx(mFallers[fallerIndex].mMoveAngle) * 0xe80 + 0x800 >> 12);
                    mFallers[fallerIndex].mVelocityY =
                        ((s64) FX_SinIdx(mFallers[fallerIndex].mMoveAngle) * 0xe80 + 0x800 >> 12);
                    mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_ACCELERATING_FALL;
                    mFallers[fallerIndex].mIsShown = 1;
                    mFallers[fallerIndex].mImageIndex = 0;
                    mFallers[fallerIndex].mScale = 0x1000;
                    mFallers[fallerIndex].mTimer = 16;
                }
            }
            break;
        }
    }

    addedCountRemainder = mAddedFallerCount;
    tensCount = 0;
    while (addedCountRemainder >= 10) {
        addedCountRemainder -= 10;
        tensCount++;
    }

    if (tensCount != 0) {
        if (addedCountRemainder == 0) {
            mLevel++;
        }
    }
    if (mLevel > 40) {
        mLevel = 39;
    }
    mFallerTimer -= mLevel << 2;
    if ((s16) mFallerTimer <= 32) {
        mFallerTimer = 32;
    }
}

void ShotScene::SendFallerAwayIfNearShot(s32 fallerIndex) {
    s32 shotIndex;
    s32 deltaRow;
    s32 deltaColumn;
    s32 sentAwayIndex;
    s32 sineValue;
    s16 cosineValue;
    s64 deltaColumnWide;
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mShots[shotIndex].mIsActive != 0 && mShots[shotIndex].mState >= DRAG_SHOT_STATE_FLIGHT) {
            deltaColumn = mFallers[fallerIndex].mPosX - mShots[shotIndex].mPosX >> 12;
            deltaColumnWide = (s64) deltaColumn;
            if (ComputeSquareRoot((s64) (deltaRow = mFallers[fallerIndex].mPosY - mShots[shotIndex].mPosY >> 12) *
                                      deltaRow +
                                  deltaColumnWide * deltaColumn) <= 24) {
                mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_SPINNING_AWAY;
                mFallers[fallerIndex].mAngle = mShots[shotIndex].mAngle;
                mFallers[fallerIndex].mVelocityX =
                    ((s64) FX_CosIdx(mFallers[fallerIndex].mAngle) * 0x2000 + 0x800 >> 12);
                mFallers[fallerIndex].mVelocityY =
                    ((s64) FX_SinIdx(mFallers[fallerIndex].mAngle) * 0x2000 + 0x800 >> 12);
                mFallers[fallerIndex].mDrawOffsetLength = 0;
                cosineValue = FX_CosIdx(mFallers[fallerIndex].mAngle);
                mFallers[fallerIndex].mDrawOffsetX =
                    ((s64) mFallers[fallerIndex].mDrawOffsetLength * cosineValue + 0x800 >> 12);
                sineValue = FX_SinIdx(mFallers[fallerIndex].mAngle);
                mFallers[fallerIndex].mDrawOffsetY =
                    ((s64) mFallers[fallerIndex].mDrawOffsetLength * sineValue + 0x800 >> 12);
                sentAwayIndex = mShots[shotIndex].mSentAwayCount;
                if (sentAwayIndex >= 5) {
                    sentAwayIndex = 5;
                }
                StartSoundWithPanFromFixedX(gSoundIdBySentAwayCount[sentAwayIndex], mFallers[fallerIndex].mPosX);
                AddBurst(mFallers[fallerIndex].mPosX, mFallers[fallerIndex].mPosY, BURST_ENTRY_KIND_ALTERNATE_IMAGES,
                         gScoreBySentAwayCount[sentAwayIndex], 0);
                mShots[shotIndex].mSentAwayCount++;
                return;
            }
        }
    }
}

void ShotScene::AdvanceFallers() {
    for (s32 fallerIndex = 0; fallerIndex < 30; fallerIndex++) {
        if (mFallers[fallerIndex].mIsActive != 0) {
            (this->*gFallerStateAdvanceFuncs[mFallers[fallerIndex].mState])(fallerIndex);
        }
    }
}

void ShotScene::AdvanceFallerTimerThenStartFall(s32 fallerIndex) {
    if (mFallers[fallerIndex].mTimer != 0) {
        mFallers[fallerIndex].mTimer--;
        return;
    }
    mFallers[fallerIndex].mState =
        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) + 1;
    mFallers[fallerIndex].mHasStarted = 0;
    mFallers[fallerIndex].mIsShown = 1;
    mFallers[fallerIndex].mImageIndex = 0;
    mFallers[fallerIndex].mAngle = 0;
    mFallers[fallerIndex].mDrawOffsetLength = 0;
    mFallers[fallerIndex].mDrawOffsetX = 0;
    mFallers[fallerIndex].mDrawOffsetY = 0;
    mFallers[fallerIndex].mScale = 0x1000;
    mFallers[fallerIndex].mIsEnterSoundDone = 0;
}

void ShotScene::AdvanceFallerStraightFall(s32 fallerIndex) {
    if (mFallers[fallerIndex].mHasStarted == 0) {
        mFallers[fallerIndex].mHasStarted++;
        if (mLevel > 12) {
            mFallers[fallerIndex].mVelocityY =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 128 + 0xb80 +
                (mLevel - 12) * 128;
        } else {
            mFallers[fallerIndex].mVelocityY =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 128 + 0x400 +
                mLevel * 160;
        }
    } else {
        mFallers[fallerIndex].mPosY += mFallers[fallerIndex].mVelocityY;
    }
    StartFallerEnterSound(fallerIndex);
    SendFallerAwayIfNearShot(fallerIndex);
    RemoveFallerAndBurstIfNearTarget(fallerIndex);
    RemoveFallerIfOutOfBounds(fallerIndex);
    AimFallerAtRandomTarget(fallerIndex);
}

void ShotScene::AdvanceFallerSidewaysFall(s32 fallerIndex) {
    StartFallerEnterSound(fallerIndex);
    if (mFallers[fallerIndex].mHasStarted == 0) {
        mFallers[fallerIndex].mHasStarted++;
        if (mLevel > 12) {
            mFallers[fallerIndex].mVelocityY =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 128 + 0xb80 +
                (mLevel - 12) * 128;
        } else {
            mFallers[fallerIndex].mVelocityY =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 128 + 0x400 +
                mLevel * 160;
        }
        if ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) {
            mFallers[fallerIndex].mVelocityX = mLevel * 128 + 0x600;
            mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X;
        } else {
            mFallers[fallerIndex].mVelocityX = -(mLevel * 128 + 0x600);
            mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X;
        }
        mFallers[fallerIndex].mTimer =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) * 8 + 32;
    } else {
        mFallers[fallerIndex].mPosY += mFallers[fallerIndex].mVelocityY;
        mFallers[fallerIndex].mPosX += mFallers[fallerIndex].mVelocityX;
        s32 column = mFallers[fallerIndex].mPosX >> 12;
        if (column > 240) {
            mFallers[fallerIndex].mVelocityX = -mFallers[fallerIndex].mVelocityX;
            if (mFallers[fallerIndex].mStep != FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X) {
                if (mFallers[fallerIndex].mStep == FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X) {
                    mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_ACCELERATE_NEGATIVE_X;
                } else {
                    mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X;
                }
            }
            mFallers[fallerIndex].mPosX = 0xf0000;
        }
        if (column < 16) {
            mFallers[fallerIndex].mVelocityX = -mFallers[fallerIndex].mVelocityX;
            if (mFallers[fallerIndex].mStep != FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X) {
                if (mFallers[fallerIndex].mStep == FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X) {
                    mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_ACCELERATE_NEGATIVE_X;
                } else {
                    mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X;
                }
            }
            mFallers[fallerIndex].mPosX = 0x10000;
        }
        SendFallerAwayIfNearShot(fallerIndex);
        RemoveFallerAndBurstIfNearTarget(fallerIndex);
        RemoveFallerIfOutOfBounds(fallerIndex);
        if (mFallers[fallerIndex].mTimer != 0) {
            mFallers[fallerIndex].mTimer--;
            if (mFallers[fallerIndex].mVelocityX > 0) {
                mFallers[fallerIndex].mAngle -= 128;
                if ((s16) mFallers[fallerIndex].mAngle <= -0x1800) {
                    mFallers[fallerIndex].mAngle = 0xe800;
                }
            } else if (mFallers[fallerIndex].mVelocityX < 0) {
                mFallers[fallerIndex].mAngle += 128;
                if ((s16) mFallers[fallerIndex].mAngle >= 0x1800) {
                    mFallers[fallerIndex].mAngle = 0x1800;
                }
            }
            if ((s16) mFallers[fallerIndex].mTimer < 0) {
                mFallers[fallerIndex].mTimer = 0;
            }
            return;
        }
        if (mFallers[fallerIndex].mStep == FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X) {
            if (mFallers[fallerIndex].mVelocityX > 0) {
                mFallers[fallerIndex].mVelocityX -= 32;
                mFallers[fallerIndex].mAngle += 128;
                if ((s16) mFallers[fallerIndex].mAngle >= 0) {
                    mFallers[fallerIndex].mAngle = 0;
                }
                if (mFallers[fallerIndex].mVelocityX <= 0) {
                    mFallers[fallerIndex].mStep =
                        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) + 1;
                    mFallers[fallerIndex].mTimer =
                        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) * 4;
                    mFallers[fallerIndex].mAngle = 0;
                }
            } else if (mFallers[fallerIndex].mVelocityX < 0) {
                mFallers[fallerIndex].mVelocityX += 32;
                mFallers[fallerIndex].mAngle -= 128;
                if ((s16) mFallers[fallerIndex].mAngle < 0) {
                    mFallers[fallerIndex].mAngle = 0;
                }
                if (mFallers[fallerIndex].mVelocityX >= 0) {
                    mFallers[fallerIndex].mStep =
                        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15) + 1;
                    mFallers[fallerIndex].mTimer =
                        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15) * 4;
                    mFallers[fallerIndex].mAngle = 0;
                }
            }
        } else if (mFallers[fallerIndex].mStep == FALLER_ENTRY_STEP_ACCELERATE_POSITIVE_X) {
            mFallers[fallerIndex].mVelocityX += 32;
            mFallers[fallerIndex].mAngle -= 128;
            if ((s16) mFallers[fallerIndex].mAngle <= -0x1800) {
                mFallers[fallerIndex].mAngle = 0xe800;
            }
            if (mFallers[fallerIndex].mVelocityX >= mLevel * 128 + 0x600) {
                mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X;
                mFallers[fallerIndex].mVelocityX = mLevel * 128 + 0x600;
                mFallers[fallerIndex].mTimer =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) * 8 + 16;
            }
        } else {
            mFallers[fallerIndex].mVelocityX -= 32;
            mFallers[fallerIndex].mAngle += 128;
            if ((s16) mFallers[fallerIndex].mAngle >= 0x1800) {
                mFallers[fallerIndex].mAngle = 0x1800;
            }
            if (mFallers[fallerIndex].mVelocityX <= -(mLevel * 128 + 0x600)) {
                mFallers[fallerIndex].mStep = FALLER_ENTRY_STEP_TO_ZERO_VELOCITY_X;
                mFallers[fallerIndex].mVelocityX = -(mLevel * 128 + 0x600);
                mFallers[fallerIndex].mTimer =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) * 8 + 16;
            }
        }
    }
    AimFallerAtRandomTarget(fallerIndex);
}

void ShotScene::AdvanceFallerAcceleratingFall(s32 fallerIndex) {
    s32 velocityYLimit;
    if (mFallers[fallerIndex].mTimer != 0) {
        mFallers[fallerIndex].mTimer--;
        if (mFallers[fallerIndex].mTimer == 0) {
            StartSoundWithPanFromFixedX(NCS_SE_MGM_BOMB_APPEAR2, mFallers[fallerIndex].mPosX);
        }
    }
    mFallers[fallerIndex].mPosX += mFallers[fallerIndex].mVelocityX;
    mFallers[fallerIndex].mPosY += mFallers[fallerIndex].mVelocityY;
    if (mLevel > 12) {
        velocityYLimit = (mLevel - 12) * 128 + 0xd80;
    } else {
        velocityYLimit = mLevel * 160 + 0x600;
    }
    if (mFallers[fallerIndex].mVelocityY <= velocityYLimit) {
        mFallers[fallerIndex].mVelocityY += mLevel * 4 + 8;
    }
    SendFallerAwayIfNearShot(fallerIndex);
    RemoveFallerAndBurstIfNearTarget(fallerIndex);
    RemoveFallerIfOutOfBounds(fallerIndex);
    mFallers[fallerIndex].mMoveAngle =
        ComputeAngleFromComponents(mFallers[fallerIndex].mVelocityY, mFallers[fallerIndex].mVelocityX);
    mFallers[fallerIndex].mAngle = mFallers[fallerIndex].mMoveAngle - 0x4000;
    AimFallerAtRandomTarget(fallerIndex);
}

void ShotScene::AdvanceFallerAngleTowardMoveAngle(s32 fallerIndex) {
    u16 currentAngle;
    u16 targetAngle;
    mFallers[fallerIndex].mPosX += mFallers[fallerIndex].mVelocityX;
    mFallers[fallerIndex].mPosY += mFallers[fallerIndex].mVelocityY;
    targetAngle = mFallers[fallerIndex].mMoveAngle - 0x4000;
    if ((s16) (currentAngle = mFallers[fallerIndex].mAngle) > (s16) targetAngle) {
        mFallers[fallerIndex].mAngle = currentAngle - 0x100;
        if ((s16) mFallers[fallerIndex].mAngle <= (s16) targetAngle) {
            mFallers[fallerIndex].mAngle = targetAngle;
        }
    } else if ((s16) currentAngle < (s16) targetAngle) {
        mFallers[fallerIndex].mAngle = currentAngle + 0x100;
        if ((s16) mFallers[fallerIndex].mAngle >= (s16) targetAngle) {
            mFallers[fallerIndex].mAngle = targetAngle;
        }
    }
    SendFallerAwayIfNearShot(fallerIndex);
    RemoveFallerAndBurstIfNearTarget(fallerIndex);
    RemoveFallerIfOutOfBounds(fallerIndex);
}

void ShotScene::AdvanceFallerSpinningAway(s32 fallerIndex) {
    s32 drawColumn;
    s32 drawRow;
    s32 outOfBoundsCount;
    s32 offsetValue;
    s32 cosineIndex;
    s16 sineValue;
    mFallers[fallerIndex].mPosX += mFallers[fallerIndex].mVelocityX;
    mFallers[fallerIndex].mPosY += mFallers[fallerIndex].mVelocityY;
    mFallers[fallerIndex].mAngle += 0x800;
    if (mFallers[fallerIndex].mDrawOffsetLength <= 0x30000) {
        mFallers[fallerIndex].mDrawOffsetLength += 0x800;
    }
    cosineIndex = (mFallers[fallerIndex].mAngle >> 4) * 2;
    cosineIndex += 1;
    offsetValue = ((s64) FX_SinCosTable_[cosineIndex] * mFallers[fallerIndex].mDrawOffsetLength + 0x800 >> 12);
    mFallers[fallerIndex].mDrawOffsetX = offsetValue;
    sineValue = FX_SinIdx(mFallers[fallerIndex].mAngle);
    offsetValue = ((s64) sineValue * mFallers[fallerIndex].mDrawOffsetLength + 0x800 >> 12);
    mFallers[fallerIndex].mDrawOffsetY = offsetValue;
    drawColumn = mFallers[fallerIndex].mPosX + mFallers[fallerIndex].mDrawOffsetX >> 12;
    drawRow = mFallers[fallerIndex].mPosY + mFallers[fallerIndex].mDrawOffsetY >> 12;
    mFallers[fallerIndex].mPlayingSoundId = StartOrRenewEntryId(mFallers[fallerIndex].mPlayingSoundId, 1, 0x12e, 0);
    outOfBoundsCount = 0;
    if (drawColumn >= 304 || drawColumn <= -48) {
        outOfBoundsCount++;
    }
    if (drawRow >= 240 || drawRow <= -272) {
        outOfBoundsCount++;
    }
    if (outOfBoundsCount != 0) {
        mFallers[fallerIndex].mIsActive = 0;
        mFallers[fallerIndex].mIsShown = 0;
    }
}

void ShotScene::AdvanceFallerTimerThenBurst(s32 fallerIndex) {
    if (mFallers[fallerIndex].mTimer != 0) {
        mFallers[fallerIndex].mTimer--;
        if (mFallers[fallerIndex].mTimer != 0) {
            return;
        }
        AddBurst(mFallers[fallerIndex].mPosX, mFallers[fallerIndex].mPosY, BURST_ENTRY_KIND_ALTERNATE_IMAGES,
                 gScoreBySentAwayCount[0], 0);
        StartSoundWithPanFromFixedX(NCS_SE_MGM_BAKUHATSU, mFallers[fallerIndex].mPosX);
    } else {
        mFallers[fallerIndex].mIsActive = 0;
        mFallers[fallerIndex].mIsShown = 0;
    }
}

void ShotScene::StartFallerEnterSound(s32 fallerIndex) {
    if (mFallers[fallerIndex].mIsEnterSoundDone != 0) {
        return;
    }
    if (mFallers[fallerIndex].mPosY >> 12 < -242) {
        return;
    }
    mFallers[fallerIndex].mIsEnterSoundDone++;
    StartSoundWithPanFromFixedX(NCS_SE_MGM_BOMB_APPEAR, mFallers[fallerIndex].mPosX);
}

void ShotScene::AimFallerAtRandomTarget(s32 fallerIndex) {
    s32 hasAliveTarget;
    s32 reducedSpeed;
    s32 targetIndex;
    s32 scaledLevel;
    s32 soundPan;
    s32 tableValue;
    s32 targetSlot;
    hasAliveTarget = 0;
    for (targetSlot = 0; targetSlot < 4; targetSlot++) {
        if (mTargets[targetSlot].mIsAlive != 0) {
            hasAliveTarget++;
            break;
        }
    }
    if (hasAliveTarget == 0) {
        return;
    }
    if (mFallers[fallerIndex].mPosY >> 12 < 0) {
        return;
    }
    s32 *velocityXPtr = &mFallers[fallerIndex].mVelocityX;
    s32 *velocityYPtr = &mFallers[fallerIndex].mVelocityY;
    reducedSpeed = ComputeSquareRoot((s64) *velocityXPtr * *velocityXPtr + (s64) *velocityYPtr * *velocityYPtr);
    reducedSpeed = reducedSpeed * 9 / 10;
    targetIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
    for (;;) {
        if (mTargets[targetIndex].mIsAlive != 0) {
            break;
        }
        targetIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
    }
    mFallers[fallerIndex].mMoveAngle =
        ComputeAngleFromComponents(mTargets[targetIndex].mPosY - mFallers[fallerIndex].mPosY >> 12,
                                   mTargets[targetIndex].mPosX - mFallers[fallerIndex].mPosX >> 12);
    tableValue = FX_CosIdx(mFallers[fallerIndex].mMoveAngle);
    mFallers[fallerIndex].mVelocityX = MUL_FIXED12_ROUNDED(tableValue, reducedSpeed);
    tableValue = FX_SinIdx(mFallers[fallerIndex].mMoveAngle);
    mFallers[fallerIndex].mVelocityY = MUL_FIXED12_ROUNDED(tableValue, reducedSpeed);
    scaledLevel = mFallers[fallerIndex].mLevel * 384 / 40;
    soundPan = ComputeSoundPanFromFixedX(mFallers[fallerIndex].mPosX);
    StartSoundAndSetupTracks(NCS_SE_MGM_BOMB_FALL, 6, 0, scaledLevel - 128, soundPan);
    mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_ANGLE_TO_MOVE_ANGLE;
    mFallers[fallerIndex].mTargetIndex = targetIndex;
}

void ShotScene::RemoveFallerAndBurstIfNearTarget(s32 fallerIndex) {
    if (mFallers[fallerIndex].mState == FALLER_ENTRY_STATE_SPINNING_AWAY) {
        return;
    }
    for (s32 targetIndex = 0; targetIndex < 4; targetIndex++) {
        if (mTargets[targetIndex].mIsAlive != 0) {
            s32 deltaColumn = mTargets[targetIndex].mPosX - mFallers[fallerIndex].mPosX >> 12;
            s32 deltaRow = mTargets[targetIndex].mPosY - mFallers[fallerIndex].mPosY >> 12;
            if (deltaColumn >= -16 && deltaColumn <= 24 && deltaRow >= -16 && deltaRow <= 24) {
                mFallers[fallerIndex].mIsActive = 0;
                mFallers[fallerIndex].mIsShown = 0;
                AddBurst(mTargets[targetIndex].mPosX, mTargets[targetIndex].mPosY, BURST_ENTRY_KIND_ALTERNATE_IMAGES, 0,
                         targetIndex + 1);
                StartMoversCycle(0);
                StartSoundWithPanFromFixedX(NCS_SE_MGM_KINO_DEAD, mFallers[fallerIndex].mPosX);
                return;
            }
        }
    }
}

void ShotScene::RemoveFallerIfOutOfBounds(s32 fallerIndex) {
    s32 column;
    s32 row;
    s32 outOfBoundsCount;
    if (mFallers[fallerIndex].mState == FALLER_ENTRY_STATE_SPINNING_AWAY) {
        return;
    }
    column = mFallers[fallerIndex].mPosX >> 12;
    row = mFallers[fallerIndex].mPosY >> 12;
    outOfBoundsCount = 0;
    if (row >= 208) {
        outOfBoundsCount++;
    }
    if (column >= 288 || column <= -32) {
        outOfBoundsCount++;
    }
    if (outOfBoundsCount != 0) {
        mFallers[fallerIndex].mIsActive = 0;
        mFallers[fallerIndex].mIsShown = 0;
    }
}

void ShotScene::DrawFallers() {
    for (s32 fallerIndex = 0; fallerIndex < 30; fallerIndex++) {
        if (mFallers[fallerIndex].mIsShown != 0) {
            s32 matrix[4];
            s32 imageIndex = mFallers[fallerIndex].mImageIndex;
            s32 drawColumn = (mFallers[fallerIndex].mPosX + mFallers[fallerIndex].mDrawOffsetX) >> 12;
            s32 drawRow = (mFallers[fallerIndex].mPosY + mFallers[fallerIndex].mDrawOffsetY) >> 12;
            WriteScaledRotationMatrix(matrix, mFallers[fallerIndex].mAngle, mFallers[fallerIndex].mScale);
            DrawMatrixEntryOnBothPaletteOnly(gFallerOamEntry[imageIndex], drawColumn, drawRow, -1, matrix);
        }
    }
}

void ShotScene::ResetMovers() {
    for (s32 i = 0; i < 2; i++) {
        mMovers[i].mIsActive = 1;
        mMovers[i].mIsShown = 0;
        mMovers[i].mState = MOVER_STATE_START_IN_RANDOM_DIRECTION;
        mMovers[i].mTurnPhase = 0;
        mMovers[i].mImageIndex = 0;
        mMovers[i].mImageShownFrames = 0;
        mMovers[i].mPosX = gMoverStartX[i] << 12;
        mMovers[i].mPosY = 0x68000;
        mMovers[i].mVelocityX = 0;
        mMovers[i].mUnk_0c = 0;
        mMovers[i].mStartedMovingRight = 0;
        mMovers[i].mCycleCount = 0;
    }
}

void ShotScene::AdvanceMovers() {
    for (s32 i = 0; i < 2; i++) {
        if (mMovers[i].mIsActive != 0) {
            (this->*gMoverStateAdvanceFuncs[mMovers[i].mState])(i);
        }
    }
}

void ShotScene::StartMoverInRandomDirection(s32 moverIndex) {
    s32 directionIndex;
    mMovers[moverIndex].mState =
        gMoverDirectionStates[directionIndex =
                                  (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15];
    mMovers[moverIndex].mTurnPhase = 0;
    if (mMovers[moverIndex].mState == MOVER_STATE_RIGHT_THEN_LEFT) {
        mMovers[moverIndex].mStartedMovingRight = 1;
        mMovers[moverIndex].mVelocityX = 0x1000;
    } else {
        mMovers[moverIndex].mStartedMovingRight = 0;
        mMovers[moverIndex].mVelocityX = -0x1000;
    }
    mMovers[moverIndex].mImageShownFrames = 0;
    mMovers[moverIndex].mSequenceIndex = 0;
    mMovers[moverIndex].mIsShown = 1;
}

void ShotScene::AdvanceMoverLeftThenRight(s32 moverIndex) {
    s32 column;
    if (mMovers[moverIndex].mTurnPhase != 0) {
        mMovers[moverIndex].mImageShownFrames++;
        if (mMovers[moverIndex].mImageShownFrames < 4) {
            return;
        }
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mSequenceIndex++;
        if (mMovers[moverIndex].mSequenceIndex >= 3) {
            mMovers[moverIndex].mSequenceIndex = 0;
            mMovers[moverIndex].mState = MOVER_STATE_RIGHT_THEN_LEFT;
            mMovers[moverIndex].mTurnPhase = 0;
            return;
        }
        mMovers[moverIndex].mImageIndex = gMoverLeftLimitImages[mMovers[moverIndex].mSequenceIndex];
        return;
    }
    mMovers[moverIndex].mImageShownFrames++;
    if (mMovers[moverIndex].mImageShownFrames >= 4) {
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mSequenceIndex++;
        if (mMovers[moverIndex].mSequenceIndex >= 6) {
            mMovers[moverIndex].mSequenceIndex = 0;
        }
        mMovers[moverIndex].mImageIndex = gMoverLeftImages[mMovers[moverIndex].mSequenceIndex];
    }
    mMovers[moverIndex].mPosX += mMovers[moverIndex].mVelocityX;
    column = mMovers[moverIndex].mPosX >> 12;
    if (column <= gMoverLeftLimits[moverIndex + 2]) {
        if (mMovers[moverIndex].mVelocityX <= -0x800) {
            mMovers[moverIndex].mVelocityX += 0x80;
        }
    } else {
        mMovers[moverIndex].mVelocityX -= 0x80;
    }
    if (column > gMoverLeftLimits[moverIndex]) {
        return;
    }
    mMovers[moverIndex].mPosX = gMoverLeftLimits[moverIndex] << 12;
    mMovers[moverIndex].mVelocityX = 0x1000;
    mMovers[moverIndex].mTurnPhase++;
    mMovers[moverIndex].mImageShownFrames = 0;
    mMovers[moverIndex].mSequenceIndex = 0;
    mMovers[moverIndex].mImageIndex = gMoverLeftLimitImages[0];
}

void ShotScene::AdvanceMoverRightThenLeft(s32 moverIndex) {
    s32 column;
    if (mMovers[moverIndex].mTurnPhase != 0) {
        mMovers[moverIndex].mImageShownFrames++;
        if (mMovers[moverIndex].mImageShownFrames < 4) {
            return;
        }
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mSequenceIndex++;
        if (mMovers[moverIndex].mSequenceIndex >= 3) {
            mMovers[moverIndex].mSequenceIndex = 0;
            mMovers[moverIndex].mState = MOVER_STATE_LEFT_THEN_RIGHT;
            mMovers[moverIndex].mTurnPhase = 0;
            return;
        }
        mMovers[moverIndex].mImageIndex = gMoverRightLimitImages[mMovers[moverIndex].mSequenceIndex];
        return;
    }
    mMovers[moverIndex].mImageShownFrames++;
    if (mMovers[moverIndex].mImageShownFrames >= 4) {
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mSequenceIndex++;
        if (mMovers[moverIndex].mSequenceIndex >= 6) {
            mMovers[moverIndex].mSequenceIndex = 0;
        }
        mMovers[moverIndex].mImageIndex = gMoverRightImages[mMovers[moverIndex].mSequenceIndex];
    }
    mMovers[moverIndex].mPosX += mMovers[moverIndex].mVelocityX;
    column = mMovers[moverIndex].mPosX >> 12;
    if (column >= gMoverRightLimits[moverIndex + 2]) {
        if (mMovers[moverIndex].mVelocityX >= 0x800) {
            mMovers[moverIndex].mVelocityX -= 0x80;
        }
    } else {
        mMovers[moverIndex].mVelocityX += 0x80;
    }
    if (column < gMoverRightLimits[moverIndex]) {
        return;
    }
    mMovers[moverIndex].mPosX = gMoverRightLimits[moverIndex] << 12;
    mMovers[moverIndex].mVelocityX = -0x1000;
    mMovers[moverIndex].mTurnPhase++;
    mMovers[moverIndex].mImageShownFrames = 0;
    mMovers[moverIndex].mSequenceIndex = 0;
    mMovers[moverIndex].mImageIndex = gMoverRightLimitImages[0];
}

void ShotScene::AdvanceMoverCycleThenRestart(s32 moverIndex) {
    mMovers[moverIndex].mImageShownFrames++;
    if (mMovers[moverIndex].mImageShownFrames >= gMoverCycleFrameCounts[mMovers[moverIndex].mSequenceIndex]) {
        mMovers[moverIndex].mImageShownFrames = 0;
        mMovers[moverIndex].mSequenceIndex++;
        if (mMovers[moverIndex].mSequenceIndex >= 8) {
            mMovers[moverIndex].mSequenceIndex = 0;
            mMovers[moverIndex].mCycleCount++;
        }
        mMovers[moverIndex].mImageIndex = gMoverCycleImages[mMovers[moverIndex].mSequenceIndex];
    }
    if (mMovers[moverIndex].mIsEndless != 0) {
        mMovers[moverIndex].mCycleCount = 0;
        return;
    }
    if (mMovers[moverIndex].mCycleCount >= MOVER_CYCLE_COUNT_LIMIT) {
        mMovers[moverIndex].mState = MOVER_STATE_START_IN_RANDOM_DIRECTION;
        mMovers[moverIndex].mCycleCount = 0;
    }
}

void ShotScene::StartMoversCycle(s32 isEndless) {
    for (s32 i = 0; i < 2; i++) {
        if (mMovers[i].mIsActive != 0) {
            mMovers[i].mState = MOVER_STATE_CYCLE_THEN_RESTART;
            mMovers[i].mCycleCount = 0;
            mMovers[i].mIsEndless = isEndless;
        }
    }
}

void ShotScene::DrawMovers() {
    s32 moverIndex;
    for (moverIndex = 0; moverIndex < 2; moverIndex++) {
        if (mMovers[moverIndex].mIsShown != 0) {
            DrawEntriesOnBoth(gMoverRunnerImages[mMovers[moverIndex].mImageIndex], mMovers[moverIndex].mPosX >> 12,
                              mMovers[moverIndex].mPosY >> 12, -1, 2);
        }
    }
}

void ShotScene::DrawLinesToShot() {
    s32 shotIndex;
    s32 bandIndex;
    s32 cursorColumn;
    s32 endColumn;
    s32 shotRow;
    s32 endRow;
    s32 cursorRow;
    s32 deltaColumn;
    s32 absDeltaColumn;
    s32 deltaRow;
    s32 absDeltaRow;
    if (mLineShotNumber == 0) {
        return;
    }
    shotIndex = mLineShotNumber - 1;
    if (mShots[shotIndex].mPosX != mShots[shotIndex].mPrevPosX ||
        mShots[shotIndex].mPosY != mShots[shotIndex].mPrevPosY) {
        MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
        for (bandIndex = 0; bandIndex < 2; bandIndex++) {
            if (bandIndex == 0) {
                cursorColumn = 108;
                cursorRow = 34;
                endColumn = mShots[shotIndex].mPosX >> 12;
                shotRow = mShots[shotIndex].mPosY >> 12;
                if (shotRow >= 34) {
                    endRow = shotRow + 4;
                } else {
                    endRow = shotRow - 4;
                }
                endColumn -= 4;
            } else {
                cursorColumn = 148;
                cursorRow = 34;
                shotRow = mShots[shotIndex].mPosY >> 12;
                endColumn = mShots[shotIndex].mPosX >> 12;
                if (shotRow >= 34) {
                    endRow = shotRow + 4;
                } else {
                    endRow = shotRow - 4;
                }
                endColumn += 4;
            }
            deltaColumn = endColumn - cursorColumn;
            absDeltaColumn = deltaColumn;
            if (deltaColumn < 0) {
                absDeltaColumn = -deltaColumn;
            }
            deltaRow = endRow - cursorRow;
            absDeltaRow = deltaRow;
            if (deltaRow < 0) {
                absDeltaRow = -deltaRow;
            }
            if (absDeltaColumn >= absDeltaRow) {
                mLineError = absDeltaColumn / 2;
                for (;;) {
                    if (deltaColumn == 0) {
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        break;
                    } else if (deltaColumn > 0) {
                        cursorColumn++;
                        mLineError += absDeltaRow;
                        if (mLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mLineError -= absDeltaColumn;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    } else {
                        cursorColumn--;
                        mLineError += absDeltaRow;
                        if (mLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mLineError -= absDeltaColumn;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    }
                }
            } else {
                mLineError = absDeltaRow / 2;
                for (;;) {
                    if (deltaRow == 0) {
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        break;
                    } else if (deltaRow > 0) {
                        cursorRow++;
                        mLineError += absDeltaColumn;
                        if (mLineError > absDeltaRow) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mLineError -= absDeltaRow;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        if (cursorRow == endRow) {
                            break;
                        }
                    } else {
                        cursorRow--;
                        mLineError += absDeltaColumn;
                        if (mLineError > absDeltaRow) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mLineError -= absDeltaRow;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, 2);
                        if (cursorRow == endRow) {
                            break;
                        }
                    }
                }
            }
        }
    }
    mShots[shotIndex].mPrevPosX = mShots[shotIndex].mPosX;
    mShots[shotIndex].mPrevPosY = mShots[shotIndex].mPosY;
}

void ShotScene::PlotBg2Block(s32 pixelColumn, s32 pixelRow, s32 colorIndex) {
    s32 i;
    s32 j;
    s32 rowByteOffset;
    s32 tileRowOffset;
    s32 centerColumn = pixelColumn;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            s32 plotRow = pixelRow - 1 + i;
            pixelColumn = centerColumn - 1 + j;
            rowByteOffset = (plotRow & 7) << 2;
            tileRowOffset = plotRow >> 3;
            tileRowOffset <<= 5;
            u8 *tilePtr = SUB_BG2_CHAR_U8() + ((tileRowOffset + (pixelColumn >> 3)) << 5);
            *(u32 *) (tilePtr + rowByteOffset) |= colorIndex << ((pixelColumn & 7) << 2);
        }
    }
}

void ShotScene::ClearLineShotIfNearFixedPoint() {
    s32 deltaColumn;
    s32 deltaRow;
    if (mLineShotNumber == 0) {
        return;
    }
    deltaColumn = 128 - (mShots[mLineShotNumber - 1].mPosX >> 12);
    deltaRow = 32 - (mShots[mLineShotNumber - 1].mPosY >> 12);
    if (deltaColumn < -6 || deltaColumn > 6 || deltaRow < -6 || deltaRow > 6) {
        return;
    }
    if (mShots[mLineShotNumber - 1].mState != DRAG_SHOT_STATE_FLIGHT) {
        return;
    }
    mLineShotNumber = 0;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
}

void ShotScene::AddScorePopupAndAddToScore(s32 burstIndex, u16 score) {
    s32 popupIndex;
    for (popupIndex = 29; popupIndex >= 0; popupIndex--) {
        if (mScorePopups[popupIndex].mTimer == 0) {
            mScorePopups[popupIndex].mPosX = mBursts[burstIndex].mPosX;
            mScorePopups[popupIndex].mPosY = mBursts[burstIndex].mPosY;
            mScorePopups[popupIndex].mTimer = 48;
            mScorePopups[popupIndex].mScore = score;
            SetLatestValueAndBeatBestIfLive(mScorePopups[popupIndex].mScore + GetLatestValueIfLive());
            if ((u32) GetLatestValueIfLive() < 0xbb8) {
                return;
            }
            if (mIsEntryEnabled != 0) {
                mIsEntryEnabled = 0;
            }
            return;
        }
    }
}

void ShotScene::AdvanceScorePopups() {
    s32 popupIndex;
    for (popupIndex = 0; popupIndex < 30; popupIndex++) {
        if (mScorePopups[popupIndex].mTimer != 0) {
            mScorePopups[popupIndex].mTimer--;
            if ((s16) mScorePopups[popupIndex].mTimer < 0) {
                mScorePopups[popupIndex].mTimer = 0;
            }
        }
    }
}

void ShotScene::DrawScorePopups() {
    s32 popupIndex;
    for (popupIndex = 0; popupIndex < 30; popupIndex++) {
        if (mScorePopups[popupIndex].mTimer != 0) {
            DrawNumberUncapped(mScorePopups[popupIndex].mPosX >> 12, mScorePopups[popupIndex].mPosY >> 12,
                               mScorePopups[popupIndex].mScore, -1, -1, 0, 0);
        }
    }
}

void ShotScene::DrawTopValue() {
    DrawEntryAndNumber(GetTopValueIfLive());
}

void ShotScene::DrawLatestValue() {
    DrawNumberAndEntry(GetLatestValueIfLive(), 6);
}

void ShotScene::StartEndStateIfNoTargetAlive() {
    s32 hasAliveTarget;
    s32 targetIndex;
    hasAliveTarget = 0;
    for (targetIndex = 0; targetIndex < 4; targetIndex++) {
        if (mTargets[targetIndex].mIsAlive != 0) {
            hasAliveTarget++;
            break;
        }
    }
    if (hasAliveTarget != 0) {
        return;
    }
    mState = SHOT_SCENE_STATE_TIMER_THEN_START_STATE;
    mStateTimer = 0x40;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    mUnk_3af0 = 0;
    ClearAllShots();
    StartMoversCycle(1);
}

void ShotScene::AddBurst(s32 pointX, s32 pointY, s32 kind, s32 score, s32 targetNumber) {
    s32 burstIndex;
    for (burstIndex = 0; burstIndex < 30; burstIndex++) {
        if (mBursts[burstIndex].mIsActive == 0) {
            mBursts[burstIndex].mPosX = pointX;
            mBursts[burstIndex].mPosY = pointY;
            mBursts[burstIndex].mIsActive = 1;
            mBursts[burstIndex].mIsShown = 1;
            mBursts[burstIndex].mImageShownFrames = 0;
            mBursts[burstIndex].mImageIndex = 0;
            mBursts[burstIndex].mKind = kind;
            mBursts[burstIndex].mScore = score;
            mBursts[burstIndex].mTargetNumber = targetNumber;
            return;
        }
    }
}

void ShotScene::AdvanceBursts() {
    s32 burstIndex;
    s32 endImageIndex;
    s32 targetNumber;
    for (burstIndex = 0; burstIndex < 30; burstIndex++) {
        if (mBursts[burstIndex].mIsActive != 0) {
            mBursts[burstIndex].mImageShownFrames++;
            if (mBursts[burstIndex].mImageShownFrames >= 6) {
                mBursts[burstIndex].mImageShownFrames = 0;
                mBursts[burstIndex].mImageIndex++;
                endImageIndex = 3;
                if (mBursts[burstIndex].mKind == BURST_ENTRY_KIND_ALTERNATE_IMAGES) {
                    endImageIndex = 5;
                }
                targetNumber = mBursts[burstIndex].mTargetNumber;
                if (targetNumber != 0 && endImageIndex - 2 == mBursts[burstIndex].mImageIndex) {
                    mTargets[targetNumber - 1].mIsAlive = 0;
                    mTargets[targetNumber - 1].mImageIndex = 1;
                }
                if (mBursts[burstIndex].mImageIndex >= endImageIndex) {
                    mBursts[burstIndex].mIsShown = 0;
                    mBursts[burstIndex].mIsActive = 0;
                    if (mBursts[burstIndex].mScore != 0) {
                        AddScorePopupAndAddToScore(burstIndex, mBursts[burstIndex].mScore);
                    }
                }
            }
        }
    }
}

void ShotScene::DrawBursts() {
    s32 burstIndex;
    s32 drawHorizontal;
    s32 drawVertical;
    s32 imageIndex;
    for (burstIndex = 0; burstIndex < 30; burstIndex++) {
        if (mBursts[burstIndex].mIsShown != 0) {
            drawHorizontal = mBursts[burstIndex].mPosX >> 12;
            drawVertical = mBursts[burstIndex].mPosY >> 12;
            imageIndex = mBursts[burstIndex].mImageIndex;
            if (mBursts[burstIndex].mKind != BURST_ENTRY_KIND_ALTERNATE_IMAGES) {
                DrawEntriesOnBoth(gBurstDefaultOamEntriesByImage[imageIndex], drawHorizontal, drawVertical, -1, -1);
            } else {
                DrawEntriesOnBoth(gBurstImageEntries[imageIndex], drawHorizontal, drawVertical, -1, -1);
            }
        }
    }
}

void ShotScene::StartFlyerIfNoneStarted() {
    s32 aliveTargetCount;
    s32 targetIndex;
    if (mIsFlyerStarted != 0) {
        return;
    }
    mFlyers[0].mIsActive = 1;
    mFlyers[0].mState = FLYER_STATE_TIMER_THEN_ENTER;
    mFlyers[0].mPlayingSoundId = 0;
    mFlyers[0].mTimer = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) * 8 + 512;
    aliveTargetCount = 0;
    for (targetIndex = 0; targetIndex < 4; targetIndex++) {
        if (mTargets[targetIndex].mIsAlive != 0) {
            aliveTargetCount++;
        }
    }
    if (aliveTargetCount == 1) {
        mFlyers[0].mTimer =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15) * 4 + 512;
    }
    mIsFlyerStarted++;
}

void ShotScene::AdvanceFlyer() {
    if (mFlyers[0].mIsActive == 0) {
        return;
    }
    (this->*gFlyerStateAdvanceFuncs[mFlyers[0].mState])(0);
    StartFallerBurstsIfShotNearFlyer(0);
}

void ShotScene::AdvanceFlyerTimerThenEnter(s32 flyerIndex) {
    s32 direction;
    if (mFlyers[flyerIndex].mTimer != 0) {
        mFlyers[flyerIndex].mTimer--;
        if ((s16) mFlyers[flyerIndex].mTimer < 0) {
            mFlyers[flyerIndex].mTimer = 0;
        }
        return;
    }
    StartSound2(NCS_SE_MGM_JUGEM_APPEAR);
    mFlyers[flyerIndex].mState = FLYER_STATE_DESCEND_AND_SWEEP;
    direction = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 2 >> 15;
    mFlyers[flyerIndex].mDirection = direction;
    if (direction != 0) {
        mFlyers[flyerIndex].mIsShown = 1;
        mFlyers[flyerIndex].mPosX = -0x10000;
        mFlyers[flyerIndex].mVelocityX = 0x400;
    } else {
        mFlyers[flyerIndex].mIsShown = 1;
        mFlyers[flyerIndex].mPosX = 0x110000;
        mFlyers[flyerIndex].mVelocityX = -0x400;
    }
    mFlyers[flyerIndex].mPosY = -0xf8000;
    mFlyers[flyerIndex].mSweepsRemaining =
        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 2;
    mFlyers[flyerIndex].mVelocityY = 0x2000;
}

void ShotScene::AdvanceFlyerDescendAndSweep(s32 flyerIndex) {
    mFlyers[flyerIndex].mPosY += mFlyers[flyerIndex].mVelocityY;
    if (mFlyers[flyerIndex].mPosY >> 12 >= -192) {
        mFlyers[flyerIndex].mPosY = -0xc0000;
        mFlyers[flyerIndex].mVelocityY = 0;
    } else {
        mFlyers[flyerIndex].mVelocityY -= 0x60;
    }
    AdvanceFlyerSweep(flyerIndex);
}

void ShotScene::AdvanceFlyerSweep(s32 flyerIndex) {
    s32 column;
    mFlyers[flyerIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 0x130, 4, 0, 0,
                                          ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    mFlyers[flyerIndex].mPosX += mFlyers[flyerIndex].mVelocityX;
    column = mFlyers[flyerIndex].mPosX >> 12;
    if (mFlyers[flyerIndex].mDirection != 0) {
        if (column >= 192) {
            mFlyers[flyerIndex].mVelocityX -= 0x80;
        } else if (mFlyers[flyerIndex].mVelocityX <= 0x3000) {
            mFlyers[flyerIndex].mVelocityX += 0x200;
        }
        if (column < 240) {
            return;
        }
        if (mFlyers[flyerIndex].mSweepsRemaining == 0) {
            mFlyers[flyerIndex].mState = FLYER_STATE_UNTIL_OFF_SCREEN;
            return;
        }
        mFlyers[flyerIndex].mPosX = 0xf0000;
        mFlyers[flyerIndex].mVelocityX = 0;
        mFlyers[flyerIndex].mDirection ^= 1;
        mFlyers[flyerIndex].mTimer =
            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 2 + 16;
        mFlyers[flyerIndex].mState = FLYER_STATE_TIMER_THEN_SWEEP;
    } else {
        if (column <= 64) {
            mFlyers[flyerIndex].mVelocityX += 0x80;
        } else if (mFlyers[flyerIndex].mVelocityX >= -0x3000) {
            mFlyers[flyerIndex].mVelocityX -= 0x200;
        }
        if (column > 16) {
            return;
        }
        if (mFlyers[flyerIndex].mSweepsRemaining != 0) {
            mFlyers[flyerIndex].mPosX = 0x10000;
            mFlyers[flyerIndex].mVelocityX = 0;
            mFlyers[flyerIndex].mDirection ^= 1;
            mFlyers[flyerIndex].mTimer =
                ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) * 2 + 16;
            mFlyers[flyerIndex].mState = FLYER_STATE_TIMER_THEN_SWEEP;
        } else {
            mFlyers[flyerIndex].mState = FLYER_STATE_UNTIL_OFF_SCREEN;
        }
    }
}

void ShotScene::AdvanceFlyerTimerThenSweep(s32 flyerIndex) {
    if (mFlyers[flyerIndex].mTimer != 0) {
        mFlyers[flyerIndex].mTimer--;
        if ((s16) mFlyers[flyerIndex].mTimer < 0) {
            mFlyers[flyerIndex].mTimer = 0;
        }
        return;
    }
    mFlyers[flyerIndex].mState = FLYER_STATE_SWEEP;
    mFlyers[flyerIndex].mSweepsRemaining--;
}

void ShotScene::AdvanceFlyerUntilOffscreen(s32 flyerIndex) {
    s32 column;
    mFlyers[flyerIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 0x130, 4, 0, 0,
                                          ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    mFlyers[flyerIndex].mPosX += mFlyers[flyerIndex].mVelocityX;
    column = mFlyers[flyerIndex].mPosX >> 12;
    if (column < 0x110 && column > -16) {
        return;
    }
    mFlyers[flyerIndex].mIsActive = 0;
    mFlyers[flyerIndex].mIsShown = 0;
    mIsFlyerStarted = 0;
}

void ShotScene::StartFallerBurstsIfShotNearFlyer(s32 flyerIndex) {
    s32 deltaColumn;
    s32 deltaRow;
    s32 shotIndex;
    s32 fallerIndex;
    if (mFlyers[flyerIndex].mState == FLYER_STATE_TIMER_THEN_ENTER) {
        return;
    }
    for (shotIndex = 0; shotIndex < 48; shotIndex++) {
        if (mShots[shotIndex].mIsActive != 0 && mShots[shotIndex].mState >= DRAG_SHOT_STATE_FLIGHT) {
            deltaColumn = mFlyers[flyerIndex].mPosX - mShots[shotIndex].mPosX >> 12;
            deltaRow = mFlyers[flyerIndex].mPosY - mShots[shotIndex].mPosY >> 12;
            if (ComputeSquareRoot(deltaColumn * deltaColumn + deltaRow * deltaRow) <= 24) {
                mFreezeTimer = 0x20;
                mShots[shotIndex].mIsActive = 0;
                mShots[shotIndex].mIsShown = 0;
                AddBurst(mFlyers[flyerIndex].mPosX, mFlyers[flyerIndex].mPosY, BURST_ENTRY_KIND_ALTERNATE_IMAGES, 0, 0);
                for (fallerIndex = 0; fallerIndex < 30; fallerIndex++) {
                    if (mFallers[fallerIndex].mIsActive != 0 &&
                        mFallers[fallerIndex].mState != FALLER_ENTRY_STATE_TIMER_THEN_START_FALL &&
                        mFallers[fallerIndex].mState < FALLER_ENTRY_STATE_SPINNING_AWAY) {
                        mFallers[fallerIndex].mState = FALLER_ENTRY_STATE_TIMER_THEN_BURST;
                        mFallers[fallerIndex].mTimer = 16;
                    }
                }

                mFlyers[flyerIndex].mIsShown = 0;
                mFlyers[flyerIndex].mIsActive = 0;
                mIsFlyerStarted = 0;
                StartSound2(NCS_SE_MGM_JUGEM_DEAD);
                return;
            }
        }
    }
}

void ShotScene::DrawFlyer() {
    if (mFlyers[0].mIsShown == 0) {
        return;
    }
    DrawEntriesOnBoth(gFlyerEntriesByIndex[mFlyers[0].mDirection], mFlyers[0].mPosX >> 12, mFlyers[0].mPosY >> 12, -1,
                      -1);
}

void ShotScene::ClearTargets() {
    s32 targetIndex;
    for (targetIndex = 0; targetIndex < 4; targetIndex++) {
        mTargets[targetIndex].mIsAlive = 0;
        mTargets[targetIndex].mIsShown = 0;
    }
}

void ShotScene::ResetTargets() {
    s32 targetIndex;
    for (targetIndex = 0; targetIndex < 4; targetIndex++) {
        mTargets[targetIndex].mIsAlive = 1;
        mTargets[targetIndex].mIsShown = 1;
        mTargets[targetIndex].mPosX = gTargetX[targetIndex] << 12;
        mTargets[targetIndex].mPosY = 0xa0000;
        mTargets[targetIndex].mImageIndex = 0;
    }
}

void ShotScene::DrawTargets() {
    s32 targetIndex;
    for (targetIndex = 0; targetIndex < 4; targetIndex++) {
        if (mTargets[targetIndex].mIsShown != 0) {
            DrawEntriesOnBoth(gTargetOamEntriesByImage[mTargets[targetIndex].mImageIndex],
                              mTargets[targetIndex].mPosX >> 12, mTargets[targetIndex].mPosY >> 12, -1, 1);
        }
    }
}

void ShotScene::ClearScrollActive() {
    gMainDispcntFlags &= ~4;
    mScrolls[0].mIsActive = 0;
}

void ShotScene::ResetScroll() {
    mScrolls[0].mIsActive = 1;
    mScrolls[0].mPosX = 0x100000;
    mScrolls[0].mPosY = 0x40000;
    mScrolls[0].mVelocityX = 0;
    mScrolls[0].mVelocityY = 0;
    mScrolls[0].mState = SCROLL_STATE_TIMER_THEN_START;
    mScrolls[0].mTimer = 0;
    reg_G2_BG2OFS = (mScrolls[0].mPosX >> 12 & 0x1ff) | ((mScrolls[0].mPosY >> 12) << 16 & 0x1ff0000);
}

void ShotScene::AdvanceScrollAndRockers() {
    if (mScrolls[0].mIsActive != 0) {
        (this->*gScrollStateAdvanceFuncs[mScrolls[0].mState])(0);
    }
    AdvanceRockers();
}

void ShotScene::AdvanceScrollTimerThenStart(s32 scrollIndex) {
    s32 scrollRow;
    s32 scrollColumn;
    if (mState == SHOT_SCENE_STATE_TIMER_THEN_START_STATE) {
        return;
    }
    if (mScrolls[scrollIndex].mTimer != 0) {
        mScrolls[scrollIndex].mTimer--;
        return;
    }
    gMainDispcntFlags |= 4;
    mScrolls[scrollIndex].mPosX = 0x100000;
    mScrolls[scrollIndex].mPosY = 0x40000;
    mScrolls[scrollIndex].mVelocityX = -0x1000;
    mScrolls[scrollIndex].mVelocityY = -0x1000;
    scrollColumn = mScrolls[scrollIndex].mPosX >> 12;
    scrollRow = mScrolls[scrollIndex].mPosY >> 12;
    mScrolls[scrollIndex].mState = SCROLL_STATE_UNTIL_TOP;
    reg_G2_BG2OFS = scrollColumn & 0x1ff | scrollRow << 16 & 0x1ff0000;
    AddRockers();
}

void ShotScene::AdvanceScrollUntilTop(s32 scrollIndex) {
    s32 scrollRow;
    s32 scrollColumn;
    mScrolls[scrollIndex].mPosX += mScrolls[scrollIndex].mVelocityX;
    mScrolls[scrollIndex].mPosY += mScrolls[scrollIndex].mVelocityY;
    if (mScrolls[scrollIndex].mVelocityX <= -0x2000) {
        mScrolls[scrollIndex].mVelocityX -= 0x100;
    }
    if (mScrolls[scrollIndex].mVelocityY <= -0xc00) {
        mScrolls[scrollIndex].mVelocityY += 0x40;
    }
    scrollColumn = mScrolls[scrollIndex].mPosX >> 12;
    scrollRow = mScrolls[scrollIndex].mPosY >> 12;
    if (scrollRow <= 0) {
        scrollRow = 0;
        mScrolls[scrollIndex].mPosY = 0;
        mScrolls[scrollIndex].mVelocityY = 0;
        mScrolls[scrollIndex].mState = SCROLL_STATE_UNTIL_X_LIMIT;
    }
    SetMainBg2Scroll(scrollColumn, scrollRow);
}

void ShotScene::AdvanceScrollUntilXLimit(s32 scrollIndex) {
    s32 scrollColumn;
    mScrolls[scrollIndex].mPosX += mScrolls[scrollIndex].mVelocityX;
    if (mScrolls[scrollIndex].mVelocityX <= -0x2000) {
        mScrolls[scrollIndex].mVelocityX -= 0x100;
    }
    scrollColumn = mScrolls[scrollIndex].mPosX >> 12;
    SetMainBg2Scroll(scrollColumn, mScrolls[scrollIndex].mPosY >> 12);
    if (scrollColumn > -144) {
        return;
    }
    mScrolls[scrollIndex].mVelocityY = 0x800;
    mScrolls[scrollIndex].mState = SCROLL_STATE_DOWN_THEN_RESTART;
}

void ShotScene::AdvanceScrollDownThenRestart(s32 scrollIndex) {
    s32 scrollRow;
    mScrolls[scrollIndex].mPosX += mScrolls[scrollIndex].mVelocityX;
    mScrolls[scrollIndex].mPosY += mScrolls[scrollIndex].mVelocityY;
    if (mScrolls[scrollIndex].mVelocityX <= -0x1000) {
        mScrolls[scrollIndex].mVelocityX += 0x40;
    }
    if (mScrolls[scrollIndex].mVelocityY >= 0x3000) {
        mScrolls[scrollIndex].mVelocityY += 0x100;
    }
    scrollRow = mScrolls[scrollIndex].mPosY >> 12;
    SetMainBg2Scroll(mScrolls[scrollIndex].mPosX >> 12, scrollRow);
    if (scrollRow < 64) {
        return;
    }
    mScrolls[scrollIndex].mTimer = 600;
    mScrolls[scrollIndex].mState = SCROLL_STATE_TIMER_THEN_START;
    gMainDispcntFlags &= ~4;
    ClearRockers();
}

void ShotScene::ClearRockers() {
    s32 rockerIndex;
    for (rockerIndex = 0; rockerIndex < 3; rockerIndex++) {
        mRockers[rockerIndex].mIsActive = 0;
        mRockers[rockerIndex].mIsShown = 0;
    }
}

void ShotScene::AddRockers() {
    s32 rockerIndex;
    for (rockerIndex = 0; rockerIndex < 3; rockerIndex++) {
        if (mRockers[rockerIndex].mIsActive == 0) {
            mRockers[rockerIndex].mIsActive = 1;
            mRockers[rockerIndex].mIsShown = 1;
            mRockers[rockerIndex].mPosX = (gRockerX[rockerIndex] << 12) - mScrolls[0].mPosX;
            mRockers[rockerIndex].mPosY = -mScrolls[0].mPosY;
            mRockers[rockerIndex].mUnk_12 = 0;
            mRockers[rockerIndex].mAngle = 0;
            mRockers[rockerIndex].mIsAngleDecreasing = 0;
        }
    }
}

void ShotScene::AdvanceRockers() {
    s32 rockerIndex;
    for (rockerIndex = 0; rockerIndex < 3; rockerIndex++) {
        mRockers[rockerIndex].mPosX = (gRockerX[rockerIndex] << 12) - mScrolls[0].mPosX;
        mRockers[rockerIndex].mPosY = -mScrolls[0].mPosY;
        if (mRockers[rockerIndex].mIsAngleDecreasing != 0) {
            mRockers[rockerIndex].mAngle -= 0x40;
            if ((s16) mRockers[rockerIndex].mAngle <= -0x1000) {
                mRockers[rockerIndex].mAngle = 0xf000;
                mRockers[rockerIndex].mIsAngleDecreasing = 0;
            }
        } else {
            mRockers[rockerIndex].mAngle += 0x40;
            if ((s16) mRockers[rockerIndex].mAngle >= 0x1000) {
                mRockers[rockerIndex].mAngle = 0x1000;
                mRockers[rockerIndex].mIsAngleDecreasing++;
            }
        }
    }
}

void ShotScene::DrawRockers() {
    s32 rockerIndex;
    for (rockerIndex = 0; rockerIndex < 3; rockerIndex++) {
        if (mRockers[rockerIndex].mIsShown != 0) {
            AddOamEntriesWithScaleAndAngle(0, gRockerOamEntry, mRockers[rockerIndex].mPosX >> 12,
                                           mRockers[rockerIndex].mPosY >> 12, -1, -1, 0x1000, 0x1000,
                                           mRockers[rockerIndex].mAngle, -1);
        }
    }
}

ShotSceneFn gShotStateAdvanceFuncs[5] = {ShotScene::HandlerFor(HANDLER_ADVANCE_SHOT_UNTIL_GRABBED),
                                         ShotScene::HandlerFor(HANDLER_ADVANCE_SHOT_DRAG_THEN_LAUNCH),
                                         ShotScene::HandlerFor(HANDLER_ADVANCE_SHOT_FLIGHT),
                                         ShotScene::HandlerFor(HANDLER_ADVANCE_SHOT_ALONG_ANGLE_THEN_CLEAR),
                                         ShotScene::HandlerFor(HANDLER_CLEAR_SHOT_ACTIVE_AND_SHOWN)};

ShotSceneFn gFallerStateAdvanceFuncs[7] = {ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_TIMER_THEN_START_FALL),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_STRAIGHT_FALL),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_SIDEWAYS_FALL),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_ACCELERATING_FALL),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_ANGLE_TOWARD_MOVE_ANGLE),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_SPINNING_AWAY),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_FALLER_TIMER_THEN_BURST)};

ShotSceneFn gMoverStateAdvanceFuncs[4] = {ShotScene::HandlerFor(HANDLER_START_MOVER_IN_RANDOM_DIRECTION),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_MOVER_LEFT_THEN_RIGHT),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_MOVER_RIGHT_THEN_LEFT),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_MOVER_CYCLE_THEN_RESTART)};

ShotSceneFn gFlyerStateAdvanceFuncs[5] = {ShotScene::HandlerFor(HANDLER_ADVANCE_FLYER_TIMER_THEN_ENTER),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_FLYER_DESCEND_AND_SWEEP),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_FLYER_SWEEP),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_FLYER_TIMER_THEN_SWEEP),
                                          ShotScene::HandlerFor(HANDLER_ADVANCE_FLYER_UNTIL_OFFSCREEN)};

ShotSceneFn gScrollStateAdvanceFuncs[4] = {ShotScene::HandlerFor(HANDLER_ADVANCE_SCROLL_TIMER_THEN_START),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_SCROLL_UNTIL_TOP),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_SCROLL_UNTIL_X_LIMIT),
                                           ShotScene::HandlerFor(HANDLER_ADVANCE_SCROLL_DOWN_THEN_RESTART)};
