#include "ov129/multi_catcher_scene.h"
#include "main/course_table.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov127/mover_runner_images.h"
#include "ov127/catch_burst_image_entries.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/nameplate_screen.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov129/catcher_marker_entries.h"
#include "ov129/catcher_entries.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/multi_piece_scene.h"
#include "main/main_oam_entries.h"
#include "autoload_2/approach_target_values.h"
#include "cpu_copy_clear_16.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_find_scene.h"
#include "ov127/matrix_entry.h"
#include "ov129/multi_jump_scene.h"
#include "main/wireless_connection_stages.h"
#include "main/line_attachment.h"
#include "main/textured_strip.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/minigames_text_screen.h"
// MultiThrownShot.mPosX, mPosY: where a shot waits for the player to grab it.
#define MULTI_THROWN_SHOT_WAIT_POS_X 0x80000
// MultiThrownShot.mPosX, mPosY: where a shot waits for the player to grab it.
#define MULTI_THROWN_SHOT_WAIT_POS_Y 0x28000
// MultiThrownShot.mVelocityY: the falling speed stops growing here.
#define MULTI_THROWN_SHOT_MAX_VELOCITY_Y 0x8000
// MultiThrownShot.mAcceleration: the launched shot's acceleration stops growing here.
#define MULTI_THROWN_SHOT_MAX_ACCELERATION 0x600
// MultiThrownShot.mSpeed: the launch speed computed from the drag distance stops here.
#define MULTI_THROWN_SHOT_MAX_LAUNCH_SPEED 0x9400
// MultiThrownShot.mPosX, mPosY while dragged: the position is clamped to these values.
#define MULTI_THROWN_SHOT_DRAG_MAX_POS_X 0xf8000
// MultiThrownShot.mPosX, mPosY while dragged: the position is clamped to these values.
#define MULTI_THROWN_SHOT_DRAG_MIN_POS_X 0x8000
// MultiThrownShot.mPosX, mPosY while dragged: the position is clamped to these values.
#define MULTI_THROWN_SHOT_DRAG_MAX_POS_Y 0xb8000
// MultiThrownShot.mPosX, mPosY while dragged: the position is clamped to these values.
#define MULTI_THROWN_SHOT_DRAG_MIN_POS_Y 0x8000
// MultiThrownShot.mPosY: where a landed shot is placed.
#define MULTI_THROWN_SHOT_GROUND_POS_Y 0xa8000
#include "fixed12.h"

static inline void FillHalfwordRun(void *destination, u16 data, u32 size) {
    MIi_CpuClear16(data, destination, size);
}

static inline s32 GetTouchRecordX(s32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mX;
}

static inline s32 GetTouchRecordY(s32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mY;
}

Process *CreateMultiCatcherScene(void) {
    return new MultiCatcherScene();
}

s32 MultiCatcherScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NCG_BIN);
    UncompressToHalfwords(loadedFile, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(loadedFile, 96, 416);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(loadedFile, 0, 0x800);
    FreeBlockIfNotNull(loadedFile);
    void *objectCharsFile = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCG_BIN);
    void *objectPaletteFile = LoadFileToHeapAndStoreCache(FILE_PACHINKO_D_2D_MGVS_PACHINKO_NCL_BIN);
    UncompressToHalfwords(objectCharsFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objectPaletteFile, 0, 256);
    gSubDispcntFlags |= 13;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x418;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    s32 tileIndex = 0;
    for (s32 i = 0; i < 24; i++) {
        for (s32 j = 0; j < 32; tileIndex++, j++) {
            FillHalfwordRun(SUB_BG2_SCR_U16() + j + i * 32, tileIndex, 2);
        }
    }
    ResetDrawingBg(0, 2, 0);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x208;
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN);
    UncompressToHalfwords(loadedFile, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(loadedFile, 96, 416);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(loadedFile, 0, 0x800);
    FreeBlockIfNotNull(loadedFile);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x608;
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_TAMAIRE_D_2D_HEI_TOP_DOWN_NSC_BIN);
    GXS_LoadBG0Scr(loadedFile, 0, 0x800);
    FreeBlockIfNotNull(loadedFile);
    UncompressToHalfwords(objectCharsFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objectPaletteFile, 0, 256);
    FreeBlockIfNotNull(objectCharsFile);
    FreeBlockIfNotNull(objectPaletteFile);
    ResetShotsBurstsAndCaughtKinds();
    mEntriesAndCounters.ResetAll();
    RefreshLayoutIndex();
    ResetParticipantCatchers();
    ResetRunners();
    StartIntro();
    SetScreenGap(32);
    mIsFadeClearSkipped = 1;
    mNextShotTimerByPlayer[3] = 16;
    mNextShotTimerByPlayer[2] = mNextShotTimerByPlayer[3];
    mNextShotTimerByPlayer[1] = mNextShotTimerByPlayer[2];
    mNextShotTimerByPlayer[0] = mNextShotTimerByPlayer[1];
    mState = MULTI_CATCHER_SCENE_STATE_PLAY;
    return TRUE;
}

s32 MultiCatcherScene::AdvanceOnExecute() {
    switch (mState) {
        case MULTI_CATCHER_SCENE_STATE_SETUP:
            RefreshLayoutIndex();
            ResetParticipantCatchers();
            ResetRunners();
            StartIntro();
            mNextShotTimerByPlayer[3] = 16;
            mNextShotTimerByPlayer[2] = mNextShotTimerByPlayer[3];
            mNextShotTimerByPlayer[1] = mNextShotTimerByPlayer[2];
            mNextShotTimerByPlayer[0] = mNextShotTimerByPlayer[1];
            mState = MULTI_CATCHER_SCENE_STATE_PLAY;
            break;
        case MULTI_CATCHER_SCENE_STATE_PLAY:
            AdvanceIntro();
            AdvanceSecondsRemaining();
            AddShotsWhenTimersEnd();
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceCatchBursts();
            EnterFlyToTargetWhenSecondsRunOut();
            break;
        case MULTI_CATCHER_SCENE_STATE_FINISH:
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceCatchBursts();
            if (mStateTimer != 0) {
                mStateTimer--;
            } else {
                FinishWhenFirstThreeCatchersDropped();
            }
            AdvanceValuePopups();
            break;
        case MULTI_CATCHER_SCENE_STATE_KIND_LAYER:
            AdvanceThrownShots();
            AdvanceCatchers();
            AdvanceRunners();
            AdvanceValuePopups();
            if (mStateTimer != 0) {
                mStateTimer--;
                if ((s16) mStateTimer <= 0) {
                    SetKindLayer(1);
                    gFirstKindX = 128;
                    gFirstKindY = 160;
                    gSecondKindX = 128;
                    gSecondKindY = 160;
                    gTimerKindX = 128;
                    gTimerKindY = 160;
                    if (mResultKind == 2) {
                        StartLiveSceneState(12);
                    } else {
                        StartLiveSceneState(ComputeCounterRankIfLive(gOwnParticipantIndex) + 5);
                    }
                }
            }
            break;
    }
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    return 1;
}

s32 MultiCatcherScene::DrawObject() {
    DrawIntroNumber();
    DrawSecondsRemaining();
    if ((u32) (mState - 2) <= 1) {
        mEntriesAndCounters.DrawEntriesAndCounters();
    }
    DrawCatchBursts();
    DrawValuePopups();
    DrawThrownShots();
    DrawCatchers();
    DrawRunners();
    return 1;
}

void MultiCatcherScene::ResetForStartCode(s32 startCode) {
    mState = MULTI_CATCHER_SCENE_STATE_SETUP;
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 0x270e) {
        mRoundIndex = 0x270e;
    }
    RemoveButtonsOfKind(0x2f);
    ResetShotsBurstsAndCaughtKinds();
}

void MultiCatcherScene::ResetShotsBurstsAndCaughtKinds() {
    mState = MULTI_CATCHER_SCENE_STATE_SETUP;
    for (s32 i = 0; i < 48; i++) {
        mShots[i].mPosX = 0;
        mShots[i].mPosY = 0;
        mShots[i].mPrevPosX = 0;
        mShots[i].mPrevPosY = 0;
        mShots[i].mSpeed = 0;
        mShots[i].mAcceleration = 0;
        mShots[i].mAimAngle = 0;
        mShots[i].mCounter = 0;
        mShots[i].mIsActive = 0;
        mShots[i].mState = MULTI_THROWN_SHOT_STATE_UNTIL_GRABBED;
        mShots[i].mIsShown = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        mCatchBursts[i].mIsActive = 0;
        mCatchBursts[i].mIsShown = 0;
    }
    mStateTimer = 0;
    mUnk_14dc = 0;
    mResultKind = 0;
    mUnk_14e2 = 0;
    mSecondFrames = 0;
    mIsCountdownStarted = 0;
    mHasAddedShot = 0;
    ClearCatchers();
    ClearRunners();
    ClearIntroFlags();
    for (s32 i = 0; i < 127; i++) {
        mCaughtKindsByCatcher[0][i] = 0xff;
        mCaughtKindsByCatcher[1][i] = 0xff;
        mCaughtKindsByCatcher[2][i] = 0xff;
        mCaughtKindsByCatcher[3][i] = 0xff;
    }
}

void MultiCatcherScene::AddShotsWhenTimersEnd() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) == 0) {
            continue;
        }
        if (mNextShotTimerByPlayer[i] == 0) {
            continue;
        }
        mNextShotTimerByPlayer[i]--;
        if ((s16) mNextShotTimerByPlayer[i] > 0) {
            continue;
        }
        mNextShotTimerByPlayer[i] = 0;
        for (s32 j = 0; j < 48; j++) {
            if (mShots[j].mIsActive != 0) {
                continue;
            }
            mShots[j].mIsActive = 1;
            mShots[j].mState = MULTI_THROWN_SHOT_STATE_UNTIL_GRABBED;
            mShots[j].mAcceleration = 0;
            mShots[j].mPosX = MULTI_THROWN_SHOT_WAIT_POS_X;
            mShots[j].mPosY = MULTI_THROWN_SHOT_WAIT_POS_Y;
            mShots[j].mGrabOffsetX = 0;
            mShots[j].mGrabOffsetY = 0;
            mShots[j].mUnk_3b = 0;
            mShots[j].mVelocityX = 0;
            mShots[j].mVelocityY = 0;
            mShots[j].mCounter = 0;
            mShots[j].mAngle = 0;
            mShots[j].mAngleStep = 0;
            mShots[j].mImageIndex = 0;
            mShots[j].mSequenceIndex = 0;
            mShots[j].mIsMovingRight = 0;
            mShots[j].mPlayingSoundId = 0;
            mShots[j].mDragDistance = 4;
            mShots[j].mPlayerIndex = i;
            mShots[j].mKind = i;
            if (i == gOwnParticipantIndex) {
                mBandShotNumber = j + 1;
                mShots[j].mIsShown = 1;
            } else {
                mShots[j].mIsShown = 0;
            }
            if (mHasAddedShot != 0) {
                if (i == gOwnParticipantIndex) {
                    StartSound2(NCS_SE_MGM_TAMAIRE_LOAD_BALL);
                }
            } else {
                mHasAddedShot++;
            }
            break;
        }
    }
}

void MultiCatcherScene::AdvanceFallAndAddValue(s32 shotIndex) {
    mShots[shotIndex].mPosX += mShots[shotIndex].mVelocityX;
    mShots[shotIndex].mPosY += mShots[shotIndex].mVelocityY;
    mShots[shotIndex].mAcceleration += 16;
    mShots[shotIndex].mVelocityY += mShots[shotIndex].mAcceleration;
    if (mShots[shotIndex].mVelocityY >= MULTI_THROWN_SHOT_MAX_VELOCITY_Y) {
        mShots[shotIndex].mVelocityY = MULTI_THROWN_SHOT_MAX_VELOCITY_Y;
    }
    if (mShots[shotIndex].mCounter != 0) {
        mShots[shotIndex].mCounter--;
        if (mShots[shotIndex].mCounter == 32) {
            AddToCounterIfLive(mShots[shotIndex].mPlayerIndex & 3, 1);
            s32 playerIndex = mShots[shotIndex].mPlayerIndex;
            AddValuePopup(mShots[shotIndex].mPosX, mShots[shotIndex].mPosY, GetCounterValueIfLive(playerIndex),
                          playerIndex);
        }
    }
    if (mShots[shotIndex].mPosY >> 12 >= 168) {
        StartLanding(shotIndex);
    }
}

void MultiCatcherScene::RemoveShot(s32 shotIndex) {
    mShots[shotIndex].mIsActive = 0;
    mShots[shotIndex].mIsShown = 0;
}

const u8 gMultiRunnerReverseImagesFromRight[4] = {6, 5, 4, 0};

const s32 gTwoAngleStartRowsYTwoPlayers[2] = {-0x140, -0x140};
const s32 gEllipseStartRowsYTwoPlayers[2] = {-0x140, -0x140};
const u8 gMultiRunnerRunRightImages[8] = {7, 8, 9, 0xa, 9, 8, 0, 0};
const s32 gRectangleStartRowsYThreePlayers[3] = {-0x140, -0x188, -0x140};
const s32 gEllipseStartRowsYThreePlayers[3] = {-0x164, -0xfe, -0x164};
const s32 gTwoAngleStartRowsYThreePlayers[3] = {-0x140, -0x140, -0x140};
const s32 gEllipseStartRowsYFourPlayers[4] = {-0x140, -0xfe, -0x140, -0x182};
const s32 gRectangleStartRowsYFourPlayers[4] = {-0x140, -0x188, -0x140, -0xf8};
const s32 gValuePopupGlyphBases[4] = {0x14, 0x50, 0, 0x28};
const s32 gEllipseFallSlotStart[5] = {0, 0, 0, 2, 5};
const s32 gTwoAngleFallSlotStart[5] = {0, 0, 0, 2, 5};
const s32 gCatcherTargetSlotStart[5] = {0, 0, 0, 2, 5};
const s32 gCatcherExitSlotStart[5] = {0, 0, 0, 2, 5};
const s32 gRectangleFallSlotStart[5] = {0, 0, 0, 2, 5};
const s32 gMultiRunnerRightLimitsX[6] = {0x60, 0xe0, 0x58, 0xd8, 0x40, 0xc0};
const s32 gTwoAngleStartTwoPlayers[8] = {-0x18, 0x118, 0x400, -0x400, 0x8000, 0, 0x8000, 0x8000};
const s32 gEllipseStartTwoPlayers[8] = {-0x18, 0x118, 0x400, -0x400, 0x8000, 0, 0x8000, 0x8000};
const s32 gEllipseFallTargetsX[9] = {0x28, 0xd8, 0x34, 0x80, 0xcc, 0x28, 0x80, 0xd8, 0x80};
const s32 gEllipseFallTargetsY[9] = {-0x80, -0x80, -0xa4, -0x3e, -0xa4, -0x80, -0x3e, -0x80, -0xc2};
const s32 gTwoAngleFallTargetsX[9] = {0x28, 0xd8, 0x28, 0xd8, 0x80, 0x40, 0x40, 0xc0, 0xc0};
const s32 gTwoAngleFallTargetsY[9] = {-0x80, -0x80, -0x80, -0x80, -0x80, -0xc8, -0x38, -0xc8, -0x38};
const s32 gRectangleStartThreePlayers[9] = {-0x18,
                                            0x80,
                                            0x118,
                                            0x400,
                                            0,
                                            -0x400,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_POS_Y,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_NEG_X,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_NEG_Y};
const s32 gCatcherTargetsX[9] = {0x50, 0xb0, 0x30, 0x80, 0xd0, 0x20, 0x60, 0xa0, 0xe0};
const s32 gMultiCatcherExitVelocityX[9] = {-0x400, 0x400, -0x400, 0, 0x400, -0x400, -0x400, 0x400, 0x400};
const s32 gRectangleFallTargetsX[9] = {0x28, 0xd8, 0x28, 0x80, 0xd8, 0x28, 0x80, 0xd8, 0x80};
const s32 gRectangleFallTargetsY[9] = {-0x80, -0x80, -0x80, -0xc8, -0x80, -0x80, -0xc8, -0x80, -0x38};
const s32 gTwoAngleStartThreePlayers[12] = {-0x18, 0x118, 0x80, 0x400, -0x400, 0, 0x8000, 0, 0x4000, 0x8000, 0x8000, 0};
const s32 gEllipseStartThreePlayers[12] = {6,      0xb0,   0xfa,   0x400,  -0x400, -0x400,
                                           0x9555, 0x4000, 0xeaaa, 0x9555, 0x4000, 0xeaaa};
const s32 gRectangleStartFourPlayers[12] = {-0x18,
                                            0xc0,
                                            0x118,
                                            0x40,
                                            0x400,
                                            -0x400,
                                            -0x400,
                                            0x400,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_POS_Y,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_NEG_X,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_NEG_Y,
                                            MULTI_CATCHER_RECT_EDGE_MOVE_POS_X};
const s32 gTwoAngleStartFourPlayers[16] = {-8,     0x88,   0x108,  0x78,   0x400,  -0x400, -0x400, 0x400,
                                           0xa000, 0x6000, 0x2000, 0xe000, 0xc000, 0x4000, 0xc000, 0x4000};
const s32 gEllipseStartFourPlayers[16] = {-0x18,  0xb0,   0x118, 0x50,   0x400,  -0x400, -0x400, 0x400,
                                          0x8000, 0x4000, 0,     0xc000, 0x8000, 0x4000, 0,      0};
const s32 *gEllipseStartByPlayerCount[5] = {gEllipseStartTwoPlayers, gEllipseStartTwoPlayers, gEllipseStartTwoPlayers,
                                            gEllipseStartThreePlayers, gEllipseStartFourPlayers};
const s32 *gEllipseStartRowsYByPlayerCount[5] = {gEllipseStartRowsYTwoPlayers, gEllipseStartRowsYTwoPlayers,
                                                 gEllipseStartRowsYTwoPlayers, gEllipseStartRowsYThreePlayers,
                                                 gEllipseStartRowsYFourPlayers};
const s32 *gTwoAngleStartRowsYByPlayerCount[5] = {gTwoAngleStartRowsYTwoPlayers, gTwoAngleStartRowsYTwoPlayers,
                                                  gTwoAngleStartRowsYTwoPlayers, gTwoAngleStartRowsYThreePlayers,
                                                  gTwoAngleStartRowsYFourPlayers};
const s32 *gRectangleStartByPlayerCount[5] = {gRectangleStartTwoPlayers, gRectangleStartTwoPlayers,
                                              gRectangleStartTwoPlayers, gRectangleStartThreePlayers,
                                              gRectangleStartFourPlayers};
const s32 *gRectangleStartRowsYByPlayerCount[5] = {gRectangleStartRowsYTwoPlayers, gRectangleStartRowsYTwoPlayers,
                                                   gRectangleStartRowsYTwoPlayers, gRectangleStartRowsYThreePlayers,
                                                   gRectangleStartRowsYFourPlayers};
KindTableRecord gMultiCatcherSceneRecord = {
    {CreateMultiCatcherScene, 0x172, 0x172}, 1, 7, gMultiCatcherSceneArchiveSlots};

const u8 gMultiShotGroundImages[4] = {1, 2, 3, 4};
const u8 gMultiRunnerReverseImagesFromLeft[4] = {4, 5, 6, 0};
const u8 gMultiRunnerEndPoseImages[8] = {0xb, 0xc, 0xd, 0xe, 0xf, 0xe, 0xd, 0xc};
const s32 gRectangleStartRowsYTwoPlayers[2] = {-0x140, -0x140};
const u8 gMultiRunnerRunLeftImages[8] = {0, 1, 2, 3, 2, 1, 0, 0};
const u8 gMultiRunnerEndPoseImageShownFrames[8] = {4, 2, 3, 2, 4, 2, 3, 2};
const s32 gMultiRunnerStartX[2] = {0x40, 0xc0};
const u16 gMultiRunnerStandImage0[8] = {0x10, 0x13, 0x14, 0x13, 0x14, 0x13, 0x10, 0};
const u16 gMultiRunnerStandImage1[8] = {0x10, 0x11, 0x12, 0x11, 0x12, 0x11, 0x10, 0};
const u16 *gMultiRunnerStandImages[2] = {gMultiRunnerStandImage0, gMultiRunnerStandImage1};
const u16 gMultiRunnerStandImageShownFrames[8] = {5, 5, 0x50, 8, 0x50, 5, 0x4b, 0};
const s32 gTwoAngleStartRowsYFourPlayers[4] = {-0x188, -0xf8, -0x188, -0xf8};
const s32 gMultiRunnerLeftLimitsX[6] = {0x20, 0xa0, 0x28, 0xa8, 0x40, 0xc0};
const s32 gRectangleStartTwoPlayers[6] = {
    -0x18, 0x118, 0x400, -0x400, MULTI_CATCHER_RECT_EDGE_MOVE_POS_Y, MULTI_CATCHER_RECT_EDGE_MOVE_NEG_Y};
s32 gMultiCatcherSceneArchiveSlots[3] = {0x1d, 0x2b, 0x2f};
const s32 *gTwoAngleStartByPlayerCount[5] = {gTwoAngleStartTwoPlayers, gTwoAngleStartTwoPlayers,
                                             gTwoAngleStartTwoPlayers, gTwoAngleStartThreePlayers,
                                             gTwoAngleStartFourPlayers};

MultiCatcherSceneFn gMultiThrownShotStateAdvanceFuncs[8];

MultiCatcherSceneFn gMultiCatcherStateAdvanceFuncs[7];

MultiCatcherSceneFn gRectangleStepAdvanceFuncs[3];

MultiCatcherSceneFn gTwoAngleStepAdvanceFuncs[3];

MultiCatcherSceneFn gEllipseStepAdvanceFuncs[3];

MultiCatcherSceneFn gMultiRunnerStateAdvanceFuncs[5];

struct Init {
    Init() {
        const MultiCatcherSceneFn &advanceRunLeft = &MultiCatcherScene::AdvanceRunLeft;
        const MultiCatcherSceneFn &advanceRectangleMoveAndSound = &MultiCatcherScene::AdvanceRectangleMoveAndSound;
        const MultiCatcherSceneFn &advanceTwoAngleMoveAndSound = &MultiCatcherScene::AdvanceTwoAngleMoveAndSound;
        const MultiCatcherSceneFn &startFallIntoRectangle = &MultiCatcherScene::StartFallIntoRectangle;
        const MultiCatcherSceneFn &removeShot = &MultiCatcherScene::RemoveShot;
        const MultiCatcherSceneFn &enterRandomEndMove = &MultiCatcherScene::EnterRandomEndMove;
        const MultiCatcherSceneFn &advanceLandedThenEnterGroundMove =
            &MultiCatcherScene::AdvanceLandedThenEnterGroundMove;
        const MultiCatcherSceneFn &advanceUntilGrabbedThenEnterDrag =
            &MultiCatcherScene::AdvanceUntilGrabbedThenEnterDrag;
        const MultiCatcherSceneFn &advanceFallIntoTwoAngleOrbit = &MultiCatcherScene::AdvanceFallIntoTwoAngleOrbit;
        const MultiCatcherSceneFn &showAndEnterStand = &MultiCatcherScene::ShowAndEnterStand;
        const MultiCatcherSceneFn &advanceFallIntoEllipse = &MultiCatcherScene::AdvanceFallIntoEllipse;
        const MultiCatcherSceneFn &advanceRunRight = &MultiCatcherScene::AdvanceRunRight;
        const MultiCatcherSceneFn &advanceTimerThenFlyUpAndOut = &MultiCatcherScene::AdvanceTimerThenFlyUpAndOut;
        const MultiCatcherSceneFn &startFallIntoEllipse = &MultiCatcherScene::StartFallIntoEllipse;
        const MultiCatcherSceneFn &advanceEllipseMoveAndSound = &MultiCatcherScene::AdvanceEllipseMoveAndSound;
        const MultiCatcherSceneFn &startFallIntoTwoAngleOrbit = &MultiCatcherScene::StartFallIntoTwoAngleOrbit;
        const MultiCatcherSceneFn &advanceRectangleCycle = &MultiCatcherScene::AdvanceRectangleCycle;
        const MultiCatcherSceneFn &advanceDragThenLaunchOnRelease = &MultiCatcherScene::AdvanceDragThenLaunchOnRelease;
        const MultiCatcherSceneFn &advanceEllipseOrbit = &MultiCatcherScene::AdvanceEllipseOrbit;
        const MultiCatcherSceneFn &advanceDropCaughtShots = &MultiCatcherScene::AdvanceDropCaughtShots;
        const MultiCatcherSceneFn &advanceFallIntoRectangle = &MultiCatcherScene::AdvanceFallIntoRectangle;
        const MultiCatcherSceneFn &advanceFallUntilGround = &MultiCatcherScene::AdvanceFallUntilGround;
        const MultiCatcherSceneFn &advanceFlightThenEnterFall = &MultiCatcherScene::AdvanceFlightThenEnterFall;
        const MultiCatcherSceneFn &advanceFallAndAddValue = &MultiCatcherScene::AdvanceFallAndAddValue;
        const MultiCatcherSceneFn &advanceTimerThenEnterLayoutMove =
            &MultiCatcherScene::AdvanceTimerThenEnterLayoutMove;
        const MultiCatcherSceneFn &advanceGroundMoveThenEnterRemove =
            &MultiCatcherScene::AdvanceGroundMoveThenEnterRemove;
        const MultiCatcherSceneFn &advanceTimerThenFlyToTarget = &MultiCatcherScene::AdvanceTimerThenFlyToTarget;
        const MultiCatcherSceneFn &advanceStandOrEndPoseImages = &MultiCatcherScene::AdvanceStandOrEndPoseImages;
        const MultiCatcherSceneFn &advanceTwoAngleOrbit = &MultiCatcherScene::AdvanceTwoAngleOrbit;
        gMultiThrownShotStateAdvanceFuncs[0] = advanceUntilGrabbedThenEnterDrag;
        gMultiThrownShotStateAdvanceFuncs[1] = advanceDragThenLaunchOnRelease;
        gMultiThrownShotStateAdvanceFuncs[2] = advanceFlightThenEnterFall;
        gMultiThrownShotStateAdvanceFuncs[3] = advanceFallUntilGround;
        gMultiThrownShotStateAdvanceFuncs[4] = advanceLandedThenEnterGroundMove;
        gMultiThrownShotStateAdvanceFuncs[5] = advanceGroundMoveThenEnterRemove;
        gMultiThrownShotStateAdvanceFuncs[6] = removeShot;
        gMultiThrownShotStateAdvanceFuncs[7] = advanceFallAndAddValue;
        gMultiCatcherStateAdvanceFuncs[0] = advanceTimerThenEnterLayoutMove;
        gMultiCatcherStateAdvanceFuncs[1] = advanceEllipseMoveAndSound;
        gMultiCatcherStateAdvanceFuncs[2] = advanceRectangleMoveAndSound;
        gMultiCatcherStateAdvanceFuncs[3] = advanceTwoAngleMoveAndSound;
        gMultiCatcherStateAdvanceFuncs[4] = advanceTimerThenFlyToTarget;
        gMultiCatcherStateAdvanceFuncs[5] = advanceDropCaughtShots;
        gMultiCatcherStateAdvanceFuncs[6] = advanceTimerThenFlyUpAndOut;
        gEllipseStepAdvanceFuncs[0] = startFallIntoEllipse;
        gEllipseStepAdvanceFuncs[1] = advanceFallIntoEllipse;
        gEllipseStepAdvanceFuncs[2] = advanceEllipseOrbit;
        gRectangleStepAdvanceFuncs[0] = startFallIntoRectangle;
        gRectangleStepAdvanceFuncs[1] = advanceFallIntoRectangle;
        gRectangleStepAdvanceFuncs[2] = advanceRectangleCycle;
        gTwoAngleStepAdvanceFuncs[0] = startFallIntoTwoAngleOrbit;
        gTwoAngleStepAdvanceFuncs[1] = advanceFallIntoTwoAngleOrbit;
        gTwoAngleStepAdvanceFuncs[2] = advanceTwoAngleOrbit;
        gMultiRunnerStateAdvanceFuncs[0] = showAndEnterStand;
        gMultiRunnerStateAdvanceFuncs[1] = advanceStandOrEndPoseImages;
        gMultiRunnerStateAdvanceFuncs[2] = advanceRunLeft;
        gMultiRunnerStateAdvanceFuncs[3] = advanceRunRight;
        gMultiRunnerStateAdvanceFuncs[4] = enterRandomEndMove;
    }
};

static Init sInit;

static u8 sUnreadByte;

void MultiCatcherScene::AdvanceGroundMoveThenEnterRemove(s32 shotIndex) {
    mShots[shotIndex].mCounter++;
    if (mShots[shotIndex].mCounter >= 4) {
        mShots[shotIndex].mCounter = 0;
        mShots[shotIndex].mSequenceIndex++;
        if (mShots[shotIndex].mSequenceIndex >= 4) {
            mShots[shotIndex].mSequenceIndex = 0;
        }
    }
    mShots[shotIndex].mImageIndex = gMultiShotGroundImages[mShots[shotIndex].mSequenceIndex];
    if (mShots[shotIndex].mIsMovingRight != 0) {
        mShots[shotIndex].mImageIndex += 4;
    }
    mShots[shotIndex].mPosX += mShots[shotIndex].mVelocityX;
    s32 column = mShots[shotIndex].mPosX >> 12;
    if (column >= 272 || column <= -16) {
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_REMOVE_SHOT;
    }
}

void MultiCatcherScene::AdvanceLandedThenEnterGroundMove(s32 shotIndex) {
    mShots[shotIndex].mPosY += mShots[shotIndex].mVelocityY;
    s32 velocityBefore = mShots[shotIndex].mVelocityY;
    mShots[shotIndex].mVelocityY = velocityBefore + 0x200;
    if (velocityBefore < 0 && mShots[shotIndex].mVelocityY >= 0) {
        mShots[shotIndex].mAngle = 0;
        s32 column = mShots[shotIndex].mPosX >> 12;
        if (column > 128) {
            mShots[shotIndex].mIsMovingRight = 1;
            mShots[shotIndex].mImageIndex = 5;
            mShots[shotIndex].mVelocityX = 0x1000;
        } else if (column < 128) {
            mShots[shotIndex].mIsMovingRight = 0;
            mShots[shotIndex].mImageIndex = 1;
            mShots[shotIndex].mVelocityX = -0x1000;
        } else if ((((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 2) >> 15) {
            mShots[shotIndex].mIsMovingRight = 1;
            mShots[shotIndex].mImageIndex = 5;
            mShots[shotIndex].mVelocityX = 0x1000;
        } else {
            mShots[shotIndex].mIsMovingRight = 0;
            mShots[shotIndex].mImageIndex = 1;
            mShots[shotIndex].mVelocityX = -0x1000;
        }
    }
    if ((mShots[shotIndex].mPosY >> 12) >= 168) {
        mShots[shotIndex].mPosY = MULTI_THROWN_SHOT_GROUND_POS_Y;
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_GROUND_MOVE;
    }
}

void MultiCatcherScene::AdvanceFallUntilGround(s32 shotIndex) {
    mShots[shotIndex].mPosX += mShots[shotIndex].mVelocityX;
    mShots[shotIndex].mPosY += mShots[shotIndex].mVelocityY;
    mShots[shotIndex].mAcceleration += 32;
    mShots[shotIndex].mVelocityY += mShots[shotIndex].mAcceleration;
    mShots[shotIndex].mAngle += mShots[shotIndex].mAngleStep;
    if (mShots[shotIndex].mVelocityY >= MULTI_THROWN_SHOT_MAX_VELOCITY_Y) {
        mShots[shotIndex].mVelocityY = MULTI_THROWN_SHOT_MAX_VELOCITY_Y;
    }
    s32 column = mShots[shotIndex].mPosX >> 12;
    u8 playerIndex = mShots[shotIndex].mPlayerIndex;
    s32 row = mShots[shotIndex].mPosY >> 12;
    if (playerIndex != gOwnParticipantIndex) {
        if (row >= -16) {
            mShots[shotIndex].mIsShown = 0;
        }
    }
    if (row <= -320) {
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (column >= 320 || column <= -64) {
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (row >= 168) {
        StartLanding(shotIndex);
    }
}

void MultiCatcherScene::AdvanceFlightThenEnterFall(s32 shotIndex) {
    s32 tableIndex;
    s32 playerIndex;
    s16 cosineValue;
    if (FX_SinIdx(mShots[shotIndex].mAimAngle) <= 0) {
        cosineValue = *((&FX_SinCosTable_[(mShots[shotIndex].mAimAngle >> 4) * 2 + 1]));
        mShots[shotIndex].mPosX += MUL_FIXED12_ROUNDED(cosineValue, mShots[shotIndex].mSpeed);
        tableIndex = (mShots[shotIndex].mAimAngle >> 4) * 2;
        mShots[shotIndex].mPosY += MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], mShots[shotIndex].mSpeed);
        mShots[shotIndex].mAcceleration += 16;
        mShots[shotIndex].mSpeed -= mShots[shotIndex].mAcceleration;
        if (mShots[shotIndex].mAcceleration >= MULTI_THROWN_SHOT_MAX_ACCELERATION) {
            mShots[shotIndex].mAcceleration = MULTI_THROWN_SHOT_MAX_ACCELERATION;
        }
        if (mShots[shotIndex].mSpeed < 0) {
            mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_FALL_TO_GROUND;
            mShots[shotIndex].mSpeed = 0;
            mShots[shotIndex].mAcceleration = 0;
            mShots[shotIndex].mVelocityY = 0;
            mShots[shotIndex].mVelocityX = 0;
        }
    } else {
        mShots[shotIndex].mPosX += mShots[shotIndex].mVelocityX;
        mShots[shotIndex].mPosY += mShots[shotIndex].mVelocityY;
        mShots[shotIndex].mAcceleration += 16;
        mShots[shotIndex].mVelocityY += mShots[shotIndex].mAcceleration;
        s32 horizontalSpeed = mShots[shotIndex].mVelocityX;
        if (horizontalSpeed > 0) {
            horizontalSpeed -= 0x200;
            if (horizontalSpeed <= 0) {
                horizontalSpeed = 0;
            }
        } else if (horizontalSpeed < 0) {
            horizontalSpeed += 0x200;
            if (horizontalSpeed >= 0) {
                horizontalSpeed = 0;
            }
        } else {
            mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_FALL_TO_GROUND;
            mShots[shotIndex].mSpeed = 0;
            mShots[shotIndex].mAcceleration = 0;
            mShots[shotIndex].mVelocityX = 0;
            return;
        }
        mShots[shotIndex].mVelocityX = horizontalSpeed;
    }
    s32 column = mShots[shotIndex].mPosX >> 12;
    s32 row = mShots[shotIndex].mPosY >> 12;
    if (mShots[shotIndex].mIsShown == 0) {
        if (row <= -16) {
            mShots[shotIndex].mIsShown = 1;
        }
    }
    mShots[shotIndex].mAngle += mShots[shotIndex].mAngleStep;
    if (row <= -320 || row >= 208) {
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    if (column >= 320 || column <= -64) {
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_REMOVE_SHOT;
    }
    playerIndex = mShots[shotIndex].mPlayerIndex;
    if (playerIndex == gOwnParticipantIndex) {
        ClearBandWhenShotNearFixedPoint();
        if (mBandShotNumber != 0) {
            RefreshBandLines();
        }
    }
}

void MultiCatcherScene::AdvanceDragThenLaunchOnRelease(s32 shotIndex) {
    u8 playerIndex = mShots[shotIndex].mPlayerIndex;
    if (gTouchRecords[playerIndex].mDown != 0) {
        u32 column;
        s32 row;
        column = gTouchRecords[playerIndex].mX;
        row = gTouchRecords[playerIndex].mY;
        mShots[shotIndex].mPosX = mShots[shotIndex].mGrabOffsetX + (column << 12);
        row = mShots[shotIndex].mGrabOffsetY + (row << 12);
        mShots[shotIndex].mPosY = row;
        column = mShots[shotIndex].mPosX >> 12;
        row = mShots[shotIndex].mPosY >> 12;
        if ((s32) column >= 248) {
            mShots[shotIndex].mPosX = MULTI_THROWN_SHOT_DRAG_MAX_POS_X;
        }
        if ((s32) column <= 8) {
            mShots[shotIndex].mPosX = MULTI_THROWN_SHOT_DRAG_MIN_POS_X;
        }
        if (row >= 184) {
            mShots[shotIndex].mPosY = MULTI_THROWN_SHOT_DRAG_MAX_POS_Y;
        }
        if (row <= 8) {
            mShots[shotIndex].mPosY = MULTI_THROWN_SHOT_DRAG_MIN_POS_Y;
        }
        s32 deltaColumn;
        s32 deltaRow;
        deltaColumn = (mShots[shotIndex].mPosX >> 12) - GetTouchRecordX(playerIndex);
        deltaRow = (mShots[shotIndex].mPosY >> 12) - GetTouchRecordY(playerIndex);
        mShots[shotIndex].mGrabOffsetX = deltaColumn << 12;
        mShots[shotIndex].mGrabOffsetY = deltaRow << 12;
        deltaColumn = 128 - (mShots[shotIndex].mPosX >> 12);
        deltaRow = 32 - (mShots[shotIndex].mPosY >> 12);
        s32 rootSum = ComputeSquareRoot(deltaColumn * deltaColumn + deltaRow * deltaRow);
        s32 previousDistance = mShots[shotIndex].mDragDistance;
        mShots[shotIndex].mDragDistance = rootSum;
        if (playerIndex == gOwnParticipantIndex && rootSum > previousDistance) {
            if (rootSum > previousDistance + 10) {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x122, 0);
            } else {
                mShots[shotIndex].mPlayingSoundId = StartOrRenewEntryId(mShots[shotIndex].mPlayingSoundId, 1, 0x123, 0);
            }
        }
    } else {
        s32 columnToFixed;
        s32 rowToFixed;
        s32 squaredDistance;
        s32 distance;
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_FLIGHT;
        columnToFixed = 128 - (mShots[shotIndex].mPosX >> 12);
        rowToFixed = 32 - (mShots[shotIndex].mPosY >> 12);
        squaredDistance = columnToFixed * columnToFixed + rowToFixed * rowToFixed;
        distance = ComputeSquareRoot(squaredDistance);
        if (distance >= 16) {
            mShots[shotIndex].mAimAngle = ComputeAngleFromComponents(rowToFixed, columnToFixed);
            mShots[shotIndex].mSpeed = ComputeSquareRoot(squaredDistance) << 8;
            mShots[shotIndex].mSpeed += mShots[shotIndex].mSpeed >> 3;
            mShots[shotIndex].mSpeed += 0x1800;
            if (mShots[shotIndex].mSpeed >= MULTI_THROWN_SHOT_MAX_LAUNCH_SPEED) {
                mShots[shotIndex].mSpeed = MULTI_THROWN_SHOT_MAX_LAUNCH_SPEED;
            }
            mNextShotTimerByPlayer[playerIndex] = mShots[shotIndex].mSpeed >> 11;
            mNextShotTimerByPlayer[playerIndex] += mNextShotTimerByPlayer[playerIndex] >> 1;
            if (mNextShotTimerByPlayer[playerIndex] == 0) {
                mNextShotTimerByPlayer[playerIndex] = 1;
            }
            mShots[shotIndex].mVelocityX =
                ComputeFixed12ProductForSineTable(LookupCosine(mShots[shotIndex].mAimAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mVelocityY =
                ComputeFixed12ProductForSineTable(LookupSine(mShots[shotIndex].mAimAngle), mShots[shotIndex].mSpeed);
            mShots[shotIndex].mCounter = 0;
            mShots[shotIndex].mAngleStep = mShots[shotIndex].mVelocityX >> 2;
            if (distance >= 64) {
                StartSound2(NCS_SE_MGM_PCH_BALL2);
            } else {
                StartSound2(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            mShots[shotIndex].mPosX = MULTI_THROWN_SHOT_WAIT_POS_X;
            mShots[shotIndex].mPosY = MULTI_THROWN_SHOT_WAIT_POS_Y;
            mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_UNTIL_GRABBED;
        }
    }
    if (playerIndex == gOwnParticipantIndex) {
        RefreshBandLines();
    }
}

void MultiCatcherScene::AdvanceUntilGrabbedThenEnterDrag(s32 shotIndex) {
    u8 playerIndex = mShots[shotIndex].mPlayerIndex;
    BOOL isPointerDown = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isPointerDown = TRUE;
        }
    }
    if (isPointerDown) {
        s32 grabColumnOffset = (mShots[shotIndex].mPosX >> 12) - gTouchRecords[playerIndex].mX;
        s32 grabRowOffset = (mShots[shotIndex].mPosY >> 12) - gTouchRecords[playerIndex].mY;
        mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_DRAG_TO_LAUNCH;
        mShots[shotIndex].mGrabOffsetX = grabColumnOffset << 12;
        mShots[shotIndex].mGrabOffsetY = grabRowOffset << 12;
        mShots[shotIndex].mUnk_3b = 0;
    }
    if (playerIndex == gOwnParticipantIndex) {
        RefreshBandLines();
    }
}

void MultiCatcherScene::AdvanceThrownShots() {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive != 0) {
            (this->*gMultiThrownShotStateAdvanceFuncs[mShots[i].mState])(i);
        }
    }
}

void MultiCatcherScene::DrawThrownShots() {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsShown != 0) {
            s32 column = mShots[i].mPosX >> 12;
            s32 row = mShots[i].mPosY >> 12;
            u8 imageIndex = mShots[i].mImageIndex;
            if (imageIndex != 0) {
                s32 entryIndex = imageIndex - 1;
                if (mShots[i].mKind != 0) {
                    entryIndex += (mShots[i].mKind & MULTI_THROWN_SHOT_KIND_MASK) << 3;
                }
                DrawEntriesOnBoth(gMultiThrownShotImageEntryLists[entryIndex], column, row, -1, -1);
            } else {
                OamSourceEntry *rotatedEntry =
                    gMultiThrownShotRotatedEntryLists[mShots[i].mKind & MULTI_THROWN_SHOT_KIND_MASK];
                AddOamEntriesWithScaleAndAngle(0, rotatedEntry, column, row + 0xe0, -1, -1, 0x1000, 0x1000,
                                               mShots[i].mAngle, -1);
                AddOamEntriesWithScaleAndAngle(1, rotatedEntry, column, row, -1, -1, 0x1000, 0x1000, mShots[i].mAngle,
                                               -1);
            }
        }
    }
}

void MultiCatcherScene::ClearShotFlags() {
    for (s32 i = 0; i < 48; i++) {
        mShots[i].mIsShown = 0;
        mShots[i].mIsActive = 0;
    }
}

void MultiCatcherScene::StartLanding(s32 shotIndex) {
    mShots[shotIndex].mState = MULTI_THROWN_SHOT_STATE_LANDED;
    mShots[shotIndex].mVelocityY = -mShots[shotIndex].mVelocityY >> 2;
    mShots[shotIndex].mVelocityX = 0;
    mShots[shotIndex].mCounter = 0;
    mShots[shotIndex].mSequenceIndex = 0;
    mShots[shotIndex].mPosY = MULTI_THROWN_SHOT_GROUND_POS_Y;
    StartSoundWithPanFromFixedX(NCS_SE_MGM_BALL_GRND, mShots[shotIndex].mPosX);
}

void MultiCatcherScene::AddDroppedShot(s32 startColumn, s32 startRow, s32 isOddCount, u8 playerIndex) {
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive == 0) {
            mShots[i].mIsActive = 1;
            mShots[i].mState = MULTI_THROWN_SHOT_STATE_FALL_ADD_VALUE;
            mShots[i].mCounter = 0x40;
            mShots[i].mIsShown = 1;
            mShots[i].mImageIndex = 0;
            if (isOddCount != 0) {
                mShots[i].mAimAngle = 0xd000;
            } else {
                mShots[i].mAimAngle = 0xb000;
            }
            mShots[i].mPosX = startColumn << 12;
            mShots[i].mPosY = (startRow - 18) << 12;
            mShots[i].mVelocityX = (s32) (((s64) FX_CosIdx(mShots[i].mAimAngle) * 0x2000 + 0x800) >> 12);
            mShots[i].mVelocityY = (s32) (((s64) FX_SinIdx(mShots[i].mAimAngle) * 0x2000 + 0x800) >> 12);
            mShots[i].mAcceleration = 0;
            StartSound2(NCS_SE_MGM_BALL_COUNT);
            mShots[i].mPlayerIndex = playerIndex;
            mShots[i].mKind = mCaughtKindsByCatcher[playerIndex][mCatchers[playerIndex].mCaughtCount &
                                                                 MULTI_CATCHER_CAUGHT_COUNT_MASK];
            return;
        }
    }
}

void MultiCatcherScene::RefreshBandLines() {
    if (mBandShotNumber == 0) {
        return;
    }
    s32 shotIndex = mBandShotNumber - 1;
    if (mShots[shotIndex].mPosX != mShots[shotIndex].mPrevPosX ||
        mShots[shotIndex].mPosY != mShots[shotIndex].mPrevPosY) {
        MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
        for (s32 i = 0; i < 2; i++) {
            s32 cursorColumn;
            s32 endColumn;
            s32 endRow;
            s32 cursorRow;
            s32 shotRow;
            if (i == 0) {
                cursorColumn = 108;
                cursorRow = 34;
                shotRow = mShots[shotIndex].mPosY >> 12;
                endColumn = mShots[shotIndex].mPosX >> 12;
                if (shotRow >= 34) {
                    endRow = shotRow + 4;
                } else {
                    endRow = shotRow - 4;
                }
                endColumn = endColumn - 4;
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
                endColumn = endColumn + 4;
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
                        PlotBandPixel(cursorColumn, cursorRow, 2);
                        break;
                    } else if (deltaColumn > 0) {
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
                        PlotBandPixel(cursorColumn, cursorRow, 2);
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
                        PlotBandPixel(cursorColumn, cursorRow, 2);
                        if (cursorColumn == endColumn) {
                            break;
                        }
                    }
                }
            } else {
                mBandLineError = absDeltaRow / 2;
                for (;;) {
                    if (deltaRow == 0) {
                        PlotBandPixel(cursorColumn, cursorRow, 2);
                        break;
                    } else if (deltaRow > 0) {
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
                        PlotBandPixel(cursorColumn, cursorRow, 2);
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
                        PlotBandPixel(cursorColumn, cursorRow, 2);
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

void MultiCatcherScene::PlotBandPixel(s32 column, s32 centerRow, s32 color) {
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

void MultiCatcherScene::ClearBandWhenShotNearFixedPoint() {
    if (mBandShotNumber == 0) {
        return;
    }
    s32 shotIndex = mBandShotNumber - 1;
    s32 deltaColumn = 128 - (mShots[shotIndex].mPosX >> 12);
    s32 deltaRow = 32 - (mShots[shotIndex].mPosY >> 12);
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
    if (mShots[shotIndex].mState != MULTI_THROWN_SHOT_STATE_FLIGHT) {
        return;
    }
    mBandShotNumber = 0;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
}

void MultiCatcherScene::AdvanceSecondsRemaining() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames < 60) {
        return;
    }
    mSecondFrames = 0;
    mSecondsRemaining--;
    s16 seconds = mSecondsRemaining;
    if (seconds < 30 && seconds < 10) {
        if (seconds >= 6) {
            StartSound2(NCS_SE_VS_COUNT_A2);
        } else if (seconds >= 3) {
            StartSound2(NCS_SE_VS_COUNT_A1);
        } else if (seconds >= 0) {
            StartSound2(NCS_SE_VS_COUNT_A0);
        } else {
            StartSound2(NCS_SE_VS_TIMEUP_A);
        }
    }
    if (mSecondsRemaining == 0) {
        mSecondFrames++;
    }
    s16 clampedSeconds = mSecondsRemaining;
    if (clampedSeconds < 0) {
        clampedSeconds = 0;
        mSecondsRemaining = clampedSeconds;
        mIsCountdownStarted = clampedSeconds;
    }
}

void MultiCatcherScene::DrawSecondsRemaining() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    DrawCenteredTimerAndEntry(mSecondsRemaining);
}

void MultiCatcherScene::EnterFlyToTargetWhenSecondsRunOut() {
    if (mIsIntroRunning != 0) {
        return;
    }
    if (mSecondsRemaining != 0) {
        return;
    }
    if (mSecondFrames != 0) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        EnterFlyToTarget(i);
    }
    SetLowMusicTargetBigStepFlagOn();
    mState = MULTI_CATCHER_SCENE_STATE_FINISH;
    mStateTimer = 0x40;
    s32 playerCount = gPresentParticipantCount;
    if (playerCount >= 3) {
        mStateTimer = mStateTimer + ((playerCount - 2) << 6);
    }
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    mResultKind = 0;
    ClearShotFlags();
}

void MultiCatcherScene::ClearCatchers() {
    for (s32 i = 0; i < 4; i++) {
        mCatchers[i].mIsActive = 0;
        mCatchers[i].mIsShown = 0;
    }
}

void MultiCatcherScene::ResetParticipantCatchers() {
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            mCatchers[i].mIsActive = 1;
            mCatchers[i].mState = MULTI_CATCHER_STATE_TIMER_LAYOUT_MOVE;
            mCatchers[i].mStep = MULTI_CATCHER_STEP_START_FALL;
            mCatchers[i].mTimer = 16;
            mCatchers[i].mPlayingSoundId = 0;
            mCatchers[i].mHorizontalOrbitRadius = 0;
            mCatchers[i].mVerticalOrbitRadius = 0;
            mCatchers[i].mUnk_3c = 0;
            mCatchers[i].mUnk_3d = 0;
            mCatchers[i].mUnk_3e = 0;
            mCatchers[i].mIsMarkerHidden = 0;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        mUnk_14e6[i] = 0;
    }
}

void MultiCatcherScene::AdvanceCatchers() {
    for (s32 i = 0; i < 4; i++) {
        s32 catcherIndex = GetPlayerInOrder(i);
        if (mCatchers[catcherIndex].mIsActive != 0) {
            (this->*gMultiCatcherStateAdvanceFuncs[mCatchers[catcherIndex].mState])(catcherIndex);
            CatchOrDeflectShots(catcherIndex);
        }
    }
}

void MultiCatcherScene::AdvanceTimerThenEnterLayoutMove(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    mCatchers[catcherIndex].mState = mLayoutIndex + 1;
    mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_START_FALL;
}

void MultiCatcherScene::AdvanceEllipseMoveAndSound(s32 catcherIndex) {
    (this->*gEllipseStepAdvanceFuncs[mCatchers[catcherIndex].mStep])(catcherIndex);
    s32 pan = ComputeSoundPanFromFixedX(mCatchers[catcherIndex].mPosX);
    mCatchers[catcherIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 4, 0, 0, pan, 0);
}

void MultiCatcherScene::StartFallIntoEllipse(s32 catcherIndex) {
    u8 playerCount = gPresentParticipantCount;
    mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ADVANCE_FALL;
    mCatchers[catcherIndex].mIsShown = 1;
    const s32 *startTable = gEllipseStartByPlayerCount[playerCount];
    mCatchers[catcherIndex].mPosX = startTable[catcherIndex] << 12;
    mCatchers[catcherIndex].mVelocityX = startTable[playerCount + catcherIndex];
    mCatchers[catcherIndex].mPosY = gEllipseStartRowsYByPlayerCount[playerCount][catcherIndex] << 12;
    mCatchers[catcherIndex].mHorizontalOrbitRadius = 0x58000;
    mCatchers[catcherIndex].mVerticalOrbitRadius = 0x58000;
    mCatchers[catcherIndex].mHorizontalOrbitAngle = startTable[catcherIndex + playerCount * 2];
    mCatchers[catcherIndex].mVelocityY = 0x1800;
}

void MultiCatcherScene::AdvanceFallIntoEllipse(s32 catcherIndex) {
    s32 slotStart = gEllipseFallSlotStart[gPresentParticipantCount];
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    if (mCatchers[catcherIndex].mVelocityY < 0x1800) {
        mCatchers[catcherIndex].mVelocityY += 0x30;
    }
    s32 slotIndex = slotStart + catcherIndex;
    s32 targetRow = gEllipseFallTargetsY[slotIndex];
    if ((mCatchers[catcherIndex].mPosY >> 12) >= targetRow) {
        mCatchers[catcherIndex].mPosY = targetRow << 12;
        mCatchers[catcherIndex].mVelocityX = 0x40;
        mCatchers[catcherIndex].mVelocityY = 0x40;
        mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ORBIT_OR_CYCLE;
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    s32 column = mCatchers[catcherIndex].mPosX >> 12;
    if (mCatchers[catcherIndex].mVelocityX > 0) {
        mCatchers[catcherIndex].mVelocityX += 20;
        s32 rightTargetColumn = gEllipseFallTargetsX[slotIndex];
        if (column >= rightTargetColumn) {
            mCatchers[catcherIndex].mPosX = rightTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    } else if (mCatchers[catcherIndex].mVelocityX < 0) {
        mCatchers[catcherIndex].mVelocityX -= 20;
        s32 leftTargetColumn = gEllipseFallTargetsX[slotIndex];
        if (column <= leftTargetColumn) {
            mCatchers[catcherIndex].mPosX = leftTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    }
}

void MultiCatcherScene::AdvanceEllipseOrbit(s32 catcherIndex) {
    s32 horizontalTableIndex = (mCatchers[catcherIndex].mHorizontalOrbitAngle >> 4) * 2;
    mCatchers[catcherIndex].mPosX =
        (s32) (((s64) FX_SinCosTable_[horizontalTableIndex + 1] * mCatchers[catcherIndex].mHorizontalOrbitRadius +
                0x800) >>
               12) +
        0x80000;
    s32 verticalTableIndex = (mCatchers[catcherIndex].mHorizontalOrbitAngle >> 4) * 2;
    s32 verticalPart =
        MUL_FIXED12_ROUNDED(FX_SinCosTable_[verticalTableIndex], mCatchers[catcherIndex].mVerticalOrbitRadius);
    mCatchers[catcherIndex].mPosY = (verticalPart >> 1) + (verticalPart >> 2) - 0x80000;
    mCatchers[catcherIndex].mHorizontalOrbitAngle += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mHorizontalOrbitAngle &= 0xffff;
}

void MultiCatcherScene::AdvanceRectangleMoveAndSound(s32 catcherIndex) {
    (this->*gRectangleStepAdvanceFuncs[mCatchers[catcherIndex].mStep])(catcherIndex);
    s32 pan = ComputeSoundPanFromFixedX(mCatchers[catcherIndex].mPosX);
    mCatchers[catcherIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 4, 0, 0, pan, 0);
}

void MultiCatcherScene::StartFallIntoRectangle(s32 catcherIndex) {
    u8 playerCount = gPresentParticipantCount;
    mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ADVANCE_FALL;
    mCatchers[catcherIndex].mIsShown = 1;
    const s32 *startTable = gRectangleStartByPlayerCount[playerCount];
    mCatchers[catcherIndex].mPosX = startTable[catcherIndex] << 12;
    mCatchers[catcherIndex].mVelocityX = startTable[playerCount + catcherIndex];
    mCatchers[catcherIndex].mPosY = gRectangleStartRowsYByPlayerCount[playerCount][catcherIndex] << 12;
    mCatchers[catcherIndex].mRectangleEdge = startTable[catcherIndex + playerCount * 2];
    mCatchers[catcherIndex].mVelocityY = 0x1800;
}

void MultiCatcherScene::AdvanceFallIntoRectangle(s32 catcherIndex) {
    s32 slotStart = ((const s32 *) gRectangleFallSlotStart)[gPresentParticipantCount];
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVelocityY += 64;
    s32 slotIndex = slotStart + catcherIndex;
    s32 targetRow = gRectangleFallTargetsY[slotIndex];
    if (mCatchers[catcherIndex].mPosY >> 12 >= targetRow) {
        mCatchers[catcherIndex].mPosY = targetRow << 12;
        mCatchers[catcherIndex].mVelocityX = 0;
        mCatchers[catcherIndex].mVelocityY = 0;
        mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ORBIT_OR_CYCLE;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    s32 column = mCatchers[catcherIndex].mPosX >> 12;
    if (mCatchers[catcherIndex].mVelocityX > 0) {
        mCatchers[catcherIndex].mVelocityX += 40;
        s32 rightTargetColumn = gRectangleFallTargetsX[slotIndex];
        if (column >= rightTargetColumn) {
            mCatchers[catcherIndex].mPosX = rightTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    } else if (mCatchers[catcherIndex].mVelocityX < 0) {
        mCatchers[catcherIndex].mVelocityX -= 40;
        s32 leftTargetColumn = gRectangleFallTargetsX[slotIndex];
        if (column <= leftTargetColumn) {
            mCatchers[catcherIndex].mPosX = leftTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    }
}

void MultiCatcherScene::AdvanceRectangleCycle(s32 catcherIndex) {
    if ((mCatchers[catcherIndex].mRectangleEdge & MULTI_CATCHER_RECT_EDGE_FLAG_MOVES_Y) == 0) {
        mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
        s32 column = mCatchers[catcherIndex].mPosX >> 12;
        if ((mCatchers[catcherIndex].mRectangleEdge & MULTI_CATCHER_RECT_EDGE_FLAG_SECOND_MOVE) != 0) {
            if (column >= 192 && mCatchers[catcherIndex].mVelocityX > 0x800) {
                mCatchers[catcherIndex].mVelocityX -= 16;
            } else if (mCatchers[catcherIndex].mVelocityX < 0x1000) {
                mCatchers[catcherIndex].mVelocityX += 64;
            }
            if (column < 216) {
                return;
            }
            mCatchers[catcherIndex].mPosX = 0xd8000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mRectangleEdge = MULTI_CATCHER_RECT_EDGE_MOVE_NEG_Y;
        } else {
            if (column <= 64 && mCatchers[catcherIndex].mVelocityX < -0x800) {
                mCatchers[catcherIndex].mVelocityX += 16;
            } else if (mCatchers[catcherIndex].mVelocityX > -0x1000) {
                mCatchers[catcherIndex].mVelocityX -= 64;
            }
            if (column > 40) {
                return;
            }
            mCatchers[catcherIndex].mPosX = 0x28000;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mRectangleEdge = MULTI_CATCHER_RECT_EDGE_MOVE_POS_Y;
        }
    } else {
        mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
        s32 row = mCatchers[catcherIndex].mPosY >> 12;
        if ((mCatchers[catcherIndex].mRectangleEdge & MULTI_CATCHER_RECT_EDGE_FLAG_SECOND_MOVE) != 0) {
            if (row <= -160 && mCatchers[catcherIndex].mVelocityY < -0x800) {
                mCatchers[catcherIndex].mVelocityY += 16;
            } else if (mCatchers[catcherIndex].mVelocityY > -0x1000) {
                mCatchers[catcherIndex].mVelocityY -= 64;
            }
            if (row > -200) {
                return;
            }
            mCatchers[catcherIndex].mPosY = -0xc8000;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mRectangleEdge = MULTI_CATCHER_RECT_EDGE_MOVE_NEG_X;
        } else {
            if (row >= -96 && mCatchers[catcherIndex].mVelocityY > 0x800) {
                mCatchers[catcherIndex].mVelocityY -= 16;
            } else if (mCatchers[catcherIndex].mVelocityY < 0x1000) {
                mCatchers[catcherIndex].mVelocityY += 64;
            }
            if (row < -56) {
                return;
            }
            mCatchers[catcherIndex].mPosY = -0x38000;
            mCatchers[catcherIndex].mVelocityY = 0;
            mCatchers[catcherIndex].mVelocityX = 0;
            mCatchers[catcherIndex].mRectangleEdge = MULTI_CATCHER_RECT_EDGE_MOVE_POS_X;
        }
    }
}

void MultiCatcherScene::AdvanceTwoAngleMoveAndSound(s32 catcherIndex) {
    (this->*gTwoAngleStepAdvanceFuncs[mCatchers[catcherIndex].mStep])(catcherIndex);
    s32 pan = ComputeSoundPanFromFixedX(mCatchers[catcherIndex].mPosX);
    mCatchers[catcherIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mCatchers[catcherIndex].mPlayingSoundId, 1, 0x136, 4, 0, 0, pan, 0);
}

void MultiCatcherScene::StartFallIntoTwoAngleOrbit(s32 catcherIndex) {
    u8 playerCount = gPresentParticipantCount;
    mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ADVANCE_FALL;
    mCatchers[catcherIndex].mIsShown = 1;
    const s32 *startTable = gTwoAngleStartByPlayerCount[playerCount];
    mCatchers[catcherIndex].mPosX = startTable[catcherIndex] << 12;
    mCatchers[catcherIndex].mVelocityX = startTable[playerCount + catcherIndex];
    mCatchers[catcherIndex].mPosY = gTwoAngleStartRowsYByPlayerCount[playerCount][catcherIndex] << 12;
    mCatchers[catcherIndex].mHorizontalOrbitRadius = 0x58000;
    mCatchers[catcherIndex].mVerticalOrbitRadius = 0x48000;
    mCatchers[catcherIndex].mHorizontalOrbitAngle = startTable[catcherIndex + playerCount * 2];
    mCatchers[catcherIndex].mVerticalOrbitAngle = startTable[playerCount * 3 + catcherIndex];
    mCatchers[catcherIndex].mVelocityY = 0x1800;
}

void MultiCatcherScene::AdvanceFallIntoTwoAngleOrbit(s32 catcherIndex) {
    s32 slotStart = gTwoAngleFallSlotStart[gPresentParticipantCount];
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    if (mCatchers[catcherIndex].mVelocityY < 0x1800) {
        mCatchers[catcherIndex].mVelocityY += 0x30;
    }
    s32 slotIndex = slotStart + catcherIndex;
    s32 targetRow = gTwoAngleFallTargetsY[slotIndex];
    if ((mCatchers[catcherIndex].mPosY >> 12) >= targetRow) {
        mCatchers[catcherIndex].mPosY = targetRow << 12;
        mCatchers[catcherIndex].mVelocityX = 0x40;
        mCatchers[catcherIndex].mVelocityY = 0x80;
        mCatchers[catcherIndex].mStep = MULTI_CATCHER_STEP_ORBIT_OR_CYCLE;
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    s32 column = mCatchers[catcherIndex].mPosX >> 12;
    if (mCatchers[catcherIndex].mVelocityX > 0) {
        mCatchers[catcherIndex].mVelocityX += 20;
        s32 rightTargetColumn = gTwoAngleFallTargetsX[slotIndex];
        if (column >= rightTargetColumn) {
            mCatchers[catcherIndex].mPosX = rightTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    } else if (mCatchers[catcherIndex].mVelocityX < 0) {
        mCatchers[catcherIndex].mVelocityX -= 20;
        s32 leftTargetColumn = gTwoAngleFallTargetsX[slotIndex];
        if (column <= leftTargetColumn) {
            mCatchers[catcherIndex].mPosX = leftTargetColumn << 12;
            mCatchers[catcherIndex].mVelocityX = 0;
        }
    }
}

void MultiCatcherScene::AdvanceTwoAngleOrbit(s32 catcherIndex) {
    s32 horizontalTableIndex = (mCatchers[catcherIndex].mHorizontalOrbitAngle >> 4) * 2;
    mCatchers[catcherIndex].mPosX =
        (s32) (((s64) FX_SinCosTable_[horizontalTableIndex + 1] * mCatchers[catcherIndex].mHorizontalOrbitRadius +
                0x800) >>
               12) +
        0x80000;
    s32 verticalTableIndex = (mCatchers[catcherIndex].mVerticalOrbitAngle >> 4) * 2;
    mCatchers[catcherIndex].mPosY =
        MUL_FIXED12_ROUNDED(FX_SinCosTable_[verticalTableIndex], mCatchers[catcherIndex].mVerticalOrbitRadius) -
        0x80000;
    mCatchers[catcherIndex].mHorizontalOrbitAngle += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mHorizontalOrbitAngle &= 0xffff;
    mCatchers[catcherIndex].mVerticalOrbitAngle += mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVerticalOrbitAngle &= 0xffff;
}

void MultiCatcherScene::AdvanceTimerThenFlyToTarget(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer < 0) {
            mCatchers[catcherIndex].mTimer = 0;
        }
        return;
    }
    s32 deltaRow;
    s32 targetColumn;
    s32 slotStart;
    s32 deltaColumn;
    slotStart = gCatcherTargetSlotStart[gPresentParticipantCount];
    targetColumn = gCatcherTargetsX[slotStart + catcherIndex];
    deltaColumn = mCatchers[catcherIndex].mPosX >> 12;
    deltaRow = mCatchers[catcherIndex].mPosY >> 12;
    deltaColumn = targetColumn - deltaColumn;
    deltaRow = -128 - deltaRow;
    mCatchers[catcherIndex].mAngle = ComputeAngleFromComponents(deltaRow, deltaColumn);
    mCatchers[catcherIndex].mPosX += ComputeFixed12ProductForSineTable(
        FX_SinCosTable_[((mCatchers[catcherIndex].mAngle >> 4) << 1) + 1], mCatchers[catcherIndex].mApproachSpeed);
    mCatchers[catcherIndex].mPosY += ComputeFixed12ProductForSineTable(
        FX_SinCosTable_[(mCatchers[catcherIndex].mAngle >> 4) << 1], mCatchers[catcherIndex].mApproachSpeed);
    mCatchers[catcherIndex].mApproachSpeed += 0x100;
    s32 columnFromTarget = (mCatchers[catcherIndex].mPosX >> 12) - targetColumn;
    s32 rowFromTarget = (mCatchers[catcherIndex].mPosY >> 12) + 128;
    if (columnFromTarget < -3 || columnFromTarget > 3 || rowFromTarget < -3 || rowFromTarget > 3) {
        return;
    }
    mCatchers[catcherIndex].mPosX = targetColumn << 12;
    mCatchers[catcherIndex].mPosY = -0x80000;
    mCatchers[catcherIndex].mState = MULTI_CATCHER_STATE_DROP_CAUGHT_SHOTS;
    SetRunnersEndPose();
    mCatchers[catcherIndex].mTimer = 0x40;
    if (catcherIndex & 1) {
        mCatchers[catcherIndex].mTimer += 0x20;
    }
}

void MultiCatcherScene::AdvanceDropCaughtShots(s32 catcherIndex) {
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
    mCatchers[catcherIndex].mTimer = 0x30;
    AddDroppedShot(mCatchers[catcherIndex].mPosX >> 12, mCatchers[catcherIndex].mPosY >> 12,
                   mCatchers[catcherIndex].mCaughtCount & 1, catcherIndex);
}

void MultiCatcherScene::AdvanceTimerThenFlyUpAndOut(s32 catcherIndex) {
    s32 slotStart = gCatcherExitSlotStart[gPresentParticipantCount];
    if (mCatchers[catcherIndex].mTimer != 0) {
        mCatchers[catcherIndex].mTimer--;
        if ((s16) mCatchers[catcherIndex].mTimer > 0) {
            return;
        }
        mCatchers[catcherIndex].mVelocityY = 0;
        mCatchers[catcherIndex].mVelocityX = gMultiCatcherExitVelocityX[slotStart + catcherIndex];
        return;
    }
    mCatchers[catcherIndex].mPosX += mCatchers[catcherIndex].mVelocityX;
    mCatchers[catcherIndex].mPosY += mCatchers[catcherIndex].mVelocityY;
    mCatchers[catcherIndex].mVelocityY -= 32;
    if (mCatchers[catcherIndex].mVelocityX > 0) {
        if (mCatchers[catcherIndex].mVelocityX <= 0xc00) {
            mCatchers[catcherIndex].mVelocityX += 0x80;
        }
    } else if (mCatchers[catcherIndex].mVelocityX < 0) {
        if (mCatchers[catcherIndex].mVelocityX >= -0xc00) {
            mCatchers[catcherIndex].mVelocityX -= 0x80;
        }
    }
    if ((mCatchers[catcherIndex].mPosY >> 12) <= -288) {
        mCatchers[catcherIndex].mIsActive = 0;
        mCatchers[catcherIndex].mIsShown = 0;
    }
}

void MultiCatcherScene::CatchOrDeflectShots(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mState == MULTI_CATCHER_STATE_TIMER_LAYOUT_MOVE) {
        return;
    }
    if (mCatchers[catcherIndex].mStep == MULTI_CATCHER_STEP_START_FALL) {
        return;
    }
    if (mCatchers[catcherIndex].mState >= MULTI_CATCHER_STATE_TIMER_FLY_TO_TARGET) {
        return;
    }
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive == 0 || mShots[i].mState < MULTI_THROWN_SHOT_STATE_FLIGHT ||
            mShots[i].mVelocityY <= 0x2000) {
            continue;
        }
        s32 deltaColumn = (mCatchers[catcherIndex].mPosX - mShots[i].mPosX) >> 12;
        s32 deltaRow = (mCatchers[catcherIndex].mPosY - mShots[i].mPosY) >> 12;
        if (deltaColumn < -48 || deltaColumn > 48 || deltaRow < 0 || deltaRow > 8) {
            continue;
        }
        if (deltaColumn >= -16 && deltaColumn <= 16) {
            mCaughtKindsByCatcher[catcherIndex][mCatchers[catcherIndex].mCaughtCount &
                                                MULTI_CATCHER_CAUGHT_COUNT_MASK] = mShots[i].mPlayerIndex;
            mCatchers[catcherIndex].mCaughtCount++;
            mShots[i].mIsShown = 0;
            mShots[i].mIsActive = 0;
            AddCatchBurst(mShots[i].mPosX, mShots[i].mPosY);
            StartSoundWithPanFromFixedX(NCS_SE_MGM_BALL_IN, mShots[i].mPosX);
            if (mCatchers[catcherIndex].mIsMarkerHidden == 0 && catcherIndex == mShots[i].mPlayerIndex) {
                mCatchers[catcherIndex].mIsMarkerHidden = 1;
            }
        } else if (deltaColumn >= -32 && deltaColumn <= 32) {
            if (deltaColumn < 0) {
                mShots[i].mVelocityX = mCatchers[catcherIndex].mVelocityX - 0x1800;
            } else {
                mShots[i].mVelocityX = mCatchers[catcherIndex].mVelocityX + 0x1800;
            }
            mShots[i].mVelocityY = -0x2000;
            StartSound2(NCS_SE_MGM_BALL_FLICK);
        } else {
            if (deltaColumn < 0) {
                mShots[i].mVelocityX = 0x1800;
            } else {
                mShots[i].mVelocityX = -0x1800;
            }
            mShots[i].mVelocityY = -0x2800;
            StartSound2(NCS_SE_MGM_BALL_FLICK);
        }
    }
}

void MultiCatcherScene::EnterFlyToTarget(s32 catcherIndex) {
    if (mCatchers[catcherIndex].mIsActive == 0) {
        return;
    }
    mCatchers[catcherIndex].mAngle = 0;
    mCatchers[catcherIndex].mApproachSpeed = 0;
    mCatchers[catcherIndex].mTimer = 0x40;
    mCatchers[catcherIndex].mState = MULTI_CATCHER_STATE_TIMER_FLY_TO_TARGET;
    mCatchers[catcherIndex].mIsMarkerHidden = 1;
}

void MultiCatcherScene::EnterFlyUpAndOutAll() {
    for (s32 i = 0; i < 4; i++) {
        if (mCatchers[i].mIsActive != 0) {
            mCatchers[i].mState = MULTI_CATCHER_STATE_TIMER_FLY_UP_AND_OUT;
            mCatchers[i].mTimer = 0x88;
        }
    }
}

void MultiCatcherScene::DrawCatchers() {
    for (s32 i = 0; i < 4; i++) {
        if (mCatchers[i].mIsShown != 0) {
            s32 column = mCatchers[i].mPosX >> 12;
            s32 row = mCatchers[i].mPosY >> 12;
            if (i == gOwnParticipantIndex && mCatchers[i].mIsMarkerHidden == 0) {
                DrawEntriesOnBoth(gCatcherMarkerEntries[i], column, row - 16, -1, -1);
                DrawEntryByIndex(i, column, row - 32, -1, -1);
            }
            DrawEntriesOnBoth(gCatcherEntries[i], column, row, -1, -1);
        }
    }
}

void MultiCatcherScene::FinishWhenFirstThreeCatchersDropped() {
    if (mCatchers[0].mCaughtCount != 0 && mCatchers[0].mIsActive != 0) {
        return;
    }
    if (mCatchers[1].mCaughtCount != 0 && mCatchers[1].mIsActive != 0) {
        return;
    }
    if (mCatchers[2].mCaughtCount != 0 && mCatchers[2].mIsActive != 0) {
        return;
    }
    if (mCatchers[0].mState != MULTI_CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[0].mIsActive != 0) {
        return;
    }
    if (mCatchers[1].mState != MULTI_CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[1].mIsActive != 0) {
        return;
    }
    if (mCatchers[2].mState != MULTI_CATCHER_STATE_DROP_CAUGHT_SHOTS && mCatchers[2].mIsActive != 0) {
        return;
    }
    s32 hasActiveShot = 0;
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive != 0) {
            hasActiveShot++;
            break;
        }
    }
    if (hasActiveShot != 0) {
        return;
    }
    EnterResultState();
    EnterFlyUpAndOutAll();
}

void MultiCatcherScene::EnterResultState() {
    u8 resultKind = gOwnParticipantIndex;
    if (mEntriesAndCounters.DoCounterValuesMatch()) {
        resultKind = 2;
    } else if (mEntriesAndCounters.IsCounterHighest(resultKind)) {
        resultKind = 1;
    } else {
        resultKind = 0;
    }
    mState = MULTI_CATCHER_SCENE_STATE_KIND_LAYER;
    mStateTimer = 0x40;
    MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
    mResultKind = resultKind;
    ClearShotFlags();
}

void MultiCatcherScene::AddCatchBurst(s32 fixedColumn, s32 fixedRow) {
    for (s32 i = 0; i < 16; i++) {
        if (mCatchBursts[i].mIsActive == 0) {
            mCatchBursts[i].mPosX = fixedColumn;
            mCatchBursts[i].mPosY = fixedRow;
            mCatchBursts[i].mIsActive = 1;
            mCatchBursts[i].mAgeFrames = 0;
            mCatchBursts[i].mUnk_08 = 0;
            mCatchBursts[i].mUnk_0c = 0;
            mCatchBursts[i].mIsShown = 1;
            mCatchBursts[i].mImageIndex = 0;
            return;
        }
    }
}

void MultiCatcherScene::AdvanceCatchBursts() {
    for (s32 i = 0; i < 16; i++) {
        if (mCatchBursts[i].mIsActive != 0) {
            mCatchBursts[i].mAgeFrames++;
            if (mCatchBursts[i].mAgeFrames >= 8) {
                mCatchBursts[i].mImageIndex++;
                if (mCatchBursts[i].mImageIndex >= 4) {
                    mCatchBursts[i].mIsActive = 0;
                    mCatchBursts[i].mImageIndex = 0;
                    mCatchBursts[i].mIsShown = 0;
                }
            }
        }
    }
}

void MultiCatcherScene::DrawCatchBursts() {
    for (s32 i = 0; i < 16; i++) {
        if (mCatchBursts[i].mIsShown != 0) {
            DrawEntriesOnBoth(gCatchBurstImageEntries[mCatchBursts[i].mImageIndex], mCatchBursts[i].mPosX >> 12,
                              mCatchBursts[i].mPosY >> 12, -1, -1);
        }
    }
}

void MultiCatcherScene::AddValuePopup(s32 fixedColumn, s32 fixedRow, s32 shownValue, s32 playerIndex) {
    for (s32 i = 0; i < 32; i++) {
        if (mValuePopups[i].mIsActive == 0) {
            mValuePopups[i].mIsActive = 1;
            mValuePopups[i].mIsShown = 1;
            mValuePopups[i].mPosX = fixedColumn;
            mValuePopups[i].mPosY = fixedRow + 0x48000;
            mValuePopups[i].mUnk_0c = 0;
            mValuePopups[i].mVelocityY = 0;
            mValuePopups[i].mValue = shownValue;
            mValuePopups[i].mIsRiseDone = 0;
            mValuePopups[i].mTimer = 64;
            mValuePopups[i].mPlayerIndex = playerIndex;
            return;
        }
    }
}

void MultiCatcherScene::AdvanceValuePopups() {
    for (s32 i = 0; i < 32; i++) {
        if (mValuePopups[i].mIsActive) {
            if (mValuePopups[i].mIsRiseDone == 0) {
                mValuePopups[i].mPosY += mValuePopups[i].mVelocityY;
                mValuePopups[i].mVelocityY -= 512;
                if (mValuePopups[i].mTimer == 48) {
                    mValuePopups[i].mIsRiseDone++;
                }
            }
            if (mValuePopups[i].mTimer != 0) {
                mValuePopups[i].mTimer--;
            } else {
                mValuePopups[i].mIsShown = 0;
                mValuePopups[i].mIsActive = 0;
                mValuePopups[i].mTimer = 0;
            }
        }
    }
}

void MultiCatcherScene::DrawValuePopups() {
    for (s32 i = 0; i < 32; i++) {
        if (mValuePopups[i].mIsShown) {
            DrawNumberByDivision(mValuePopups[i].mPosX >> 12, mValuePopups[i].mPosY >> 12, mValuePopups[i].mValue, -1,
                                 -1, NUMBER_ALIGNMENT_CENTERED_ON_X,
                                 gValuePopupGlyphBases[mValuePopups[i].mPlayerIndex]);
        }
    }
}

void MultiCatcherScene::RefreshLayoutIndex() {
    mLayoutIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
}

void MultiCatcherScene::ClearRunners() {
    for (s32 i = 0; i < 2; i++) {
        mRunners[i].mIsActive = 0;
        mRunners[i].mIsShown = 0;
        mRunners[i].mIsEndPose = 0;
    }
}

void MultiCatcherScene::ResetRunners() {
    for (s32 i = 0; i < 2; i++) {
        mRunners[i].mIsActive = 1;
        mRunners[i].mIsShown = 0;
        mRunners[i].mState = MULTI_RUNNER_STATE_SHOW_AND_ENTER_STAND;
        mRunners[i].mStep = MULTI_RUNNER_STEP_RUN;
        mRunners[i].mImageIndex = 0;
        mRunners[i].mSequenceIndex = 0;
        mRunners[i].mUnk_1a = 0;
        mRunners[i].mPosX = gMultiRunnerStartX[i] << 12;
        mRunners[i].mPosY = 0x68000;
    }
}

void MultiCatcherScene::AdvanceRunners() {
    for (s32 i = 0; i < 2; i++) {
        if (mRunners[i].mIsActive) {
            (this->*gMultiRunnerStateAdvanceFuncs[mRunners[i].mState])(i);
        }
    }
}

void MultiCatcherScene::ShowAndEnterStand(s32 runnerIndex) {
    mRunners[runnerIndex].mImageIndex = MULTI_RUNNER_IMAGE_INDEX_STAND;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mIsShown = 1;
    mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_STAND_OR_END_POSE;
}

void MultiCatcherScene::AdvanceStandOrEndPoseImages(s32 runnerIndex) {
    if (mRunners[runnerIndex].mIsEndPose != 0) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >=
            gMultiRunnerEndPoseImageShownFrames[mRunners[runnerIndex].mSequenceIndex]) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 8) {
                mRunners[runnerIndex].mSequenceIndex = 0;
                if (mRunners[runnerIndex].mCyclesRemaining == 0) {
                    mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_ENTER_RANDOM_END_MOVE;
                    mRunners[runnerIndex].mImageIndex = MULTI_RUNNER_IMAGE_INDEX_STAND;
                    return;
                }
                mRunners[runnerIndex].mCyclesRemaining--;
            }
        }
        mRunners[runnerIndex].mImageIndex = gMultiRunnerEndPoseImages[mRunners[runnerIndex].mSequenceIndex];
    } else {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >=
            gMultiRunnerStandImageShownFrames[mRunners[runnerIndex].mSequenceIndex]) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 7) {
                mRunners[runnerIndex].mSequenceIndex = 0;
            }
            mRunners[runnerIndex].mImageIndex =
                gMultiRunnerStandImages[runnerIndex][mRunners[runnerIndex].mSequenceIndex];
        }
        StartRunIfShotBelow(runnerIndex);
    }
}

void MultiCatcherScene::AdvanceRunLeft(s32 runnerIndex) {
    if (mRunners[runnerIndex].mStep == MULTI_RUNNER_STEP_TURN_AROUND) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >= 4) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 3) {
                mRunners[runnerIndex].mSequenceIndex = 0;
                mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_RIGHT;
                if (mRunners[runnerIndex].mIsEndPose != 0 && mRunners[runnerIndex].mCyclesRemaining != 0) {
                    mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
                    mRunners[runnerIndex].mCyclesRemaining--;
                } else {
                    mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN_TO_STOP_COLUMN;
                }
            } else {
                mRunners[runnerIndex].mImageIndex =
                    gMultiRunnerReverseImagesFromLeft[mRunners[runnerIndex].mSequenceIndex];
            }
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
        mRunners[runnerIndex].mImageIndex = gMultiRunnerRunLeftImages[mRunners[runnerIndex].mSequenceIndex];
    }
    mRunners[runnerIndex].mPosX += mRunners[runnerIndex].mVelocityX;
    s32 column = mRunners[runnerIndex].mPosX >> 12;
    if (mRunners[runnerIndex].mStep == MULTI_RUNNER_STEP_RUN_TO_STOP_COLUMN) {
        s32 stopColumn = gMultiRunnerLeftLimitsX[runnerIndex + 4];
        if (column <= stopColumn) {
            mRunners[runnerIndex].mPosX = stopColumn << 12;
            mRunners[runnerIndex].mVelocityX = 0;
            mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
            mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_SHOW_AND_ENTER_STAND;
            return;
        }
    }
    if (column <= gMultiRunnerLeftLimitsX[runnerIndex + 2]) {
        if (mRunners[runnerIndex].mVelocityX <= -0x800) {
            mRunners[runnerIndex].mVelocityX += 128;
        }
    } else {
        mRunners[runnerIndex].mVelocityX -= 128;
    }
    s32 turnColumn = gMultiRunnerLeftLimitsX[runnerIndex];
    if (column > turnColumn) {
        return;
    }
    mRunners[runnerIndex].mPosX = turnColumn << 12;
    mRunners[runnerIndex].mVelocityX = 0x1000;
    mRunners[runnerIndex].mStep++;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageIndex = gMultiRunnerReverseImagesFromLeft[0];
}

void MultiCatcherScene::AdvanceRunRight(s32 runnerIndex) {
    if (mRunners[runnerIndex].mStep == MULTI_RUNNER_STEP_TURN_AROUND) {
        mRunners[runnerIndex].mImageShownFrames++;
        if (mRunners[runnerIndex].mImageShownFrames >= 4) {
            mRunners[runnerIndex].mImageShownFrames = 0;
            mRunners[runnerIndex].mSequenceIndex++;
            if (mRunners[runnerIndex].mSequenceIndex >= 3) {
                mRunners[runnerIndex].mSequenceIndex = 0;
                mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_LEFT;
                if (mRunners[runnerIndex].mIsEndPose != 0 && mRunners[runnerIndex].mCyclesRemaining != 0) {
                    mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
                    mRunners[runnerIndex].mCyclesRemaining--;
                } else {
                    mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN_TO_STOP_COLUMN;
                }
            } else {
                mRunners[runnerIndex].mImageIndex =
                    gMultiRunnerReverseImagesFromRight[mRunners[runnerIndex].mSequenceIndex];
            }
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
        mRunners[runnerIndex].mImageIndex = gMultiRunnerRunRightImages[mRunners[runnerIndex].mSequenceIndex];
    }
    mRunners[runnerIndex].mPosX += mRunners[runnerIndex].mVelocityX;
    s32 column = mRunners[runnerIndex].mPosX >> 12;
    if (mRunners[runnerIndex].mStep == MULTI_RUNNER_STEP_RUN_TO_STOP_COLUMN) {
        s32 stopColumn = gMultiRunnerRightLimitsX[runnerIndex + 4];
        if (column >= stopColumn) {
            mRunners[runnerIndex].mPosX = stopColumn << 12;
            mRunners[runnerIndex].mVelocityX = 0;
            mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
            mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_SHOW_AND_ENTER_STAND;
            return;
        }
    }
    if (column >= gMultiRunnerRightLimitsX[runnerIndex + 2]) {
        if (mRunners[runnerIndex].mVelocityX >= 0x800) {
            mRunners[runnerIndex].mVelocityX -= 128;
        }
    } else {
        mRunners[runnerIndex].mVelocityX += 128;
    }
    s32 turnColumn = gMultiRunnerRightLimitsX[runnerIndex];
    if (column < turnColumn) {
        return;
    }
    mRunners[runnerIndex].mPosX = turnColumn << 12;
    mRunners[runnerIndex].mVelocityX = -0x1000;
    mRunners[runnerIndex].mStep++;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageIndex = gMultiRunnerReverseImagesFromRight[0];
}

void MultiCatcherScene::EnterRandomEndMove(s32 runnerIndex) {
    s32 isRunning = 0;
    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) {
        isRunning = 1;
        if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) {
            mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_RIGHT;
            mRunners[runnerIndex].mVelocityX = 0x1800;
        } else {
            mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_LEFT;
            mRunners[runnerIndex].mVelocityX = -0x1800;
        }
        mRunners[runnerIndex].mCyclesRemaining = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 6 >> 15) + 1;
    } else {
        mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_STAND_OR_END_POSE;
        mRunners[runnerIndex].mCyclesRemaining = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
    }
    if (mRunners[runnerIndex].mLastMoveKind != MULTI_RUNNER_LAST_MOVE_KIND_NONE) {
        if (isRunning == mRunners[runnerIndex].mLastMoveKind) {
            mRunners[runnerIndex].mSameKindCount++;
            if (mRunners[runnerIndex].mSameKindCount >= MULTI_RUNNER_SAME_KIND_COUNT_LIMIT) {
                if (isRunning != 0) {
                    mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_STAND_OR_END_POSE;
                    mRunners[runnerIndex].mCyclesRemaining = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15;
                    isRunning = 0;
                } else {
                    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) {
                        mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_RIGHT;
                        mRunners[runnerIndex].mVelocityX = 0x1800;
                    } else {
                        mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_LEFT;
                        mRunners[runnerIndex].mVelocityX = -0x1800;
                    }
                    mRunners[runnerIndex].mCyclesRemaining =
                        ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 6 >> 15) + 1;
                    isRunning = 1;
                }
            }
        } else {
            mRunners[runnerIndex].mSameKindCount = 0;
        }
    }
    mRunners[runnerIndex].mLastMoveKind = isRunning;
    mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
    mRunners[runnerIndex].mImageIndex = MULTI_RUNNER_IMAGE_INDEX_STAND;
    mRunners[runnerIndex].mSequenceIndex = 0;
    mRunners[runnerIndex].mImageShownFrames = 0;
    mRunners[runnerIndex].mUnk_1a = 1;
}

void MultiCatcherScene::StartRunIfShotBelow(s32 runnerIndex) {
    s32 isShotBelow = 0;
    for (s32 i = 0; i < 48; i++) {
        if (mShots[i].mIsActive != 0 && mShots[i].mState >= MULTI_THROWN_SHOT_STATE_FALL_TO_GROUND) {
            s32 deltaColumn = (mShots[i].mPosX - mRunners[runnerIndex].mPosX) >> 12;
            s32 deltaRow = (mShots[i].mPosY - mRunners[runnerIndex].mPosY) >> 12;
            if (deltaColumn >= -24 && deltaColumn <= 24 && deltaRow >= 0 && deltaRow <= 64) {
                isShotBelow++;
                break;
            }
        }
    }
    if (isShotBelow == 0) {
        return;
    }
    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) {
        mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_RIGHT;
        mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
        mRunners[runnerIndex].mVelocityX = 0x1800;
        mRunners[runnerIndex].mImageIndex = MULTI_RUNNER_IMAGE_INDEX_STAND;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mUnk_1a = 1;
    } else {
        mRunners[runnerIndex].mState = MULTI_RUNNER_STATE_RUN_LEFT;
        mRunners[runnerIndex].mStep = MULTI_RUNNER_STEP_RUN;
        mRunners[runnerIndex].mVelocityX = -0x1800;
        mRunners[runnerIndex].mImageIndex = MULTI_RUNNER_IMAGE_INDEX_STAND;
        mRunners[runnerIndex].mSequenceIndex = 0;
        mRunners[runnerIndex].mImageShownFrames = 0;
        mRunners[runnerIndex].mUnk_1a = 0;
    }
}

void MultiCatcherScene::SetRunnersEndPose() {
    for (s32 i = 0; i < 2; i++) {
        mRunners[i].mIsEndPose = 1;
        mRunners[i].mLastMoveKind = MULTI_RUNNER_LAST_MOVE_KIND_NONE;
        mRunners[i].mCyclesRemaining = 0;
        mRunners[i].mSameKindCount = 0;
    }
}

void MultiCatcherScene::DrawRunners() {
    for (s32 i = 0; i < 2; i++) {
        if (mRunners[i].mIsShown) {
            DrawEntriesOnBoth(gMoverRunnerImages[mRunners[i].mImageIndex], mRunners[i].mPosX >> 12,
                              mRunners[i].mPosY >> 12, -1, 2);
        }
    }
}

void MultiCatcherScene::ClearIntroFlags() {
    mIsIntroRunning = 0;
    mIsIntroNumberShown = 0;
}

void MultiCatcherScene::StartIntro() {
    mIsIntroRunning = 1;
    mIsIntroNumberShown = 1;
    mIntroNumber = 3;
    mIntroFrames = 0;
    StartSound(NCS_SE_SYS_START_COUNT_1);
}

void MultiCatcherScene::AdvanceIntro() {
    if (mIsIntroRunning == 0) {
        return;
    }
    mIntroFrames++;
    if (mIntroNumber == 0) {
        if (mIntroFrames >= 30) {
            RemoveButtonsOfKind(13);
            mIsIntroRunning = 0;
            mIntroFrames = 0;
        }
    } else if (mIntroFrames >= 60) {
        mIntroFrames = 0;
        mIntroNumber--;
        if (mIntroNumber == 0) {
            StartSound(NCS_SE_SYS_START_COUNT_0);
            OpenButton(13, 128, 96, 1, -1, 16);
            mIsIntroNumberShown = 0;
            mSecondsRemaining = 30;
            mSecondFrames = 0;
            mIsCountdownStarted = 1;
        } else {
            StartSound(NCS_SE_SYS_START_COUNT_1);
        }
    }
}

void MultiCatcherScene::DrawIntroNumber() {
    if (mIsIntroNumberShown == 0) {
        return;
    }
    DrawFourDigitNumberWithMatrix(128, 96, mIntroNumber, 1, 0, 2048, 0, 0);
}
