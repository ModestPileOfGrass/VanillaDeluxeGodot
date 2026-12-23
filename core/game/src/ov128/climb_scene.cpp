#include "ov128/climb_scene.h"
#include "main/course_table.h"
#include "types.h"
#include "ov128/common.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "ov128/value_table_scene_state_machine.h"
#include "main/system_init_and_sleep.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/minigames_text_screen.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "main/textured_strip.h"
#include "main/view_bounds_checks.h"
#include "main/random_init_from_ticks.h"
#include "main/common.h"
#include "ov128/dragged_actor_scene.h"
#include "ov127/mic_sampling.h"
#include "vram_bank_display_setup_4.h"
#include "vram_load_2d_graphics.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "registers.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/oam_source_entries.h"
#include "ov127/climb_decor_marker_entries.h"
#include "ov127/climb_follower_burst_images.h"
#include "ov127/climb_image_entry_table1.h"
#include "ov127/climb_obstacle_entry_lists.h"

const s32 gObstacleOrbitStartOffsetX[4] = {112, 0, -112, 0};
const u16 gLayerMapOffsets[4] = {28672, 22528, 16384, 0};
u8 gStartImages[4] = {0, 1, 2, 1};
const s32 gFollowerTargetXTriple[3] = {-12, 0, 12};
u8 gFlyImageFrameCounts[4] = {120, 4, 4, 0};
inline ClimbSceneIndexFn ClimbScene::EnterFlyStateWhenHurtImagesEndFunc() {
    return &ClimbScene::EnterFlyStateWhenHurtImagesEnd;
}
u8 gTopImages[8] = {18, 19, 20, 21, 22, 23, 24, 25};
s32 gClimbSceneArchiveSlots[2] = {0x23, 0x2f};
u8 gHurtImages[12] = {6, 7, 8, 7, 8, 7, 8, 7, 6, 0, 0, 0};
u8 gFallImages[4] = {6, 7, 9, 10};
const s32 gFollowerTargetXSingle[1] = {0};
const s32 gFollowerTargetYTriple[3] = {-28, -30, -28};
KindTableRecord gClimbSceneRecord = {{CreateClimbScene, 355, 355}, 1, 12, gClimbSceneArchiveSlots};
u8 gCrashEndImageFrameCounts[4] = {200, 8, 10, 8};
u8 gHurtImageFrameCounts[12] = {4, 3, 3, 3, 3, 3, 3, 3, 4, 0, 0, 0};
u8 gFallImageFrameCounts[4] = {4, 4, 5, 5};
const u8 gObstacleOrbitStartDirections[4] = {0, 0, 1, 1};
u8 gStartImageFrameCounts[4] = {12, 12, 12, 12};
u8 gNeverSelectedSequenceImages[4] = {26, 27, 28, 15};
const s32 gFollowerTargetYSingle[1] = {-28};
u8 gPlayerSequenceImageCounts[8] = {4, 3, 9, 4, 4, 8, 4, 7};
ClimbSceneVoidNoArgFn gClimbStateAdvanceFuncs[4] = {
    &ClimbScene::StartCountdownAndMarker, &ClimbScene::AdvanceCountdownThenStartRun,
    &ClimbScene::EnterEndStateOrAdvanceRun, &ClimbScene::AdvanceCounterThenFinishRun};
u8 gTopImageFrameCounts[8] = {6, 1, 2, 5, 13, 2, 4, 8};
ClimbSceneIndexFn gPlayerStateAdvanceFuncs[6] = {
    &ClimbScene::EnterFlyStateAfterCountdown,    &ClimbScene::AdvanceMicFlyUntilTop,
    ClimbScene::AdvanceRiseThenStandAtTopFunc(), ClimbScene::EnterFlyStateWhenHurtImagesEndFunc(),
    &ClimbScene::AdvanceFallUntilGround,         &ClimbScene::AdvanceTimerThenSetCrashEndImages};
ClimbSceneVoidS32S32ArgFn gFollowerStateAdvanceFuncs[3] = {&ClimbScene::EnterFollowStateAtPlayer,
                                                           &ClimbScene::EnterMicStateOrAdvanceOffsets,
                                                           &ClimbScene::AdvanceMicStateSteps};
ClimbSceneIndexFn gObstacleStateAdvanceFuncs[4] = {
    &ClimbScene::AdvanceTimerThenEnterMoveState, &ClimbScene::AdvanceMoveToSideEdge,
    &ClimbScene::AdvanceTimerFlippingDirection, ClimbScene::AdvanceOrbitFunc()};
inline ClimbSceneIndexFn ClimbScene::AdvanceRiseThenStandAtTopFunc() {
    return &ClimbScene::AdvanceRiseThenStandAtTop;
}
const s32 gFollowerTargetYPair[2] = {-28, -28};
u8 gCrashImages[8] = {11, 12, 13, 14, 15, 16, 15, 0};
u8 gCrashEndImages[4] = {17, 15, 17, 15};
u8 gCrashImageFrameCounts[8] = {2, 4, 6, 6, 4, 4, 120, 0};
const s32 gDecorPosX[3] = {48, 112, 176};
u8 gFlyImages[4] = {3, 4, 5, 0};
const u16 gObstacleOrbitStartAngles[4] = {0, 16384, 32768, 49152};
const s32 gObstacleOrbitStartOffsetY[4] = {0, 84, 0, -84};
u8 gNeverSelectedSequenceFrameCounts[4] = {9, 6, 4, 120};
const s32 gFollowerTargetXPair[2] = {-8, 8};
u8 *gPlayerSequenceImages[8] = {gStartImages, gFlyImages,      gHurtImages, gFallImages, gNeverSelectedSequenceImages,
                                gTopImages,   gCrashEndImages, gCrashImages};
const s32 *gFollowerTargetYByCount[4] = {gFollowerTargetYSingle, gFollowerTargetYSingle, gFollowerTargetYPair,
                                         gFollowerTargetYTriple};
inline ClimbSceneIndexFn ClimbScene::AdvanceOrbitFunc() {
    return &ClimbScene::AdvanceOrbit;
}
const s32 *gFollowerTargetXByCount[4] = {gFollowerTargetXSingle, gFollowerTargetXSingle, gFollowerTargetXPair,
                                         gFollowerTargetXTriple};
u8 *gPlayerSequenceFrameCounts[8] = {gStartImageFrameCounts,
                                     gFlyImageFrameCounts,
                                     gHurtImageFrameCounts,
                                     gFallImageFrameCounts,
                                     gNeverSelectedSequenceFrameCounts,
                                     gTopImageFrameCounts,
                                     gCrashEndImageFrameCounts,
                                     gCrashImageFrameCounts};
Process *CreateClimbScene() {
    return new ClimbScene;
}

s32 ClimbScene::TryInitOnCreate() {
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
    void *objCharData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BALLOON_FIGHT_NCG_BIN);
    void *objPlttData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BALLOON_FIGHT_NCL_BIN);
    UncompressToHalfwords(objCharData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPlttData, 0, 256);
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
    UncompressToHalfwords(objCharData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPlttData, 0, 256);
    FreeBlockIfNotNull(objCharData);
    FreeBlockIfNotNull(objPlttData);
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
    return TRUE;
}

s32 ClimbScene::AdvanceOnExecute() {
    (this->*gClimbStateAdvanceFuncs[mState])();
    AdvanceMarker();
    AdvanceDecorAngles();
    return TRUE;
}

s32 ClimbScene::DrawObject() {
    DrawCountdown();
    DrawTimeLimit();
    DrawFollowersAndPlayer();
    DrawObstacles();
    DrawDecors();
    return TRUE;
}

void ClimbScene::ResetForStartCode(s32 startCode) {
    ResetAll();
    LoadScreenMaps();
    SetupPlayerOnGround();
    SetupRandomObstacles();
    SetupDecors();
    mState = CLIMB_STATE_START_COUNTDOWN_AND_MARKER;
}

ClimbScene::ClimbScene() {}

ClimbScene::~ClimbScene() {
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

void ClimbScene::ResetAll() {
    ClearPlayer();
    ResetScroll();
    ClearCountdown();
    ClearMarker();
    ClearObstacles();
    ClearTimeLimit();
    ClearDecors();
    ClearMicPrompt();
    mUnk_2b34 = 0;
    mUnk_2b35 = 0;
    mHasEndedAtTop = 0;
    mIsTopReached = 0;
    mIsScrollFrozen = 0;
    mEndTimer = 0;
}

void ClimbScene::StartCountdownAndMarker() {
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    StartCountdown();
    StartMarker();
    mState = CLIMB_STATE_COUNTDOWN_THEN_START_RUN;
}

void ClimbScene::AdvanceCountdownThenStartRun() {
    AdvanceCountdown();
    AdvanceObstacles();
    AdvancePlayer();
    if (mIsCountdownActive != 0) {
        return;
    }
    mCounter++;
    if (mCounter < 32) {
        return;
    }
    RemoveButtonsOfKind(13);
    mState = CLIMB_STATE_END_OR_ADVANCE_RUN;
    SetupFollowersAndFlyImageSequence();
    StartTimeLimit();
    StartMicPrompt();
}

void ClimbScene::EnterEndStateOrAdvanceRun() {
    if (TryEndRunAndStartFallOnTimeUp() != 0) {
        mState = CLIMB_STATE_COUNTER_THEN_FINISH_RUN;
        mCounter = 48;
    } else {
        AdvanceTimeLimit();
        AdvanceMicPrompt();
        AdvanceObstacles();
        AdvancePlayer();
        AdvanceScrollToPlayer();
    }
}

void ClimbScene::AdvanceCounterThenFinishRun() {
    AdvanceObstacles();
    AdvancePlayer();
    AdvanceScrollToPlayer();
    if (mCounter == 0) {
        return;
    }
    mCounter--;
    if (mCounter != 0) {
        return;
    }
    ClearTimeLimit();
    if (mHasEndedAtTop != 0) {
        RemoveButtonsOfKind(27);
        SetOverrideKind(4);
        StartStateAndClearRevealIfLive(19);
    } else {
        RemoveButtonsOfKind(27);
        StartStateAndClearRevealIfLive(3);
    }
    mIsEntryEnabled = 0;
}

BOOL ClimbScene::TryEndRunAndStartFallOnTimeUp() {
    if (mEndTimer != 0) {
        mEndTimer--;
        if (mEndTimer == 0) {
            return TRUE;
        }
    }
    if (mIsTopReached != 0) {
        mHasEndedAtTop++;
        return TRUE;
    }
    if (mIsTimeLimitActive == 0 && mTimeLimitSecondsRemaining == 0) {
        StartSound2(NCS_SE_VS_BAL_BURST_LAST);
        mPlayers[0].mState = PLAYER_STATE_FALL_UNTIL_GROUND;
        mPlayers[0].mImageSequence = 3;
        mPlayers[0].mVelocityY = -0x1000;
        mIsScrollFrozen = 1;
        return TRUE;
    }
    return FALSE;
}

void ClimbScene::ResetScroll() {
    for (s32 layerIndex = 0; layerIndex < 3; layerIndex++) {
        mLayerScrolls[layerIndex].mUnk_00 = 0;
        mLayerScrolls[layerIndex].mScrollY = 0x260000;
        mLayerScrolls[layerIndex].mTileRowsScrollY = 0x260000;
    }
    SetMainBg0Scroll(0, mLayerScrolls[0].mScrollY >> 12);
    SetMainBg2Scroll(0, mLayerScrolls[1].mScrollY >> 12);
    SetMainBg3Scroll(0, mLayerScrolls[2].mScrollY >> 12);
    SetSubBg0Scroll(0, (mLayerScrolls[0].mScrollY >> 12) + 224);
    SetSubBg2Scroll(0, (mLayerScrolls[1].mScrollY >> 12) + 224);
    SetSubBg3Scroll(0, (mLayerScrolls[2].mScrollY >> 12) + 224);
}

void ClimbScene::LoadScreenMaps() {
    void *fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT01_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT02_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_BALLOON_FIGHT_D_2D_MGVS_BG_BALLOON_FIGHT03_03_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
}

void ClimbScene::WriteTileRowsForLayer(s32 layerIndex) {
    s32 rowOffset = 27;
    if (mLayerScrolls[layerIndex].mScrollY < mLayerScrolls[layerIndex].mTileRowsScrollY) {
        rowOffset = -3;
    }
    s32 mainTileRow = rowOffset + (mLayerScrolls[layerIndex].mScrollY >> 15);
    s32 mainMapOffset = (mainTileRow & 32) << 5;
    mainMapOffset += (mainTileRow & 31) << 5;
    u16 *mainMapRow;
    if (layerIndex == 0) {
        mainMapRow = BG0_SCR_U16() + mainMapOffset;
    } else if (layerIndex == 1) {
        mainMapRow = BG2_SCR_U16() + mainMapOffset;
    } else {
        mainMapRow = BG3_SCR_U16() + mainMapOffset;
    }
    s32 layerTileOffset = gLayerMapOffsets[layerIndex];
    for (s32 columnIndex = 0; columnIndex < 32; columnIndex++) {
        u8 *mainSourceEntry = BG3_CHAR_U8() + (mainTileRow << 6) + columnIndex * 2;
        MIi_CpuClear16(*(u16 *) (mainSourceEntry + (layerTileOffset << 1)), mainMapRow, 2);
        mainMapRow++;
    }
    s32 subTileRow = rowOffset + ((mLayerScrolls[layerIndex].mScrollY + 0xe0000) >> 15);
    s32 subMapOffset = (subTileRow & 32) << 5;
    subMapOffset += (subTileRow & 31) << 5;
    u16 *subMapRow;
    if (layerIndex == 0) {
        subMapRow = SUB_BG0_SCR_U16() + subMapOffset;
    } else if (layerIndex == 1) {
        subMapRow = SUB_BG2_SCR_U16() + subMapOffset;
    } else {
        subMapRow = SUB_BG3_SCR_U16() + subMapOffset;
    }
    for (s32 subColumnIndex = 0; subColumnIndex < 32; subColumnIndex++) {
        u8 *subSourceEntry = BG3_CHAR_U8() + (subTileRow << 6) + subColumnIndex * 2;
        MIi_CpuClear16(*(u16 *) (subSourceEntry + (layerTileOffset << 1)), subMapRow, 2);
        subMapRow++;
    }
}

void ClimbScene::AdvanceScrollToPlayer() {
    if (mIsScrollFrozen != 0) {
        return;
    }
    for (s32 layerIndex = 0; layerIndex < 3; layerIndex++) {
        s32 playerFixedY = mPlayers[0].mPosY;
        if (playerFixedY >> 12 >= 928) {
            mLayerScrolls[layerIndex].mScrollY = 0x260000;
        } else if (playerFixedY >> 12 <= 320) {
            mLayerScrolls[layerIndex].mScrollY = 0;
        } else {
            mLayerScrolls[layerIndex].mScrollY = playerFixedY - 0x140000;
        }
        if (mLayerScrolls[layerIndex].mScrollY >> 15 != mLayerScrolls[layerIndex].mTileRowsScrollY >> 15) {
            WriteTileRowsForLayer(layerIndex);
            mLayerScrolls[layerIndex].mTileRowsScrollY = mLayerScrolls[layerIndex].mScrollY;
        }
    }
    SetMainBg0Scroll(0, mLayerScrolls[0].mScrollY >> 12);
    SetMainBg2Scroll(0, mLayerScrolls[1].mScrollY >> 12);
    SetMainBg3Scroll(0, mLayerScrolls[2].mScrollY >> 12);
    SetSubBg0Scroll(0, (mLayerScrolls[0].mScrollY >> 12) + 224);
    SetSubBg2Scroll(0, (mLayerScrolls[1].mScrollY >> 12) + 224);
    SetSubBg3Scroll(0, (mLayerScrolls[2].mScrollY >> 12) + 224);
}

void ClimbScene::ClearPlayer() {
    mPlayers[0].mPosX = 0;
    mPlayers[0].mPosY = 0;
    mPlayers[0].mIsActive = 0;
    mPlayers[0].mIsShown = 0;
    for (s32 followerIndex = 0; followerIndex < 3; followerIndex++) {
        mPlayers[0].mFollowerIsLive[followerIndex] = 0;
        mPlayers[0].mFollowerIsShown[followerIndex] = 0;
    }
}

void ClimbScene::SetupPlayerOnGround() {
    mPlayers[0].mIsActive = 1;
    mPlayers[0].mState = 0;
    mPlayers[0].mPosX = 0x80000;
    mPlayers[0].mPosY = 0x3e0000;
    mPlayers[0].mIsShown = 1;
    mPlayers[0].mImageSequence = 0;
    mPlayers[0].mImageShownFrames = 0;
    mPlayers[0].mImageIndex = 0;
    mPlayers[0].mInvulnerableTimer = 0;
    mPlayers[0].mFramesToTop = 0;
    mPlayers[0].mPlayingSoundId = 0;
}

void ClimbScene::AdvancePlayer() {
    if (mPlayers[0].mIsActive == 0) {
        return;
    }
    AdvancePlayerImageIndex(0);
    (this->*gPlayerStateAdvanceFuncs[mPlayers[0].mState])(0);
    AdvanceFollowers(0);
    AdvanceInvulnerableOrStartHurt(0);
    AdvanceObstacleProximitySound(0);
}

void ClimbScene::DrawFollowersAndPlayer() {
    BOOL isDrawn = TRUE;
    u8 imageId;
    if (mPlayers[0].mInvulnerableTimer != 0 && (mPlayers[0].mInvulnerableTimer & 8) != 0) {
        isDrawn = FALSE;
    }
    if (isDrawn == FALSE) {
        return;
    }
    for (s32 followerIndex = 0; followerIndex < 2; followerIndex++) {
        if (mPlayers[0].mFollowerIsShown[followerIndex] != 0) {
            DrawEntriesOnBoth(gFollowerBurstImages[mPlayers[0].mFollowerBurstImageIndex[followerIndex] + 4],
                              mPlayers[0].mFollowerPosX[followerIndex] >> 12,
                              (mPlayers[0].mFollowerPosY[followerIndex] - mLayerScrolls[2].mScrollY >> 12) - 224, -1,
                              -1);
        }
    }

    if (mPlayers[0].mIsShown == 0) {
        return;
    }
    u8 *sequenceImages = gPlayerSequenceImages[mPlayers[0].mImageSequence];
    s32 playerFixedX = mPlayers[0].mPosX;
    imageId = *((volatile u8 *) (&sequenceImages[mPlayers[0].mImageIndex]));
    DrawEntriesOnBoth(gImageEntryTable1[imageId], playerFixedX >> 12,
                      (mPlayers[0].mPosY - mLayerScrolls[2].mScrollY >> 12) - 224, -1, -1);
}

void ClimbScene::EnterFlyStateAfterCountdown(s32 playerIndex) {
    if (mState == CLIMB_STATE_COUNTDOWN_THEN_START_RUN) {
        return;
    }
    mPlayers[playerIndex].mState = PLAYER_STATE_MIC_FLY_UNTIL_TOP;
    mPlayers[playerIndex].mMicLiftLevel = 0;
}

void ClimbScene::AdvanceMicFlyUntilTop(s32 playerIndex) {
    if (IsRecentlySlept() == 0) {
        CopyMicSamples();
        mMicLevel = ComputeMicLevel();
    }
    AdvanceMoveWithMicLift(playerIndex);
    if (mPlayers[playerIndex].mPosY >> 12 > 64) {
        return;
    }
    mIsTopReached++;
    mPlayers[playerIndex].mPosY = 0x40000;
    mPlayers[playerIndex].mState = PLAYER_STATE_RISE_THEN_STAND_AT_TOP;
    mPlayers[playerIndex].mVelocityY = -0xc00;
    mPlayers[playerIndex].mFramesToTop = 1200 - mTimeLimitFramesRemaining;
    mPlayers[playerIndex].mInvulnerableTimer = 0;
    SetLatestValueAndBeatBestIfLive(mPlayers[playerIndex].mFramesToTop);
    StartSound2(NCS_SE_VS_BAL_GOAL);
    for (s32 followerIndex = 0; followerIndex < 2; followerIndex++) {
        if (mPlayers[playerIndex].mFollowerIsShown[followerIndex] != 0) {
            mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] = 1;
        }
    }
}

void ClimbScene::AdvanceRiseThenStandAtTop(s32 playerIndex) {
    s32 fixedHeight = mPlayers[playerIndex].mPosY;
    if (fixedHeight >> 12 != 69) {
        mPlayers[playerIndex].mPosY = fixedHeight + mPlayers[playerIndex].mVelocityY;
        mPlayers[playerIndex].mVelocityY += 256;
        return;
    }
    if (mPlayers[playerIndex].mImageSequence != 1) {
        return;
    }
    mPlayers[playerIndex].mPosY = 282624;
    mPlayers[playerIndex].mVelocityY = 0;
    mPlayers[playerIndex].mImageSequence = 5;
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
}

void ClimbScene::EnterFlyStateWhenHurtImagesEnd(s32 playerIndex) {
    if (mPlayers[playerIndex].mImageIndex != gPlayerSequenceImageCounts[mPlayers[playerIndex].mImageSequence] - 1) {
        return;
    }
    mPlayers[playerIndex].mState = PLAYER_STATE_MIC_FLY_UNTIL_TOP;
    mPlayers[playerIndex].mImageSequence = 1;
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
}

void ClimbScene::AdvanceFallUntilGround(s32 playerIndex) {
    mPlayers[playerIndex].mPosY += mPlayers[playerIndex].mVelocityY;
    if (mPlayers[playerIndex].mVelocityY < 12288) {
        mPlayers[playerIndex].mVelocityY += 192;
    }
    if (mPlayers[playerIndex].mPosY >> 12 < 992) {
        return;
    }
    mPlayers[playerIndex].mPosY = 4063232;
    mPlayers[playerIndex].mState = PLAYER_STATE_CRASH_THEN_END_IMAGES;
    mPlayers[playerIndex].mInvulnerableTimer = 0;
    mPlayers[playerIndex].mCrashTimer = 96;
    StartSound2(NCS_SE_VS_BAL_FALL);
    mPlayers[playerIndex].mImageIndex = 0;
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageSequence = 7;
}

void ClimbScene::AdvanceTimerThenSetCrashEndImages(s32 playerIndex) {
    if (mPlayers[playerIndex].mCrashTimer == 0) {
        return;
    }
    mPlayers[playerIndex].mCrashTimer--;
    if (mPlayers[playerIndex].mCrashTimer != 0) {
        return;
    }
    mPlayers[playerIndex].mImageSequence = 6;
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageIndex = 0;
}

void ClimbScene::AdvanceMoveWithMicLift(s32 playerIndex) {
    mPlayers[playerIndex].mPosY += mPlayers[playerIndex].mVelocityY;
    s32 heightPixels = mPlayers[playerIndex].mPosY >> 12;
    if (heightPixels >= 992) {
        mPlayers[playerIndex].mPosY = 4063232;
        heightPixels = 992;
    }
    s32 micLevel = mMicLevel;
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
    s32 gravity = 4;
    if (mPlayers[playerIndex].mVelocityY < 0) {
        gravity += 120;
    }
    mPlayers[playerIndex].mVelocityY += gravity;
    if (mPlayers[playerIndex].mVelocityY < 512) {
        return;
    }
    mPlayers[playerIndex].mVelocityY = 512;
    if (heightPixels == 992) {
        mPlayers[playerIndex].mVelocityY = mPlayers[playerIndex].mVelocityY >> 1;
    }
}

void ClimbScene::AdvancePlayerImageIndex(s32 playerIndex) {
    if (gPlayerSequenceFrameCounts[mPlayers[playerIndex].mImageSequence][mPlayers[playerIndex].mImageIndex] == 255) {
        return;
    }
    mPlayers[playerIndex].mImageShownFrames++;
    if (mPlayers[playerIndex].mImageShownFrames <
        gPlayerSequenceFrameCounts[mPlayers[playerIndex].mImageSequence][mPlayers[playerIndex].mImageIndex]) {
        return;
    }
    mPlayers[playerIndex].mImageShownFrames = 0;
    mPlayers[playerIndex].mImageIndex++;
    if (mPlayers[playerIndex].mImageIndex < gPlayerSequenceImageCounts[mPlayers[playerIndex].mImageSequence]) {
        return;
    }
    mPlayers[playerIndex].mImageIndex = 0;
    if (mPlayers[playerIndex].mImageSequence == 3) {
        mPlayers[playerIndex].mImageIndex = 2;
    }
}

void ClimbScene::AdvanceInvulnerableOrStartHurt(s32 playerIndex) {
    if (mPlayers[playerIndex].mState != PLAYER_STATE_MIC_FLY_UNTIL_TOP) {
        return;
    }
    if (mPlayers[playerIndex].mInvulnerableTimer != 0) {
        mPlayers[playerIndex].mInvulnerableTimer--;
        s32 distanceSinceHurt = mPlayers[playerIndex].mPosY - mPlayers[playerIndex].mHurtY;
        if (distanceSinceHurt < 0) {
            distanceSinceHurt = -distanceSinceHurt;
        }
        distanceSinceHurt >>= 12;
        if (distanceSinceHurt >= 40) {
            mPlayers[playerIndex].mInvulnerableTimer = 0;
        }
        return;
    }
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsActive == 0) {
            continue;
        }
        s32 sideDistance = (mPlayers[playerIndex].mPosX - mObstacles[i].mPosX) >> 12;
        s32 heightDistance = (mPlayers[playerIndex].mPosY - mObstacles[i].mPosY) >> 12;
        if (sideDistance > 15 || sideDistance < -15 || heightDistance > 32 || heightDistance < -24) {
            continue;
        }
        mPlayers[playerIndex].mState = PLAYER_STATE_HURT_IMAGES_THEN_FLY;
        mPlayers[playerIndex].mImageSequence = 2;
        mPlayers[playerIndex].mImageIndex = 0;
        mPlayers[playerIndex].mImageShownFrames = 0;
        mPlayers[playerIndex].mInvulnerableTimer = 128;
        mPlayers[playerIndex].mHurtY = mPlayers[playerIndex].mPosY;
        if (playerIndex == gOwnParticipantIndex) {
            mMicLevel = 0;
        }
        mPlayers[playerIndex].mVelocityY = 0;
        mPlayers[playerIndex].mMicLiftLevel = 0;
        s32 burstFollowerIndex = 0;
        if (sideDistance >= 4) {
            for (s32 j = 0; j < 2; j++) {
                if (mPlayers[playerIndex].mFollowerIsLive[j] != 0) {
                    burstFollowerIndex = j;
                    break;
                }
            }
        } else if (sideDistance <= -4) {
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

void ClimbScene::AdvanceObstacleProximitySound(s32 playerIndex) {
    s32 obstacleCount = 0;
    s32 nearestDistance;
    for (s32 i = 0; i < 24; i++) {
        if (mObstacles[i].mIsActive != 0) {
            if (obstacleCount == 0) {
                nearestDistance = mPlayers[playerIndex].mPosY - mObstacles[i].mPosY;
                obstacleCount++;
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

void ClimbScene::StartFallIfOneFollowerLive(s32 playerIndex) {
    s32 liveCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveCount++;
        }
    }
    if (liveCount != 1) {
        StartSound2(NCS_SE_VS_BAL_BURST);
        return;
    }
    StartSound2(NCS_SE_VS_BAL_BURST_LAST);
    mPlayers[playerIndex].mState = PLAYER_STATE_FALL_UNTIL_GROUND;
    mPlayers[playerIndex].mImageSequence = 3;
    mPlayers[playerIndex].mVelocityY = -4096;
    mIsScrollFrozen = 1;
    mEndTimer = 96;
}

s32 ClimbScene::ComputeFollowerTargetOffsetX(s32 playerIndex, s32 followerIndex) {
    s32 liveCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveCount++;
        }
    }
    s32 liveBefore = 0;
    for (s32 i = 0; i < liveCount; i++) {
        if (i == followerIndex) {
            break;
        }
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveBefore++;
        }
    }
    return gFollowerTargetXByCount[liveCount][liveBefore];
}

s32 ClimbScene::ComputeFollowerTargetOffsetY(s32 playerIndex, s32 followerIndex) {
    s32 liveCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveCount++;
        }
    }
    s32 liveBefore = 0;
    for (s32 i = 0; i < liveCount; i++) {
        if (i == followerIndex) {
            break;
        }
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            liveBefore++;
        }
    }
    return gFollowerTargetYByCount[liveCount][liveBefore];
}

void ClimbScene::SetupFollowersAndFlyImageSequence() {
    mPlayers[0].mMicStartStep = 0;
    for (s32 i = 0; i < 2; i++) {
        mPlayers[0].mFollowerState[i] = 0;
        mPlayers[0].mFollowerIsLive[i] = 1;
        mPlayers[0].mFollowerIsShown[i] = 1;
    }
    for (s32 i = 0; i < 2; i++) {
        mPlayers[0].mFollowerOffsetX[i] = 0;
        mPlayers[0].mFollowerOffsetY[i] = -65536;
        mPlayers[0].mFollowerAmplitudeX[i] = 0;
        mPlayers[0].mFollowerAmplitudeY[i] = 0;
        mPlayers[0].mFollowerPosX[i] = mPlayers[0].mPosX + mPlayers[0].mFollowerOffsetX[i];
        mPlayers[0].mFollowerPosY[i] = mPlayers[0].mPosY + mPlayers[0].mFollowerOffsetY[i];
        mPlayers[0].mFollowerOffsetSpeedPerCall[i] = 2816;
        mPlayers[0].mFollowerOffsetSpeedPerCall[i] = 3072;
    }
    mPlayers[0].mImageSequence = 1;
    mPlayers[0].mImageIndex = 0;
    mPlayers[0].mImageShownFrames = 0;
}

void ClimbScene::AdvanceFollowers(s32 playerIndex) {
    s32 notFollowingCount = 0;
    for (s32 i = 0; i < 2; i++) {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0 &&
            mPlayers[playerIndex].mFollowerState[i] != FOLLOWER_STATE_ADVANCE_OFFSETS) {
            notFollowingCount++;
        }
    }

    s32 micLevel = mMicLevel;
    if (micLevel != 0 && mPlayers[playerIndex].mMicStartStep == 1) {
        mPlayers[playerIndex].mMicStartStep++;
    }
    if (notFollowingCount == 0 && micLevel != 0 && mPlayers[playerIndex].mMicStartStep == 0) {
        mPlayers[playerIndex].mMicStartStep++;
    }
    s32 i;
    s32 notFollowingCountAfter = 0;
    i = 0;
    do {
        if (mPlayers[playerIndex].mFollowerIsLive[i] != 0) {
            (this->*gFollowerStateAdvanceFuncs[mPlayers[playerIndex].mFollowerState[i]])(playerIndex, i);
            AdvanceFollowerBurst(playerIndex, i);
            if (mPlayers[playerIndex].mFollowerState[i] != FOLLOWER_STATE_ADVANCE_OFFSETS) {
                notFollowingCountAfter = (s32) (notFollowingCountAfter + 1);
                notFollowingCountAfter = (u32) notFollowingCountAfter;
            }
        }
        i = i + 1;
    } while (i < 2);
    if (notFollowingCountAfter != 0) {
        return;
    }
    if (mPlayers[playerIndex].mMicStartStep != 0 && mPlayers[playerIndex].mMicLiftLevel == 0) {
        mPlayers[playerIndex].mMicStartStep = 0;
    }
}

void ClimbScene::AdvanceFollowerBurst(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] == 0) {
        return;
    }
    mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex]++;
    if (mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex] < 3) {
        return;
    }
    mPlayers[playerIndex].mFollowerBurstShownFrames[followerIndex] = 0;
    mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex]++;
    if (mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] < 4) {
        return;
    }
    mPlayers[playerIndex].mFollowerIsLive[followerIndex] = 0;
    mPlayers[playerIndex].mFollowerIsShown[followerIndex] = 0;
    mPlayers[playerIndex].mFollowerBurstImageIndex[followerIndex] = 0;
}

void ClimbScene::EnterFollowStateAtPlayer(s32 playerIndex, s32 followerIndex) {
    mPlayers[playerIndex].mFollowerState[followerIndex] = FOLLOWER_STATE_ADVANCE_OFFSETS;
    mPlayers[playerIndex].mFollowerPosX[followerIndex] =
        mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
    mPlayers[playerIndex].mFollowerPosY[followerIndex] =
        mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
}

void ClimbScene::EnterMicStateOrAdvanceOffsets(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mMicStartStep == 1) {
        s32 micLevel = mMicLevel;
        mPlayers[playerIndex].mFollowerState[followerIndex] = FOLLOWER_STATE_MIC_STATE_STEPS;
        mPlayers[playerIndex].mFollowerMicHoldTimer[followerIndex] = 0;
        mPlayers[playerIndex].mFollowerStep[followerIndex] = 0;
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
    s32 offsetXPixels = mPlayers[playerIndex].mFollowerOffsetX[followerIndex] >> 12;
    if (offsetXPixels > targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetX[followerIndex] -
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if (offsetXPixels < targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetX[followerIndex] +
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else {
        s32 amplitudeXPixels = mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] >> 12;
        mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] = (amplitudeXPixels * 3 >> 2) << 12;
        mPlayers[playerIndex].mIsFollowerAmplitudeXFlipped[followerIndex] ^= 1;
        if (mPlayers[playerIndex].mIsFollowerAmplitudeXFlipped[followerIndex] & 1) {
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
    s32 offsetYPixels = mPlayers[playerIndex].mFollowerOffsetY[followerIndex] >> 12;
    if (offsetYPixels > targetOffsetYPixels) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] -
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if (offsetYPixels < targetOffsetYPixels) {
        mPlayers[playerIndex].mFollowerOffsetY[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetY[followerIndex] +
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else {
        s32 amplitudeYPixels = mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] >> 12;
        mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] = (amplitudeYPixels * 3 >> 2) << 12;
        mPlayers[playerIndex].mIsFollowerAmplitudeYFlipped[followerIndex] ^= 1;
        if (mPlayers[playerIndex].mIsFollowerAmplitudeYFlipped[followerIndex] & 1) {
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

void ClimbScene::AdvanceMicStateSteps(s32 playerIndex, s32 followerIndex) {
    if (mPlayers[playerIndex].mFollowerStep[followerIndex] == 0) {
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
                ComputeFollowerTargetOffsetY(playerIndex, followerIndex) - (micLevelFirst >> 2) << 12;
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
            mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] * 3 >> 1;
        }
    } else if (mPlayers[playerIndex].mFollowerStep[followerIndex] == 1) {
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
                    ComputeFollowerTargetOffsetY(playerIndex, followerIndex) + (micLevelSecond << 1 >> 1) << 12;
                if (mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] >= -0x8000) {
                    mPlayers[playerIndex].mFollowerTargetOffsetY[followerIndex] = -0x8000;
                }
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                    ComputeFollowerTargetOffsetX(playerIndex, followerIndex) << 12;
                mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] =
                    mPlayers[playerIndex].mFollowerTargetOffsetX[followerIndex] >> 8;
            }
        }
    } else if (mPlayers[playerIndex].mFollowerStep[followerIndex] == 2) {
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
            mPlayers[playerIndex].mFollowerState[followerIndex] = FOLLOWER_STATE_ADVANCE_OFFSETS;
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex] = 768;
            mPlayers[playerIndex].mFollowerMicVelocityY[followerIndex] = 1024;
            s32 micLevelFourth = mPlayers[playerIndex].mFollowerMicLevel[followerIndex];
            s32 tableTargetOffsetXPixels = ComputeFollowerTargetOffsetX(playerIndex, followerIndex);
            if (tableTargetOffsetXPixels != 0) {
                mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] = micLevelFourth * 3 << 10;
                if (mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] >= 0xc000) {
                    mPlayers[playerIndex].mFollowerAmplitudeX[followerIndex] = 0xc000;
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
                if (mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] >= 0x10000) {
                    mPlayers[playerIndex].mFollowerAmplitudeY[followerIndex] = 0x10000;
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
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetX[followerIndex] -
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    } else if (offsetXPixels < targetOffsetXPixels) {
        mPlayers[playerIndex].mFollowerOffsetX[followerIndex] =
            mPlayers[playerIndex].mFollowerOffsetX[followerIndex] +
            mPlayers[playerIndex].mFollowerOffsetSpeedPerCall[followerIndex];
    }
    mPlayers[playerIndex].mFollowerPosX[followerIndex] =
        mPlayers[playerIndex].mPosX + mPlayers[playerIndex].mFollowerOffsetX[followerIndex];
    mPlayers[playerIndex].mFollowerPosY[followerIndex] =
        mPlayers[playerIndex].mPosY + mPlayers[playerIndex].mFollowerOffsetY[followerIndex];
}

void ClimbScene::ClearCountdown() {
    mIsCountdownActive = 0;
    mIsCountdownShown = 0;
}

void ClimbScene::StartCountdown() {
    mIsCountdownActive = 1;
    mIsCountdownShown = 1;
    mCountdownSecondsRemaining = 3;
    mCountdownSecondFrames = 0;
    StartSound(NCS_SE_SYS_START_COUNT_1);
}

void ClimbScene::AdvanceCountdown() {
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

void ClimbScene::DrawCountdown() {
    if (mIsCountdownActive == 0) {
        return;
    }
    DrawNumberWithMatrix(128, 96, mCountdownSecondsRemaining, 0, 0, 2048, 0);
}

void ClimbScene::ClearMarker() {
    mIsMarkerActive = 0;
    mIsMarkerShown = 0;
}

void ClimbScene::StartMarker() {
    mIsMarkerActive = 1;
    mIsMarkerShown = 1;
    mMarkerPosX = mPlayers[0].mPosX >> 12;
    mMarkerPosY = (mPlayers[0].mPosY >> 12) - 32;
    mMarkerFrames = 0;
    mMarkerToggleCount = 0;
}

void ClimbScene::AdvanceMarker() {
    if (mIsMarkerActive == 0) {
        return;
    }
    mMarkerPosY = (mPlayers[0].mPosY >> 12) - 32;
    mMarkerFrames++;
    if (mMarkerFrames < 32) {
        return;
    }
    mMarkerFrames = 0;
    mMarkerToggleCount++;
    if (mMarkerToggleCount & 1) {
        mIsMarkerShown = 0;
    } else {
        mIsMarkerShown = 1;
    }
    if (mMarkerToggleCount >= 6) {
        mIsMarkerActive = 0;
        mIsMarkerShown = 0;
    }
}

void ClimbScene::ClearObstacles() {
    for (s32 obstacleIndex = 0; obstacleIndex < 24; obstacleIndex++) {
        mObstacles[obstacleIndex].mIsActive = 0;
        mObstacles[obstacleIndex].mIsShown = 0;
    }
}

void ClimbScene::SetupRandomObstacles() {
    s32 rowTop = 224;
    s32 obstacleIndex = 0;
    mIsPrevRowOrbit = 0;
    do {
        mObstacles[obstacleIndex].mIsActive = 1;
        mObstacles[obstacleIndex].mIsShown = 1;
        mObstacles[obstacleIndex].mIsActive = 1;
        mObstacles[obstacleIndex].mIsShown = 1;
        if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) & 1) {
            mObstacles[obstacleIndex].mDirection = 0;
        } else {
            mObstacles[obstacleIndex].mDirection = 1;
        }
        s32 laneIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        mObstacles[obstacleIndex].mPosX = (laneIndex * 48 + 56) << 12;
        rowTop += 80;
        mObstacles[obstacleIndex].mPosY = rowTop << 12;
        u8 firstVariant = 0;
        if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) & 1) {
            firstVariant = 3;
        }
        mObstacles[obstacleIndex].mVariant = firstVariant;
        mObstacles[obstacleIndex].mImageIndex = 0;
        mObstacles[obstacleIndex].mState = OBSTACLE_STATE_TIMER_THEN_MOVE;
        mObstacles[obstacleIndex].mTimer = 0;
        mObstacles[obstacleIndex].mUnk_18 = 0;
        s32 orbitKindRandom = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15;
        if ((orbitKindRandom == 1 || orbitKindRandom == 3 || orbitKindRandom == 6) && mIsPrevRowOrbit == 0) {
            u32 orbitRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            mObstacles[obstacleIndex].mOrbitCenterX = 524288;
            mObstacles[obstacleIndex].mOrbitCenterY = rowTop << 12;
            mObstacles[obstacleIndex].mState = OBSTACLE_STATE_ORBIT;
            s32 startQuadrant = (orbitRandom >> 16 & 0x7fff) * 4 >> 15;
            mObstacles[obstacleIndex].mPosX =
                mObstacles[obstacleIndex].mOrbitCenterX + (gObstacleOrbitStartOffsetX[startQuadrant] << 12);
            mObstacles[obstacleIndex].mPosY =
                mObstacles[obstacleIndex].mOrbitCenterY + (gObstacleOrbitStartOffsetY[startQuadrant] << 12);
            mObstacles[obstacleIndex].mOrbitAngle = gObstacleOrbitStartAngles[startQuadrant];
            mObstacles[obstacleIndex].mState = OBSTACLE_STATE_ORBIT;
            mObstacles[obstacleIndex].mDirection = gObstacleOrbitStartDirections[startQuadrant];
            if (((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15) & 1) {
                mObstacles[obstacleIndex].mVariant = 1;
            } else {
                mObstacles[obstacleIndex].mVariant = 2;
            }
            mIsPrevRowOrbit++;
        } else {
            mIsPrevRowOrbit = 0;
        }
        u32 firstIndex = obstacleIndex;
        mObstacles[obstacleIndex + 1].mIsActive = 1;
        mObstacles[obstacleIndex + 1].mIsShown = 1;
        mObstacles[obstacleIndex + 1].mIsActive = 1;
        mObstacles[obstacleIndex + 1].mIsShown = 1;
        mObstacles[obstacleIndex + 1].mDirection = mObstacles[firstIndex].mDirection ^ 1;
        s32 laneStep = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15;
        mObstacles[obstacleIndex + 1].mPosX = ((laneIndex + laneStep + 1 & 3) * 48 + 56) << 12;
        mObstacles[obstacleIndex + 1].mPosY = rowTop << 12;
        mObstacles[obstacleIndex + 1].mVariant =
            (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        mObstacles[obstacleIndex + 1].mImageIndex = 0;
        mObstacles[obstacleIndex + 1].mState = OBSTACLE_STATE_TIMER_THEN_MOVE;
        mObstacles[obstacleIndex + 1].mTimer = 0;
        mObstacles[obstacleIndex + 1].mUnk_18 = 0;
        if (rowTop >= 640) {
            break;
        }
        obstacleIndex += 2;
    } while (1);
}

void ClimbScene::AdvanceObstacles() {
    for (s32 obstacleIndex = 0; obstacleIndex < 24; obstacleIndex++) {
        if (mObstacles[obstacleIndex].mIsActive != 0) {
            (this->*gObstacleStateAdvanceFuncs[mObstacles[obstacleIndex].mState])(obstacleIndex);
            AdvanceObstacleImageIndex(obstacleIndex);
        }
    }
}

void ClimbScene::DrawObstacles() {
    for (s32 obstacleIndex = 0; obstacleIndex < 24; obstacleIndex++) {
        if (mObstacles[obstacleIndex].mIsShown != 0) {
            DrawEntriesOnBoth(
                gObstacleEntryLists[mObstacles[obstacleIndex].mImageIndex + mObstacles[obstacleIndex].mDirection * 3 +
                                    mObstacles[obstacleIndex].mVariant * 6],
                mObstacles[obstacleIndex].mPosX >> 12,
                ((mObstacles[obstacleIndex].mPosY - mLayerScrolls[2].mScrollY) >> 12) - 224, -1, -1);
        }
    }
}

void ClimbScene::AdvanceTimerThenEnterMoveState(s32 obstacleIndex) {
    if (mObstacles[obstacleIndex].mTimer != 0) {
        mObstacles[obstacleIndex].mTimer--;
        return;
    }
    mObstacles[obstacleIndex].mState = OBSTACLE_STATE_MOVE_TO_SIDE_EDGE;
    mObstacles[obstacleIndex].mVelocityX = 0;
}

void ClimbScene::AdvanceMoveToSideEdge(s32 obstacleIndex) {
    s32 startPixels = mObstacles[obstacleIndex].mPosX >> 12;
    if (mObstacles[obstacleIndex].mDirection == 0) {
        if (startPixels < 48) {
            if (mObstacles[obstacleIndex].mVelocityX < -896) {
                mObstacles[obstacleIndex].mVelocityX += 16;
            }
            if (mObstacles[obstacleIndex].mVelocityX > -896) {
                mObstacles[obstacleIndex].mVelocityX -= 32;
            }
        } else if (mObstacles[obstacleIndex].mVelocityX > -3584) {
            mObstacles[obstacleIndex].mVelocityX -= 32;
        }
    } else if (startPixels >= 208) {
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
    s32 endPixels = mObstacles[obstacleIndex].mPosX >> 12;
    s32 edgeCount = 0;
    if (endPixels < 8) {
        mObstacles[obstacleIndex].mPosX = 32768;
        edgeCount++;
    }
    if (endPixels > 248) {
        mObstacles[obstacleIndex].mPosX = 1015808;
        edgeCount++;
    }
    if (edgeCount == 0) {
        return;
    }
    mObstacles[obstacleIndex].mState = OBSTACLE_STATE_TIMER_THEN_MOVE;
    mObstacles[obstacleIndex].mDirection ^= 1;
    mObstacles[obstacleIndex].mTimer =
        ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15) * 16;
}

void ClimbScene::AdvanceTimerFlippingDirection(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mDirectionFrames++;
    if (mObstacles[obstacleIndex].mDirectionFrames >= 32) {
        mObstacles[obstacleIndex].mDirection ^= 1;
        mObstacles[obstacleIndex].mDirectionFrames = 0;
    }
    if (mObstacles[obstacleIndex].mTimer != 0) {
        mObstacles[obstacleIndex].mTimer--;
    } else {
        mObstacles[obstacleIndex].mState = OBSTACLE_STATE_TIMER_THEN_MOVE;
    }
}

void ClimbScene::AdvanceOrbit(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mPosX =
        mObstacles[obstacleIndex].mOrbitCenterX +
        (s32) (((s64) FX_CosIdx(mObstacles[obstacleIndex].mOrbitAngle) * 458752 + 2048) >> 12);
    mObstacles[obstacleIndex].mPosY =
        mObstacles[obstacleIndex].mOrbitCenterY +
        ((s32) (((s64) FX_SinIdx(mObstacles[obstacleIndex].mOrbitAngle) * 458752 + 2048) >> 12) * 3 >>
         2);
    mObstacles[obstacleIndex].mOrbitAngle += 64;
    if (FX_CosIdx(mObstacles[obstacleIndex].mOrbitAngle) >= 0) {
        mObstacles[obstacleIndex].mDirection = 0;
    } else {
        mObstacles[obstacleIndex].mDirection = 1;
    }
}

void ClimbScene::AdvanceObstacleImageIndex(s32 obstacleIndex) {
    mObstacles[obstacleIndex].mImageShownFrames++;
    if (mObstacles[obstacleIndex].mImageShownFrames < 4) {
        return;
    }
    mObstacles[obstacleIndex].mImageShownFrames = 0;
    mObstacles[obstacleIndex].mImageIndex++;
    if (mObstacles[obstacleIndex].mImageIndex >= 3) {
        mObstacles[obstacleIndex].mImageIndex = 0;
    }
}

void ClimbScene::ClearTimeLimit() {
    mIsTimeLimitShown = 0;
    mIsTimeLimitActive = 0;
}

void ClimbScene::StartTimeLimit() {
    mIsTimeLimitShown = 1;
    mIsTimeLimitActive = 1;
    mTimeLimitFramesRemaining = 1200;
    mTimeLimitSecondsRemaining = 20;
    mTimeLimitSecondRemainder = 0;
    mTimeDisplayPosX = 524288;
    mTimeDisplayPosY = -851968;
    mTimeDisplayVelocityY = 8192;
}

void ClimbScene::AdvanceTimeLimit() {
    if (mIsTimeLimitActive == 0) {
        return;
    }
    if (mTimeLimitFramesRemaining != 0) {
        mTimeLimitFramesRemaining--;
        if (mTimeLimitFramesRemaining == 0) {
            mIsTimeLimitShown = 0;
            mIsTimeLimitActive = 0;
            mTimeLimitSecondRemainder = 0;
            mTimeLimitSecondsRemaining = 0;
        }
    }
    s32 secondsRemaining = mTimeLimitFramesRemaining / 60;
    s32 remainderFrames = mTimeLimitFramesRemaining % 60;
    if (secondsRemaining <= 10 && mTimeDisplayPosY < 65536) {
        mTimeDisplayPosY += mTimeDisplayVelocityY;
        if (mTimeDisplayVelocityY < 20480) {
            mTimeDisplayVelocityY += 512;
        }
    }
    if (secondsRemaining < 3) {
        if (remainderFrames % 15 == 0) {
            StartSound(NCS_SE_SYS_START_COUNT_1);
        }
    } else if (secondsRemaining <= 10) {
        if (remainderFrames % 30 == 0) {
            StartSound(NCS_SE_SYS_START_COUNT_1);
        }
    } else if (remainderFrames % 60 == 0) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    }
    mTimeLimitSecondsRemaining = secondsRemaining;
    mTimeLimitSecondRemainder = remainderFrames;
}

void ClimbScene::DrawTimeLimit() {
    if (mIsTimeLimitShown == 0) {
        return;
    }
    s32 horizontal = mTimeDisplayPosX >> 12;
    s32 vertical = mTimeDisplayPosY >> 12;
    DrawMatrixEntryOnBothAsIs(gOamSourceEntries[3], horizontal - 40, vertical, NULL);
    horizontal -= 8;
    if (mTimeLimitSecondsRemaining >= 10) {
        horizontal += 4;
    }
    DrawNumberUncapped(horizontal, vertical, mTimeLimitSecondsRemaining, -1, 0, 0, 0);
    horizontal += 16;
    if (mTimeLimitSecondsRemaining >= 10) {
        horizontal += 4;
    }
    DrawMatrixEntryOnBothAsIs(gOamSourceEntries[6], horizontal, vertical, NULL);
    s32 hundredthsOnes = mTimeLimitSecondRemainder * 100 / 60;
    s32 hundredthsTens = 0;
    while (hundredthsOnes >= 10) {
        hundredthsOnes -= 10;
        hundredthsTens++;
    }
    if (mTimeLimitSecondRemainder == 0) {
        hundredthsTens = 0;
        hundredthsOnes = 0;
    }
    DrawNumberUncapped(horizontal + 16, vertical, hundredthsTens, -1, 0, 0, 0);
    DrawNumberUncapped(horizontal + 32, vertical, hundredthsOnes, -1, 0, 0, 0);
    DrawMatrixEntryOnBothAsIs(gOamSourceEntries[7], horizontal + 44, vertical, NULL);
}

void ClimbScene::ClearDecors() {
    for (s32 decorIndex = 0; decorIndex < 3; decorIndex++) {
        mDecors[decorIndex].mIsActive = 0;
        mDecors[decorIndex].mIsShown = 0;
    }
}

void ClimbScene::SetupDecors() {
    for (s32 decorIndex = 0; decorIndex < 3; decorIndex++) {
        if (mDecors[decorIndex].mIsActive == 0) {
            mDecors[decorIndex].mIsActive = 1;
            mDecors[decorIndex].mIsShown = 1;
            mDecors[decorIndex].mPosX = gDecorPosX[decorIndex] << 12;
            mDecors[decorIndex].mPosY = 425984;
            mDecors[decorIndex].mUnk_12 = 0;
            mDecors[decorIndex].mAngle = 0;
            mDecors[decorIndex].mIsAngleDecreasing = 0;
        }
    }
}

void ClimbScene::AdvanceDecorAngles() {
    for (s32 decorIndex = 0; decorIndex < 3; decorIndex++) {
        if (mDecors[decorIndex].mIsAngleDecreasing != 0) {
            mDecors[decorIndex].mAngle -= 128;
            if ((s16) mDecors[decorIndex].mAngle <= -4096) {
                mDecors[decorIndex].mAngle = 61440;
                mDecors[decorIndex].mIsAngleDecreasing = 0;
            }
        } else {
            mDecors[decorIndex].mAngle += 128;
            if ((s16) mDecors[decorIndex].mAngle >= 4096) {
                mDecors[decorIndex].mAngle = 4096;
                mDecors[decorIndex].mIsAngleDecreasing++;
            }
        }
    }
}

void ClimbScene::DrawDecors() {
    if (mLayerScrolls[2].mScrollY >> 12 >= 160) {
        return;
    }
    for (s32 decorIndex = 0; decorIndex < 3; decorIndex++) {
        if (mDecors[decorIndex].mIsShown != 0) {
            AddOamEntriesWithScaleAndAngle(0, gDecorEntriesPointer, mDecors[decorIndex].mPosX >> 12,
                                           (mDecors[decorIndex].mPosY - mLayerScrolls[2].mScrollY) >> 12, -1, -1, 4096,
                                           4096, mDecors[decorIndex].mAngle, -1);
        }
    }
}

void ClimbScene::ClearMicPrompt() {
    mIsPromptActive = 0;
    mIsPromptBlinking = 0;
    mPromptImageIndex = 0;
}

void ClimbScene::StartMicPrompt() {
    mIsPromptActive = 1;
    mIsPromptBlinking = 0;
    mNoInputFrames = 90;
    OpenButton(27, 128, 96, 0, -1, 16);
    SetButtonShownByKind(27, mPromptImageIndex);
}

void ClimbScene::AdvanceMicPrompt() {
    if (mIsPromptActive == 0) {
        return;
    }
    if (mIsPromptBlinking == 0) {
        if (mMicLevel != 0) {
            mNoInputFrames = 0;
            return;
        }
        mNoInputFrames++;
        if (mNoInputFrames < 180) {
            return;
        }
        mNoInputFrames = 0;
        mIsPromptBlinking = 1;
        mPromptImageIndex = 1;
        mBlinkToggle = 1;
        mIsMicInputSeen = 0;
        SetButtonShownByKind(27, mPromptImageIndex);
        return;
    }
    mBlinkFrames++;
    if (mBlinkFrames >= 30) {
        mBlinkFrames = 0;
        mBlinkToggle ^= 1;
        mPromptImageIndex ^= 1;
        SetButtonShownByKind(27, mPromptImageIndex);
    }
    if (mMicLevel != 0) {
        mIsMicInputSeen = 1;
    }
    if (mIsMicInputSeen != 0 && mBlinkToggle == 0) {
        mIsPromptBlinking = 0;
        mPromptImageIndex = 0;
        SetButtonShownByKind(27, mPromptImageIndex);
    }
}
