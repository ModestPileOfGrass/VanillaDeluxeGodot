#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/course_table.h"
#include "main/file_slot.h"
#include "main/nameplate_screen.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "uncompress_to_halfwords.h"
#include "registers.h"
#include "ov129/common.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "ov129/multi_climb_scene.h"
#include "ov129/create_multi_climb_scene.h"
#include "main/connection_callback_queue.h"
#include "main/system_init_and_sleep.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "main/minigames_text_screen.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "ov129/multi_scene_state_machine.h"
#include "cpu_copy_clear_16.h"
#include "ov127/climb_decor_marker_entries.h"
#include "ov127/climb_follower_burst_images.h"
#include "ov127/climb_image_entry_table0.h"
#include "ov127/climb_image_entry_table1.h"
#include "ov127/climb_image_entry_table2.h"
#include "ov127/climb_image_entry_table3.h"
#include "ov127/climb_marker_entry_lists.h"
#include "ov127/climb_obstacle_entry_lists.h"

u8 gMultiFallImages[4] = {6, 7, 9, 0xa};
const s32 gMultiFollowerTargetYTriple[3] = {-0x1c, -0x1e, -0x1c};
const s32 gMultiFollowerTargetYPair[2] = {-0x1c, -0x1c};
u8 gMultiStartImages[4] = {0, 1, 2, 1};
u8 gMultiHurtImages[12] = {6, 7, 8, 7, 8, 7, 8, 7, 6, 0, 0, 0};
s32 gKindRecord381ArchiveSlots[2] = {0x23, 0x2f};
const u16 gMultiObstacleOrbitStartAngles[4] = {0, 0x4000, 0x8000, 0xc000};
const s32 gMultiFollowerTargetXPair[2] = {-8, 8};
u8 gMultiCrashEndImageFrameCounts[4] = {0xc8, 8, 0xa, 8};
u8 gMultiHurtImageFrameCounts[12] = {4, 3, 3, 3, 3, 3, 3, 3, 4, 0, 0, 0};
const s32 gMultiStartXAndSpacingByCount[10] = {0, 0, 0, 0, 0x50, 0x60, 0x30, 0x50, 0x20, 0x40};
const s32 gMultiDecorPosX[3] = {0x30, 0x70, 0xb0};
const s32 *gMultiFollowerTargetYByCount[4] = {&gMultiFollowerTargetYSingle, &gMultiFollowerTargetYSingle,
                                              gMultiFollowerTargetYPair, gMultiFollowerTargetYTriple};
const u8 gMultiObstacleOrbitStartDirections[4] = {0, 0, 1, 1};
const u16 gMultiLayerMapOffsets[4] = {0x7000, 0x5800, 0x4000, 0};
u8 gMultiCrashImageFrameCounts[8] = {2, 4, 6, 6, 4, 4, 0x78, 0};
u8 gMultiTopNotFirstImages[4] = {0x1a, 0x1b, 0x1c, 0xf};
u8 gMultiTopNotFirstImageFrameCounts[4] = {9, 6, 4, 0x78};
u8 gMultiFlyImageFrameCounts[4] = {0x78, 4, 4, 0};
const s32 gMultiFollowerTargetXSingle = 0;
u8 *gMultiPlayerSequenceFrameCounts[8] = {gMultiStartImageFrameCounts,       gMultiFlyImageFrameCounts,
                                          gMultiHurtImageFrameCounts,        gMultiFallImageFrameCounts,
                                          gMultiTopNotFirstImageFrameCounts, gMultiTopFirstImageFrameCounts,
                                          gMultiCrashEndImageFrameCounts,    gMultiCrashImageFrameCounts};
u8 gMultiPlayerSequenceImageCounts[8] = {4, 3, 9, 4, 4, 8, 4, 7};
MultiClimbSceneVoidNoArgFn gMultiClimbStateAdvanceFuncs[4] = {
    &MultiClimbScene::StartCountdownAndLocalMarker, &MultiClimbScene::AdvanceCountdownThenStartRun,
    &MultiClimbScene::EnterEndStateOrAdvanceRun, &MultiClimbScene::AdvanceCounterThenShowRankMessage};
const s32 *gMultiFollowerTargetXByCount[4] = {&gMultiFollowerTargetXSingle, &gMultiFollowerTargetXSingle,
                                              gMultiFollowerTargetXPair, gMultiFollowerTargetXTriple};
const s32 gMultiObstacleOrbitStartOffsetX[4] = {0x70, 0, -0x70, 0};
const s32 gMultiFollowerTargetXTriple[3] = {-0xc, 0, 0xc};
u8 gMultiTopFirstImages[8] = {0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19};
MultiClimbSceneIndexFn gMultiPlayerStateAdvanceFuncs[6] = {
    &MultiClimbScene::EnterFlyStateAfterCountdown, &MultiClimbScene::AdvanceMicFlyUntilTop,
    &MultiClimbScene::AdvanceRiseThenStandAtTop,   &MultiClimbScene::EnterFlyStateWhenHurtImagesEnd,
    &MultiClimbScene::AdvanceFallUntilGround,      &MultiClimbScene::AdvanceTimerThenSetCrashEndImages};
inline MultiClimbSceneVoidS32S32ArgFn MultiClimbScene::EnterFollowStateAtPlayerFunc() {
    return &MultiClimbScene::EnterFollowStateAtPlayer;
}
u8 gMultiFallImageFrameCounts[4] = {4, 4, 5, 5};
u8 gMultiStartImageFrameCounts[4] = {0xc, 0xc, 0xc, 0xc};
KindTableRecord gKindRecord381 = {{CreateMultiClimbScene, 0x17d, 0x17d}, 1, 0xc, gKindRecord381ArchiveSlots};
u8 gMultiFlyImages[4] = {3, 4, 5, 0};
MultiClimbSceneVoidS32S32ArgFn gMultiFollowerStateAdvanceFuncs[3] = {MultiClimbScene::EnterFollowStateAtPlayerFunc(),
                                                                     &MultiClimbScene::EnterMicStateOrAdvanceOffsets,
                                                                     &MultiClimbScene::AdvanceMicStateSteps};
const s32 gMultiObstacleOrbitStartOffsetY[4] = {0, 0x54, 0, -0x54};
MultiClimbSceneIndexFn gMultiObstacleStateAdvanceFuncs[4] = {
    &MultiClimbScene::AdvanceTimerThenEnterMoveState, &MultiClimbScene::AdvanceMoveToSideEdge,
    &MultiClimbScene::AdvanceTimerFlippingDirection, &MultiClimbScene::AdvanceOrbit};
u8 *gMultiPlayerSequenceImages[8] = {gMultiStartImages,    gMultiFlyImages,         gMultiHurtImages,
                                     gMultiFallImages,     gMultiTopNotFirstImages, gMultiTopFirstImages,
                                     gMultiCrashEndImages, gMultiCrashImages};
u8 gMultiTopFirstImageFrameCounts[8] = {6, 1, 2, 5, 0xd, 2, 4, 8};
u8 gMultiCrashEndImages[4] = {0x11, 0xf, 0x11, 0xf};
u8 gMultiCrashImages[8] = {0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0xf, 0};
const s32 gMultiFollowerTargetYSingle = -0x1c;
s32 MultiClimbScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x9294;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    gMainDispcntFlags |= 4;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x940c;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_NCL_BIN);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    gMainDispcntFlags |= 1;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x960c;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    void *objNcgData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BALLOON_FIGHT_NCG_BIN);
    void *objNclData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BALLOON_FIGHT_NCL_BIN);
    UncompressToHalfwords(objNcgData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objNclData, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x9294;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x940c;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_NCL_BIN);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    gSubDispcntFlags |= 1;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x960c;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    UncompressToHalfwords(objNcgData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objNclData, 0, 256);
    FreeBlockIfNotNull(objNcgData);
    FreeBlockIfNotNull(objNclData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_01_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0x8000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_02_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0x9000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_03_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xa000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_01_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xb000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_02_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xc000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_03_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xd000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_01_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xe000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_02_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0xf000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_03_NSC_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0x10000);
    FreeBlockIfNotNull(fileData);
    GX_SetBankForBGExtPltt(64);
    GX_BeginLoadBGExtPltt();
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_NCL_BIN);
    GX_LoadBGExtPltt(fileData, 0x6000, 512);
    GX_EndLoadBGExtPltt();
    GX_SetBankForSubBGExtPltt(128);
    GXS_BeginLoadBGExtPltt();
    GXS_LoadBGExtPltt(fileData, 0x6000, 512);
    GXS_EndLoadBGExtPltt();
    FreeBlockIfNotNull(fileData);
    mMicRingBuffer = AllocFromCurrentHeapEx(1024, 32);
    mMicCopyBuffer = AllocFromCurrentHeapEx(1024, 32);
    mMicSetup.mRingBuffer = mMicRingBuffer;
    mMicSetup.mRingBufferSize = 1024;
    mMicSetup.mCopyBuffer = mMicCopyBuffer;
    mMicSetup.mCopyCapacity = 1000;
    mMicSetup.mSampleType = MICROPHONE_SAMPLE_TYPE_BYTES_SECOND;
    mMicSetup.mSampleRate = 8000;
    mMicSetup.mPeakFlags = PEAK_FLAG_TRACK_AMPLITUDE;
    InitMicHardware();
    mMicSetup.InitMicStateFromSetup();
    WriteMicAmpGain(MICROPHONE_AMP_GAIN_LIMIT);
    InitMicSampleAnalysisFromState();
    StartMicSampling();
    StartMicSampleAnalysis();
    SetMicLimitLevel(1);
    SetScreenGap(32);
    ResetForStartCode(-1);
    mRankRows.ResetAll();
    mRankRows.EnableTimeMode();
    return TRUE;
}

#define MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_X 49152
// MultiPlayer.mFollowerAmplitudeY: upper limit.
#define MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_Y 65536

s32 MultiClimbScene::AdvanceOnExecute() {
    (this->*gMultiClimbStateAdvanceFuncs[mState])();
    AdvanceMarkersThenClearOnMicInput();
    AdvanceRankTimerThenSetDoneByte();
    AdvanceDecorAngles();
    mRankRows.AdvanceHandlerFunc();
    return 1;
}

s32 MultiClimbScene::DrawObject() {
    mRankRows.DrawRows();
    DrawCountdown();
    DrawTimeLimit();
    DrawMarkers();
    DrawPlayersAndFollowers();
    DrawObstacles();
    DrawDecors();
    return 1;
}

void MultiClimbScene::ResetForStartCode(s32 startCode) {
    ResetAll();
    SetupPlayersOnGround();
    SetupRandomObstacles();
    SetupDecors();
    mState = MULTI_CLIMB_STATE_START_COUNTDOWN;
}

MultiClimbScene::MultiClimbScene() {}

MultiClimbScene::~MultiClimbScene() {
    StopMicSampling();
    if (IsMicSampleAnalysisActive() != 0) {
        StopMicSampleAnalysis();
    }
    if (mMicRingBuffer != NULL) {
        FreeToCurrentHeap(mMicRingBuffer);
        mMicRingBuffer = NULL;
    }
    if (mMicCopyBuffer != NULL) {
        FreeToCurrentHeap(mMicCopyBuffer);
        mMicCopyBuffer = NULL;
    }
}

void MultiClimbScene::ResetAll() {
    ClearPlayers();
    ResetScroll();
    ClearCountdown();
    ClearMarkers();
    ClearObstacles();
    ClearRankTimer();
    ClearTimeLimit();
    ClearDecors();
    ClearMicPrompt();
    SetByte(mMicLevelByte.mReservedByteIndex, 0);
    SetByte(mTopReachedByte.mReservedByteIndex, 0);
    SetByte(mRankTimerDoneByte.mReservedByteIndex, 0);
    for (s32 i = 0; i < 4; i++) {
        mRankByPlayer[i] = 255;
        mFramesToTopByPlayer[i] = 0xffff;
    }
    mNextRank = 0;
    mIsAllTied = 0;
}

void MultiClimbScene::StartCountdownAndLocalMarker() {
    StartCountdown();
    StartLocalMarker();
    mState = MULTI_CLIMB_STATE_COUNTDOWN_THEN_RUN;
}

void MultiClimbScene::AdvanceCountdownThenStartRun() {
    AdvanceCountdown();
    AdvancePlayers();
    AdvanceObstacles();
    if (mIsCountdownActive != 0) {
        return;
    }
    mCounter++;
    if (mCounter < 60) {
        return;
    }
    RemoveButtonsOfKind(13);
    mState = MULTI_CLIMB_STATE_END_OR_ADVANCE_RUN;
    SetupFollowersAndFlyImageSequence();
    StartTimeLimit();
    StartMicPrompt();
}

void MultiClimbScene::EnterEndStateOrAdvanceRun() {
    AdvanceTimeLimit();
    AdvanceMicPrompt();
    if (TryAssignRanksAndStartRankTimer()) {
        for (s32 i = 0; i < 4; i++) {
            mRankRows.SetRowRank(mRankByPlayer[i], i);
            mRankRows.SetRowValue(i, (s16) mFramesToTopByPlayer[i]);
        }
        ClearMarkers();
        RemoveButtonsOfKind(47);
        mRankRows.StartRanking();
        mState = MULTI_CLIMB_STATE_SHOW_RANK_MESSAGE;
        mCounter = 32;
        ClearMicPrompt();
        RemoveButtonsOfKind(27);
        SetLowMusicTargetBigStepFlagOn();
    } else {
        AdvanceObstacles();
        AdvancePlayers();
        AdvanceScrollToPlayer();
    }
}

void MultiClimbScene::AdvanceCounterThenShowRankMessage() {
    AdvanceObstacles();
    AdvancePlayers();
    AdvanceScrollToPlayer();
    if (mRankRows.mIsRevealDone == 0) {
        return;
    }
    if (mCounter == 0) {
        return;
    }
    mCounter--;
    if (mCounter != 0) {
        return;
    }
    ClearRankTimer();
    SetKindLayer(1);
    if (mIsAllTied != 0) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(mRankByPlayer[gOwnParticipantIndex] + 21);
    }
}

BOOL MultiClimbScene::TryAssignRanksAndStartRankTimer() {
    s32 unrankedCount;
    s32 pendingCount = 0;
    if (mIsTimeLimitActive == 0) {
        s32 tiedCount = 0;
        s32 highestPixels;
        s32 playerPixels;
        for (;;) {
            unrankedCount = 0;
            for (s32 i = 0; i < 4; i++) {
                if (mRankByPlayer[i] == 255 && (gParticipantFlags[i] & 2) != 0) {
                    highestPixels = mPlayers[i].mPosY >> 12;
                    StartFallAndBurstLiveFollowers(i);
                    unrankedCount++;
                }
            }
            if (unrankedCount == 0) {
                break;
            }
            for (s32 i = 0; i < 4; i++) {
                if (mRankByPlayer[i] == 255 && (gParticipantFlags[i] & 2) != 0) {
                    playerPixels = mPlayers[i].mPosY >> 12;
                    if (playerPixels < highestPixels) {
                        highestPixels = playerPixels;
                    }
                }
            }
            tiedCount = 0;
            for (s32 i = 0; i < 4; i++) {
                if (mRankByPlayer[i] == 255 && (gParticipantFlags[i] & 2) != 0 &&
                    highestPixels == (mPlayers[i].mPosY >> 12)) {
                    mRankByPlayer[i] = mNextRank;
                    tiedCount++;
                    s32 heightValue = ((0x3e0000 - mPlayers[i].mPosY) >> 16) * 220 >> 8;
                    if (mPlayers[i].mState != MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES) {
                        mRankRows.mRows[i].mSecondValue = heightValue;
                        mRankRows.mRows[i].mHasSecondValue = 1;
                    } else {
                        pendingCount++;
                    }
                }
            }
            mNextRank += tiedCount;
        }
        if (pendingCount != 0) {
            s32 groundedCount = 0;
            for (s32 i = 0; i < 4; i++) {
                if ((mPlayers[i].mPosY >> 12) == 992 &&
                    mPlayers[i].mState != MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES) {
                    groundedCount++;
                }
            }
            if (groundedCount != 0) {
                for (s32 i = 0; i < 4; i++) {
                    if ((mPlayers[i].mPosY >> 12) == 992 &&
                        mPlayers[i].mState == MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES) {
                        mRankByPlayer[i] += groundedCount;
                    }
                }
            }
        }
        s32 i;
        s32 differentRankCount = 0;
        for (i = 0; i < 4; i++) {
            if (i != 0 && mRankByPlayer[0] != mRankByPlayer[i] && (gParticipantFlags[i] & 2) != 0) {
                differentRankCount++;
            }
            if (i == gOwnParticipantIndex && (gParticipantFlags[i] & 2) != 0) {
                StartRankTimer(mRankByPlayer[i]);
            }
        }
        if (differentRankCount == 0) {
            mIsAllTied = 1;
        }
        return TRUE;
    }
    for (s32 i = 0; i < 4; i++) {
        if (GetParticipantByte(i, mRankTimerDoneByte.mReservedByteIndex) == 0 && (gParticipantFlags[i] & 2) != 0) {
            pendingCount++;
        }
        if (mPlayers[i].mState == MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES) {
            pendingCount--;
        }
    }
    s32 rankedCount = 0;
    for (s32 i = 0; i < 4; i++) {
        s32 playerIndex = GetPlayerInOrder(i);
        if (GetParticipantByte(playerIndex, mTopReachedByte.mReservedByteIndex) != 0 &&
            mRankByPlayer[playerIndex] == 255 && (gParticipantFlags[playerIndex] & 2) != 0) {
            mRankByPlayer[playerIndex] = mNextRank;
            mFramesToTopByPlayer[playerIndex] = (19 - mTimeLimitSecondsRemaining) * 60 + mTimeLimitSecondFrames;
            StartSound2(NCS_SE_VS_BAL_GOAL);
            for (s32 j = 0; j < 2; j++) {
                if (mPlayers[playerIndex].mFollowerIsShown[j] != 0) {
                    mPlayers[playerIndex].mFollowerBurstImageIndex[j] = 1;
                }
            }
            if (playerIndex == gOwnParticipantIndex) {
                StartRankTimer(mNextRank);
            }
            rankedCount++;
        }
    }
    mNextRank += rankedCount;
    if (pendingCount != 0) {
        return FALSE;
    }
    for (s32 i = 0; i < 4; i++) {
        if (mRankByPlayer[i] == 255 && (gParticipantFlags[i] & 2) != 0) {
            mRankByPlayer[i] = mNextRank;
        }
    }
    s32 i;
    s32 notFirstCount = 0;
    for (i = 0; i < 4; i++) {
        if (mRankByPlayer[i] != 0 && mRankByPlayer[i] != 255) {
            notFirstCount++;
        }
    }
    if (notFirstCount == 0) {
        mIsAllTied = 1;
    }
    return TRUE;
}

void MultiClimbScene::ResetScroll() {
    for (s32 i = 0; i < 3; i++) {
        mLayerScrolls[i].mUnk_00 = 0;
        mLayerScrolls[i].mScrollY = 0x260000;
        mLayerScrolls[i].mTileRowsScrollY = 0x260000;
    }
    SetMainBg0Scroll(0, mLayerScrolls[0].mScrollY >> 12);
    SetMainBg2Scroll(0, mLayerScrolls[1].mScrollY >> 12);
    SetMainBg3Scroll(0, mLayerScrolls[2].mScrollY >> 12);
    SetSubBg0Scroll(0, (mLayerScrolls[0].mScrollY >> 12) + 224);
    SetSubBg2Scroll(0, (mLayerScrolls[1].mScrollY >> 12) + 224);
    SetSubBg3Scroll(0, (mLayerScrolls[2].mScrollY >> 12) + 224);
}

void MultiClimbScene::WriteTileRowsForLayer(s32 layerIndex) {
    s32 rowOffset = 27;
    if (mLayerScrolls[layerIndex].mScrollY < mLayerScrolls[layerIndex].mTileRowsScrollY) {
        rowOffset = -3;
    }
    s32 mainTileRow = rowOffset + (mLayerScrolls[layerIndex].mScrollY >> 15);
    s32 mainMapOffset = (mainTileRow & 32) << 5;
    mainMapOffset += (mainTileRow & 31) << 5;
    u16 *bgScr;
    if (layerIndex == 0) {
        bgScr = BG0_SCR_U16() + mainMapOffset;
    } else if (layerIndex == 1) {
        bgScr = BG2_SCR_U16() + mainMapOffset;
    } else {
        bgScr = BG3_SCR_U16() + mainMapOffset;
    }
    s32 layerTileOffset = gMultiLayerMapOffsets[layerIndex];
    for (s32 columnIndex = 0; columnIndex < 32; columnIndex++) {
        u8 *bg3Char = BG3_CHAR_U8() + (mainTileRow << 6) + columnIndex * 2;
        MIi_CpuClear16(*(u16 *) (bg3Char + (layerTileOffset << 1)), bgScr, 2);
        bgScr++;
    }
    s32 subTileRow = rowOffset + ((mLayerScrolls[layerIndex].mScrollY + 0xe0000) >> 15);
    s32 subMapOffset = (subTileRow & 32) << 5;
    subMapOffset += (subTileRow & 31) << 5;
    u16 *subBgScr;
    if (layerIndex == 0) {
        subBgScr = SUB_BG0_SCR_U16() + subMapOffset;
    } else if (layerIndex == 1) {
        subBgScr = SUB_BG2_SCR_U16() + subMapOffset;
    } else {
        subBgScr = SUB_BG3_SCR_U16() + subMapOffset;
    }
    for (s32 subColumnIndex = 0; subColumnIndex < 32; subColumnIndex++) {
        u8 *bg3Char = BG3_CHAR_U8() + (subTileRow << 6) + subColumnIndex * 2;
        MIi_CpuClear16(*(u16 *) (bg3Char + (layerTileOffset << 1)), subBgScr, 2);
        subBgScr++;
    }
}

void MultiClimbScene::AdvanceScrollToPlayer() {
    u8 ownIndex = gOwnParticipantIndex;
    for (s32 i = 0; i < 3; i++) {
        if ((mPlayers[ownIndex].mPosY >> 12) >= 928) {
            mLayerScrolls[i].mScrollY = 0x260000;
        } else if ((mPlayers[ownIndex].mPosY >> 12) <= 320) {
            mLayerScrolls[i].mScrollY = 0;
        } else {
            mLayerScrolls[i].mScrollY = mPlayers[ownIndex].mPosY - 0x140000;
        }
        if ((mLayerScrolls[i].mScrollY >> 15) != (mLayerScrolls[i].mTileRowsScrollY >> 15)) {
            WriteTileRowsForLayer(i);
            mLayerScrolls[i].mTileRowsScrollY = mLayerScrolls[i].mScrollY;
        }
    }
    SetMainBg0Scroll(0, mLayerScrolls[0].mScrollY >> 12);
    SetMainBg2Scroll(0, mLayerScrolls[1].mScrollY >> 12);
    SetMainBg3Scroll(0, mLayerScrolls[2].mScrollY >> 12);
    SetSubBg0Scroll(0, (mLayerScrolls[0].mScrollY >> 12) + 224);
    SetSubBg2Scroll(0, (mLayerScrolls[1].mScrollY >> 12) + 224);
    SetSubBg3Scroll(0, (mLayerScrolls[2].mScrollY >> 12) + 224);
}

void MultiClimbScene::ClearPlayers() {
    for (s32 i = 0; i < 4; i++) {
        mPlayers[i].mPosX = 0;
        mPlayers[i].mPosY = 0;
        mPlayers[i].mIsActive = 0;
        mPlayers[i].mIsShown = 0;
        for (s32 j = 0; j < 3; j++) {
            mPlayers[i].mFollowerIsLive[j] = 0;
            mPlayers[i].mFollowerIsShown[j] = 0;
        }
    }
}

void MultiClimbScene::SetupPlayersOnGround() {
    s32 orderIndex = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            s32 tableRow = gPresentParticipantCount * 2;
            mPlayers[i].mIsActive = 1;
            mPlayers[i].mPosX =
                gMultiStartXAndSpacingByCount[tableRow] + orderIndex * gMultiStartXAndSpacingByCount[tableRow + 1];
            orderIndex++;
            mPlayers[i].mPosX = mPlayers[i].mPosX << 12;
            mPlayers[i].mPosY = 0x3e0000;
            mPlayers[i].mIsShown = 1;
            mPlayers[i].mImageSequence = 0;
            mPlayers[i].mImageShownFrames = 0;
            mPlayers[i].mImageIndex = 0;
            mPlayers[i].mInvulnerableTimer = 0;
            mPlayers[i].mFramesRemainingAtTop = 0;
            mPlayers[i].mPlayingSoundId = 0;
        }
    }
}

void MultiClimbScene::AdvancePlayers() {
    for (s32 i = 0; i < 4; i++) {
        if (mPlayers[i].mIsActive != 0) {
            AdvancePlayerImageIndex(i);
            (this->*gMultiPlayerStateAdvanceFuncs[mPlayers[i].mState])(i);
            AdvanceFollowers(i);
            AdvanceInvulnerableOrStartHurt(i);
            AdvanceObstacleProximitySound(i);
        }
    }
}

void MultiClimbScene::DrawPlayersAndFollowers() {
    s32 hideValue = 0;
    s32 startIndex = 0;
    for (s32 i = 0; i < 4; i++) {
        s32 isDrawn = 1;
        if (mPlayers[i].mInvulnerableTimer != 0 && (mPlayers[i].mInvulnerableTimer & 8) != 0) {
            isDrawn = hideValue;
        }
        if (isDrawn != 0) {
            for (s32 j = startIndex; j < 2; j++) {
                if (mPlayers[i].mFollowerIsShown[j] != 0) {
                    DrawEntriesOnBoth(gFollowerBurstImages[mPlayers[i].mFollowerBurstImageIndex[j] + i * 4],
                                      mPlayers[i].mFollowerPosX[j] >> 12,
                                      ((mPlayers[i].mFollowerPosY[j] - mScrollY) >> 12) - 224, -1, -1);
                }
            }
            if (mPlayers[i].mIsShown != 0) {
                s32 playerColumn = mPlayers[i].mPosX >> 12;
                s32 playerLine = (mPlayers[i].mPosY - mScrollY) >> 12;
                u8 imageId = gMultiPlayerSequenceImages[mPlayers[i].mImageSequence][mPlayers[i].mImageIndex];
                OamSourceEntry *imageEntry;
                if (i == 0) {
                    imageEntry = gImageEntryTable0[imageId];
                } else if (i == 1) {
                    imageEntry = gImageEntryTable1[imageId];
                } else if (i == 2) {
                    imageEntry = gImageEntryTable2[imageId];
                } else {
                    imageEntry = gImageEntryTable3[imageId];
                }
                DrawEntriesOnBoth(imageEntry, playerColumn, playerLine - 224, -1, -1);
            }
        }
    }
}

void MultiClimbScene::EnterFlyStateAfterCountdown(s32 playerIndex) {
    if (mState == MULTI_CLIMB_STATE_COUNTDOWN_THEN_RUN) {
        return;
    }
    mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_MIC_FLY_UNTIL_TOP;
    mPlayers[playerIndex].mMicLiftLevel = 0;
}

void MultiClimbScene::AdvanceMicFlyUntilTop(s32 playerIndex) {
    if (playerIndex == gOwnParticipantIndex && IsRecentlySlept() == 0) {
        CopyMicSamples();
        SetByte(mMicLevelByte.mReservedByteIndex, ComputeMicLevel());
    }
    AdvanceMoveWithMicLift(playerIndex);
    if ((mPlayers[playerIndex].mPosY >> 12) > 64) {
        return;
    }
    mPlayers[playerIndex].mPosY = 0x40000;
    mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_RISE_STAND_AT_TOP;
    mPlayers[playerIndex].mVelocityY = -3072;
    mPlayers[playerIndex].mFramesRemainingAtTop = (mTimeLimitSecondsRemaining + 1) * 60 - mTimeLimitSecondFrames;
    mPlayers[playerIndex].mInvulnerableTimer = 0;
    if (playerIndex != gOwnParticipantIndex) {
        return;
    }
    RemoveButtonsOfKind(27);
    OpenButton(4, 128, 96, 0, -1, 16);
    SetByte(mTopReachedByte.mReservedByteIndex, 1);
}

void MultiClimbScene::AdvanceRiseThenStandAtTop(s32 playerIndex) {
    if ((mPlayers[playerIndex].mPosY >> 12) != 69) {
        mPlayers[playerIndex].mPosY += mPlayers[playerIndex].mVelocityY;
        mPlayers[playerIndex].mVelocityY += 256;
        return;
    }
    if (mPlayers[playerIndex].mImageSequence == 4 && mPlayers[playerIndex].mImageIndex == 0 &&
        mPlayers[playerIndex].mImageShownFrames == 0) {
        mPlayers[playerIndex].mImageSequence = 6;
    }
    if (mPlayers[playerIndex].mImageSequence != 1) {
        return;
    }
    mPlayers[playerIndex].mPosY = 0x45000;
    mPlayers[playerIndex].mVelocityY = 0;
    if (mRankByPlayer[playerIndex] != 0) {
        mPlayers[playerIndex].mImageSequence = 4;
    } else {
        mPlayers[playerIndex].mImageSequence = 5;
    }
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
}

void MultiClimbScene::EnterFlyStateWhenHurtImagesEnd(s32 playerIndex) {
    if (mPlayers[playerIndex].mImageIndex !=
        gMultiPlayerSequenceImageCounts[mPlayers[playerIndex].mImageSequence] - 1) {
        return;
    }
    mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_MIC_FLY_UNTIL_TOP;
    mPlayers[playerIndex].mImageSequence = 1;
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
}

void MultiClimbScene::AdvanceFallUntilGround(s32 playerIndex) {
    mPlayers[playerIndex].mPosY += mPlayers[playerIndex].mVelocityY;
    if (mPlayers[playerIndex].mVelocityY < 0x3000) {
        mPlayers[playerIndex].mVelocityY += 192;
    }
    if ((mPlayers[playerIndex].mPosY >> 12) < 992) {
        return;
    }
    mPlayers[playerIndex].mPosY = 0x3e0000;
    mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES;
    mPlayers[playerIndex].mInvulnerableTimer = 0;
    mPlayers[playerIndex].mCrashEndTimer = 96;
    StartSound2(NCS_SE_VS_BAL_FALL);
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageSequence = 7;
}

void MultiClimbScene::AdvanceTimerThenSetCrashEndImages(s32 playerIndex) {
    if (mPlayers[playerIndex].mCrashEndTimer == 0) {
        return;
    }
    mPlayers[playerIndex].mCrashEndTimer--;
    if (mPlayers[playerIndex].mCrashEndTimer != 0) {
        return;
    }
    mPlayers[playerIndex].mImageSequence = 6;
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageIndex = 0;
}

void MultiClimbScene::AdvanceMoveWithMicLift(s32 playerIndex) {
    mPlayers[playerIndex].mPosY += mPlayers[playerIndex].mVelocityY;
    s32 pixelHeight = mPlayers[playerIndex].mPosY >> 12;
    if (pixelHeight >= 992) {
        mPlayers[playerIndex].mPosY = 0x3e0000;
        pixelHeight = 992;
    }
    s32 micLevel = GetParticipantByte(playerIndex, mMicLevelByte.mReservedByteIndex);
    if (micLevel > 0) {
        if (mPlayers[playerIndex].mMicLiftLevel > micLevel) {
            mPlayers[playerIndex].mMicLiftLevel--;
        } else {
            mPlayers[playerIndex].mMicLiftLevel++;
        }
    } else if (mPlayers[playerIndex].mMicLiftLevel != 0) {
        mPlayers[playerIndex].mMicLiftLevel--;
    }
    if ((s8) mPlayers[playerIndex].mMicLiftLevel > 0) {
        mPlayers[playerIndex].mVelocityY -= mPlayers[playerIndex].mMicLiftLevel * 44;
        if (mPlayers[playerIndex].mVelocityY < -7680) {
            mPlayers[playerIndex].mVelocityY = -7680;
        }
        return;
    }
    const MultiClimbScene *readOnlyThis = this;
    s32 speedBefore = readOnlyThis->mPlayers[playerIndex].mVelocityY;
    s32 speedStep = 4;
    if (speedBefore < 0) {
        speedStep += 120;
    }
    mPlayers[playerIndex].mVelocityY += speedStep;
    if (speedBefore < 0) {
        if (mPlayers[playerIndex].mVelocityY > 0) {
            mPlayers[playerIndex].mVelocityY = 0;
        }
    }
    if (mPlayers[playerIndex].mVelocityY < 512) {
        return;
    }
    mPlayers[playerIndex].mVelocityY = 512;
    if (pixelHeight == 992) {
        mPlayers[playerIndex].mVelocityY = mPlayers[playerIndex].mVelocityY >> 1;
    }
}

void MultiClimbScene::AdvancePlayerImageIndex(s32 playerIndex) {
    if (gMultiPlayerSequenceFrameCounts[mPlayers[playerIndex].mImageSequence][mPlayers[playerIndex].mImageIndex] ==
        255) {
        return;
    }
    mPlayers[playerIndex].mImageShownFrames++;
    if (mPlayers[playerIndex].mImageShownFrames <
        gMultiPlayerSequenceFrameCounts[mPlayers[playerIndex].mImageSequence][mPlayers[playerIndex].mImageIndex]) {
        return;
    }
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageIndex++;
    if (mPlayers[playerIndex].mImageIndex >= gMultiPlayerSequenceImageCounts[mPlayers[playerIndex].mImageSequence]) {
        mPlayers[playerIndex].mImageIndex = 0;
        if (mPlayers[playerIndex].mImageSequence == 3) {
            mPlayers[playerIndex].mImageIndex = 2;
        }
    }
}

void MultiClimbScene::AdvanceInvulnerableOrStartHurt(s32 playerIndex) {
    if (mPlayers[playerIndex].mState != MULTI_PLAYER_STATE_MIC_FLY_UNTIL_TOP) {
        return;
    }
    if (mPlayers[playerIndex].mInvulnerableTimer != 0) {
        mPlayers[playerIndex].mInvulnerableTimer--;
        s32 distanceFromHurt = mPlayers[playerIndex].mPosY - mPlayers[playerIndex].mHurtY;
        if (distanceFromHurt < 0) {
            distanceFromHurt = -distanceFromHurt;
        }
        if ((distanceFromHurt >> 12) >= 40) {
            mPlayers[playerIndex].mInvulnerableTimer = 0;
        }
        return;
    }
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsActive != 0) {
            s32 horizontalGap = (mPlayers[playerIndex].mPosX - mObstacles[i].mPosX) >> 12;
            s32 verticalGap = (mPlayers[playerIndex].mPosY - mObstacles[i].mPosY) >> 12;
            if (horizontalGap > 15 || horizontalGap < -15 || verticalGap > 32 || verticalGap < -24) {
                continue;
            }
            mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_HURT_IMAGES_THEN_FLY;
            mPlayers[playerIndex].mImageSequence = 2;
            mPlayers[playerIndex].mImageIndex = 0;
            mPlayers[playerIndex].mImageShownFrames = 0;
            mPlayers[playerIndex].mInvulnerableTimer = 192;
            mPlayers[playerIndex].mHurtY = mPlayers[playerIndex].mPosY;
            if (playerIndex == gOwnParticipantIndex) {
                SetByte(mMicLevelByte.mReservedByteIndex, 0);
            }
            mPlayers[playerIndex].mVelocityY = 0;
            mPlayers[playerIndex].mMicLiftLevel = 0;
            s32 burstFollowerIndex = 0;
            if (horizontalGap >= 4) {
                for (s32 j = 0; j < 2; j++) {
                    if (mPlayers[playerIndex].mFollowerIsLive[j] != 0) {
                        burstFollowerIndex = j;
                        break;
                    }
                }
            } else if (horizontalGap <= -4) {
                for (s32 j = 1; j >= 0; j--) {
                    if (mPlayers[playerIndex].mFollowerIsLive[j] != 0) {
                        burstFollowerIndex = j;
                        break;
                    }
                }
            } else if (mPlayers[playerIndex].mFollowerIsLive[2] != 0) {
                burstFollowerIndex = 1;
            } else {
                for (s32 j = 0; j < 2; j++) {
                    if (mPlayers[playerIndex].mFollowerIsLive[j] != 0) {
                        burstFollowerIndex = j;
                        break;
                    }
                }
            }
            mPlayers[playerIndex].mFollowerBurstImageIndex[burstFollowerIndex] = 1;
            StartFallIfOneFollowerLive(playerIndex);
            return;
        }
    }
}

void MultiClimbScene::AdvanceObstacleProximitySound(s32 playerIndex) {
    if (playerIndex != gOwnParticipantIndex) {
        return;
    }
    s32 seenCount = 0;
    s32 nearestDistance;
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsActive != 0) {
            if (seenCount == 0) {
                seenCount++;
                nearestDistance = mPlayers[playerIndex].mPosY - mObstacles[i].mPosY;
                if (nearestDistance < 0) {
                    nearestDistance = -nearestDistance;
                }
            } else {
                s32 distance = mPlayers[playerIndex].mPosY - mObstacles[i].mPosY;
                if (distance < 0) {
                    distance = -distance;
                }
                if (distance < nearestDistance) {
                    nearestDistance = distance;
                }
            }
        }
    }
    s32 volume = 127 - (nearestDistance >> 13);
    if (volume < 0) {
        volume = 0;
    }
    mPlayers[playerIndex].mPlayingSoundId =
        StartOrRenewEntryIdAndSetupTracks(mPlayers[playerIndex].mPlayingSoundId, 1, 186, 1, volume, 0, 0, 0);
}

void MultiClimbScene::StartFallIfOneFollowerLive(s32 playerIndex) {
    s32 liveFollowerCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveFollowerCount++;
        }
    }
    if (liveFollowerCount != 1) {
        StartSound2(NCS_SE_VS_BAL_BURST);
        return;
    }
    ClearMicPrompt();
    RemoveButtonsOfKind(27);
    StartSound2(NCS_SE_VS_BAL_BURST_LAST);
    mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_FALL_UNTIL_GROUND;
    mPlayers[playerIndex].mImageSequence = 3;
    mPlayers[playerIndex].mVelocityY = -0x1000;
    mPlayers[playerIndex].mInvulnerableTimer = 0;
}

s32 MultiClimbScene::ComputeFollowerTargetOffsetX(s32 playerIndex, s32 followerIndex) {
    s32 liveCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveCount++;
        }
    }
    s32 rankAmongLive = 0;
    for (s32 i = 0; i < liveCount; i++) {
        if (i == followerIndex) {
            break;
        }
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            rankAmongLive++;
        }
    }
    return gMultiFollowerTargetXByCount[liveCount][rankAmongLive];
}

s32 MultiClimbScene::ComputeFollowerTargetOffsetY(s32 playerIndex, s32 followerIndex) {
    s32 liveCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveCount++;
        }
    }
    s32 rankAmongLive = 0;
    for (s32 i = 0; i < liveCount; i++) {
        if (i == followerIndex) {
            break;
        }
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            rankAmongLive++;
        }
    }
    return gMultiFollowerTargetYByCount[liveCount][rankAmongLive];
}

void MultiClimbScene::SetupFollowersAndFlyImageSequence() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPlayers[i].mMicStartStep = 0;
            for (s32 j = 0; j < 2; j++) {
                mPlayers[i].mFollowerState[j] = 0;
                mPlayers[i].mFollowerIsLive[j] = 1;
                mPlayers[i].mFollowerIsShown[j] = 1;
            }
            for (s32 j = 0; j < 2; j++) {
                mPlayers[i].mFollowerOffsetX[j] = 0;
                mPlayers[i].mFollowerOffsetY[j] = -0x10000;
                mPlayers[i].mFollowerAmplitudeX[j] = 0;
                mPlayers[i].mFollowerAmplitudeY[j] = 0;
                mPlayers[i].mFollowerPosX[j] = mPlayers[i].mPosX + mPlayers[i].mFollowerOffsetX[j];
                mPlayers[i].mFollowerPosY[j] = mPlayers[i].mPosY + mPlayers[i].mFollowerOffsetY[j];
                mPlayers[i].mFollowerOffsetSpeedPerCall[j] = 2816;
                mPlayers[i].mFollowerOffsetSpeedPerCall[j] = 3072;
            }
            mPlayers[i].mImageSequence = 1;
            mPlayers[i].mImageIndex = 0;
            mPlayers[i].mImageShownFrames = 0;
        }
    }
}

void MultiClimbScene::AdvanceFollowers(s32 playerIndex) {
    s32 notFollowingCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0 &&
            mPlayers[playerIndex].mFollowerState[i] != MULTI_FOLLOWER_STATE_ADVANCE_OFFSETS) {
            notFollowingCount++;
        }
    }

    s32 micLevel = GetParticipantByte(playerIndex, mMicLevelByte.mReservedByteIndex);
    if (micLevel != 0) {
        if (mPlayers[playerIndex].mMicStartStep == 1) {
            mPlayers[playerIndex].mMicStartStep++;
        }
    }
    if (notFollowingCount == 0 && micLevel != 0) {
        if (mPlayers[playerIndex].mMicStartStep == 0) {
            mPlayers[playerIndex].mMicStartStep++;
        }
    }
    s32 notFollowingCountAfter = 0;
    s32 i = 0;
    for (; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            (this->*gMultiFollowerStateAdvanceFuncs[mPlayers[playerIndex].mFollowerState[i]])(playerIndex, i);
            AdvanceFollowerBurst(playerIndex, i);
            if (mPlayers[playerIndex].mFollowerState[i] != MULTI_FOLLOWER_STATE_ADVANCE_OFFSETS) {
                notFollowingCountAfter = (s32) (notFollowingCountAfter + 1);
                notFollowingCountAfter = (s32) notFollowingCountAfter;
            }
        }
    }

    if (notFollowingCountAfter != 0) {
        return;
    }
    if (mPlayers[playerIndex].mMicStartStep == 0) {
        return;
    }
    if (mPlayers[playerIndex].mMicLiftLevel == 0) {
        mPlayers[playerIndex].mMicStartStep = 0;
    }
}

void MultiClimbScene::AdvanceFollowerBurst(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] == 0) {
        return;
    }
    mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex]++;
    if (mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex] < 3) {
        return;
    }
    mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex] = 0;
    mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex]++;
    if (mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] >= 4) {
        mPlayers[playerIndex].mFollowerIsLive[followerIndex] = 0;
        mPlayers[playerIndex].mFollowerIsShown[followerIndex] = 0;
        mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] = 0;
    }
}

void MultiClimbScene::StartFallAndBurstLiveFollowers(s32 playerIndex) {
    s32 burstCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0 && mPlayers[playerIndex].mFollowerBurstImageIndex[i] == 0) {
            mPlayers[playerIndex].mFollowerBurstImageIndex[i] = 1;
            mPlayers[playerIndex].mState = MULTI_PLAYER_STATE_FALL_UNTIL_GROUND;
            mPlayers[playerIndex].mImageSequence = 3;
            mPlayers[playerIndex].mInvulnerableTimer = 0;
            mPlayers[playerIndex].mVelocityY = -0x1000;
            mPlayers[playerIndex].mImageIndex = 0;
            mPlayers[playerIndex].mImageShownFrames = 0;
            burstCount++;
        }
    }
    if (burstCount != 0) {
        StartSound2(NCS_SE_VS_BAL_BURST_LAST);
    }
}

void MultiClimbScene::EnterFollowStateAtPlayer(s32 playerIndex, s32 followerIndex) {
    mPlayers[playerIndex].mFollowerState[followerIndex] = MULTI_FOLLOWER_STATE_ADVANCE_OFFSETS;
    mPlayers[playerIndex].mFollowerPosX[followerIndex] =
        mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
    mPlayers[playerIndex].mFollowerPosY[followerIndex] =
        mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
}

void MultiClimbScene::EnterMicStateOrAdvanceOffsets(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mMicStartStep == 1) {
        s32 micLevel = GetParticipantByte(playerIndex, mMicLevelByte.mReservedByteIndex);
        mPlayers[playerIndex].mFollowerState[followerIndex] = MULTI_FOLLOWER_STATE_MIC_STATE_STEPS;
        mPlayers[playerIndex].mFollowerMicHoldTimer[followerIndex] = 0;
        mPlayers[playerIndex].mFollowerStep[followerIndex] = MULTI_FOLLOWER_MIC_STEP_RAISE_FIRST;
        mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] = micLevel << 8;
        mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex] = 1792;
        mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] + (micLevel << 12);
        if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >= 0) {
            mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] = 0;
        }
        if (mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] < 1024) {
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] = 1024;
        }
        mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
            ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
        mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] >> 8;
        mPlayers[playerIndex].mFollowerMicLevel[followerIndex] = micLevel;
        return;
    }
    s32 targetOffsetXPixels;
    if (mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] != 0) {
        targetOffsetXPixels = mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] >> 12;
    } else {
        targetOffsetXPixels = ComputeFollowerTargetOffsetX(playerIndex, followerIndex);
    }
    if ((mPlayers[playerIndex].mFollowerOffsetX[followerIndex] >> 12) > targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] -=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if ((mPlayers[playerIndex].mFollowerOffsetX[followerIndex] >> 12) < targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] +=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else {
        mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] =
            (mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] >> 12) * 3 >> 2 << 12;
        mPlayers[playerIndex].mIsFollowerAmplitudeXFlipped[followerIndex] ^= 1;
        if ((mPlayers[playerIndex].mIsFollowerAmplitudeXFlipped[followerIndex] & 1) != 0) {
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                (ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12) -
                mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex];
        } else {
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] +
                (ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12);
        }
    }
    s32 targetOffsetYPixels;
    if (mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] != 0) {
        targetOffsetYPixels = mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >> 12;
    } else {
        targetOffsetYPixels = ComputeFollowerTargetOffsetY(playerIndex, followerIndex);
    }
    if ((mPlayers[playerIndex].mFollowerOffsetY[followerIndex] >> 12) > targetOffsetYPixels) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] -=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if ((mPlayers[playerIndex].mFollowerOffsetY[followerIndex] >> 12) < targetOffsetYPixels) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] +=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else {
        mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] =
            (mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] >> 12) * 3 >> 2 << 12;
        mPlayers[playerIndex].mIsFollowerAmplitudeYFlipped[followerIndex] ^= 1;
        if ((mPlayers[playerIndex].mIsFollowerAmplitudeYFlipped[followerIndex] & 1) != 0) {
            mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                ComputeFollowerTargetOffsetY(playerIndex, followerIndex) << 12;
        } else {
            mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] +
                (ComputeFollowerTargetOffsetY(playerIndex, followerIndex) << 12);
        }
    }
    mPlayers[playerIndex].mFollowerPosX[followerIndex] =
        mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
    mPlayers[playerIndex].mFollowerPosY[followerIndex] =
        mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
}

void MultiClimbScene::AdvanceMicStateSteps(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mFollowerStep[followerIndex] == MULTI_FOLLOWER_MIC_STEP_RAISE_FIRST) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] +=
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex];
        if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] <
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex]) {
            mPlayers[playerIndex].mFollowerStep[followerIndex]++;
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
                mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex];
            mPlayers[playerIndex].mFollowerMicHoldTimer[followerIndex] = 16;
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] =
                mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] * 3 >> 2;
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex] =
                mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex] * 3 >> 2;
            s32 micLevelFirst = mPlayers[playerIndex].mFollowerMicLevel[followerIndex];
            mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                (ComputeFollowerTargetOffsetY(playerIndex, followerIndex) - (micLevelFirst >> 2)) << 12;
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] * 3 >> 1;
        }
    } else if (mPlayers[playerIndex].mFollowerStep[followerIndex] == MULTI_FOLLOWER_MIC_STEP_HOLD_THEN_LOWER) {
        if (mPlayers[playerIndex].mFollowerMicHoldTimer[followerIndex] != 0) {
            mPlayers[playerIndex].mFollowerMicHoldTimer[followerIndex]--;
            mPlayers[playerIndex].mFollowerPosX[followerIndex] =
                mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
            mPlayers[playerIndex].mFollowerPosY[followerIndex] =
                mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
        } else {
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] -=
                mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex];
            if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >
                mPlayers[playerIndex].mFollowerOffsetY[followerIndex]) {
                s32 micLevelSecond = mPlayers[playerIndex].mFollowerMicLevel[followerIndex];
                mPlayers[playerIndex].mFollowerStep[followerIndex]++;
                mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
                    mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex];
                mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                    (ComputeFollowerTargetOffsetY(playerIndex, followerIndex) + (micLevelSecond * 2 >> 1)) << 12;
                if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >= -0x8000) {
                    mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] = -0x8000;
                }
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                    ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                    mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] >> 8;
            }
        }
    } else if (mPlayers[playerIndex].mFollowerStep[followerIndex] == MULTI_FOLLOWER_MIC_STEP_RAISE_SECOND) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] +=
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex];
        if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] <
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex]) {
            mPlayers[playerIndex].mFollowerStep[followerIndex]++;
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
                mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex];
            mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                ComputeFollowerTargetOffsetY(playerIndex, followerIndex) << 12;
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
        }
    } else {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] -=
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex];
        if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex]) {
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
                ComputeFollowerTargetOffsetY(playerIndex, followerIndex) << 12;
            mPlayers[playerIndex].mFollowerState[followerIndex] =
                MULTI_FOLLOWER_STATE_ADVANCE_OFFSETS;
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex] = 768;
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] = 1024;
            s32 micLevelFourth = mPlayers[playerIndex].mFollowerMicLevel[followerIndex];
            s32 tableTargetOffsetXPixels = ComputeFollowerTargetOffsetX(playerIndex, followerIndex);
            if (tableTargetOffsetXPixels != 0) {
                mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] = micLevelFourth * 3 << 10;
                if (mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] >= MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_X) {
                    mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] = MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_X;
                }
                if (tableTargetOffsetXPixels > 0) {
                    mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                        (ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12) -
                        mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex];
                } else {
                    mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                        mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] +
                        (ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12);
                }
            } else {
                mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] = micLevelFourth * 3 << 10;
                if (mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] >= MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_Y) {
                    mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] = MULTI_CLIMB_FOLLOWER_MAX_AMPLITUDE_Y;
                }
                mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] =
                    mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] +
                    (ComputeFollowerTargetOffsetY(playerIndex, followerIndex) << 12);
            }
            mPlayers[playerIndex].mIsFollowerAmplitudeXFlipped[followerIndex] = 0;
            mPlayers[playerIndex].mIsFollowerAmplitudeYFlipped[followerIndex] = 0;
        }
    }
    s32 offsetXPixels = mPlayers[playerIndex].mFollowerOffsetX[followerIndex] >> 12;
    s32 targetOffsetXPixels = mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] >> 12;
    if (offsetXPixels > targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] -=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if (offsetXPixels < targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] +=
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    }
    mPlayers[playerIndex].mFollowerPosX[followerIndex] =
        mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
    mPlayers[playerIndex].mFollowerPosY[followerIndex] =
        mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
}

void MultiClimbScene::ClearCountdown() {
    mIsCountdownActive = 0;
    mIsCountdownShown = 0;
}

void MultiClimbScene::StartCountdown() {
    mIsCountdownActive = 1;
    mIsCountdownShown = 1;
    mCountdownSecondsRemaining = 3;
    mCountdownSecondFrames = 0;
    StartSound(NCS_SE_SYS_START_COUNT_1);
}

void MultiClimbScene::AdvanceCountdown() {
    if (mIsCountdownActive == 0) {
        return;
    }
    if (mCountdownSecondsRemaining == 0) {
        return;
    }
    mCountdownSecondFrames++;
    if (mCountdownSecondFrames < 60) {
        return;
    }
    mCountdownSecondFrames = 0;
    mCountdownSecondsRemaining--;
    if (mCountdownSecondsRemaining == 0) {
        mIsCountdownActive = 0;
        mIsCountdownShown = 0;
        mCounter = 0;
        OpenButton(13, 128, 96, 0, -1, 16);
        StartSound(NCS_SE_SYS_START_COUNT_0);
    } else {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    }
}

void MultiClimbScene::DrawCountdown() {
    if (mIsCountdownActive == 0) {
        return;
    }
    DrawFourDigitNumberWithMatrix(128, 96, mCountdownSecondsRemaining, 0, 0, 0x800, 0, 0);
}

void MultiClimbScene::ClearMarkers() {
    for (s32 i = 0; i < 4; i++) {
        mMarkers[i].mIsActive = 0;
        mMarkers[i].mIsShown = 0;
    }
}

void MultiClimbScene::StartLocalMarker() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && i == gOwnParticipantIndex) {
            mMarkers[i].mIsActive = 1;
            mMarkers[i].mIsShown = 1;
            mMarkers[i].mPosX = mPlayers[i].mPosX >> 12;
            mMarkers[i].mPosY = (mPlayers[i].mPosY >> 12) - 32;
            mMarkers[i].mBlinkFrames = 0;
            mMarkers[i].mToggleCount = 0;
        }
    }
}

void MultiClimbScene::AdvanceMarkersThenClearOnMicInput() {
    for (s32 i = 0; i < 4; i++) {
        if (mMarkers[i].mIsActive != 0) {
            mMarkers[i].mPosY = (mPlayers[i].mPosY >> 12) - 32;
            mMarkers[i].mBlinkFrames++;
            if (mMarkers[i].mBlinkFrames >= 32) {
                mMarkers[i].mBlinkFrames = 0;
                mMarkers[i].mToggleCount++;
                if ((mMarkers[i].mToggleCount & 1) != 0) {
                    mMarkers[i].mIsShown = 0;
                } else {
                    mMarkers[i].mIsShown = 1;
                }
            }
        }
    }
    if (GetParticipantByte(gOwnParticipantIndex, mMicLevelByte.mReservedByteIndex) != 0) {
        ClearMarkers();
    }
}

void MultiClimbScene::DrawMarkers() {
    for (s32 i = 0; i < 4; i++) {
        if (mMarkers[i].mIsShown != 0) {
            s32 column = mMarkers[i].mPosX;
            s32 line = mMarkers[i].mPosY - 224 - (mScrollY >> 12);
            DrawEntryByIndex(i, column, line - 16, -1, -1);
            DrawEntriesOnBoth(gMarkerEntryLists[i], column, line, -1, -1);
        }
    }
}

void MultiClimbScene::ClearObstacles() {
    for (s32 i = 0; i < 24; i++) {
        mObstacles[i].mIsActive = 0;
        mObstacles[i].mIsShown = 0;
    }
}

void MultiClimbScene::SetupRandomObstacles() {
    s32 i;
    s32 orbitRandom;
    s32 columnIndex;
    s32 rowLine;
    s32 orbitChosen;
    s32 variant;
    s32 orbitTableIndex;
    s32 rowFixed;
    s32 orbitKind;
    rowLine = 208;
    i = 0;
    orbitKind = (s8) gSelectedLevel;
    mIsPrevRowOrbit = 0;
    for (;;) {
        mObstacles[i].mIsActive = 1;
        mObstacles[i].mIsShown = 1;
        mObstacles[i].mIsActive = 1;
        mObstacles[i].mIsShown = 1;
        if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
            mObstacles[i].mDirection = 0;
        } else {
            mObstacles[i].mDirection = 1;
        }
        columnIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        rowLine += 96;
        mObstacles[i].mPosX = (columnIndex * 48 + 56) << 12;
        rowFixed = rowLine << 12;
        mObstacles[i].mPosY = rowFixed;
        variant = 0;
        if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
            variant = 3;
        }
        mObstacles[i].mVariant = variant;
        mObstacles[i].mImageIndex = 0;
        mObstacles[i].mState = MULTI_OBSTACLE_STATE_TIMER_THEN_MOVE;
        mObstacles[i].mTimer = 0;
        orbitChosen = 0;
        if (orbitKind != 0) {
            orbitRandom = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15;
            if (orbitKind == 1) {
                if (orbitRandom == 1 || orbitRandom == 6) {
                    if (mIsPrevRowOrbit == 0) {
                        orbitChosen++;
                    }
                }
            } else if (orbitRandom == 1 || orbitRandom == 3 || orbitRandom == 5 || orbitRandom == 6) {
                if (mIsPrevRowOrbit == 0) {
                    orbitChosen++;
                }
            }
            if (orbitChosen != 0) {
                orbitTableIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                mObstacles[i].mOrbitCenterX = 0x80000;
                mObstacles[i].mOrbitCenterY = rowFixed;
                mObstacles[i].mPosX =
                    mObstacles[i].mOrbitCenterX + (gMultiObstacleOrbitStartOffsetX[orbitTableIndex] << 12);
                mObstacles[i].mPosY =
                    mObstacles[i].mOrbitCenterY + (gMultiObstacleOrbitStartOffsetY[orbitTableIndex] << 12);
                mObstacles[i].mOrbitAngle = gMultiObstacleOrbitStartAngles[orbitTableIndex];
                mObstacles[i].mState = MULTI_OBSTACLE_STATE_ORBIT;
                mObstacles[i].mDirection = gMultiObstacleOrbitStartDirections[orbitTableIndex];
                if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
                    mObstacles[i].mVariant = 1;
                } else {
                    mObstacles[i].mVariant = 2;
                }
                mIsPrevRowOrbit++;
            } else {
                mIsPrevRowOrbit = 0;
            }
        }
        mObstacles[i + 1].mIsActive = 1;
        mObstacles[i + 1].mIsShown = 1;
        mObstacles[i + 1].mIsActive = 1;
        mObstacles[i + 1].mIsShown = 1;
        mObstacles[i + 1].mDirection = mObstacles[(u32) i].mDirection ^ 1;
        s32 columnShift = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 3 >> 15;
        mObstacles[i + 1].mPosX = ((columnIndex + columnShift + 1 & 3) * 48 + 56) << 12;
        mObstacles[i + 1].mPosY = rowFixed;
        mObstacles[i + 1].mVariant = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        mObstacles[i + 1].mImageIndex = 0;
        mObstacles[i + 1].mState = MULTI_OBSTACLE_STATE_TIMER_THEN_MOVE;
        mObstacles[i + 1].mTimer = 0;
        mObstacles[i + 1].mVariant = variant;
        i += 2;
        if (rowLine >= 640) {
            break;
        }
        if (orbitKind == 0) {
            rowLine += 96;
        }
    }
}

void MultiClimbScene::AdvanceObstacles() {
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsActive != 0) {
            (this->*gMultiObstacleStateAdvanceFuncs[mObstacles[i].mState])(i);
            AdvanceObstacleImageIndex(i);
        }
    }
}

void MultiClimbScene::DrawObstacles() {
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsShown != 0) {
            DrawEntriesOnBoth(gObstacleEntryLists[mObstacles[i].mImageIndex + mObstacles[i].mDirection * 3 +
                                                  mObstacles[i].mVariant * 6],
                              mObstacles[i].mPosX >> 12, ((mObstacles[i].mPosY - mScrollY) >> 12) - 224, -1, -1);
        }
    }
}

void MultiClimbScene::AdvanceTimerThenEnterMoveState(s32 obstacleIndex) {
    if (mObstacles[obstacleIndex].mTimer != 0) {
        mObstacles[obstacleIndex].mTimer--;
    } else {
        mObstacles[obstacleIndex].mState = MULTI_OBSTACLE_STATE_MOVE_TO_SIDE_EDGE;
        mObstacles[obstacleIndex].mVelocityX = 0;
    }
}

void MultiClimbScene::AdvanceMoveToSideEdge(s32 obstacleIndex) {
    s32 columnBefore = mObstacles[obstacleIndex].mPosX >> 12;
    if (mObstacles[obstacleIndex].mDirection == 0) {
        if (columnBefore < 48) {
            if (mObstacles[obstacleIndex].mVelocityX < -896) {
                mObstacles[obstacleIndex].mVelocityX += 16;
            }
            if (mObstacles[obstacleIndex].mVelocityX > -896) {
                mObstacles[obstacleIndex].mVelocityX -= 32;
            }
        } else if (mObstacles[obstacleIndex].mVelocityX > -3584) {
            mObstacles[obstacleIndex].mVelocityX -= 32;
        }
    } else if (columnBefore >= 208) {
        if (mObstacles[obstacleIndex].mVelocityX > 896) {
            mObstacles[obstacleIndex].mVelocityX -= 16;
        }
        if (mObstacles[obstacleIndex].mVelocityX < 896) {
            mObstacles[obstacleIndex].mVelocityX += 32;
        }
    } else if (mObstacles[obstacleIndex].mVelocityX < 3584) {
        mObstacles[obstacleIndex].mVelocityX += 32;
    }
    mObstacles[obstacleIndex].mPosX += mObstacles[obstacleIndex].mVelocityX;
    s32 columnAfter = mObstacles[obstacleIndex].mPosX >> 12;
    s32 edgeCount = 0;
    if (columnAfter < 8) {
        mObstacles[obstacleIndex].mPosX = 0x8000;
        edgeCount++;
    }
    if (columnAfter > 248) {
        mObstacles[obstacleIndex].mPosX = 0xf8000;
        edgeCount++;
    }
    if (edgeCount != 0) {
        mObstacles[obstacleIndex].mState = MULTI_OBSTACLE_STATE_TIMER_THEN_MOVE;
        mObstacles[obstacleIndex].mDirection ^= 1;
        mObstacles[obstacleIndex].mTimer = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) << 4;
    }
}

void MultiClimbScene::AdvanceTimerFlippingDirection(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mDirectionFrames++;
    if (mObstacles[obstacleIndex].mDirectionFrames >= 32) {
        mObstacles[obstacleIndex].mDirection ^= 1;
        mObstacles[obstacleIndex].mDirectionFrames = 0;
    }
    if (mObstacles[obstacleIndex].mTimer != 0) {
        mObstacles[obstacleIndex].mTimer--;
    } else {
        mObstacles[obstacleIndex].mState = MULTI_OBSTACLE_STATE_TIMER_THEN_MOVE;
    }
}

void MultiClimbScene::AdvanceOrbit(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mPosX =
        mObstacles[obstacleIndex].mOrbitCenterX +
        (s32) (((s64) FX_CosIdx(mObstacles[obstacleIndex].mOrbitAngle) * 0x70000 + 0x800) >> 12);
    mObstacles[obstacleIndex].mPosY =
        mObstacles[obstacleIndex].mOrbitCenterY +
        ((s32) (((s64) FX_SinIdx(mObstacles[obstacleIndex].mOrbitAngle) * 0x70000 + 0x800) >> 12) * 3 >>
         2);
    mObstacles[obstacleIndex].mOrbitAngle += 64;
    if (FX_CosIdx(mObstacles[obstacleIndex].mOrbitAngle) >= 0) {
        mObstacles[obstacleIndex].mDirection = 0;
    } else {
        mObstacles[obstacleIndex].mDirection = 1;
    }
}

void MultiClimbScene::AdvanceObstacleImageIndex(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mImageShownFrames++;
    if (mObstacles[obstacleIndex].mImageShownFrames < 2) {
        return;
    }
    mObstacles[obstacleIndex].mImageShownFrames = 0;
    mObstacles[obstacleIndex].mImageIndex++;
    if (mObstacles[obstacleIndex].mImageIndex >= 3) {
        mObstacles[obstacleIndex].mImageIndex = 0;
    }
}

void MultiClimbScene::ClearRankTimer() {
    mIsRankTimerActive = 0;
    mUnk_845 = 0;
}

void MultiClimbScene::StartRankTimer(u8 rank) {
    mIsRankTimerActive = 1;
    mUnk_845 = 1;
    mRankTimer = 128;
    mRankAtTimerStart = rank;
    mUnk_83c = 128;
    mUnk_83e = 96;
}

void MultiClimbScene::AdvanceRankTimerThenSetDoneByte() {
    if (mIsRankTimerActive == 0) {
        return;
    }
    if (mRankTimer == 0) {
        return;
    }
    mRankTimer--;
    if (mRankTimer != 0) {
        return;
    }
    SetByte(mRankTimerDoneByte.mReservedByteIndex, 1);
}

void MultiClimbScene::ClearTimeLimit() {
    mIsTimeLimitShown = 0;
    mIsTimeLimitActive = 0;
}

void MultiClimbScene::StartTimeLimit() {
    mIsTimeLimitShown = 1;
    mIsTimeLimitActive = 1;
    mTimeLimitSecondsRemaining = 20;
    mTimeLimitSecondFrames = 60;
    mTimeDisplayPosX = 0x80000;
    mTimeDisplayPosY = -0xd0000;
    mUnk_850 = 0x2000;
}

void MultiClimbScene::AdvanceTimeLimit() {
    if (mIsTimeLimitActive == 0) {
        return;
    }
    mTimeLimitSecondFrames++;
    if (mTimeLimitSecondFrames < 60) {
        return;
    }
    mTimeLimitSecondFrames = 0;
    mTimeLimitSecondsRemaining--;
    if ((s16) mTimeLimitSecondsRemaining < 10) {
        if ((s16) mTimeLimitSecondsRemaining >= 6) {
            StartSound(NCS_SE_VS_COUNT_A2);
        } else if ((s16) mTimeLimitSecondsRemaining >= 3) {
            StartSound(NCS_SE_VS_COUNT_A1);
        } else if ((s16) mTimeLimitSecondsRemaining >= 0) {
            StartSound(NCS_SE_VS_COUNT_A0);
        }
    }
    if ((s16) mTimeLimitSecondsRemaining < 0) {
        mIsTimeLimitShown = 0;
        mIsTimeLimitActive = 0;
        mTimeLimitSecondFrames = 0;
        mTimeLimitSecondsRemaining = 0;
    }
}

void MultiClimbScene::DrawTimeLimit() {
    if (mIsTimeLimitShown == 0) {
        return;
    }
    s32 horizontal = mTimeDisplayPosX >> 12;
    s32 vertical = mTimeDisplayPosY >> 12;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[3], horizontal - 40, vertical, NULL);
    horizontal -= 8;
    if (mTimeLimitSecondsRemaining >= 10) {
        horizontal += 4;
    }
    DrawNumberByDivision(horizontal, vertical, mTimeLimitSecondsRemaining, -1, 0, 0, 0);
    horizontal += 16;
    if (mTimeLimitSecondsRemaining >= 10) {
        horizontal += 4;
    }
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[25], horizontal, vertical, NULL);
    u16 secondFrames = mTimeLimitSecondFrames;
    s32 hundredthsOnes = (60 - secondFrames) * 100 / 60;
    s32 hundredthsTens = 0;
    while (hundredthsOnes >= 10) {
        hundredthsOnes -= 10;
        hundredthsTens++;
    }
    if (secondFrames == 0) {
        hundredthsTens = 0;
        hundredthsOnes = hundredthsTens;
    }
    DrawNumberByDivision(horizontal + 16, vertical, hundredthsTens, -1, 0, 0, 0);
    DrawNumberByDivision(horizontal + 32, vertical, hundredthsOnes, -1, 0, 0, 0);
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[26], horizontal + 44, vertical, NULL);
}

void MultiClimbScene::ClearDecors() {
    for (s32 i = 0; i < 3; i++) {
        mDecors[i].mIsActive = 0;
        mDecors[i].mIsShown = 0;
    }
}

void MultiClimbScene::SetupDecors() {
    for (s32 i = 0; i < 3; i++) {
        if (mDecors[i].mIsActive == 0) {
            mDecors[i].mIsActive = 1;
            mDecors[i].mIsShown = 1;
            mDecors[i].mPosX = gMultiDecorPosX[i] << 12;
            mDecors[i].mPosY = 0x68000;
            mDecors[i].mUnk_12 = 0;
            mDecors[i].mAngle = 0;
            mDecors[i].mIsAngleDecreasing = 0;
        }
    }
}

void MultiClimbScene::AdvanceDecorAngles() {
    for (s32 i = 0; i < 3; i++) {
        if (mDecors[i].mIsAngleDecreasing != 0) {
            mDecors[i].mAngle -= 128;
            if ((s16) mDecors[i].mAngle <= -4096) {
                mDecors[i].mAngle = 0xf000;
                mDecors[i].mIsAngleDecreasing = 0;
            }
        } else {
            mDecors[i].mAngle += 128;
            if ((s16) mDecors[i].mAngle >= 4096) {
                mDecors[i].mAngle = 4096;
                mDecors[i].mIsAngleDecreasing++;
            }
        }
    }
}

void MultiClimbScene::DrawDecors() {
    if ((mScrollY >> 12) >= 160) {
        return;
    }
    for (s32 i = 0; i < 3; i++) {
        if (mDecors[i].mIsShown != 0) {
            AddOamEntriesWithScaleAndAngle(0, gDecorEntriesPointer, mDecors[i].mPosX >> 12,
                                           (mDecors[i].mPosY - mScrollY) >> 12, -1, -1, 0x1000, 0x1000,
                                           mDecors[i].mAngle, -1);
        }
    }
}

void MultiClimbScene::ClearMicPrompt() {
    mIsPromptActive = 0;
    mIsPromptBlinking = 0;
    mPromptImageIndex = 0;
}

void MultiClimbScene::StartMicPrompt() {
    mIsPromptActive = 1;
    mIsPromptBlinking = 0;
    mNoInputFrames = 90;
    OpenButton(27, 128, 96, 0, -1, 16);
    SetButtonShownByKind(27, mPromptImageIndex);
}

void MultiClimbScene::AdvanceMicPrompt() {
    u8 ownIndex = gOwnParticipantIndex;
    if (mIsPromptActive == 0) {
        return;
    }
    if (mIsPromptBlinking == 0) {
        if (GetParticipantByte(ownIndex, mMicLevelByte.mReservedByteIndex) != 0) {
            mNoInputFrames = 0;
        } else {
            mNoInputFrames++;
            if (mNoInputFrames >= 180) {
                mNoInputFrames = 0;
                mIsPromptBlinking = 1;
                mPromptImageIndex = 1;
                mBlinkToggle = 1;
                mIsMicInputSeen = 0;
                SetButtonShownByKind(27, mPromptImageIndex);
            }
        }
    } else {
        mBlinkFrames++;
        if (mBlinkFrames >= 30) {
            mBlinkFrames = 0;
            mBlinkToggle ^= 1;
            mPromptImageIndex ^= 1;
            SetButtonShownByKind(27, mPromptImageIndex);
        }
        if (GetParticipantByte(ownIndex, mMicLevelByte.mReservedByteIndex) != 0) {
            mIsMicInputSeen = 1;
        }
        if (mIsMicInputSeen != 0 && mBlinkToggle == 0) {
            mIsPromptBlinking = 0;
            mPromptImageIndex = 0;
            mNoInputFrames = 0;
            SetButtonShownByKind(27, mPromptImageIndex);
        }
    }
    if (GetParticipantByte(ownIndex, mTopReachedByte.mReservedByteIndex) != 0) {
        ClearMicPrompt();
    }
}
