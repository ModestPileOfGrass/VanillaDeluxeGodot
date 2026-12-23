#include "ov129/multi_flyer_shot_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_piece_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov127/flyer_entries_for_index.h"
#include "ov127/piece_burst_entries.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/wireless_connection_stages.h"
#include "main/nameplate_screen.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/line_attachment.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "ov129/live_scene.h"
#include "ov129/multi_find_scene.h"
#include "ov127/matrix_entry.h"
#include "ov129/multi_jump_scene.h"
#include "main/textured_strip.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_catcher_scene.h"
#include "registers.h"
#include "main/file_loading.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov129/catcher_marker_entries.h"
#include "ov129/catcher_entries.h"
#include "main/main_oam_entries.h"
#include "main/text_reader_and_canvas.h"
#include "ov129/multi_rising_target_scene.h"
#include "ov127/dealer.h"
#include "ov127/common.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "fixed12.h"
#include "angle.h"
#include "timing.h"

static inline s32 GetTouchX(s32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mX;
}

static inline s32 GetTouchY(s32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mY;
}

s32 gMultiFlyerShotSceneArchiveSlots[3] = {0x27, 0x1d, 0x2f};
KindTableRecord gMultiFlyerShotSceneRecord = {
    {CreateMultiFlyerShotScene, 0x171, 0x171}, 1, 8, gMultiFlyerShotSceneArchiveSlots};
MultiFlyerShotSceneFn gMultiShotStateAdvanceFuncs[4] = {
    &MultiFlyerShotScene::AdvanceUntilGrabbedThenEnterDrag, &MultiFlyerShotScene::AdvanceDragThenLaunchOnRelease,
    &MultiFlyerShotScene::AdvanceFlightThenEnterRemove, &MultiFlyerShotScene::RemoveShot};
const s32 gMultiScoreBySentAwayCount[4] = {0x64, 0xc8, 0x190, 0x320};
MultiFlyerShotSceneFn gMultiFlyerStateAdvanceFuncs[4] = {
    &MultiFlyerShotScene::EnterRandomPatternState, &MultiFlyerShotScene::AdvanceSweep,
    &MultiFlyerShotScene::AdvanceOrbit, &MultiFlyerShotScene::AdvanceWave};
MultiFlyerShotSceneFn gMultiFlyerSweepStepAdvanceFuncs[4] = {
    &MultiFlyerShotScene::StartSweep, &MultiFlyerShotScene::AdvanceSweepMove, &MultiFlyerShotScene::AdvanceSweepPause,
    &MultiFlyerShotScene::AdvanceSweepUntilOffscreen};
const s32 gSweepRowPosYs[8] = {-0xb0, -0x90, -0x50, -0x30, 0x10, 0x30, 0x70, 0x90};
MultiFlyerShotSceneFn gMultiFlyerOrbitStepAdvanceFuncs[3] = {&MultiFlyerShotScene::StartOrbit,
                                                             &MultiFlyerShotScene::AdvanceOrbitUntilRepeatsEnd,
                                                             &MultiFlyerShotScene::AdvanceOrbitUntilOffscreen};
MultiFlyerShotSceneFn gMultiFlyerWaveStepAdvanceFuncs[3] = {&MultiFlyerShotScene::StartWave,
                                                            &MultiFlyerShotScene::AdvanceWaveUntilOffscreen,
                                                            &MultiFlyerShotScene::RemoveFlyer};
MultiFlyerShotSceneFn gMultiBonusStateAdvanceFuncs[3] = {&MultiFlyerShotScene::ShowAndEnterFollowState,
                                                         &MultiFlyerShotScene::AdvanceFollowFlyer,
                                                         &MultiFlyerShotScene::AdvanceFloatAwayThenAddBonus};
MultiFlyerShotSceneFn gMultiFlyerMarkerStateAdvanceFuncs[2] = {&MultiFlyerShotScene::FollowFlyerAndRefreshTilt,
                                                               &MultiFlyerShotScene::FollowFlyerAndRefreshTilt2};
const u8 gBonusPuffImageIndices[8] = {2, 0, 1, 3, 6, 4, 5, 7};
const u16 gContactSparkImageFrameCounts[4] = {8, 3, 2, 2};
const u8 gContactSparkImageIndices[4] = {2, 0, 1, 2};
const u8 gBonusSparkImageIndices[20] = {0, 1, 2, 3, 0, 1, 6, 7, 4, 5, 6, 7, 4, 5, 8, 9, 0xa, 0xb, 9, 0xb};
const s32 gBonusSparkVelocityXs[5] = {-0x2000, -0x1000, 0, 0x1000, 0x2000};
const s32 gBonusSparkVelocityYs[5] = {0x3000, 0x3800, 0x4000, 0x3800, 0x3000};

Process *CreateMultiFlyerShotScene(void) {
    return new MultiFlyerShotScene();
}

s32 MultiFlyerShotScene::TryInitOnCreate() {
    gMainDispcntFlags |= 13;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1418;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x9200;
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_UP_NCG_BIN);
    UncompressToHalfwords(loadedFile, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(loadedFile, 96, 416);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_UP_NSC_BIN);
    UncompressToHalfwords(loadedFile, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(loadedFile);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG0OFS = 0;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x1600;
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_UP_RIVER_NSC_BIN);
    UncompressToHalfwords(loadedFile, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(loadedFile);
    void *objChars = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 256);
    gSubDispcntFlags |= 13;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x418;
    ResetDrawingBg(1, 2, 0);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x208;
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_DOWN_NCG_BIN);
    UncompressToHalfwords(loadedFile, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(loadedFile, 96, 416);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_DOWN_NSC_BIN);
    UncompressToHalfwords(loadedFile, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(loadedFile);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x608;
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_PACHINKO_D_2D_MGVS_BG_JUGEMPACHINKO_DOWN_RIVER_NSC_BIN);
    UncompressToHalfwords(loadedFile, G2S_GetBG0ScrPtr());
    FreeBlockIfNotNull(loadedFile);
    UncompressToHalfwords(objChars, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPalette, 0, 256);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    ResetPoolsAndTimers();
    ResetCountdown();
    ResetBackgroundScroll();
    SetScreenGap(32);
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.SetSixDigitDrawAndGlyphBases();
    mEntriesAndCounters.mIsMarkerOnCounterLine = 1;
    SetCounterLayout();
    mIsFadeClearSkipped = 1;
    mNextShotTimers[1] = 16;
    mNextShotTimers[0] = mNextShotTimers[1];
    StartCountdown();
    mIsFadeClearSkipped = 1;
    return 1;
}

s32 MultiFlyerShotScene::AdvanceOnExecute() {
    AdvanceBackgroundScroll();
    AdvanceSecondsRemaining();
    EnterEndStateWhenSecondsRunOut();
    switch (mState) {
        case MULTI_FLYER_SHOT_SCENE_STATE_SETUP:
            mState = MULTI_FLYER_SHOT_SCENE_STATE_PLAY;
            G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 9, 11, 5);
            G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 1, 9, 11, 5);
            break;
        case MULTI_FLYER_SHOT_SCENE_STATE_PLAY:
            AddShotWhenTimerEnds();
            AdvanceThrownShots();
            StartFlyerWhenBelowLimit();
            AdvanceFlyers();
            AdvanceFlyerMarkers();
            AdvanceBonuses();
            AdvanceBonusPuffs();
            AdvanceContactSparks();
            AdvanceBonusSparks();
            AdvanceScorePopups();
            AdvanceBurstsThenAddScore();
            break;
        case MULTI_FLYER_SHOT_SCENE_STATE_ENDING:
            if (mEndTimer != 0) {
                mEndTimer--;
                if ((s16) mEndTimer <= 0) {
                    u8 localPlayerIndex = gOwnParticipantIndex;
                    if (mEntriesAndCounters.DoCounterValuesMatch()) {
                        StartLiveSceneState(12);
                    } else if (mEntriesAndCounters.IsCounterHighest(localPlayerIndex)) {
                        StartLiveSceneState(9);
                    } else {
                        StartLiveSceneState(11);
                    }
                }
            }
            AdvanceBurstsThenAddScore();
            AdvanceFlyers();
            AdvanceFlyerMarkers();
            AdvanceBonuses();
            AdvanceBonusPuffs();
            AdvanceContactSparks();
            AdvanceScorePopups();
            AdvanceBonusSparks();
            break;
    }
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    return 1;
}

s32 MultiFlyerShotScene::DrawObject() {
    mEntriesAndCounters.DrawEntriesAndCounters();
    DrawSecondsRemaining();
    DrawBursts();
    DrawScorePopups();
    DrawThrownShots();
    DrawBonuses();
    DrawBonusPuffs();
    DrawContactSparks();
    DrawBonusSparks();
    DrawFlyers();
    DrawFlyerMarkers();
    return 1;
}

void MultiFlyerShotScene::ResetForStartCode(s32 startCode) {
    mState = MULTI_FLYER_SHOT_SCENE_STATE_SETUP;
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 0x270e) {
        mRoundIndex = 0x270e;
    }
}

void MultiFlyerShotScene::SetCounterLayout() {
    mEntriesAndCounters.SetEntryPosXAndDrawMode(0x20000, 1, 0);
    mEntriesAndCounters.SetEntryPosXAndDrawMode(0xb0000, 1, 1);
    mEntriesAndCounters.SetCounterPosYAndDrawMode(0x10000, 1, -1);
    mEntriesAndCounters.SetCounterPosXAndDrawMode(0x38000, 1, 0);
    mEntriesAndCounters.SetCounterPosXAndDrawMode(0xc8000, 1, 1);
    mEntriesAndCounters.SetCounterAlignment(2, -1);
    mEntriesAndCounters.SetCounterMaxKind(2);
}

void MultiFlyerShotScene::ResetPoolsAndTimers() {
    s32 i;
    s32 j;
    s32 k;
    mState = MULTI_FLYER_SHOT_SCENE_STATE_SETUP;
    for (i = 0; i < 10; i++) {
        mScorePopups[i].mPosX = 0;
        mScorePopups[i].mPosY = 0;
        mScorePopups[i].mScore = 0;
        mScorePopups[i].mTimer = 0;
    }
    for (j = 0; j < 48; j++) {
        mShots[j].mPosX = 0;
        mShots[j].mPosY = 0;
        mShots[j].mPrevPosX = 0;
        mShots[j].mPrevPosY = 0;
        mShots[j].mSpeed = 0;
        mShots[j].mAcceleration = 0;
        mShots[j].mAimAngle = 0;
        mShots[j].mUnk_36 = 0;
        mShots[j].mIsActive = 0;
        mShots[j].mState = SHOT_STATE_UNTIL_GRABBED_THEN_ENTER_DRAG;
        mShots[j].mIsShown = 0;
    }
    for (k = 0; k < 10; k++) {
        mBursts[k].mIsActive = 0;
        mBursts[k].mIsShown = 0;
    }
    ClearFlyers();
    ClearBonuses();
    ClearFlyerMarkers();
    ClearBonusPuffs();
    ClearContactSparks();
    ClearBonusSparks();
    mEndTimer = 0;
    mFlyerTimer = 0;
    mHasAddedShot = 0;
}

void MultiFlyerShotScene::AddShotWhenTimerEnds() {
    for (s32 i = 0; i < 2; i++) {
        s32 playerIndex = GetPlayerInOrder(i);
        if (mNextShotTimers[playerIndex]) {
            mNextShotTimers[playerIndex]--;
            if ((s16) mNextShotTimers[playerIndex] <= 0) {
                mNextShotTimers[playerIndex] = 0;
                for (s32 j = 0; j < 48; j++) {
                    if (!mShots[j].mIsActive) {
                        mShots[j].mIsActive = 1;
                        mShots[j].mIsShown = 1;
                        mShots[j].mState = SHOT_STATE_UNTIL_GRABBED_THEN_ENTER_DRAG;
                        mShots[j].mAcceleration = 0;
                        mShots[j].mWasReflected = 0;
                        mShots[j].mPosX = 0x80000;
                        if (playerIndex) {
                            mShots[j].mPosY = -0x68000;
                        } else {
                            mShots[j].mPosY = 0x48000;
                        }
                        mShots[j].mGrabOffsetX = 0;
                        mShots[j].mGrabOffsetY = 0;
                        mShots[j].mSentAwayCount = 0;
                        mShots[j].mVelocityX = 0;
                        mShots[j].mVelocityY = 0;
                        mShots[j].mUnk_36 = 0;
                        mShots[j].mPlayingSoundId = 0;
                        mShots[j].mDragDistance = 4;
                        mShots[j].mPlayerIndex = playerIndex;
                        mShots[j].mScale = 0x1000;
                        mBandShotNumbers[playerIndex] = j + 1;
                        if (mHasAddedShot == 0) {
                            mHasAddedShot++;
                        } else {
                            StartSound2(NCS_SE_MGM_BOMB_LOAD_BALL);
                        }
                        break;
                    }
                }
            }
        }
    }
}

void MultiFlyerShotScene::ReflectOffOtherFlyingShots(s32 shotIndex) {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive && mShots[i].mState == SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE && i != shotIndex) {
            s32 verticalDifference = mShots[i].mPosY - mShots[shotIndex].mPosY;
            s32 horizontalDifference = mShots[i].mPosX - mShots[shotIndex].mPosX;
            s32 distanceFixed = ComputeSquareRoot((s64) horizontalDifference * horizontalDifference +
                                                  (s64) verticalDifference * verticalDifference);
            s32 contactDistance = (0x8000 / mShots[i].mScale + 0x8000 / mShots[shotIndex].mScale) << 1;
            if ((distanceFixed >> 12) < contactDistance) {
                AddContactSparks(shotIndex, i);
                u16 lineAngle = ComputeAngleFromComponents(mShots[i].mPosY - mShots[shotIndex].mPosY,
                                                           mShots[i].mPosX - mShots[shotIndex].mPosX);
                u16 relativeAngle = mShots[shotIndex].mAimAngle - lineAngle;
                s32 shotSpeed = mShots[shotIndex].mSpeed;
                s32 shotAlongLine = FX_CosIdx(relativeAngle);
                s32 shotAcrossLine = FX_SinIdx(relativeAngle);
                shotAlongLine = MUL_FIXED12_ROUNDED(shotAlongLine, shotSpeed);
                relativeAngle = mShots[i].mAimAngle - lineAngle;
                s32 otherAlongLine = FX_CosIdx(relativeAngle);
                shotAcrossLine = MUL_FIXED12_ROUNDED(shotAcrossLine, shotSpeed);
                shotSpeed = mShots[i].mSpeed;
                s32 otherAcrossLine = FX_SinIdx(relativeAngle);
                otherAlongLine = MUL_FIXED12_ROUNDED(otherAlongLine, shotSpeed);
                otherAcrossLine = MUL_FIXED12_ROUNDED(otherAcrossLine, shotSpeed);
                s32 lineCosine = FX_CosIdx(lineAngle);
                s32 lineSine = FX_SinIdx(lineAngle);
                s32 shotNewVelocityX =
                    MUL_FIXED12_ROUNDED(lineCosine, otherAlongLine) - MUL_FIXED12_ROUNDED(lineSine, shotAcrossLine);
                s32 shotNewVelocityY =
                    MUL_FIXED12_ROUNDED(lineSine, otherAlongLine) + MUL_FIXED12_ROUNDED(lineCosine, shotAcrossLine);
                s32 otherNewVelocityX =
                    MUL_FIXED12_ROUNDED(lineCosine, shotAlongLine) - MUL_FIXED12_ROUNDED(lineSine, otherAcrossLine);
                s32 otherNewVelocityY =
                    MUL_FIXED12_ROUNDED(lineSine, shotAlongLine) + MUL_FIXED12_ROUNDED(lineCosine, otherAcrossLine);
                mShots[shotIndex].mAimAngle = ComputeAngleFromComponents(shotNewVelocityY, shotNewVelocityX);
                mShots[shotIndex].mSpeed = ComputeSquareRoot((s64) shotNewVelocityX * shotNewVelocityX +
                                                             (s64) shotNewVelocityY * shotNewVelocityY);
                mShots[shotIndex].mPosX =
                    mShots[i].mPosX - (s32) (((s64) lineCosine * (contactDistance << 12) + 0x800) >> 12);
                mShots[shotIndex].mPosY =
                    mShots[i].mPosY - (s32) (((s64) lineSine * (contactDistance << 12) + 0x800) >> 12);
                mShots[i].mAimAngle = ComputeAngleFromComponents(otherNewVelocityY, otherNewVelocityX);
                mShots[i].mSpeed = ComputeSquareRoot((s64) otherNewVelocityX * otherNewVelocityX +
                                                     (s64) otherNewVelocityY * otherNewVelocityY);
                if (mShots[i].mWasReflected == 0) {
                    mShots[i].mWasReflected++;
                }
                if (mShots[shotIndex].mWasReflected == 0) {
                    mShots[shotIndex].mWasReflected++;
                }
                StartSoundWithPanFromFixedX(NCS_SE_VS_JUGEM_BALL_HIT, mShots[shotIndex].mPosX);
                return;
            }
        }
    }
}

void MultiFlyerShotScene::RemoveShot(s32 shotIndex) {
    mShots[shotIndex].mIsActive = 0;
    mShots[shotIndex].mIsShown = 0;
    mShots[shotIndex].mWasReflected = 0;
}

void MultiFlyerShotScene::AdvanceFlightThenEnterRemove(s32 shotIndex) {
    mShots[shotIndex].mPosX += ComputeFixed12ProductForSineTable(
        FX_CosIdx(mShots[shotIndex].mAimAngle), mShots[shotIndex].mSpeed);
    mShots[shotIndex].mPosY += ComputeFixed12ProductForSineTable(FX_SinIdx(mShots[shotIndex].mAimAngle),
                                                                 mShots[shotIndex].mSpeed);
    if (mShots[shotIndex].mSpeed >= 0x3000) {
        mShots[shotIndex].mAcceleration += 16;
        s32 accelerationLimit = mShots[shotIndex].mSpeed >> 4;
        accelerationLimit += accelerationLimit >> 3;
        if (mShots[shotIndex].mAcceleration > accelerationLimit) {
            mShots[shotIndex].mAcceleration = accelerationLimit;
        }
        mShots[shotIndex].mSpeed -= mShots[shotIndex].mAcceleration;
    } else if (mShots[shotIndex].mScale < 0x2000) {
        mShots[shotIndex].mScale += 0x40;
    }
    s32 column = mShots[shotIndex].mPosX >> 12;
    s32 row = mShots[shotIndex].mPosY >> 12;
    if (row <= -288) {
        mShots[shotIndex].mState = SHOT_STATE_REMOVE_SHOT;
    }
    if (row >= 224) {
        mShots[shotIndex].mState = SHOT_STATE_REMOVE_SHOT;
    }
    if (column >= 320 || column <= -64) {
        mShots[shotIndex].mState = SHOT_STATE_REMOVE_SHOT;
    }
    if (mShots[shotIndex].mState == SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE) {
        ReflectOffOtherFlyingShots(shotIndex);
    }
    u8 playerIndex = mShots[shotIndex].mPlayerIndex;
    ClearBandNearFixedPointOrReflected(playerIndex);
    if (mBandShotNumbers[playerIndex]) {
        RefreshBandLinesIfBandShot(shotIndex);
    }
}

void MultiFlyerShotScene::AdvanceDragThenLaunchOnRelease(s32 shotIndex) {
    u32 playerIndex = mShots[shotIndex].mPlayerIndex;
    if (gTouchRecords[playerIndex].mDown) {
        s32 shotRow;
        s32 shotColumn;
        if (playerIndex == 0) {
            shotColumn = gTouchRecords[playerIndex].mX;
            shotRow = gTouchRecords[playerIndex].mY;
            shotColumn = shotColumn - (mShots[shotIndex].mGrabOffsetX >> 12);
            shotRow = shotRow - (mShots[shotIndex].mGrabOffsetY >> 12);
            if (shotRow >= 184) {
                shotRow = 184;
            }
            if (shotRow <= 8) {
                shotRow = 8;
            }
        } else {
            shotColumn = 256 - gTouchRecords[playerIndex].mX;
            shotColumn = shotColumn - (mShots[shotIndex].mGrabOffsetX >> 12);
            shotRow = -(gTouchRecords[playerIndex].mY + 32);
            shotRow = shotRow - (mShots[shotIndex].mGrabOffsetY >> 12);
            if (shotRow >= -40) {
                shotRow = -40;
            }
            if (shotRow <= -216) {
                shotRow = -216;
            }
        }
        if (shotColumn >= 248) {
            shotColumn = 248;
        }
        if (shotColumn <= 8) {
            shotColumn = 8;
        }
        mShots[shotIndex].mPosX = shotColumn << 12;
        mShots[shotIndex].mPosY = shotRow << 12;
        s32 grabOffsetRow;
        s32 grabOffsetColumn;
        if (mShots[shotIndex].mPlayerIndex == 0) {
            grabOffsetColumn = GetTouchX(playerIndex) - (mShots[shotIndex].mPosX >> 12);
            grabOffsetRow = GetTouchY(playerIndex) - (mShots[shotIndex].mPosY >> 12);
        } else {
            grabOffsetColumn = (256 - GetTouchX(playerIndex)) - (mShots[shotIndex].mPosX >> 12);
            grabOffsetRow = (-32 - GetTouchY(playerIndex)) - (mShots[shotIndex].mPosY >> 12);
        }
        mShots[shotIndex].mGrabOffsetX = grabOffsetColumn << 12;
        mShots[shotIndex].mGrabOffsetY = grabOffsetRow << 12;
        s32 toFixedRow;
        s32 toFixedColumn = 128 - (mShots[shotIndex].mPosX >> 12);
        if (mShots[shotIndex].mPlayerIndex == 0) {
            toFixedRow = 64 - (mShots[shotIndex].mPosY >> 12);
        } else {
            toFixedRow = -96 - (mShots[shotIndex].mPosY >> 12);
        }
        s32 distance = ComputeSquareRoot(toFixedColumn * toFixedColumn + toFixedRow * toFixedRow);
        s32 previousDistance = mShots[shotIndex].mDragDistance;
        mShots[shotIndex].mDragDistance = distance;
        if (distance > previousDistance) {
            if (distance > previousDistance + 10) {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x122, 0);
            } else {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x123, 0);
            }
        }
    } else {
        mShots[shotIndex].mState = SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE;
        s32 releaseColumn = mShots[shotIndex].mPosX >> 12;
        s32 launchRowDelta;
        s32 launchColumnDelta = 128 - releaseColumn;
        if (mShots[shotIndex].mPlayerIndex == 0) {
            launchRowDelta = 64 - (mShots[shotIndex].mPosY >> 12);
        } else {
            launchRowDelta = -96 - (mShots[shotIndex].mPosY >> 12);
        }
        s64 launchDistanceSquared = (s64) launchColumnDelta * launchColumnDelta + (s64) launchRowDelta * launchRowDelta;
        s32 launchDistance = ComputeSquareRoot(launchDistanceSquared);
        if (launchDistance >= 28) {
            mShots[shotIndex].mAimAngle = ComputeAngleFromComponents(launchRowDelta, launchColumnDelta);
            mShots[shotIndex].mSpeed = ComputeSquareRoot(launchDistanceSquared) << 8;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 2;
            if (mShots[shotIndex].mSpeed >= 0xa000) {
                mShots[shotIndex].mSpeed = 0xa000;
            }
            mNextShotTimers[mShots[shotIndex].mPlayerIndex] = mShots[shotIndex].mSpeed >> 10;
            if (mNextShotTimers[mShots[shotIndex].mPlayerIndex] == 0) {
                mNextShotTimers[mShots[shotIndex].mPlayerIndex] = 1;
            }
            mShots[shotIndex].mVelocityX =
                ComputeFixed12ProductForSineTable(LookupCosine(mShots[shotIndex].mAimAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mVelocityY =
                ComputeFixed12ProductForSineTable(LookupSine(mShots[shotIndex].mAimAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mUnk_36 = 0;
            if (launchDistance >= 64) {
                StartSound2(NCS_SE_MGM_PCH_BALL2);
            } else {
                StartSound2(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            mShots[shotIndex].mPosX = 0x80000;
            if (mShots[shotIndex].mPlayerIndex == 0) {
                mShots[shotIndex].mPosY = 0x48000;
            } else {
                mShots[shotIndex].mPosY = -0x68000;
            }
            mShots[shotIndex].mState = SHOT_STATE_UNTIL_GRABBED_THEN_ENTER_DRAG;
        }
    }
    RefreshBandLinesIfBandShot(shotIndex);
}

void MultiFlyerShotScene::AdvanceUntilGrabbedThenEnterDrag(s32 shotIndex) {
    for (s32 i = 0; i < 2; i++) {
        BOOL isPointerDown = FALSE;
        if (gTouchRecords[i].mDown) {
            if (gTouchRecords[i].mDownChanged) {
                isPointerDown = TRUE;
            }
        }
        if (isPointerDown) {
            if (i == mShots[shotIndex].mPlayerIndex) {
                s32 grabColumnOffset;
                s32 grabRowOffset;
                if (i == 0) {
                    grabColumnOffset = gTouchRecords[i].mX - (mShots[shotIndex].mPosX >> 12);
                    grabRowOffset = gTouchRecords[i].mY - (mShots[shotIndex].mPosY >> 12);
                } else {
                    grabColumnOffset = (256 - gTouchRecords[i].mX) - (mShots[shotIndex].mPosX >> 12);
                    grabRowOffset = (-32 - gTouchRecords[i].mY) - (mShots[shotIndex].mPosY >> 12);
                }
                mShots[shotIndex].mState = SHOT_STATE_DRAG_THEN_LAUNCH_ON_RELEASE;
                mShots[shotIndex].mGrabOffsetX = grabColumnOffset << 12;
                mShots[shotIndex].mGrabOffsetY = grabRowOffset << 12;
                mShots[shotIndex].mSentAwayCount = 0;
            }
        }
        RefreshBandLinesIfBandShot(shotIndex);
    }
}

void MultiFlyerShotScene::AdvanceThrownShots() {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive) {
            (this->*gMultiShotStateAdvanceFuncs[mShots[i].mState])(i);
        }
    }
}

void MultiFlyerShotScene::DrawThrownShots() {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsShown) {
            s32 column = mShots[i].mPosX >> 12;
            s32 row = mShots[i].mPosY >> 12;
            if (gOwnParticipantIndex) {
                column = 256 - column;
                row = -(row + 32);
            }
            DrawScaledEntryByRow(gShotImages[mShots[i].mPlayerIndex], column, row, -1, -1, mShots[i].mScale, 0);
        }
    }
}

void MultiFlyerShotScene::ClearShotFlags() {
    for (s32 i = 0; i < 48; i++) {
        mShots[i].mIsActive = 0;
        mShots[i].mIsShown = 0;
        mShots[i].mWasReflected = 0;
    }
}

void MultiFlyerShotScene::RefreshBandLines(s32 shotIndex) {
    if (mShots[shotIndex].mPosX != mShots[shotIndex].mPrevPosX ||
        mShots[shotIndex].mPosY != mShots[shotIndex].mPrevPosY) {
        if (gOwnParticipantIndex == 0) {
            if (mShots[shotIndex].mPlayerIndex == 0) {
                MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
            } else {
                MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
            }
        } else {
            if (mShots[shotIndex].mPlayerIndex != 0) {
                MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
            } else {
                MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
            }
        }
        s32 i;
        s32 endColumn;
        s32 endRow;
        s32 colorIndex = 2;
        for (i = 0; i < 2; i++) {
            s32 shotVertical;
            s32 cursorColumn;
            s32 cursorRow;
            if (i == 0) {
                endColumn = mShots[shotIndex].mPosX >> 12;
                shotVertical = mShots[shotIndex].mPosY >> 12;
                if (gOwnParticipantIndex == 0) {
                    if (mShots[shotIndex].mPlayerIndex == 0) {
                        cursorColumn = 108;
                        cursorRow = 66;
                        if (shotVertical >= 66) {
                            endRow = shotVertical + 4;
                        } else {
                            endRow = shotVertical - 4;
                        }
                        endColumn = endColumn - 4;
                    } else {
                        cursorColumn = 108;
                        cursorRow = 126;
                        if (shotVertical + 224 >= 126) {
                            endRow = shotVertical + 228;
                        } else {
                            endRow = shotVertical + 220;
                        }
                        endColumn = endColumn - 4;
                    }
                } else {
                    endColumn = 256 - endColumn;
                    if (mShots[shotIndex].mPlayerIndex != 0) {
                        s32 flippedVertical = -(shotVertical + 32);
                        cursorColumn = 108;
                        cursorRow = 66;
                        if (flippedVertical >= 66) {
                            endRow = flippedVertical + 4;
                        } else {
                            endRow = flippedVertical - 4;
                        }
                        endColumn = endColumn - 4;
                    } else {
                        s32 flippedVertical = 192 - shotVertical;
                        cursorColumn = 108;
                        cursorRow = 126;
                        if (flippedVertical >= 126) {
                            endRow = flippedVertical + 4;
                        } else {
                            endRow = flippedVertical - 4;
                        }
                        endColumn = endColumn - 4;
                    }
                }
            } else {
                endColumn = mShots[shotIndex].mPosX >> 12;
                shotVertical = mShots[shotIndex].mPosY >> 12;
                if (gOwnParticipantIndex == 0) {
                    if (mShots[shotIndex].mPlayerIndex == 0) {
                        cursorColumn = 148;
                        cursorRow = 66;
                        if (shotVertical >= 66) {
                            endRow = shotVertical + 4;
                        } else {
                            endRow = shotVertical - 4;
                        }
                        endColumn = endColumn + 4;
                    } else {
                        cursorColumn = 148;
                        cursorRow = 126;
                        if (shotVertical + 224 >= 126) {
                            endRow = shotVertical + 228;
                        } else {
                            endRow = shotVertical + 220;
                        }
                        endColumn = endColumn + 4;
                    }
                } else {
                    endColumn = 256 - endColumn;
                    if (mShots[shotIndex].mPlayerIndex != 0) {
                        s32 flippedVertical = -(shotVertical + 32);
                        cursorColumn = 148;
                        cursorRow = 66;
                        if (flippedVertical >= 66) {
                            endRow = flippedVertical + 4;
                        } else {
                            endRow = flippedVertical - 4;
                        }
                        endColumn = endColumn + 4;
                    } else {
                        s32 flippedVertical = 192 - shotVertical;
                        cursorColumn = 148;
                        cursorRow = 126;
                        if (flippedVertical >= 126) {
                            endRow = flippedVertical + 4;
                        } else {
                            endRow = flippedVertical - 4;
                        }
                        endColumn = endColumn + 4;
                    }
                }
            }
            s32 deltaColumn = endColumn - cursorColumn;
            s32 absDeltaColumn = deltaColumn;
            if (deltaColumn < 0) {
                absDeltaColumn = -deltaColumn;
            }
            s32 deltaRow = endRow - cursorRow;
            s32 absDeltaRow = deltaRow;
            if (deltaRow < 0) {
                absDeltaRow = -deltaRow;
            }
            if (absDeltaColumn >= absDeltaRow) {
                mBandLineError = absDeltaColumn / 2;
                for (;;) {
                    if (deltaColumn == 0) {
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
                        break;
                    }
                    if (deltaColumn > 0) {
                        cursorColumn++;
                        mBandLineError += absDeltaRow;
                        if (mBandLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mBandLineError -= absDeltaColumn;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    } else {
                        cursorColumn--;
                        mBandLineError += absDeltaRow;
                        if (mBandLineError > absDeltaColumn) {
                            if (deltaRow >= 0) {
                                cursorRow++;
                            } else {
                                cursorRow--;
                            }
                            mBandLineError -= absDeltaColumn;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    }
                }
            } else {
                mBandLineError = absDeltaRow / 2;
                for (;;) {
                    if (deltaRow == 0) {
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
                        break;
                    }
                    if (deltaRow > 0) {
                        cursorRow++;
                        mBandLineError += absDeltaColumn;
                        if (mBandLineError > absDeltaRow) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mBandLineError -= absDeltaRow;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
                        if (cursorRow == endRow) {
                            break;
                        }
                    } else {
                        cursorRow--;
                        mBandLineError += absDeltaColumn;
                        if (mBandLineError > absDeltaRow) {
                            if (deltaColumn >= 0) {
                                cursorColumn++;
                            } else {
                                cursorColumn--;
                            }
                            mBandLineError -= absDeltaRow;
                        }
                        PlotBg2Block(cursorColumn, cursorRow, colorIndex, mShots[shotIndex].mPlayerIndex);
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

void MultiFlyerShotScene::RefreshBandLinesIfBandShot(s32 shotIndex) {
    for (s32 i = 0; i < 2; i++) {
        u8 bandShotNumber = mBandShotNumbers[i];
        if (bandShotNumber && shotIndex + 1 == bandShotNumber) {
            RefreshBandLines(shotIndex);
        }
    }
}

void MultiFlyerShotScene::PlotBg2Block(s32 plotHorizontal, s32 pixelRow, s32 colorIndex, s32 playerIndex) {
    s32 blockColumn;
    s32 i;
    s32 j;
    s32 pixelRowOffset;
    s32 blockRowOffset;
    s32 centerHorizontal = plotHorizontal;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            s32 pixelVertical = pixelRow - 1 + i;
            plotHorizontal = centerHorizontal - 1 + j;
            blockColumn = plotHorizontal >> 3;
            blockRowOffset = pixelVertical >> 3;
            blockRowOffset <<= 5;
            pixelRowOffset = (pixelVertical & 7) << 2;
            u8 *bitmapStart;
            if (gOwnParticipantIndex & 1) {
                if (playerIndex) {
                    bitmapStart = SUB_BG2_CHAR_U8();
                } else {
                    bitmapStart = BG2_CHAR_U8();
                }
            } else {
                if (!playerIndex) {
                    bitmapStart = SUB_BG2_CHAR_U8();
                } else {
                    bitmapStart = BG2_CHAR_U8();
                }
            }
            u8 *blockAddress = bitmapStart + ((blockColumn + blockRowOffset) << 5);
            *(u32 *) (blockAddress + pixelRowOffset) |= colorIndex << ((plotHorizontal & 7) << 2);
        }
    }
}

void MultiFlyerShotScene::ClearBandNearFixedPointOrReflected(s32 playerIndex) {
    u8 *bandShotNumber = &mBandShotNumbers[playerIndex];
    s32 shotIndex = *bandShotNumber;
    if (!shotIndex) {
        return;
    }
    shotIndex--;
    s32 deltaColumn = 128 - (mShots[shotIndex].mPosX >> 12);
    s32 deltaRow;
    if (playerIndex == 0) {
        deltaRow = 64 - (mShots[shotIndex].mPosY >> 12);
    } else {
        deltaRow = -96 - (mShots[shotIndex].mPosY >> 12);
    }
    if (!(deltaColumn >= -6 && deltaColumn <= 6 && deltaRow >= -6 && deltaRow <= 6)) {
        if (!mShots[shotIndex].mWasReflected) {
            return;
        }
    }
    if (mShots[shotIndex].mState != SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE) {
        return;
    }
    *bandShotNumber = 0;
    if (!gOwnParticipantIndex) {
        if (playerIndex == 0) {
            MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
        } else {
            MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
        }
    } else {
        if (playerIndex != 0) {
            MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
        } else {
            MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
        }
    }
}

void MultiFlyerShotScene::AddScorePopup(s32 popupHorizontal, s32 popupVertical, s32 score, u8 playerIndex) {
    if (mState == MULTI_FLYER_SHOT_SCENE_STATE_ENDING) {
        return;
    }
    for (s32 i = 9; i >= 0; i--) {
        if (!mScorePopups[i].mTimer) {
            mScorePopups[i].mPosX = popupHorizontal;
            mScorePopups[i].mPosY = popupVertical;
            mScorePopups[i].mTimer = 48;
            mScorePopups[i].mScore = score;
            mScorePopups[i].mPlayerIndex = playerIndex;
            if (score == 1000) {
                if (popupVertical > 0) {
                    mScorePopups[i].mVelocityY = -1024;
                } else {
                    mScorePopups[i].mVelocityY = 1024;
                }
            } else {
                mScorePopups[i].mVelocityY = 0;
            }
            return;
        }
    }
}

void MultiFlyerShotScene::AdvanceScorePopups() {
    for (s32 i = 0; i < 10; i++) {
        if (mScorePopups[i].mTimer) {
            mScorePopups[i].mTimer--;
            if ((s16) mScorePopups[i].mTimer < 0) {
                mScorePopups[i].mTimer = 0;
            }
            if (mScorePopups[i].mVelocityY) {
                if (mScorePopups[i].mVelocityY > 0) {
                    mScorePopups[i].mVelocityY += 256;
                } else {
                    mScorePopups[i].mVelocityY -= 256;
                }
                mScorePopups[i].mPosY += mScorePopups[i].mVelocityY;
                s32 verticalPos = mScorePopups[i].mPosY >> 12;
                if (verticalPos <= 160 && verticalPos > 0) {
                    mScorePopups[i].mVelocityY = 0;
                } else if (verticalPos >= -192 && verticalPos < 0) {
                    mScorePopups[i].mVelocityY = 0;
                }
            }
        }
    }
}

void MultiFlyerShotScene::DrawScorePopups() {
    for (s32 i = 0; i < 10; i++) {
        if (mScorePopups[i].mTimer) {
            s32 drawHorizontal = mScorePopups[i].mPosX >> 12;
            s32 drawVertical = mScorePopups[i].mPosY >> 12;
            s32 score = mScorePopups[i].mScore;
            if (gOwnParticipantIndex) {
                drawHorizontal = 256 - drawHorizontal;
                drawVertical = -(drawVertical + 32);
            }
            s32 digitCount = 0;
            u32 remainingScore = score;
            while (remainingScore != 0) {
                remainingScore /= 10;
                digitCount = digitCount + 1u;
                digitCount = (s32) digitCount;
            }
            s32 digitHorizontalOffset = (1 - digitCount) * -7;
            while (score > 0) {
                s32 digit = score % 10;
                if (digit == 1) {
                    digitHorizontalOffset += 2;
                }
                s32 digitSetOffset;
                switch (mScorePopups[i].mPlayerIndex) {
                    case 0:
                        digitSetOffset = 20;
                        break;

                    case 1:
                        digitSetOffset = 80;
                        break;

                    case 2:
                        digitSetOffset = 0;
                        break;

                    case 3:
                        digitSetOffset = 40;
                        break;

                    default:
                        digitSetOffset = 60;
                        break;
                }

                DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[digit + digitSetOffset],
                                                drawHorizontal + digitHorizontalOffset, drawVertical, -1, 0);
                score /= 10;
                digitHorizontalOffset -= 14;
            }
        }
    }
}

void MultiFlyerShotScene::EnterEndStateWhenSecondsRunOut() {
    if (mSecondsRemaining != 0) {
        return;
    }
    if (mState != MULTI_FLYER_SHOT_SCENE_STATE_PLAY) {
        return;
    }
    mState = MULTI_FLYER_SHOT_SCENE_STATE_ENDING;
    mEndTimer = 64;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    ClearShotFlags();
    mEntriesAndCounters.StartOffsetMove(0xc0000);
    SetLowMusicTargetBigStepFlagOn();
}

void MultiFlyerShotScene::AddBurst(s32 burstHorizontal, s32 burstVertical, s32 playerIndex, s32 score) {
    for (s32 i = 0; i < 10; i++) {
        if (!mBursts[i].mIsActive) {
            mBursts[i].mPosX = burstHorizontal;
            mBursts[i].mPosY = burstVertical;
            mBursts[i].mIsActive = 1;
            mBursts[i].mIsShown = 1;
            mBursts[i].mImageShownFrames = 0;
            mBursts[i].mImageIndex = 0;
            mBursts[i].mPlayerIndex = playerIndex;
            mBursts[i].mScore = score;
            return;
        }
    }
}

void MultiFlyerShotScene::AdvanceBurstsThenAddScore() {
    for (s32 i = 0; i < 10; i++) {
        if (mBursts[i].mIsActive) {
            mBursts[i].mImageShownFrames++;
            if (mBursts[i].mImageShownFrames >= 6) {
                mBursts[i].mImageShownFrames = 0;
                mBursts[i].mImageIndex++;
                if ((s32) mBursts[i].mImageIndex >= 5) {
                    mBursts[i].mIsShown = 0;
                    mBursts[i].mIsActive = 0;
                    if (mBursts[i].mScore) {
                        AddToCounterIfLive(mBursts[i].mPlayerIndex, (s16) mBursts[i].mScore);
                        AddScorePopup(mBursts[i].mPosX, mBursts[i].mPosY, mBursts[i].mScore, mBursts[i].mPlayerIndex);
                    }
                }
            }
        }
    }
}

void MultiFlyerShotScene::DrawBursts() {
    for (s32 i = 0; i < 10; i++) {
        if (mBursts[i].mIsShown) {
            s32 drawVertical = mBursts[i].mPosY;
            s32 drawHorizontal = mBursts[i].mPosX;
            u8 imageIndex = mBursts[i].mImageIndex;
            drawVertical >>= 12;
            drawHorizontal >>= 12;
            if (gOwnParticipantIndex) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawEntriesOnBoth(gBurstImageEntries[imageIndex], drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::ClearFlyers() {
    for (s32 i = 0; i < 10; i++) {
        mFlyers[i].mIsActive = 0;
        mFlyers[i].mState = MULTI_FLYER_STATE_ENTER_RANDOM_PATTERN;
        mFlyers[i].mStep = MULTI_FLYER_STEP_START;
        mFlyers[i].mIsShown = 0;
    }
}

void MultiFlyerShotScene::StartFlyerWhenBelowLimit() {
    if (mFlyerTimer) {
        mFlyerTimer--;
        return;
    }
    s32 activeCount = 0;
    for (s32 i = 0; i < 10; i++) {
        if (mFlyers[i].mIsActive) {
            activeCount++;
        }
    }
    s32 limit;
    if (mSecondsRemaining >= 30) {
        limit = 2;
    } else if (mSecondsRemaining >= 20) {
        limit = 3;
    } else {
        limit = 4;
    }
    if (activeCount >= limit) {
        return;
    }
    for (s32 i = 0; i < 10; i++) {
        if (!mFlyers[i].mIsActive) {
            mFlyers[i].mIsShown = 0;
            mFlyers[i].mIsActive = 1;
            mFlyers[i].mState = MULTI_FLYER_STATE_ENTER_RANDOM_PATTERN;
            mFlyers[i].mStep = MULTI_FLYER_STEP_START;
            mFlyers[i].mPlayingSoundId = 0;
            mFlyerTimer = 32;
            u8 bonusIndex = MULTI_FLYER_BONUS_INDEX_NONE;
            s32 randomValue = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 10 >> 15;
            if (randomValue == 1 || randomValue == 8) {
                bonusIndex = AddBonus(i);
            }
            mFlyers[i].mBonusIndex = bonusIndex;
            return;
        }
    }
}

void MultiFlyerShotScene::AdvanceFlyers() {
    for (s32 i = 0; i < 10; i++) {
        if (mFlyers[i].mIsActive) {
            (this->*gMultiFlyerStateAdvanceFuncs[mFlyers[i].mState])(i);
            RemoveFlyerAndAddBurstIfShotNear(i);
        }
    }
}

void MultiFlyerShotScene::DrawFlyers() {
    s32 imageIndex;
    for (s32 i = 0; i < 10; i++) {
        if (mFlyers[i].mIsShown) {
            u8 direction = mFlyers[i].mDirection;
            s32 drawVertical = mFlyers[i].mPosY;
            s32 drawHorizontal = mFlyers[i].mPosX;
            drawVertical >>= 12;
            drawHorizontal >>= 12;
            imageIndex = direction + 2;
            if (gOwnParticipantIndex) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawEntriesOnBoth(gFlyerEntriesByIndex[imageIndex], drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::RemoveFlyerAndAddBurstIfShotNear(s32 flyerIndex) {
    if (!mFlyers[flyerIndex].mState) {
        return;
    }
    if (!mFlyers[flyerIndex].mStep) {
        return;
    }
    for (s32 i = 0; i < 48; i++) {
        if (!mShots[i].mIsActive) {
            continue;
        }
        if (mShots[i].mState < SHOT_STATE_FLIGHT_THEN_ENTER_REMOVE) {
            continue;
        }
        s32 horizontalDifference = mFlyers[flyerIndex].mPosX - mShots[i].mPosX >> 12;
        s32 verticalDifference = mFlyers[flyerIndex].mPosY - mShots[i].mPosY >> 12;
        if (ComputeSquareRoot(horizontalDifference * horizontalDifference + verticalDifference * verticalDifference) >
            24) {
            continue;
        }
        s32 sentAwayCount = mShots[i].mSentAwayCount;
        if (sentAwayCount >= 3) {
            sentAwayCount = 3;
        }
        AddBurst(mFlyers[flyerIndex].mPosX, mFlyers[flyerIndex].mPosY, mShots[i].mPlayerIndex,
                 gMultiScoreBySentAwayCount[sentAwayCount]);
        mFlyers[flyerIndex].mIsShown = 0;
        mFlyers[flyerIndex].mIsActive = 0;
        mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsActive = 0;
        mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsShown = 0;
        u8 shotPlayerIndex = mShots[i].mPlayerIndex;
        if (shotPlayerIndex && gOwnParticipantIndex || !shotPlayerIndex && !gOwnParticipantIndex) {
            if (mFlyers[flyerIndex].mBonusIndex == MULTI_FLYER_BONUS_INDEX_NONE) {
                s32 soundOffset = mShots[i].mSentAwayCount;
                if (soundOffset >= 4) {
                    soundOffset = 4;
                }
                StartSound2(soundOffset + 223);
            }
        } else if (mFlyers[flyerIndex].mBonusIndex == MULTI_FLYER_BONUS_INDEX_NONE) {
            StartSound2(NCS_SE_VS_JUGEM_HIT_RV);
        }
        mShots[i].mSentAwayCount++;
        StartBonusFloatAway(flyerIndex, mFlyers[flyerIndex].mBonusIndex);
        return;
    }
}

void MultiFlyerShotScene::EnterRandomPatternState(s32 flyerIndex) {
    u32 randomValue = AdvanceRandomAndSetCaller();
    u8 bonusIndex = mFlyers[flyerIndex].mBonusIndex;
    s32 pattern = ((randomValue >> 16 & 0x7fff) * 3 >> 15) + 1;
    if (bonusIndex != MULTI_FLYER_BONUS_INDEX_NONE && pattern == 1) {
        pattern = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) + 2;
    }
    mFlyers[flyerIndex].mState = pattern;
}

void MultiFlyerShotScene::AdvanceSweep(s32 flyerIndex) {
    (this->*gMultiFlyerSweepStepAdvanceFuncs[mFlyers[flyerIndex].mStep])(flyerIndex);
}

void MultiFlyerShotScene::StartSweep(s32 flyerIndex) {
    u32 sideFlag = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    mFlyers[flyerIndex].mDirection = sideFlag;
    if (sideFlag) {
        mFlyers[flyerIndex].mIsShown = 1;
        mFlyers[flyerIndex].mPosX = -0x10000;
        mFlyers[flyerIndex].mVelocityX = 1024;
    } else {
        mFlyers[flyerIndex].mIsShown = 1;
        mFlyers[flyerIndex].mPosX = 0x110000;
        mFlyers[flyerIndex].mVelocityX = -1024;
    }
    mFlyers[flyerIndex].mPosY = gSweepRowPosYs[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15] << 12;
    mFlyers[flyerIndex].mRepeatsRemaining = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15) + 2;
    mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_MOVE;
    u8 markerIndex = AddFlyerMarker(flyerIndex);
    if (markerIndex != 255) {
        mFlyers[flyerIndex].mMarkerIndex = markerIndex;
    }
}

void MultiFlyerShotScene::AdvanceSweepMove(s32 flyerIndex) {
    if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
        mFlyers[flyerIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 222, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    }
    mFlyers[flyerIndex].mPosX += mFlyers[flyerIndex].mVelocityX;
    s32 *fixedPosPtr = &mFlyers[flyerIndex].mPosX;
    s32 horizontalPos = mFlyers[flyerIndex].mPosX >> 12;
    s32 speedLimit = 8192;
    if (mSecondsRemaining >= 30) {
        speedLimit = 6144;
    }
    s32 *velocityPtr = &mFlyers[flyerIndex].mVelocityX;
    u8 *directionPtr = &mFlyers[flyerIndex].mDirection;
    if (mFlyers[flyerIndex].mDirection) {
        if (horizontalPos >= 192) {
            if (*velocityPtr >= speedLimit >> 1) {
                *velocityPtr -= 128;
            }
        } else if (*velocityPtr <= speedLimit) {
            *velocityPtr += 512;
        }
        if (horizontalPos < 240) {
            return;
        }
        if (mFlyers[flyerIndex].mRepeatsRemaining && mSecondsRemaining) {
            *fixedPosPtr = 0xf0000;
            *velocityPtr = 0;
            *directionPtr ^= 1;
            mFlyers[flyerIndex].mTimer = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) * 2 + 16;
            mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_PAUSE;
            return;
        }
        mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_UNTIL_OFF_SCREEN;
        return;
    }
    if (horizontalPos <= 64) {
        if (*velocityPtr < -(speedLimit >> 1)) {
            *velocityPtr += 128;
        }
    } else if (*velocityPtr >= -speedLimit) {
        *velocityPtr -= 512;
    }
    if (horizontalPos > 16) {
        return;
    }
    if (mFlyers[flyerIndex].mRepeatsRemaining && mSecondsRemaining) {
        *fixedPosPtr = 0x10000;
        *velocityPtr = 0;
        *directionPtr ^= 1;
        mFlyers[flyerIndex].mTimer = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) * 2 + 16;
        mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_PAUSE;
        return;
    }
    mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_UNTIL_OFF_SCREEN;
}

void MultiFlyerShotScene::AdvanceSweepPause(s32 flyerIndex) {
    u16 *timerPtr = &mFlyers[flyerIndex].mTimer;
    if (*timerPtr) {
        *timerPtr = *timerPtr - 1;
        if ((s16) *timerPtr < 0) {
            *timerPtr = 0;
        }
    } else {
        mFlyers[flyerIndex].mStep = MULTI_FLYER_SWEEP_STEP_MOVE;
        mFlyers[flyerIndex].mRepeatsRemaining--;
    }
}

void MultiFlyerShotScene::AdvanceSweepUntilOffscreen(s32 flyerIndex) {
    u8 *bonusIndexPtr = &mFlyers[flyerIndex].mBonusIndex;
    if (*bonusIndexPtr != MULTI_FLYER_BONUS_INDEX_NONE) {
        mFlyers[flyerIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 222, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    }
    mFlyers[flyerIndex].mPosX += mFlyers[flyerIndex].mVelocityX;
    s32 horizontalPos = mFlyers[flyerIndex].mPosX >> 12;
    if (horizontalPos < 272 && horizontalPos > -16) {
        return;
    }
    mFlyers[flyerIndex].mIsActive = 0;
    mFlyers[flyerIndex].mIsShown = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsActive = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsShown = 0;
    RemoveBonusOfFlyer(flyerIndex, *bonusIndexPtr);
}

void MultiFlyerShotScene::AdvanceOrbit(s32 flyerIndex) {
    if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
        mFlyers[flyerIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 222, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    }
    (this->*gMultiFlyerOrbitStepAdvanceFuncs[mFlyers[flyerIndex].mStep])(flyerIndex);
    if (mFlyers[flyerIndex].mPosX >> 12 >= 128) {
        mFlyers[flyerIndex].mDirection = 0;
    } else {
        mFlyers[flyerIndex].mDirection = 1;
    }
}

void MultiFlyerShotScene::StartOrbit(s32 flyerIndex) {
    u32 sideFlag = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    s32 angleStepMagnitude = 192;
    if (mSecondsRemaining >= 30) {
        angleStepMagnitude = 128;
    }
    if (sideFlag) {
        if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
            StartSound2(NCS_SE_VS_JUGEM_STAR_APPEAR_L);
        }
        mFlyers[flyerIndex].mPosX = -0x10000;
        mFlyers[flyerIndex].mAngle = ANGLE_HALF_TURN;
        mFlyers[flyerIndex].mAngleStep = -angleStepMagnitude;
    } else {
        if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
            StartSound2(NCS_SE_VS_JUGEM_STAR_APPEAR_R);
        }
        mFlyers[flyerIndex].mPosX = 0x110000;
        mFlyers[flyerIndex].mAngle = 0;
        mFlyers[flyerIndex].mAngleStep = angleStepMagnitude;
    }
    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) {
        mFlyers[flyerIndex].mCenterPosY = 0x40000;
    } else {
        mFlyers[flyerIndex].mCenterPosY = -0x60000;
    }
    mFlyers[flyerIndex].mAmplitude = 0x90000;
    mFlyers[flyerIndex].mRepeatsRemaining = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) + 1;
    mFlyers[flyerIndex].mStep = MULTI_FLYER_ORBIT_STEP_UNTIL_REPEATS_END;
    mFlyers[flyerIndex].mIsShown = 1;
    u8 markerIndex = AddFlyerMarker(flyerIndex);
    if (markerIndex != 255) {
        mFlyers[flyerIndex].mMarkerIndex = markerIndex;
    }
}

void MultiFlyerShotScene::AdvanceOrbitUntilRepeatsEnd(s32 flyerIndex) {
    s32 *amplitudePtr = &mFlyers[flyerIndex].mAmplitude;
    s32 cosineIndex;
    s32 sineIndex;
    s32 verticalOffset;
    if (*amplitudePtr > 0x70000) {
        *amplitudePtr -= 1024;
    }
    mFlyers[flyerIndex].mAngle += mFlyers[flyerIndex].mAngleStep;
    cosineIndex = (mFlyers[flyerIndex].mAngle >> 4) * 2 + 1;
    mFlyers[flyerIndex].mPosX =
        MUL_FIXED12_ROUNDED(FX_SinCosTable_[cosineIndex], mFlyers[flyerIndex].mAmplitude) + 0x80000;
    sineIndex = (mFlyers[flyerIndex].mAngle >> 4) * 2;
    verticalOffset = MUL_FIXED12_ROUNDED((*((&FX_SinCosTable_[sineIndex]))), mFlyers[flyerIndex].mAmplitude) * 3;
    mFlyers[flyerIndex].mPosY = mFlyers[flyerIndex].mCenterPosY + (verticalOffset >> 2);
    u32 completionAngle = 0;
    if ((s16) mFlyers[flyerIndex].mAngleStep < 0) {
        completionAngle = ANGLE_HALF_TURN;
    }
    u16 *anglePtr = &mFlyers[flyerIndex].mAngle;
    if (completionAngle != *anglePtr) {
        return;
    }
    u8 *repeatsRemainingPtr = &mFlyers[flyerIndex].mRepeatsRemaining;
    *repeatsRemainingPtr = *repeatsRemainingPtr - 1;
    if (*repeatsRemainingPtr == 0) {
        mFlyers[flyerIndex].mStep = MULTI_FLYER_ORBIT_STEP_UNTIL_OFF_SCREEN;
    }
}

void MultiFlyerShotScene::AdvanceOrbitUntilOffscreen(s32 flyerIndex) {
    s32 *amplitudePtr = &mFlyers[flyerIndex].mAmplitude;
    u32 cosineIndex;
    s16 sineValue;
    s32 verticalOffset;
    if (*amplitudePtr < 0x90000) {
        *amplitudePtr += 1024;
    }
    mFlyers[flyerIndex].mAngle += mFlyers[flyerIndex].mAngleStep;
    cosineIndex = (mFlyers[flyerIndex].mAngle >> 4) * 2 + 1;
    mFlyers[flyerIndex].mPosX =
        MUL_FIXED12_ROUNDED(FX_SinCosTable_[cosineIndex], mFlyers[flyerIndex].mAmplitude) + 0x80000;
    sineValue = FX_SinIdx(mFlyers[flyerIndex].mAngle);
    verticalOffset = MUL_FIXED12_ROUNDED(sineValue, mFlyers[flyerIndex].mAmplitude) * 3 >> 2;
    mFlyers[flyerIndex].mPosY = mFlyers[flyerIndex].mCenterPosY + verticalOffset;
    s32 horizontalPos = mFlyers[flyerIndex].mPosX >> 12;
    if (horizontalPos < 272 && horizontalPos > -16) {
        return;
    }
    RemoveBonusOfFlyer(flyerIndex, mFlyers[flyerIndex].mBonusIndex);
    mFlyers[flyerIndex].mIsActive = 0;
    mFlyers[flyerIndex].mIsShown = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsActive = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsShown = 0;
}

void MultiFlyerShotScene::AdvanceWave(s32 flyerIndex) {
    if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
        mFlyers[flyerIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mFlyers[flyerIndex].mPlayingSoundId, 1, 222, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mFlyers[flyerIndex].mPosX), 0);
    }
    (this->*gMultiFlyerWaveStepAdvanceFuncs[mFlyers[flyerIndex].mStep])(flyerIndex);
}

void MultiFlyerShotScene::StartWave(s32 flyerIndex) {
    u32 sideFlag = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    mFlyers[flyerIndex].mDirection = sideFlag;
    if (sideFlag) {
        mFlyers[flyerIndex].mPosX = -0x10000;
        mFlyers[flyerIndex].mVelocityX = 0x1000;
        if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
            StartSound2(NCS_SE_VS_JUGEM_STAR_APPEAR_L);
        }
    } else {
        mFlyers[flyerIndex].mPosX = 0x110000;
        mFlyers[flyerIndex].mVelocityX = -0x1000;
        if (mFlyers[flyerIndex].mBonusIndex != MULTI_FLYER_BONUS_INDEX_NONE) {
            StartSound2(NCS_SE_VS_JUGEM_STAR_APPEAR_R);
        }
    }
    mFlyers[flyerIndex].mIsShown = 1;
    mFlyers[flyerIndex].mStep = MULTI_FLYER_WAVE_STEP_UNTIL_OFF_SCREEN;
    mFlyers[flyerIndex].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 12;
    if (mSecondsRemaining >= 30) {
        mFlyers[flyerIndex].mAngleStep = 128;
    } else {
        mFlyers[flyerIndex].mAngleStep = 192;
    }
    mFlyers[flyerIndex].mAmplitude = 0x90000;
    u8 markerIndex = AddFlyerMarker(flyerIndex);
    if (markerIndex != 255) {
        mFlyers[flyerIndex].mMarkerIndex = markerIndex;
    }
}

void MultiFlyerShotScene::AdvanceWaveUntilOffscreen(s32 flyerIndex) {
    u16 *anglePtr = &mFlyers[flyerIndex].mAngle;
    s32 sineValue;
    *anglePtr += mFlyers[flyerIndex].mAngleStep;
    mFlyers[flyerIndex].mPosX += mFlyers[flyerIndex].mVelocityX;
    sineValue = FX_SinIdx(*anglePtr);
    mFlyers[flyerIndex].mPosY = MUL_FIXED12_ROUNDED(mFlyers[flyerIndex].mAmplitude, sineValue) - 0x10000;
    s32 horizontalPos = mFlyers[flyerIndex].mPosX >> 12;
    if (mFlyers[flyerIndex].mDirection) {
        if (horizontalPos >= 272) {
            mFlyers[flyerIndex].mStep = MULTI_FLYER_WAVE_STEP_REMOVE;
        }
    } else if (horizontalPos <= -16) {
        mFlyers[flyerIndex].mStep = MULTI_FLYER_WAVE_STEP_REMOVE;
    }
}

void MultiFlyerShotScene::RemoveFlyer(s32 flyerIndex) {
    RemoveBonusOfFlyer(flyerIndex, mFlyers[flyerIndex].mBonusIndex);
    mFlyers[flyerIndex].mIsActive = 0;
    mFlyers[flyerIndex].mIsShown = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsActive = 0;
    mFlyerMarkers[mFlyers[flyerIndex].mMarkerIndex].mIsShown = 0;
}

void MultiFlyerShotScene::ResetCountdown() {
    mSecondsRemaining = 40;
    mSecondFrames = 0;
    mIsCountdownShown = 0;
    mIsCountdownStarted = 0;
}

void MultiFlyerShotScene::StartCountdown() {
    mIsCountdownStarted = 1;
    mIsCountdownShown = 1;
}

void MultiFlyerShotScene::AdvanceSecondsRemaining() {
    if (!mIsCountdownStarted) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames < FRAMES_PER_SECOND) {
        return;
    }
    mSecondFrames = 0;
    mSecondsRemaining--;
    if ((s32) mSecondsRemaining <= 0) {
        mSecondsRemaining = 0;
        mIsCountdownStarted = 0;
    }
    s32 seconds = mSecondsRemaining;
    if (seconds >= 11) {
        return;
    }
    if (seconds >= 7) {
        StartSound2(NCS_SE_VS_COUNT_A2);
    } else if (seconds >= 4) {
        StartSound2(NCS_SE_VS_COUNT_A1);
    } else if (seconds >= 1) {
        StartSound2(NCS_SE_VS_COUNT_A0);
    } else {
        StartSound2(NCS_SE_VS_TIMEUP_A);
    }
}

void MultiFlyerShotScene::DrawSecondsRemaining() {
    if (!mIsCountdownShown) {
        return;
    }
    s32 layerOffset = GetScreenGap();
    s32 drawVertical = (mEntriesAndCounters.mOffset.mY >> 12) - 184 - layerOffset;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[3], 128, drawVertical, NULL);
    DrawNumberByDivision(128, drawVertical + 16, mSecondsRemaining, -1, 0, NUMBER_ALIGNMENT_CENTERED_ON_X, 0);
}

void MultiFlyerShotScene::ClearBonuses() {
    for (s32 i = 0; i < 8; i++) {
        mBonuses[i].mIsActive = 0;
        mBonuses[i].mIsShown = 0;
        mBonuses[i].mState = BONUS_STATE_SHOW_AND_ENTER_FOLLOW;
    }
}

u8 MultiFlyerShotScene::AddBonus(s32 flyerIndex) {
    for (s32 i = 0; i < 8; i++) {
        if (!mBonuses[i].mIsActive) {
            mBonuses[i].mIsActive = 1;
            mBonuses[i].mIsShown = 0;
            mBonuses[i].mState = BONUS_STATE_SHOW_AND_ENTER_FOLLOW;
            mBonuses[i].mFlyerIndex = flyerIndex;
            return i;
        }
    }
    return 255;
}

void MultiFlyerShotScene::AdvanceBonuses() {
    for (s32 i = 0; i < 8; i++) {
        if (mBonuses[i].mIsActive) {
            (this->*gMultiBonusStateAdvanceFuncs[mBonuses[i].mState])(i);
        }
    }
}

void MultiFlyerShotScene::DrawBonuses() {
    for (s32 i = 0; i < 8; i++) {
        if (mBonuses[i].mIsShown) {
            s32 drawHorizontal = mBonuses[i].mPosX >> 12;
            s32 drawVertical = mBonuses[i].mPosY >> 12;
            if (gOwnParticipantIndex) {
                drawHorizontal = 256 - drawHorizontal;
                drawVertical = -(drawVertical + 32);
            }
            DrawEntriesOnBoth(gBonusImage, drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::RemoveBonusOfFlyer(s32 flyerIndex, s32 bonusIndex) {
    if (bonusIndex == 255) {
        return;
    }
    if (mBonuses[bonusIndex].mIsActive == 0) {
        return;
    }
    if (flyerIndex == mBonuses[bonusIndex].mFlyerIndex) {
        mBonuses[bonusIndex].mIsActive = 0;
        mBonuses[bonusIndex].mIsShown = 0;
    }
}

void MultiFlyerShotScene::StartBonusFloatAway(s32 flyerIndex, s32 bonusIndex) {
    if (bonusIndex == 255) {
        return;
    }
    if (mBonuses[bonusIndex].mIsActive == 0) {
        return;
    }
    if (flyerIndex != mBonuses[bonusIndex].mFlyerIndex) {
        return;
    }
    if (mBonuses[bonusIndex].mState != BONUS_STATE_FOLLOW_FLYER) {
        return;
    }
    mBonuses[bonusIndex].mState = BONUS_STATE_FLOAT_AWAY_THEN_ADD_BONUS;
    mBonuses[bonusIndex].mFlyerIndex = BONUS_FLYER_INDEX_NONE;
    mBonuses[bonusIndex].mPuffFrames = 0;
    mBonuses[bonusIndex].mFloatStartPosX = mBonuses[bonusIndex].mPosX;
    mBonuses[bonusIndex].mFloatStartPosY = mBonuses[bonusIndex].mPosY;
    if ((mBonuses[bonusIndex].mPosY >> 12) < -16) {
        mBonuses[bonusIndex].mVelocityY = -256;
        if (gOwnParticipantIndex & 1) {
            StartSound2(NCS_SE_VS_JUGEM_HIT_STAR_OK);
        } else {
            StartSound2(NCS_SE_VS_JUGEM_HIT_STAR_NG);
        }
    } else {
        mBonuses[bonusIndex].mVelocityY = 256;
        if (gOwnParticipantIndex & 1) {
            StartSound2(NCS_SE_VS_JUGEM_HIT_STAR_NG);
        } else {
            StartSound2(NCS_SE_VS_JUGEM_HIT_STAR_OK);
        }
    }
}

void MultiFlyerShotScene::ShowAndEnterFollowState(s32 bonusIndex) {
    mBonuses[bonusIndex].mPosX = mFlyers[mBonuses[bonusIndex].mFlyerIndex].mPosX;
    mBonuses[bonusIndex].mPosY = mFlyers[mBonuses[bonusIndex].mFlyerIndex].mPosY;
    mBonuses[bonusIndex].mIsShown = 1;
    mBonuses[bonusIndex].mState = BONUS_STATE_FOLLOW_FLYER;
}

void MultiFlyerShotScene::AdvanceFollowFlyer(s32 bonusIndex) {
    mBonuses[bonusIndex].mPosX = mFlyers[mBonuses[bonusIndex].mFlyerIndex].mPosX;
    mBonuses[bonusIndex].mPosY = mFlyers[mBonuses[bonusIndex].mFlyerIndex].mPosY;
}

void MultiFlyerShotScene::AdvanceFloatAwayThenAddBonus(s32 bonusIndex) {
    mBonuses[bonusIndex].mPuffFrames++;
    if (mBonuses[bonusIndex].mPuffFrames >= 4) {
        mBonuses[bonusIndex].mPuffFrames = 0;
        AddBonusPuff(bonusIndex);
    }
    s32 verticalSpeed = mBonuses[bonusIndex].mVelocityY;
    if (verticalSpeed < 0) {
        if (verticalSpeed > -0x3000) {
            verticalSpeed -= 0x80;
        }
    } else if (verticalSpeed < 0x3000) {
        verticalSpeed += 0x80;
    }
    mBonuses[bonusIndex].mVelocityY = verticalSpeed;
    mBonuses[bonusIndex].mPosY += mBonuses[bonusIndex].mVelocityY;
    s32 verticalPos = mBonuses[bonusIndex].mPosY >> 12;
    s32 exitSide = 0;
    if (verticalSpeed < 0) {
        if (verticalPos <= -256) {
            mBonuses[bonusIndex].mIsActive = 0;
            mBonuses[bonusIndex].mIsShown = 0;
            exitSide = 1;
        }
    } else if (verticalPos >= 224) {
        mBonuses[bonusIndex].mIsActive = 0;
        mBonuses[bonusIndex].mIsShown = 0;
        exitSide = 2;
    }
    if (exitSide == 0) {
        return;
    }
    if (mState != MULTI_FLYER_SHOT_SCENE_STATE_PLAY) {
        return;
    }
    if (exitSide & 1) {
        AddToCounterIfLive(1, 1000);
        AddToCounterIfLive(3, 1000);
        AddScorePopup(mBonuses[bonusIndex].mPosX, mBonuses[bonusIndex].mPosY, 1000, 1);
    } else {
        AddToCounterIfLive(0, 1000);
        AddToCounterIfLive(2, 1000);
        AddScorePopup(mBonuses[bonusIndex].mPosX, mBonuses[bonusIndex].mPosY, 1000, 0);
    }
    if (gOwnParticipantIndex != 0) {
        StartSound2(NCS_SE_VS_JUGEM_STAR_POINT);
    }
    AddBonusSparks(bonusIndex);
}

void MultiFlyerShotScene::ResetBackgroundScroll() {
    mBackgroundScroll = 0;
    if (gOwnParticipantIndex & 1) {
        mBackgroundScrollPerCall = 0x800;
    } else {
        mBackgroundScrollPerCall = -0x800;
    }
}

void MultiFlyerShotScene::AdvanceBackgroundScroll() {
    mBackgroundScroll += mBackgroundScrollPerCall;
    s32 scrollOffset = 0x1ff & (mBackgroundScroll >> 12);
    reg_G2_BG0OFS = scrollOffset;
    reg_G2S_DB_BG0OFS = scrollOffset;
}

void MultiFlyerShotScene::ClearFlyerMarkers() {
    s32 i;
    for (i = 0; i < 10; i++) {
        mFlyerMarkers[i].mIsActive = 0;
        mFlyerMarkers[i].mIsShown = 0;
    }
}

u8 MultiFlyerShotScene::AddFlyerMarker(s32 flyerIndex) {
    u8 markerIndex = 255;
    s32 i;
    for (i = 0; i < 10; i++) {
        if (mFlyerMarkers[i].mIsActive == 0) {
            mFlyerMarkers[i].mIsActive = 1;
            mFlyerMarkers[i].mFlyerIndex = flyerIndex;
            mFlyerMarkers[i].mAngle = 0x1800;
            mFlyerMarkers[i].mState = FLYER_MARKER_STATE_FOLLOW_FLYER_TILT;
            mFlyerMarkers[i].mTiltEaseState = 0;
            mFlyerMarkers[i].mIsShown = 0;
            markerIndex = i;
            break;
        }
    }
    return markerIndex;
}

void MultiFlyerShotScene::AdvanceFlyerMarkers() {
    s32 i;
    for (i = 0; i < 10; i++) {
        if (mFlyerMarkers[i].mIsActive != 0) {
            (this->*gMultiFlyerMarkerStateAdvanceFuncs[mFlyerMarkers[i].mState])(i);
            if (mFlyerMarkers[i].mIsShown == 0) {
                mFlyerMarkers[i].mIsShown = 1;
            }
        }
    }
}

void MultiFlyerShotScene::DrawFlyerMarkers() {
    for (s32 i = 0; i < 10; i++) {
        if (mFlyerMarkers[i].mIsShown != 0) {
            s32 tiltMatrix[4];
            s32 drawHorizontal = mFlyerMarkers[i].mPosX >> 12;
            s32 drawVertical = mFlyerMarkers[i].mPosY >> 12;
            WriteScaledRotationMatrix(tiltMatrix, 0, mFlyerMarkers[i].mAngle);
            if (gOwnParticipantIndex != 0) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawMatrixEntryOnBoth(gFlyerEntriesByIndex[4], drawHorizontal, drawVertical, -1, 0, tiltMatrix);
        }
    }
}

void MultiFlyerShotScene::FollowFlyerAndRefreshTilt(s32 markerIndex) {
    AdvanceTiltEase(markerIndex);
    s32 flyerIndex = mFlyerMarkers[markerIndex].mFlyerIndex;
    mFlyerMarkers[markerIndex].mPosX = mFlyers[flyerIndex].mPosX;
    if (gOwnParticipantIndex != 0) {
        mFlyerMarkers[markerIndex].mPosY = mFlyers[flyerIndex].mPosY - 0x18000;
    } else {
        mFlyerMarkers[markerIndex].mPosY = mFlyers[flyerIndex].mPosY + 0x18000;
    }
    RefreshTiltEaseState(markerIndex);
}

void MultiFlyerShotScene::FollowFlyerAndRefreshTilt2(s32 markerIndex) {
    AdvanceTiltEase(markerIndex);
    s32 idx = mFlyerMarkers[markerIndex].mFlyerIndex;
    mFlyerMarkers[markerIndex].mPosX = mFlyers[idx].mPosX;
    if (gOwnParticipantIndex != 0) {
        mFlyerMarkers[markerIndex].mPosY = mFlyers[idx].mPosY - 0x18000;
    } else {
        mFlyerMarkers[markerIndex].mPosY = mFlyers[idx].mPosY + 0x18000;
    }
    RefreshTiltEaseState(markerIndex);
}

void MultiFlyerShotScene::RefreshTiltEaseState(s32 markerIndex) {
    s32 horizontalPos;
    s32 verticalPos = mFlyerMarkers[markerIndex].mPosY >> 12;
    horizontalPos = mFlyerMarkers[markerIndex].mPosX >> 12;
    s32 tiltZone = 0;
    if (verticalPos <= -184) {
        tiltZone = 1;
    }
    if (verticalPos <= -104 && horizontalPos >= 88 && horizontalPos <= 184) {
        tiltZone = 1;
    }
    if (verticalPos >= 152) {
        tiltZone = 1;
    }
    if (verticalPos >= 72 && horizontalPos >= 88 && horizontalPos <= 184) {
        tiltZone = 1;
    }
    if (verticalPos <= 56 && verticalPos >= -88) {
        tiltZone = 2;
    }
    if (verticalPos >= -168 && verticalPos <= -88 && (horizontalPos <= 64 || horizontalPos >= 192)) {
        tiltZone = 2;
    }
    if (verticalPos <= 136 && verticalPos >= 56 && (horizontalPos <= 64 || horizontalPos >= 192)) {
        tiltZone = 2;
    }
    if (tiltZone == 1) {
        if (mFlyerMarkers[markerIndex].mAngle != 0x1000) {
            mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_DECREASE_ANGLE;
            mFlyerMarkers[markerIndex].mState = 1;
        } else {
            mFlyerMarkers[markerIndex].mTiltEaseState = 0;
        }
    } else if (tiltZone == 2) {
        if (mFlyerMarkers[markerIndex].mAngle != 0x1800) {
            mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_INCREASE_ANGLE;
            mFlyerMarkers[markerIndex].mState = FLYER_MARKER_STATE_FOLLOW_FLYER_TILT;
        } else {
            mFlyerMarkers[markerIndex].mTiltEaseState = 0;
        }
    }
    if (mFlyerMarkers[markerIndex].mTiltEaseState != 0) {
        return;
    }
    if (mFlyerMarkers[markerIndex].mState == FLYER_MARKER_STATE_FOLLOW_FLYER_TILT) {
        s32 zoneOneCount = 0;
        if (verticalPos <= -168) {
            zoneOneCount++;
        }
        if (verticalPos <= -88 && horizontalPos >= 64 && horizontalPos <= 192) {
            zoneOneCount++;
        }
        if (verticalPos >= 136) {
            zoneOneCount++;
        }
        if (verticalPos >= 56 && horizontalPos >= 64 && horizontalPos <= 192) {
            zoneOneCount++;
        }
        if (zoneOneCount != 0) {
            mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_DECREASE_ANGLE;
        }
    }
    if (mFlyerMarkers[markerIndex].mState == FLYER_MARKER_STATE_FOLLOW_FLYER_TILT) {
        return;
    }
    s32 zoneTwoCount = 0;
    if (verticalPos <= 72 && verticalPos >= -104) {
        zoneTwoCount++;
    }
    if (verticalPos >= -184 && verticalPos <= -104 && (horizontalPos <= 64 || horizontalPos >= 192)) {
        zoneTwoCount++;
    }
    if (verticalPos <= 152 && verticalPos >= 72 && (horizontalPos <= 64 || horizontalPos >= 192)) {
        zoneTwoCount++;
    }
    if (zoneTwoCount != 0) {
        mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_INCREASE_ANGLE;
    }
}

void MultiFlyerShotScene::AdvanceTiltEase(s32 markerIndex) {
    if (mFlyerMarkers[markerIndex].mTiltEaseState == 0) {
        return;
    }
    if (mFlyerMarkers[markerIndex].mTiltEaseState == FLYER_MARKER_TILT_EASE_INCREASE_ANGLE) {
        if (mFlyerMarkers[markerIndex].mAngle == 0x1800) {
            return;
        }
        mFlyerMarkers[markerIndex].mAngle += 224;
        if (mFlyerMarkers[markerIndex].mAngle >= 0x1800) {
            mFlyerMarkers[markerIndex].mAngle = 0x1800;
            mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_DONE;
        }
        return;
    }
    if (mFlyerMarkers[markerIndex].mTiltEaseState != FLYER_MARKER_TILT_EASE_DECREASE_ANGLE) {
        return;
    }
    if (mFlyerMarkers[markerIndex].mAngle == 0x1000) {
        return;
    }
    mFlyerMarkers[markerIndex].mAngle -= 224;
    if (mFlyerMarkers[markerIndex].mAngle <= 0x1000) {
        mFlyerMarkers[markerIndex].mAngle = 0x1000;
        mFlyerMarkers[markerIndex].mTiltEaseState = FLYER_MARKER_TILT_EASE_DONE;
    }
}

void MultiFlyerShotScene::ClearBonusPuffs() {
    s32 i;
    for (i = 0; i < 64; i++) {
        mBonusPuffs[i].mIsActive = 0;
        mBonusPuffs[i].mIsPuffShown = 0;
        mBonusPuffs[i].mImageVariant = 0;
    }
}

void MultiFlyerShotScene::AdvanceBonusPuffs() {
    s32 i;
    for (i = 0; i < 64; i++) {
        if (mBonusPuffs[i].mIsActive != 0) {
            mBonusPuffs[i].mPosX += mBonusPuffs[i].mSpeed;
            s32 frameLimit = 4;
            if (mBonusPuffs[i].mSequenceIndex == 0) {
                frameLimit = 12;
            }
            mBonusPuffs[i].mImageShownFrames++;
            if (mBonusPuffs[i].mImageShownFrames >= frameLimit) {
                mBonusPuffs[i].mImageShownFrames = 0;
                mBonusPuffs[i].mSequenceIndex++;
                if (mBonusPuffs[i].mSequenceIndex >= 4) {
                    mBonusPuffs[i].mIsPuffShown = 0;
                    mBonusPuffs[i].mIsActive = 0;
                }
            }
        }
    }
}

void MultiFlyerShotScene::DrawBonusPuffs() {
    s32 i;
    for (i = 0; i < 64; i++) {
        if (mBonusPuffs[i].mIsPuffShown != 0) {
            s32 drawHorizontal = mBonusPuffs[i].mPosX >> 12;
            s32 drawVertical = mBonusPuffs[i].mPosY >> 12;
            if (gOwnParticipantIndex != 0) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawEntriesOnBoth(gBonusPuffImages[gBonusPuffImageIndices[mBonusPuffs[i].mSequenceIndex +
                                                                      (mBonusPuffs[i].mImageVariant << 2)]],
                              drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::AddBonusPuff(s32 bonusIndex) {
    s32 i;
    for (i = 0; i < 64; i++) {
        if (mBonusPuffs[i].mIsActive == 0) {
            mBonusPuffs[i].mIsActive = 1;
            mBonusPuffs[i].mIsPuffShown = 1;
            mBonusPuffs[i].mSequenceIndex = 0;
            mBonusPuffs[i].mImageShownFrames = 0;
            mBonusPuffs[i].mPosX = mBonuses[bonusIndex].mPosX;
            mBonusPuffs[i].mPosY = mBonuses[bonusIndex].mPosY;
            if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) != 0) {
                mBonusPuffs[i].mSpeed = 1024;
                mBonusPuffs[i].mPosX += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 11;
            } else {
                mBonusPuffs[i].mSpeed = -1024;
                mBonusPuffs[i].mPosX -= ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) << 11;
            }
            if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) != 0) {
                mBonusPuffs[i].mPosY -= ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) << 11;
            } else {
                mBonusPuffs[i].mPosY += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) << 11;
            }
            if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
                mBonusPuffs[i].mImageVariant = 1;
            } else {
                mBonusPuffs[i].mImageVariant = 0;
            }
            return;
        }
    }
}

void MultiFlyerShotScene::ClearContactSparks() {
    s32 i;
    for (i = 0; i < 64; i++) {
        mContactSparks[i].mIsActive = 0;
        mContactSparks[i].mIsSparkShown = 0;
    }
}

void MultiFlyerShotScene::AdvanceContactSparks() {
    s32 i;
    s32 sineValue;
    s16 cosineValue;
    for (i = 0; i < 64; i++) {
        if (mContactSparks[i].mIsActive != 0) {
            cosineValue = FX_SinCosTable_[(mContactSparks[i].mAngle >> 4 << 1) + 1];
            mContactSparks[i].mPosX += MUL_FIXED12_ROUNDED(cosineValue, mContactSparks[i].mSpeed);
            sineValue = FX_SinCosTable_[mContactSparks[i].mAngle >> 4 << 1];
            mContactSparks[i].mPosY += MUL_FIXED12_ROUNDED(sineValue, mContactSparks[i].mSpeed);
            mContactSparks[i].mImageShownFrames++;
            if (mContactSparks[i].mImageShownFrames >=
                gContactSparkImageFrameCounts[mContactSparks[i].mSequenceIndex]) {
                mContactSparks[i].mImageShownFrames = 0;
                mContactSparks[i].mSequenceIndex++;
                if (mContactSparks[i].mSequenceIndex >= 4) {
                    mContactSparks[i].mIsActive = 0;
                    mContactSparks[i].mIsSparkShown = 0;
                } else {
                    mContactSparks[i].mImageIndex = gContactSparkImageIndices[mContactSparks[i].mSequenceIndex];
                }
            }
        }
    }
}

void MultiFlyerShotScene::DrawContactSparks() {
    s32 i;
    for (i = 0; i < 64; i++) {
        if (mContactSparks[i].mIsSparkShown != 0) {
            s32 drawHorizontal = mContactSparks[i].mPosX >> 12;
            s32 drawVertical = mContactSparks[i].mPosY >> 12;
            if (gOwnParticipantIndex != 0) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawEntriesOnBoth(gContactSparkImages[mContactSparks[i].mImageIndex], drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::AddContactSparks(s32 firstShotIndex, s32 secondShotIndex) {
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 j;
        for (j = 0; j < 64; j++) {
            if (mContactSparks[j].mIsActive == 0) {
                mContactSparks[j].mIsActive = 1;
                mContactSparks[j].mPosX = (mShots[firstShotIndex].mPosX + mShots[secondShotIndex].mPosX) >> 1;
                mContactSparks[j].mPosY = (mShots[firstShotIndex].mPosY + mShots[secondShotIndex].mPosY) >> 1;
                mContactSparks[j].mIsSparkShown = 1;
                mContactSparks[j].mSequenceIndex = 0;
                mContactSparks[j].mImageIndex = 2;
                mContactSparks[j].mImageShownFrames = 0;
                mContactSparks[j].mSpeed = 0x1c00;
                if (i == 0) {
                    mContactSparks[j].mAngle = -mShots[firstShotIndex].mAimAngle;
                } else if (i == 1) {
                    mContactSparks[j].mAngle = -mShots[secondShotIndex].mAimAngle;
                } else {
                    u16 meanAngle =
                        (u16) (-(mShots[firstShotIndex].mAimAngle + mShots[secondShotIndex].mAimAngle)) >> 1;
                    if (i == 3) {
                        meanAngle += 0x8000;
                    }
                    mContactSparks[j].mAngle = meanAngle;
                }
                break;
            }
        }
    }
}

void MultiFlyerShotScene::ClearBonusSparks() {
    s32 i;
    for (i = 0; i < 40; i++) {
        mBonusSparks[i].mIsActive = 0;
        mBonusSparks[i].mIsShown = 0;
    }
}

void MultiFlyerShotScene::AdvanceBonusSparks() {
    s32 i;
    for (i = 0; i < 40; i++) {
        if (mBonusSparks[i].mIsActive != 0) {
            mBonusSparks[i].mPosX += mBonusSparks[i].mVelocityX;
            mBonusSparks[i].mPosY += mBonusSparks[i].mVelocityY;
            if (mBonusSparks[i].mIsGravityUp == 0) {
                mBonusSparks[i].mVelocityY += 768;
            } else {
                mBonusSparks[i].mVelocityY -= 768;
            }
            s32 horizontalVelocity = mBonusSparks[i].mVelocityX;
            if (horizontalVelocity > 0) {
                mBonusSparks[i].mVelocityX = horizontalVelocity - (horizontalVelocity >> 8);
            } else if (horizontalVelocity < 0) {
                mBonusSparks[i].mVelocityX = horizontalVelocity + (horizontalVelocity >> 8);
            }
            mBonusSparks[i].mImageShownFrames++;
            if (mBonusSparks[i].mImageShownFrames >= 2) {
                mBonusSparks[i].mImageShownFrames = 0;
                mBonusSparks[i].mSequenceIndex++;
                if (mBonusSparks[i].mSequenceIndex >= 20) {
                    mBonusSparks[i].mIsShown = 0;
                    mBonusSparks[i].mIsActive = 0;
                }
            }
        }
    }
}

void MultiFlyerShotScene::DrawBonusSparks() {
    s32 i;
    for (i = 0; i < 40; i++) {
        if (mBonusSparks[i].mIsShown != 0) {
            s32 drawHorizontal = mBonusSparks[i].mPosX >> 12;
            s32 drawVertical = mBonusSparks[i].mPosY >> 12;
            if (gOwnParticipantIndex != 0) {
                drawVertical = -(drawVertical + 32);
                drawHorizontal = 256 - drawHorizontal;
            }
            DrawEntriesOnBoth(gBonusSparkImages[gBonusSparkImageIndices[mBonusSparks[i].mSequenceIndex]],
                              drawHorizontal, drawVertical, -1, -1);
        }
    }
}

void MultiFlyerShotScene::AddBonusSparks(s32 bonusIndex) {
    s32 i;
    for (i = 0; i < 5; i++) {
        s32 j;
        for (j = 0; j < 40; j++) {
            if (mBonusSparks[j].mIsActive == 0) {
                mBonusSparks[j].mIsActive = 1;
                mBonusSparks[j].mIsShown = 1;
                mBonusSparks[j].mSequenceIndex = 0;
                mBonusSparks[j].mImageShownFrames = 0;
                mBonusSparks[j].mPosX = mBonuses[bonusIndex].mPosX;
                mBonusSparks[j].mVelocityX = gBonusSparkVelocityXs[i];
                mBonusSparks[j].mVelocityY = gBonusSparkVelocityYs[i];
                if (mBonuses[bonusIndex].mPosY <= 0) {
                    mBonusSparks[j].mIsGravityUp = 1;
                    mBonusSparks[j].mPosY = mBonuses[bonusIndex].mPosY + 0x20000;
                } else {
                    mBonusSparks[j].mIsGravityUp = 0;
                    mBonusSparks[j].mVelocityY = -mBonusSparks[j].mVelocityY;
                    mBonusSparks[j].mPosY = mBonuses[bonusIndex].mPosY - 0x20000;
                }
                break;
            }
        }
    }
}

