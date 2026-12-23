#include "autoload_2/sine_table.h"
#include "main/course_table.h"
#include "ov129/paddle_ball_scene_entries.h"
#include "ov129/paddle_ball_shadow_entries.h"
#include "ov129/paddle_ball_ball_images.h"
#include "ov129/multi_dice_scene.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov129/paddle_ball_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/player_counter_tally.h"
#include "ov129/player_cycle.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/dealer.h"
#include "ov127/common.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "ov127/upper_entry_records.h"
#include "ov127/piece_image_entries.h"
#include "ov127/piece_burst_entries.h"
#include "fixed12.h"

PaddleBallSceneVoidNoArgFn gBallGameStateFuncs[3] = {
    &PaddleBallScene::EnterMainState, &PaddleBallScene::AdvanceMainState, &PaddleBallScene::AdvanceEndedState};
const u16 *gTileCycleChars[4] = {gFirstTileCycleChars, gSecondTileCycleChars, gThirdTileCycleChars,
                                 gFourthTileCycleChars};
const u16 gFirstTileCycleChars[6] = {0x60a0, 0x60c0, 0x60e0, 0x6100, 0x60a0, 0};
const u8 gPaletteCycleOrder[8] = {3, 2, 1, 0, 1, 2, 0, 0};
s32 gPaddleBallSceneArchiveSlots[2] = {0xc, 0x2f};
const s32 gThirdPalette[8] = {0x11df55be, 0x2e5f0e9f, 0xe9f0e9f, 0xebf0ebf,
                              0xedf0edf,  0xeff0eff,  0xf3f0f1f, 0x4f9f0f5f};
u8 gSecondSetMissedImageIndices[32] = {0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1b, 0x1c, 0x1b, 0x1c, 0x1d, 0x1e,
                                       0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x25, 0x27, 0x28,
                                       0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x28, 0,    0};
const u16 gFirstTileCycleFrameCounts[6] = {4, 4, 4, 2, 4, 0};
u8 gFirstSetRemovalImageIndices[8] = {0x10, 0x13, 0x14, 0x15, 0x16, 0x17, 0, 0};
const s32 gFourthPalette[8] = {0x99f55be, 0x2a3f025f, 0x27f027f, 0x29f029f,
                               0x2bf02bf, 0x2df02df,  0x31f02ff, 0x4f9f033f};
KindTableRecord gPaddleBallSceneRecord = {{CreatePaddleBallScene, 0x170, 0x170}, 1, 8, gPaddleBallSceneArchiveSlots};
u8 *gFirstSetImageIndices[5] = {gFirstSetMovingImageIndices, gFirstSetImageIndicesOfGroup1,
                                gFirstSetImageIndicesOfGroup2, gFirstSetRemovalImageIndices,
                                gFirstSetMissedImageIndices};
const u16 gSecondTileCycleFrameCounts[6] = {0xa, 0xa, 8, 8, 4, 0};
u8 gSecondSetImageIndicesOfGroup1[4] = {6, 7, 6, 7};
u8 gBallMovingImageFrameCounts[4] = {8, 8, 0, 0};
const u16 gThirdTileCycleChars[6] = {0x68a0, 0x68c0, 0x68e0, 0x6900, 0x60a0, 0};
u8 gBallImageCountByGroup[8] = {2, 4, 4, 6, 0x1d, 0, 0, 0};
u8 *gSecondSetImageIndices[5] = {gSecondSetMovingImageIndices, gSecondSetImageIndicesOfGroup1,
                                 gSecondSetImageIndicesOfGroup2, gSecondSetRemovalImageIndices,
                                 gSecondSetMissedImageIndices};
u8 gFirstSetMovingImageIndices[4] = {0, 1, 0, 0};
OamSourceEntry *gBallImageTable[48] = {
    gBallImage0,          gBallImage1,          gBallImage2,          gBallImage3,          gPieceEntry4,
    gPieceEntry5,         gPieceEntry6,         gPieceEntry7,         gPieceEntry8,         gPieceEntry9,
    gPieceEntry10,        gPieceEntry11,        gPieceEntry12,        gPieceEntry13,        gPieceEntry14,
    gPieceEntry15,        gPieceEntry16,        gPieceEntry17,        gPieceEntry18,        gPieceEntry19,
    gPieceImage20Entries, gPieceImage21Entries, gPieceImage22Entries, gPieceImage23Entries, gBallImage24,
    gBallImage25,         gBallImage26,         gBallImage27,         gBallImage28,         gBallImage29,
    gBallImage30,         gBallImage31,         gBallImage32,         gBallImage33,         gBallImage34,
    gBallImage35,         gBallImage36,         gBallImage37,         gBallImage38,         gBallImage39,
    gBallImage40,         gBallImage41,         gBallImage42,         gBallImage43,         gBallImage44,
    gBallImage45,         gBallImage46,         gBallImage47};
const u16 gFourthTileCycleFrameCounts[6] = {0xc, 0xa, 8, 4, 4, 0};
const u16 gFourthTileCycleChars[6] = {0x6ca0, 0x6cc0, 0x6ce0, 0x6d00, 0x60a0, 0};
u8 *gBallImageFrameCountsByGroup[5] = {gBallMovingImageFrameCounts, gBallImageFrameCountsOfGroup1,
                                       gBallImageFrameCountsOfGroup2, gBallRemovalImageFrameCounts,
                                       gBallMissedImageFrameCounts};
const u16 gPaletteCycleFrameCounts[6] = {0x78, 0xc, 8, 0xc, 8, 0xc};
u8 gFirstSetImageIndicesOfGroup1[4] = {4, 5, 4, 5};
const u16 *gTileCycleFrameCounts[4] = {gFirstTileCycleFrameCounts, gSecondTileCycleFrameCounts,
                                       gThirdTileCycleFrameCounts, gFourthTileCycleFrameCounts};
const s32 gFirstPalette[8] = {0x265d55be, 0x369d22dd, 0x22dd22dd, 0x22fd22fd,
                              0x231d231d, 0x233d233d, 0x235d235d, 0x4b7d235d};
u8 gBallImageFrameCountsOfGroup2[4] = {3, 3, 3, 3};
const void *gPaletteTable[4] = {gFirstPalette, gSecondPalette, gThirdPalette, gFourthPalette};
const u16 gSecondTileCycleChars[6] = {0x64a0, 0x64c0, 0x64e0, 0x6500, 0x60a0, 0};
u8 gSecondSetRemovalImageIndices[8] = {0x11, 0x13, 0x14, 0x15, 0x16, 0x17, 0, 0};
u8 gBallRemovalImageFrameCounts[8] = {0xc, 6, 6, 6, 6, 6, 0, 0};
PaddleBallSceneIndexFn gBallStateFuncs[5] = {
    &PaddleBallScene::AdvanceShowThenMove, &PaddleBallScene::AdvanceMoveAndLand,
    &PaddleBallScene::AdvanceTimerThenStartRemoval, &PaddleBallScene::NopStateHandler, &PaddleBallScene::AdvanceByStep};
const u16 gThirdTileCycleFrameCounts[6] = {8, 6, 4, 3, 4, 0};
const s32 gEdgePointPosX[4] = {-0x10, 0x80, 0x110, 0x80};
u8 gBallMissedImageFrameCounts[32] = {4, 4, 8, 0xb, 4,   4,   4, 4, 4, 3, 3, 3, 3, 3,    3, 4,
                                      4, 4, 3, 3,   0xa, 0xc, 7, 6, 7, 5, 6, 4, 5, 0x50, 0, 0};
const s32 gEdgePointPosY[4] = {0x60, -0x10, 0x60, 0xd0};
const u16 gBallStartAngles[4] = {0xf000, 0x3000, 0x7000, 0xb000};
u8 gBallImageFrameCountsOfGroup1[4] = {5, 5, 5, 5};
u8 gFirstSetMissedImageIndices[20] = {0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21,
                                      0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x22, 0};
u8 gSecondSetMovingImageIndices[4] = {2, 3, 0, 0};
u8 gSecondSetImageIndicesOfGroup2[4] = {0xc, 0xd, 0xe, 0xf};
PaddleBallSceneIndexFn gBallStepFuncs[2] = {&PaddleBallScene::AdvanceMoveThenNextStep,
                                            &PaddleBallScene::AdvanceReflectedMoveAndLand};
const s32 gSecondPalette[8] = {0x1e1e55be, 0x327e16be, 0x16be16be, 0x16de16de,
                               0x16fe16fe, 0x171e171e, 0x175e173e, 0x4b9e175e};
u8 gFirstSetImageIndicesOfGroup2[4] = {0xa, 0xb, 0xe, 0xf};
const u16 gTileCycleCharOffsets[4] = {0x7800, 0x7820, 0x7c00, 0x7c20};
PaddleBallSceneIndexFn gPaddleStateFuncs[2] = {&PaddleBallScene::AdvanceStartDragIfDown,
                                               &PaddleBallScene::AdvanceDragUntilRelease};
Process *CreatePaddleBallScene(void) {
    return new PaddleBallScene();
}

s32 PaddleBallScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *mainBg3CharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(mainBg3CharData, BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(mainBg3CharData);
    void *mainBg3PaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GX_LoadBGPltt(mainBg3PaletteData, 96, 416);
    FreeBlockIfNotNull(mainBg3PaletteData);
    void *mainBg3ScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMTHROW_UP01_NSC_BIN);
    UncompressToHalfwords(mainBg3ScreenData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(mainBg3ScreenData);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1610;
    void *mainBg2ScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMTHROW_UP02_NSC_BIN);
    UncompressToHalfwords(mainBg2ScreenData, G2_GetBG2ScrPtr());
    gMainDispcntFlags |= 1;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x1810;
    void *mainBg0ScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMTHROW_UP03_NSC_BIN);
    UncompressToHalfwords(mainBg0ScreenData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(mainBg0ScreenData);
    void *objCharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCL_BIN);
    UncompressToHalfwords(objCharData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x210;
    void *subBg3CharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(subBg3CharData, SUB_BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(subBg3CharData);
    void *subBg3PaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GXS_LoadBGPltt(subBg3PaletteData, 96, 416);
    FreeBlockIfNotNull(subBg3PaletteData);
    void *subBg3ScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMTHROW_DOWN01_NSC_BIN);
    UncompressToHalfwords(subBg3ScreenData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(subBg3ScreenData);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1610;
    void *subBg2ScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMTHROW_DOWN02_NSC_BIN);
    UncompressToHalfwords(subBg2ScreenData, G2S_GetBG2ScrPtr());
    UncompressToHalfwords(objCharData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteData, 0, 256);
    FreeBlockIfNotNull(objCharData);
    FreeBlockIfNotNull(objPaletteData);
    ResetAll();
    AdvancePaletteCycle();
    ResetLivesRemaining();
    ResetPaddles();
    SetPlayerSides();
    SetScreenGap(32);
    return TRUE;
}

s32 PaddleBallScene::AdvanceOnExecute() {
    (this->*gBallGameStateFuncs[mState])();
    AdvanceTileCycles();
    AdvancePaletteCycle();
    return 1;
}

s32 PaddleBallScene::DrawObject() {
    DrawLives();
    DrawBalls();
    DrawShadows();
    DrawPaddles();
    return 1;
}

void PaddleBallScene::ResetForStartCode(s32 startCode) {
    ResetAll();
    mState = PADDLE_BALL_SCENE_STATE_ENTER_MAIN_STATE;
}

void PaddleBallScene::ResetAll() {
    for (s32 i = 0; i < 4; i++) {
        mPlayerSides[i] = 0;
    }
    mIsStopped = 0;
    mLosingSide = 0;
    mEndTimer = 0;
    mIsTie = 0;
    mPaletteCycleTimer = 0;
    mPaletteIndex = 0;
    ClearBallStatus();
    ResetDrawOrder();
    ClearPaddleStatus();
    ClearShadowFlags();
    ClearLivesRemaining();
    ResetTileCycles();
}

void PaddleBallScene::SetPlayerSides() {
    mPlayerSides[0] = 0;
    mPlayerSides[1] = 1;
    mPlayerSides[2] = 0;
    mPlayerSides[3] = 1;
}

void PaddleBallScene::EnterMainState() {
    mState = PADDLE_BALL_SCENE_STATE_MAIN;
}

void PaddleBallScene::AdvanceMainState() {
    AddBall();
    SortDrawOrder();
    AdvanceBalls();
    AdvancePaddles();
    UpdateShadows();
    StartEndingIfOutOfLives();
    SortDrawOrder();
}

void PaddleBallScene::AdvanceEndedState() {
    SortDrawOrder();
    AdvanceBalls();
    SortDrawOrder();
    UpdateShadows();
    if (mEndTimer == 0) {
        return;
    }
    mEndTimer--;
    if (mEndTimer != 0) {
        return;
    }
    if (mIsTie != 0) {
        StartLiveSceneState(12);
        return;
    }
    if (mLosingSide == gOwnParticipantIndex) {
        StartLiveSceneState(11);
        return;
    }
    StartLiveSceneState(9);
}

void PaddleBallScene::ClearBallStatus() {
    for (s32 i = 0; i < 16; i++) {
        mBalls[i].mPresent = 0;
        mBalls[i].mIsVisible = 0;
        mBalls[i].mUnk_36 = 0;
        mBalls[i].mSide = 0;
    }
}

void PaddleBallScene::AddBall() {
    if (mIsStopped != 0) {
        return;
    }
    s32 presentCount = 0;
    for (s32 i = 0; i < 16; i++) {
        if (mBalls[i].mPresent != 0) {
            presentCount++;
        }
    }
    if (presentCount >= 8) {
        return;
    }
    if (mAddTimer != 0) {
        mAddTimer--;
        if ((s16) mAddTimer < 0) {
            mAddTimer = 0;
        }
        return;
    }
    for (s32 i = 0; i < 16; i++) {
        if (mBalls[i].mPresent != 0) {
            continue;
        }
        mBalls[i].mPresent = 1;
        mBalls[i].mIsVisible = 1;
        u8 side = 0;
        mBalls[i].mStep = side;
        mBalls[i].mHeightOffsetY = side;
        mBalls[i].mUnk_36 = 255;
        mBalls[i].mState = PADDLE_BALL_STATE_MOVE_AND_LAND;
        mBalls[i].mImageGroup = side;
        mBalls[i].mIsBeforeFirstReflect = 1;
        mBalls[i].mUnk_39 = side;
        mBalls[i].mUnk_3a = side;
        mBalls[i].mStep = side;
        mBalls[i].mHeightVelocity = -4096;
        mBalls[i].mSpeed = 5120;
        mBalls[i].mAlternateImageToggleValue = 5;
        mBalls[i].mHeightVelocityPerCall = 56;
        mBalls[i].mUnk_3c = side;
        mBalls[i].mUnk_3d = side;
        mBalls[i].mIsAlternateImage = side;
        mBalls[i].mHasMissed = side;
        mBalls[i].mSignedHeightVelocityTotal = side;
        if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
            side = 1;
        }
        AdvanceRandomAndSetCaller();
        mBalls[i].mSide = side;
        if (side == 0) {
            mBalls[i].mPosX = gEdgePointPosX[1] << 12;
            mBalls[i].mPosY = gEdgePointPosY[1] << 12;
            mBalls[i].mAngle = gBallStartAngles[1] + (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15) << 11);
        } else {
            mBalls[i].mPosX = gEdgePointPosX[3] << 12;
            mBalls[i].mPosY = (gEdgePointPosY[3] - 224) << 12;
            mBalls[i].mAngle = gBallStartAngles[3] + (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15) << 11);
        }
        mBalls[i].mUsesSecondImageSet = 1;
        StartShadow(i);
        StartSound2(NCS_SE_VS_THROW_BOMB_IN);
        break;
    }
    mAddTimer = 768;
}

static inline s32 GetTouchRecordXByUnsignedIndex(u32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mX;
}

static inline s32 GetTouchRecordYByUnsignedIndex(u32 touchRecordIndex) {
    return gTouchRecords[touchRecordIndex].mY;
}

void PaddleBallScene::AdvanceBalls() {
    s32 nextDrawOrder = 0;
    do {
        for (s32 i = 0; i < 8; i++) {
            if (nextDrawOrder == mDrawOrder[i]) {
                (this->*gBallStateFuncs[mBalls[i].mState])(i);
                AdvanceBallImage(i);
                nextDrawOrder++;
                break;
            }
        }
    } while (nextDrawOrder < mDrawCount);
}

void PaddleBallScene::DrawBalls() {
    s32 nextDrawOrder = 0;
    do {
        for (s32 i = 0; i < 8; i++) {
            if (nextDrawOrder == mDrawOrder[i]) {
                DrawBall(i);
                nextDrawOrder++;
                break;
            }
        }
    } while (nextDrawOrder < mDrawCount);
}

void PaddleBallScene::StartEndingIfOutOfLives() {
    s32 emptyCount = 0;
    s32 emptySide = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mLivesRemaining[i] == 0) {
            emptySide = i;
            emptyCount++;
        }
    }
    if (emptyCount == 0) {
        return;
    }
    if (emptyCount == 2) {
        mIsTie = 1;
    } else {
        mLosingSide = emptySide;
    }
    mState = PADDLE_BALL_SCENE_STATE_ENDED;
    mEndTimer = 128;
    SetLowMusicTargetBigStepFlagOn();
}

void PaddleBallScene::AdvanceShowThenMove(s32 ballIndex) {
    mBalls[ballIndex].mIsVisible = 1;
    mBalls[ballIndex].mImageIndex = 0;
    mBalls[ballIndex].mState = PADDLE_BALL_STATE_MOVE_AND_LAND;
}

void PaddleBallScene::AdvanceMoveAndLand(s32 ballIndex) {
    AdvancePosAndHeight(ballIndex);
    s32 column = mBalls[ballIndex].mPosX >> 12;
    s32 line = mBalls[ballIndex].mPosY >> 12;
    s32 wallReflectCount = 0;
    if (mBalls[ballIndex].mIsBeforeFirstReflect == 0) {
        if (column + 12 > 232) {
            mBalls[ballIndex].mAngle = 0x8000 - mBalls[ballIndex].mAngle;
            wallReflectCount++;
            mBalls[ballIndex].mPosX = 0xdc000;
        } else if (column - 12 < 24) {
            mBalls[ballIndex].mAngle = 0x8000 - mBalls[ballIndex].mAngle;
            wallReflectCount++;
            mBalls[ballIndex].mPosX = 0x24000;
        }
        if (line - 12 < -208) {
            mBalls[ballIndex].mAngle = -mBalls[ballIndex].mAngle;
            mBalls[ballIndex].mPosY = -0xc4000;
            wallReflectCount++;
        } else if (line + 12 > 176) {
            mBalls[ballIndex].mAngle = -mBalls[ballIndex].mAngle;
            mBalls[ballIndex].mPosY = 0xa4000;
            wallReflectCount++;
        }
    }
    if (wallReflectCount != 0) {
        StartSound2(NCS_SE_VS_THROW_BOUND);
    }
    if ((mBalls[ballIndex].mHeightOffsetY >> 12) < 0) {
        return;
    }
    if (mIsStopped != 0) {
        mBalls[ballIndex].mPresent = 0;
        mBalls[ballIndex].mIsVisible = 0;
        mShadows[ballIndex].mPresent = 0;
        mShadows[ballIndex].mIsVisible = 0;
        return;
    }
    if (!ReflectOrMissAtPaddles(ballIndex)) {
        mBalls[ballIndex].mIsBeforeFirstReflect = 0;
        mBalls[ballIndex].mHeightOffsetY = 0;
    }
}

void PaddleBallScene::AdvanceTimerThenStartRemoval(s32 ballIndex) {
    if (mBalls[ballIndex].mTimer != 0) {
        mBalls[ballIndex].mTimer--;
        if ((s16) mBalls[ballIndex].mTimer < 0) {
            mBalls[ballIndex].mTimer = 0;
        }
        return;
    }
    mBalls[ballIndex].mState = PADDLE_BALL_STATE_HOLD;
    mBalls[ballIndex].mImageGroup = 3;
    mBalls[ballIndex].mImageIndex = 0;
    mBalls[ballIndex].mImageShownFrames = 0;
    mShadows[ballIndex].mPresent = 0;
    mShadows[ballIndex].mIsVisible = 0;
    mBalls[ballIndex].mUnk_3d = 0;
}

void PaddleBallScene::NopStateHandler(s32 ballIndex) {}

void PaddleBallScene::AdvanceByStep(s32 ballIndex) {
    (this->*gBallStepFuncs[mBalls[ballIndex].mStep])(ballIndex);
}

void PaddleBallScene::AdvanceMoveThenNextStep(s32 ballIndex) {
    AdvancePosAndHeight(ballIndex);
    mBalls[ballIndex].mHeightOffsetY = 0;
    mBalls[ballIndex].mStep = PADDLE_BALL_STEP_REFLECTED_MOVE_AND_LAND;
    mBalls[ballIndex].mTimer = 0;
}

void PaddleBallScene::AdvanceReflectedMoveAndLand(s32 ballIndex) {
    AdvancePosAndHeight(ballIndex);
    s32 column = mBalls[ballIndex].mPosX >> 12;
    s32 line = mBalls[ballIndex].mPosY >> 12;
    s32 wallReflectCount = 0;
    if (column + 12 > 232) {
        mBalls[ballIndex].mAngle = 0x8000 - mBalls[ballIndex].mAngle;
        wallReflectCount++;
        mBalls[ballIndex].mPosX = 0xdc000;
    } else if (column - 12 < 24) {
        mBalls[ballIndex].mAngle = 0x8000 - mBalls[ballIndex].mAngle;
        wallReflectCount++;
        mBalls[ballIndex].mPosX = 0x24000;
    }
    if (line - 12 < -208) {
        mBalls[ballIndex].mAngle = -mBalls[ballIndex].mAngle;
        mBalls[ballIndex].mPosY = -0xc4000;
        wallReflectCount++;
    } else if (line + 12 > 176) {
        mBalls[ballIndex].mAngle = -mBalls[ballIndex].mAngle;
        mBalls[ballIndex].mPosY = 0xa4000;
        wallReflectCount++;
    }
    if (wallReflectCount != 0) {
        StartSound2(NCS_SE_VS_THROW_BOUND);
    }
    if ((mBalls[ballIndex].mHeightOffsetY >> 12) < 0) {
        return;
    }
    if (mIsStopped != 0) {
        mBalls[ballIndex].mPresent = 0;
        mBalls[ballIndex].mIsVisible = 0;
        mShadows[ballIndex].mPresent = 0;
        mShadows[ballIndex].mIsVisible = 0;
        return;
    }
    if (ReflectOrMissAtPaddles(ballIndex)) {
        return;
    }
    mBalls[ballIndex].mHeightOffsetY = 0;
    mBalls[ballIndex].mState = PADDLE_BALL_STATE_MOVE_AND_LAND;
    mBalls[ballIndex].mStep = PADDLE_BALL_STEP_MOVE_THEN_NEXT;
    mBalls[ballIndex].mUnk_39 = 1;
    mBalls[ballIndex].mUnk_3a = 0;
}

void PaddleBallScene::AdvancePosAndHeight(s32 ballIndex) {
    s16 lineFactor;
    s16 columnFactor;
    mBalls[ballIndex].mHeightVelocity += mBalls[ballIndex].mHeightVelocityPerCall;
    columnFactor = FX_CosIdx(mBalls[ballIndex].mAngle);
    mBalls[ballIndex].mPosX += MUL_FIXED12_ROUNDED(mBalls[ballIndex].mSpeed, columnFactor);
    lineFactor = FX_SinIdx(mBalls[ballIndex].mAngle);
    mBalls[ballIndex].mPosY += MUL_FIXED12_ROUNDED(mBalls[ballIndex].mSpeed, lineFactor);
    s32 line = mBalls[ballIndex].mPosY >> 12;
    if (line > 8 || line < -40 || mBalls[ballIndex].mIsBeforeFirstReflect != 0 ||
        mBalls[ballIndex].mHeightVelocity < 0) {
        mBalls[ballIndex].mHeightOffsetY += mBalls[ballIndex].mHeightVelocity;
    } else if (mBalls[ballIndex].mHeightVelocity >= 1024) {
        mBalls[ballIndex].mHeightVelocity = 1024;
    }
    if (mBalls[ballIndex].mIsBeforeFirstReflect != 0) {
        return;
    }
    if (mBalls[ballIndex].mState != PADDLE_BALL_STATE_MOVE_AND_LAND) {
        return;
    }
    s32 absHeightVelocity = mBalls[ballIndex].mHeightVelocity;
    if (absHeightVelocity < 0) {
        absHeightVelocity = -absHeightVelocity;
    }
    if (FX_CosIdx(mBalls[ballIndex].mAngle) >= 0) {
        mBalls[ballIndex].mSignedHeightVelocityTotal += absHeightVelocity >> 3;
    } else {
        mBalls[ballIndex].mSignedHeightVelocityTotal -= absHeightVelocity >> 3;
    }
}

void PaddleBallScene::ReverseHeightVelocity(s32 ballIndex) {
    s32 dampedVelocity = mBalls[ballIndex].mHeightVelocity * 63 >> 6;
    if (dampedVelocity <= 2048) {
        dampedVelocity = 2048;
    }
    mBalls[ballIndex].mHeightVelocity = -dampedVelocity;
}

void PaddleBallScene::AdvanceBallImage(s32 ballIndex) {
    mBalls[ballIndex].mImageShownFrames++;
    s32 imageGroup = mBalls[ballIndex].mImageGroup;
    s32 imageIndex = mBalls[ballIndex].mImageIndex;
    if (imageGroup != 3 && imageGroup != 4 && imageGroup != 0) {
        s32 soundPan = ComputeSoundPanFromFixedX(mBalls[ballIndex].mPosX);
        mBalls[ballIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mBalls[ballIndex].mPlayingSoundId, 1, 350, 4, 0, 0, soundPan, 0);
    }
    s32 frameCount = gBallImageFrameCountsByGroup[imageGroup][imageIndex];
    if (mBalls[ballIndex].mHeightOffsetY < 0 && mBalls[ballIndex].mHeightOffsetY > -163840) {
        if (mBalls[ballIndex].mHeightVelocity >= 1024) {
            frameCount >>= 1;
        }
    }
    if (mBalls[ballIndex].mImageShownFrames >= frameCount) {
        mBalls[ballIndex].mImageShownFrames = 0;
        imageIndex++;
        if (imageGroup == 4 && imageIndex == 23) {
            if (mPlayerSides[gOwnParticipantIndex] != 0) {
                StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, 0x100000 - mBalls[ballIndex].mPosX);
            } else {
                StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, mBalls[ballIndex].mPosX);
            }
        }
    }
    if (imageIndex >= gBallImageCountByGroup[imageGroup]) {
        if (imageGroup == 4) {
            if (mAddTimer >= 32) {
                mAddTimer = 32;
            }
            mBalls[ballIndex].mPresent = 0;
            mBalls[ballIndex].mIsVisible = 0;
            RemoveLife(mBalls[ballIndex].mSide);
        }
        if (imageGroup == 0) {
            if (mBalls[ballIndex].mAlternateImageToggleValue == 0) {
                mBalls[ballIndex].mIsAlternateImage ^= 1;
            }
        }
        imageIndex = 0;
    }
    mBalls[ballIndex].mImageIndex = imageIndex;
}

void PaddleBallScene::DrawBall(s32 ballIndex) {
    s32 imageIndex;
    s32 column;
    s32 imageNumber;
    s32 line;
    s32 imageGroup;
    s32 drawPriority;
    s32 drawScale;

    if (mBalls[ballIndex].mIsVisible == 0) {
        return;
    }
    imageGroup = mBalls[ballIndex].mImageGroup;
    imageIndex = mBalls[ballIndex].mImageIndex;
    drawPriority = 0;
    if (mBalls[ballIndex].mUsesSecondImageSet != 0) {
        imageNumber = gSecondSetImageIndices[imageGroup][imageIndex];
    } else {
        imageNumber = gFirstSetImageIndices[imageGroup][imageIndex];
    }
    if (imageGroup == 0) {
        if (mBalls[ballIndex].mIsAlternateImage != 0) {
            imageNumber -= 2;
        }
    }
    if (mPlayerSides[gOwnParticipantIndex] == 0) {
        column = mBalls[ballIndex].mPosX >> 12;
        line = (mBalls[ballIndex].mPosY + mBalls[ballIndex].mHeightOffsetY) >> 12;
    } else {
        column = 256 - (mBalls[ballIndex].mPosX >> 12);
        line = -32 - ((mBalls[ballIndex].mPosY - mBalls[ballIndex].mHeightOffsetY) >> 12);
    }
    if (imageGroup == 4) {
        drawPriority = 2;
    }
    if (imageGroup != 3 && imageGroup != 4) {
        drawScale = (mBalls[ballIndex].mHeightOffsetY >> 7) + 4096;
        if (mBalls[ballIndex].mHasMissed != 0) {
            drawScale = 4096;
            drawPriority = 0;
        }
        if (drawScale <= 2048) {
            drawScale = 2048;
        }
        s32 scaleMatrix[4];
        WriteScaledRotationMatrix(scaleMatrix, 0, drawScale);
        DrawMatrixEntryOnBoth(gBallImageTable[imageNumber], column, line, -1, drawPriority, scaleMatrix);
    } else {
        DrawEntriesOnBoth(gBallImageTable[imageNumber], column, line, -1, drawPriority);
    }
}

BOOL PaddleBallScene::ReflectOrMissAtPaddles(s32 ballIndex) {
    s32 overlapCount = 0;
    if ((mBalls[ballIndex].mPosY >> 12) < -16) {
        mBalls[ballIndex].mSide = 1;
    } else {
        mBalls[ballIndex].mSide = 0;
    }
    s32 columnDistance;
    s32 lineDistance;
    s32 paddleIndex;
    for (s32 i = 0; i < 2; i++) {
        columnDistance = (mBalls[ballIndex].mPosX - mPaddles[i].mPosX) >> 12;
        lineDistance = (mBalls[ballIndex].mPosY - mPaddles[i].mPosY) >> 12;
        if (columnDistance <= 32 && columnDistance >= -32 && lineDistance <= 32 && lineDistance >= -32) {
            paddleIndex = i;
            overlapCount++;
            break;
        }
    }
    if (overlapCount != 0) {
        s32 tableIndex = (mBalls[ballIndex].mAngle >> 4) * 2;
        s32 columnMove = (s32) (((s64) FX_SinCosTable_[tableIndex + 1] * mBalls[ballIndex].mSpeed + 0x800) >> 12);
        s32 lineMove = MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], mBalls[ballIndex].mSpeed);
        mPaddles[paddleIndex].mScaleState = 1;
        if (columnDistance < -8) {
            columnMove -= mBalls[ballIndex].mSpeed * 3;
        } else if (columnDistance > 8) {
            columnMove += mBalls[ballIndex].mSpeed * 3;
        }
        lineMove <<= 2;
        if (lineMove >= 0 && lineMove < 1024) {
            lineMove = 1024;
        } else if (lineMove < 0 && lineMove > -1024) {
            lineMove = -1024;
        }
        if (mBalls[ballIndex].mSide == 0) {
            if (lineMove > 0) {
                lineMove = -lineMove;
            }
        } else {
            if (lineMove < 0) {
                lineMove = -lineMove;
            }
        }
        mBalls[ballIndex].mAngle = ComputeAngleFromComponents(lineMove, columnMove);
        s32 newHeightVelocity;
        if (lineDistance >= -8 && lineDistance <= 8) {
            newHeightVelocity = mBalls[ballIndex].mHeightVelocity * 15 >> 3;
        } else {
            newHeightVelocity = mBalls[ballIndex].mHeightVelocity * 19 >> 4;
        }
        if (newHeightVelocity <= 4096) {
            newHeightVelocity = 4096;
        }
        if (newHeightVelocity >= 7168) {
            newHeightVelocity = 7168;
        }
        mBalls[ballIndex].mHeightVelocity = -newHeightVelocity;
        mBalls[ballIndex].mState = PADDLE_BALL_STATE_BY_STEP;
        mBalls[ballIndex].mImageGroup = 0;
        mBalls[ballIndex].mStep = PADDLE_BALL_STEP_MOVE_THEN_NEXT;
        if (mPlayerSides[gOwnParticipantIndex] != 0) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_THROW_TRP, 0x100000 - mBalls[ballIndex].mPosX);
        } else {
            StartSoundWithPanFromFixedX(NCS_SE_VS_THROW_TRP, mBalls[ballIndex].mPosX);
        }
        return FALSE;
    }
    ReverseHeightVelocity(ballIndex);
    mBalls[ballIndex].mState = PADDLE_BALL_STATE_HOLD;
    mBalls[ballIndex].mImageGroup = 4;
    mBalls[ballIndex].mImageIndex = 0;
    mBalls[ballIndex].mImageShownFrames = 0;
    mShadows[ballIndex].mPresent = 0;
    mShadows[ballIndex].mIsVisible = 0;
    mBalls[ballIndex].mUnk_3d = 0;
    mBalls[ballIndex].mHasMissed = 1;
    if (mPlayerSides[gOwnParticipantIndex] != 0) {
        StartSoundWithPanFromFixedX(NCS_SE_VS_THROW_POCHA, 0x100000 - mBalls[ballIndex].mPosX);
    } else {
        StartSoundWithPanFromFixedX(NCS_SE_VS_THROW_POCHA, mBalls[ballIndex].mPosX);
    }
    return TRUE;
}

void PaddleBallScene::ResetDrawOrder() {
    for (s32 i = 0; i < 8; i++) {
        mDrawOrder[i] = -2;
    }
}

void PaddleBallScene::SortDrawOrder() {
    s32 nextRank = 0;
    for (s32 i = 0; i < 8; i++) {
        if (mBalls[i].mPresent != 0) {
            mDrawOrder[i] = -1;
        } else {
            mDrawOrder[i] = -2;
        }
    }
    while (true) {
        s32 unrankedCount = 0;
        s32 lowestHeight;
        for (s32 i = 0; i < 8; i++) {
            if (mDrawOrder[i] == -1) {
                unrankedCount++;
                lowestHeight = mBalls[i].mHeightOffsetY;
                break;
            }
        }
        if (unrankedCount == 0) {
            break;
        }
        for (s32 i = 0; i < 8; i++) {
            if (mBalls[i].mHeightOffsetY < lowestHeight) {
                if (mDrawOrder[i] == -1) {
                    lowestHeight = mBalls[i].mHeightOffsetY;
                }
            }
        }
        for (s32 i = 0; i < 8; i++) {
            if (lowestHeight == mBalls[i].mHeightOffsetY) {
                if (mDrawOrder[i] == -1) {
                    mDrawOrder[i] = nextRank;
                    nextRank++;
                }
            }
        }
    }
    mDrawCount = nextRank;
}

void PaddleBallScene::ClearPaddleStatus() {
    for (s32 i = 0; i < 2; i++) {
        mPaddles[i].mPresent = 0;
        mPaddles[i].mIsVisible = 0;
        mPaddles[i].mState = PADDLE_STATE_START_DRAG_IF_DOWN;
        mPaddles[i].mTimer = 0;
    }
}

void PaddleBallScene::ResetPaddles() {
    for (s32 i = 0; i < 2; i++) {
        mPaddles[i].mPresent = 1;
        mPaddles[i].mIsVisible = 1;
        mPaddles[i].mState = PADDLE_STATE_START_DRAG_IF_DOWN;
        mPaddles[i].mPosX = 0x80000;
        mPaddles[i].mScale = 4096;
        mPaddles[i].mTimer = 0;
    }
    mPaddles[0].mPosY = 0x80000;
    mPaddles[1].mPosY = -0xa0000;
}

void PaddleBallScene::AdvancePaddles() {
    for (s32 i = 0; i < 2; i++) {
        if (mPaddles[i].mPresent != 0) {
            if (mPaddles[i].mTimer != 0) {
                mPaddles[i].mTimer--;
            }
            (this->*gPaddleStateFuncs[mPaddles[i].mState])(i);
            AdvancePaddleScale(i);
        }
    }
}

void PaddleBallScene::DrawPaddles() {
    for (s32 i = 0; i < 2; i++) {
        if (mPaddles[i].mIsVisible != 0) {
            s32 column = mPaddles[i].mPosX >> 12;
            s32 line = mPaddles[i].mPosY >> 12;
            if (mPlayerSides[gOwnParticipantIndex] != 0) {
                line = -32 - line;
                column = 256 - column;
            }
            s32 scaleMatrix[4];
            WriteScaledRotationMatrix(scaleMatrix, 0, mPaddles[i].mScale);
            DrawMatrixEntryOnBoth(gPaddleEntries[i], column, line, -1, 1, scaleMatrix);
            DrawMatrixEntryOnBoth(gPaddleEntries[2], column + 3, line + 3, -1, 1, scaleMatrix);
        }
    }
}

void PaddleBallScene::AdvanceStartDragIfDown(s32 paddleIndex) {
    if (gTouchRecords[paddleIndex].mDown == 0) {
        return;
    }
    mPaddles[paddleIndex].mState = PADDLE_STATE_DRAG_UNTIL_RELEASE;
    s32 lineOffset;
    s32 columnOffset;
    if (paddleIndex == 0) {
        columnOffset = gTouchRecords[paddleIndex].mX - (mPaddles[paddleIndex].mPosX >> 12);
        lineOffset = gTouchRecords[paddleIndex].mY - (mPaddles[paddleIndex].mPosY >> 12);
    } else {
        columnOffset = 256 - gTouchRecords[paddleIndex].mX;
        columnOffset -= mPaddles[paddleIndex].mPosX >> 12;
        lineOffset = -32;
        lineOffset = (s32) (lineOffset - gTouchRecords[paddleIndex].mY);
        lineOffset -= mPaddles[paddleIndex].mPosY >> 12;
    }
    mPaddles[paddleIndex].mGrabOffsetX = columnOffset << 12;
    mPaddles[paddleIndex].mGrabOffsetY = lineOffset << 12;
    if (mPaddles[paddleIndex].mTimer == 0) {
        StartSound2(NCS_SE_MGS_TUKAMU);
        mPaddles[paddleIndex].mTimer = 10;
    }
    mPaddles[paddleIndex].mLastPosX = mPaddles[paddleIndex].mPosX;
    mPaddles[paddleIndex].mLastPosY = mPaddles[paddleIndex].mPosY;
    mPaddles[paddleIndex].mLastMoveX = 0;
    mPaddles[paddleIndex].mLastMoveY = 0;
}

void PaddleBallScene::AdvanceDragUntilRelease(s32 paddleIndex) {
    if (gTouchRecords[paddleIndex].mDown == 0) {
        mPaddles[paddleIndex].mState = PADDLE_STATE_START_DRAG_IF_DOWN;
        return;
    }
    s32 column;
    s32 line;
    if (paddleIndex == 0) {
        column = gTouchRecords[paddleIndex].mX - (mPaddles[paddleIndex].mGrabOffsetX >> 12);
        line = gTouchRecords[paddleIndex].mY - (mPaddles[paddleIndex].mGrabOffsetY >> 12);
        if (line + 24 >= 176) {
            line = 152;
        }
        if (line - 24 < 16) {
            line = 40;
        }
    } else {
        column = 256 - gTouchRecords[paddleIndex].mX - (mPaddles[paddleIndex].mGrabOffsetX >> 12);
        line = -32 - gTouchRecords[paddleIndex].mY - (mPaddles[paddleIndex].mGrabOffsetY >> 12);
        if (line - 24 < -208) {
            line = -184;
        }
        if (line + 24 > -48) {
            line = -72;
        }
    }
    if (column + 24 >= 248) {
        column = 224;
    }
    if (column - 24 <= 8) {
        column = 32;
    }
    mPaddles[paddleIndex].mPosX = column << 12;
    mPaddles[paddleIndex].mPosY = line << 12;
    if (paddleIndex == 0) {
        column = GetTouchRecordXByUnsignedIndex(paddleIndex) - column;
        line = GetTouchRecordYByUnsignedIndex(paddleIndex) - line;
    } else {
        column = 256 - GetTouchRecordXByUnsignedIndex(paddleIndex) - column;
        line = -32 - GetTouchRecordYByUnsignedIndex(paddleIndex) - line;
    }
    mPaddles[paddleIndex].mGrabOffsetX = column << 12;
    mPaddles[paddleIndex].mGrabOffsetY = line << 12;
    column = mPaddles[paddleIndex].mLastPosX - mPaddles[paddleIndex].mPosX;
    line = mPaddles[paddleIndex].mLastPosY - mPaddles[paddleIndex].mPosY;
    if (ComputeSquareRoot((s64) column * column + (s64) line * line) >> 12 < 8) {
        return;
    }
    mPaddles[paddleIndex].mLastPosX = mPaddles[paddleIndex].mPosX;
    mPaddles[paddleIndex].mLastPosY = mPaddles[paddleIndex].mPosY;
    if ((s64) column * mPaddles[paddleIndex].mLastMoveX < 0 || (s64) line * mPaddles[paddleIndex].mLastMoveY < 0) {
        if (paddleIndex == gOwnParticipantIndex) {
            StartSound2(NCS_SE_VS_THROW_TOUCH);
        }
        mPaddles[paddleIndex].mTimer = 10;
    }
    mPaddles[paddleIndex].mLastMoveX = column;
    mPaddles[paddleIndex].mLastMoveY = line;
}

void PaddleBallScene::AdvancePaddleScale(s32 paddleIndex) {
    if (mPaddles[paddleIndex].mScaleState == 0) {
        return;
    }
    if (mPaddles[paddleIndex].mScaleState == 1) {
        mPaddles[paddleIndex].mScale += 256;
        if (mPaddles[paddleIndex].mScale >= 6144) {
            mPaddles[paddleIndex].mScale = 6144;
            mPaddles[paddleIndex].mScaleState++;
        }
    } else {
        mPaddles[paddleIndex].mScale -= 64;
        if (mPaddles[paddleIndex].mScale <= 4096) {
            mPaddles[paddleIndex].mScale = 4096;
            mPaddles[paddleIndex].mScaleState = 0;
        }
    }
}

void PaddleBallScene::ClearShadowFlags() {
    for (s32 i = 0; i < 16; i++) {
        mShadows[i].mPresent = 0;
        mShadows[i].mIsVisible = 0;
    }
}

void PaddleBallScene::StartShadow(s32 ballIndex) {
    mShadows[ballIndex].mPresent = 1;
    mShadows[ballIndex].mIsVisible = 1;
    mShadows[ballIndex].mScale = 2048;
}

void PaddleBallScene::UpdateShadows() {
    for (s32 i = 0; i < 16; i++) {
        if (mShadows[i].mPresent != 0) {
            mShadows[i].mPosX = mBalls[i].mPosX;
            mShadows[i].mPosY = mBalls[i].mPosY;
            mShadows[i].mScale = 3072 - ((mBalls[i].mHeightOffsetY >> 6) + (mBalls[i].mHeightOffsetY >> 7));
        }
    }
}

void PaddleBallScene::DrawShadows() {
    for (s32 i = 0; i < 16; i++) {
        if (mShadows[i].mIsVisible != 0) {
            s32 column = mShadows[i].mPosX >> 12;
            s32 line = mShadows[i].mPosY >> 12;
            if (mPlayerSides[gOwnParticipantIndex] != 0) {
                line = -32 - line;
                column = 256 - column;
            }
            s32 scaleMatrix[4];
            WriteScaledRotationMatrix(scaleMatrix, 0, mShadows[i].mScale);
            DrawMatrixEntryOnBoth(gShadowEntry, column, line, -1, 1, scaleMatrix);
        }
    }
}

void PaddleBallScene::ClearLivesRemaining() {
    for (s32 i = 0; i < 2; i++) {
        mLivesRemaining[i] = 0;
    }
}

void PaddleBallScene::ResetLivesRemaining() {
    for (s32 i = 0; i < 2; i++) {
        mLivesRemaining[i] = 5;
    }
}

void PaddleBallScene::DrawLives() {
    for (s32 i = 0; i < 2; i++) {
        s32 j = 0;
        s32 column = 92;
        for (; j < 5; j++) {
            s32 line = i == 0 ? 176 : -208;
            if (mPlayerSides[gOwnParticipantIndex] != 0) {
                line = -32 - line;
            }
            if (j < mLivesRemaining[i]) {
                DrawMatrixEntryOnBothAsIs(gBallImageTable[2], column, line, NULL);
            } else {
                DrawMatrixEntryOnBothAsIs(gMultiEntryLists[1], column, line, NULL);
            }
            column += 18;
        }
    }
}

void PaddleBallScene::RemoveLife(s32 side) {
    if (mState != PADDLE_BALL_SCENE_STATE_ENDED) {
        mLivesRemaining[side]--;
    }
}

void PaddleBallScene::AdvancePaletteCycle() {
    if (mPaletteCycleTimer == 0) {
        GX_LoadBGPltt(gPaletteTable[gPaletteCycleOrder[mPaletteIndex]], 224, 32);
        GXS_LoadBGPltt(gPaletteTable[gPaletteCycleOrder[mPaletteIndex]], 224, 32);
        mPaletteIndex++;
        if (mPaletteIndex >= 6) {
            mPaletteIndex = 0;
        }
        mPaletteCycleTimer = gPaletteCycleFrameCounts[mPaletteIndex];
    } else {
        mPaletteCycleTimer--;
    }
}

void PaddleBallScene::ResetTileCycles() {
    for (s32 i = 0; i < 4; i++) {
        mTileCycles[i].mTimer = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) +
                                (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) << 3) + 16;
        mTileCycles[i].mImageIndex = 0;
        mTileCycles[i].mImageShownFrames = 0;
        UploadTileCycleImage(i, 4);
    }
}

void PaddleBallScene::AdvanceTileCycles() {
    for (s32 i = 0; i < 4; i++) {
        if (mTileCycles[i].mTimer != 0) {
            mTileCycles[i].mTimer--;
        } else {
            mTileCycles[i].mImageShownFrames++;
            if (mTileCycles[i].mImageShownFrames >= gTileCycleFrameCounts[i][mTileCycles[i].mImageIndex]) {
                UploadTileCycleImage(i, mTileCycles[i].mImageIndex);
                mTileCycles[i].mImageShownFrames = 0;
                mTileCycles[i].mImageIndex++;
                if (mTileCycles[i].mImageIndex >= 5) {
                    mTileCycles[i].mImageIndex = 0;
                    mTileCycles[i].mTimer = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15) +
                                            (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15) << 3) + 16;
                }
            }
        }
    }
}

void PaddleBallScene::UploadTileCycleImage(s32 cycleIndex, s32 imageIndex) {
    u32 charOffset = gTileCycleCharOffsets[cycleIndex] & ~1;
    u8 *mainDest = BG2_CHAR_U8() + charOffset;
    u8 *mainSource = BG2_CHAR_U8() + (gTileCycleChars[cycleIndex][imageIndex] & ~1);
    MIi_CpuCopy16(mainSource, mainDest, 32);
    u8 *subDest = SUB_BG2_CHAR_U8() + charOffset;
    u8 *subSource = SUB_BG2_CHAR_U8() + (gTileCycleChars[cycleIndex][imageIndex] & ~1);
    MIi_CpuCopy16(subSource, subDest, 32);
}

