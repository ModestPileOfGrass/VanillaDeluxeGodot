#include "ov129/multi_roamer_trap_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "ov129/entries_and_counters.h"
#include "main/common.h"
#include "main/byte_exchange.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_cycle_actor_frames.h"
#include "ov127/burst_entries_by_image_index.h"
#include "ov127/intro_image_entries.h"
#include "ov127/intro_actor_entries_by_image_index.h"
#include "ov127/roamer_entries_by_direction_and_image.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/multi_fall_out_scene.h"
#include "ov129/live_pool.h"
#include "ov129/multi_ribbon_character.h"
#include "ov129/multi_ribbon.h"
#include "autoload_2/vector.h"
#include "main/s16_point_xy.h"
#include "main/sub_screen_animation.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/touch_record.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "fixed12.h"
#include "timing.h"

static inline const s16 *GetSineTableEntryPtr(s32 i) {
    return &FX_SinCosTable_[i];
}

s32 gMultiRoamerTrapSceneArchiveSlots[3] = {0x19, 0x2c, 0x2f};
const s32 gMultiRoamerStartKindByPattern[5] = {0, 0, 0, 0, 0};
const u8 gMultiIntroActorStandImages[8] = {0, 1, 2, 3, 4, 3, 2, 1};
MultiRoamerTrapSceneVoidNoArgFn gMultiRoundStateAdvanceFuncs[5] = {
    &MultiRoamerTrapScene::AdvanceStartThenEnterIntro, &MultiRoamerTrapScene::AdvanceIntro,
    &MultiRoamerTrapScene::AdvanceDrawingAndCountdown, &MultiRoamerTrapScene::AdvanceNumberingThenEnterResult,
    &MultiRoamerTrapScene::AdvanceResultThenMessageOrRank};
const s32 gMultiRoamerCountByPattern[15] = {6, 0xa, 3, 0xc, 4, 0xa, 0x10, 4, 0x14, 5, 0xc, 0x14, 5, 0x18, 6};
const s32 gMultiRoamerSpeedKindByPattern[5] = {1, 3, 7, 1, 7};
KindTableRecord gMultiRoamerTrapSceneRecord = {
    {CreateMultiRoamerTrapScene, 0x173, 0x173}, 1, 0xb, gMultiRoamerTrapSceneArchiveSlots};
MultiRoamerTrapSceneIndexFn gMultiRoamerStateAdvanceFuncs[8] = {
    &MultiRoamerTrapScene::AdvanceSetupThenEnterMove,        &MultiRoamerTrapScene::AdvanceMoveUntilIntroEnds,
    &MultiRoamerTrapScene::AdvanceFadeThenEnterMoveAndTrap,  &MultiRoamerTrapScene::AdvanceMoveStopAndTrap,
    &MultiRoamerTrapScene::AdvanceMoveAndTrapUntilTimer,     &MultiRoamerTrapScene::AdvanceTimerThenAddBurstAndRemove,
    &MultiRoamerTrapScene::AdvanceFadeThenEnterReverseTimer, &MultiRoamerTrapScene::AdvanceTimerThenReverseAndFade};
s32 gMultiStampMask[8] = {0x111100, 0x1111110, 0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x1111110, 0x111100};
MultiRoamerTrapSceneIndexFn gMultiIntroActorStateAdvanceFuncs[5] = {
    &MultiRoamerTrapScene::AdvanceStartThenEnterMoveIn, &MultiRoamerTrapScene::AdvanceMoveInThenEnterPose,
    &MultiRoamerTrapScene::AdvanceStandThenEnterLower, &MultiRoamerTrapScene::AdvanceLowerThenRise,
    &MultiRoamerTrapScene::AdvanceTimerThenEndIntro};
const u8 gMultiIntroActorMoveImages[8] = {0, 1, 2, 3, 4, 3, 2, 1};
const s32 gExtraImageIndices[8] = {0, 1, 2, 3, 4, 3, 2, 1};
const u16 gMultiBlinkStepFrameCounts[8] = {0x18, 0x18, 8, 8, 4, 4, 4, 4};
MultiRoamerTrapSceneIndexFn gReflectingImageStateAdvanceFuncs[3] = {&MultiRoamerTrapScene::AdvanceStartThenEnterMove,
                                                                    &MultiRoamerTrapScene::AdvanceMoveAndReflect,
                                                                    &MultiRoamerTrapScene::AdvanceStopReflectingImage};
const s32 gMultiTrapPointOffsets[10] = {0, 0, -6, -6, -6, 6, 6, -6, 6, 6};

Process *CreateMultiRoamerTrapScene() {
    return new MultiRoamerTrapScene();
}

s32 MultiRoamerTrapScene::TryInitOnCreate() {
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1210;
    MIi_CpuClear16(0x5300, G2_GetBG2ScrPtr(), 0x800);
    gMainDispcntFlags = gMainDispcntFlags | 8;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x9310;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_NCL_BIN);
    GX_LoadBGPltt(fileData, 0x60, 0x1a0);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_ON_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0, 0x800);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_OFF_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0x800, 0x800);
    FreeBlockIfNotNull(fileData);
    void *objImageData = LoadFileToHeapAndStoreCache(FILE_VS_TERESA_D_2D_MGVS_TERESA_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_VS_TERESA_D_2D_MGVS_TERESA_NCL_BIN);
    UncompressToHalfwords(objImageData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 0x100);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x218;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    MIi_CpuClear16(0, G2S_GetBG0ScrPtr(), 0x800);
    ResetDrawingBg(0, 0, 0);
    MIi_CpuClear16(0x1111, G2S_GetBG0CharPtr(), 0x6000);
    gSubDispcntFlags = gSubDispcntFlags | 4;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x408;
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0x60, 0x1a0);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NSC_BIN);
    GXS_LoadBG2Scr(fileData, 0, 0x800);
    FreeBlockIfNotNull(fileData);
    UncompressToHalfwords(objImageData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteData, 0, 0x100);
    FreeBlockIfNotNull(objImageData);
    FreeBlockIfNotNull(objPaletteData);
    SetScreenGap(0x20);
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    mPenMarkers.ResetMarkers();
    mPenMarkers.SetFollowPen(-1);
    mRankRows.ResetAll();
    ResetRoundState();
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 0x270e) {
        mRoundIndex = 0x270e;
    }
    mPatternIndex = 0xff;
    ShowIntroImage();
    StartIntroActor();
    SetupRoamersForRound();
    ResetCountdown();
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_INTRO;
    return 1;
}

s32 MultiRoamerTrapScene::AdvanceOnExecute() {
    (this->*gMultiRoundStateAdvanceFuncs[mState])();
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPenMarkers.AdvanceFollowPensWrapper();
    mRankRows.AdvanceHandlerFunc();
    AdvanceMarkers();
    return 1;
}

s32 MultiRoamerTrapScene::DrawObject() {
    DrawReflectingImage();
    DrawOrderNumbers();
    DrawCountdown();
    mEntriesAndCounters.DrawEntriesAndCounters();
    mPenMarkers.DrawMarkers();
    DrawExtra();
    DrawMarkers();
    DrawBursts();
    DrawRoamers();
    DrawIntroActor();
    DrawIntroImage();
    return 1;
}

void MultiRoamerTrapScene::ResetForStartCode(s32 startCode) {
    ResetRoundState();
    StartIntroActor();
    ShowIntroImage();
    SetupRoamersForRound();
    MIi_CpuClear16(0x1111, G2S_GetBG0CharPtr(), 0x6000);
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_START;
    RemoveButtonsOfKind(0x2f);
}

void MultiRoamerTrapScene::func_v32() {
    RemoveButtonsOfKind(8);
}

void MultiRoamerTrapScene::StampLinePoint(s32 stampCenterColumn, s32 stampCenterRow, s32 colorIndex, s32 stampSize) {
    s32 pixelColumn;
    u8 *charBase;
    s32 pixelRow;
    u32 rowBits;
    u32 *rowPtr;
    s32 j;
    s32 bitShift;
    s32 i;
    s32 halfSize;
    halfSize = stampSize / 2;
    i = 0;
    for (; i < stampSize; i++) {
        for (j = 0; j < stampSize; j++) {
            if ((gMultiStampMask[i] & (1 << (j * 4))) != 0) {
                pixelColumn = stampCenterColumn - halfSize + j;
                pixelRow = stampCenterRow - halfSize + i;
                if (pixelColumn >= 0 && pixelColumn < 256 && pixelRow >= -0xc0 - gScreenGap && pixelRow >= 0 &&
                    pixelRow < 0xc0) {
                    charBase = SUB_BG0_CHAR_U8();
                    rowPtr = (u32 *) (charBase + (pixelColumn / 8 + (pixelRow / 8) * 32) * 32);
                    rowPtr += pixelRow & 7;
                    MIi_CpuCopy32(rowPtr, &rowBits, 4);
                    bitShift = (pixelColumn & 7) * 4;
                    rowBits = (rowBits & (0xffffffff ^ (15 << bitShift))) | (colorIndex << bitShift);
                    MIi_CpuCopy32(&rowBits, rowPtr, 4);
                }
            }
        }
    }
}

void MultiRoamerTrapScene::AdvanceStartThenEnterIntro() {
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_INTRO;
}

void MultiRoamerTrapScene::AdvanceIntro() {
    AdvanceIntroActor();
    NopIntro();
    AdvanceRoamers();
}

void MultiRoamerTrapScene::AdvanceDrawingAndCountdown() {
    AdvanceCountdown();
    AdvanceStrokeDrawing();
    AdvanceRoamers();
    EnableDrawingAfterFadeIn();
    AdvanceExtra();
    AdvanceReflectingImage();
    EnterNumberingIfTimeUpOrAllTrapped();
}

void MultiRoamerTrapScene::AdvanceNumberingThenEnterResult() {
    AdvanceReflectingImage();
    AdvanceStrokeDrawing();
    if (mTimer != 0) {
        mTimer--;
        if ((s16) mTimer > 0) {
            return;
        }
        if (mIsSuccess != 0) {
            AddOrderNumbersForTrapped();
            mStateCounter = 0x60;
            return;
        }
        AddOrderNumbersForTrapped();
        StartFreeRoamersLeaving();
        mStateCounter = 0x60;
        return;
    }
    AdvanceOrderNumbers();
    AdvanceRoamers();
    if (IsAnyOrderNumberBusy() != 0) {
        return;
    }
    if (mStateCounter != 0) {
        AdvanceBlink();
        mStateCounter--;
        if ((s16) mStateCounter > 0) {
            return;
        }
        mStateCounter = 0;
        SetOwnSyncBitWrapper(0);
        return;
    }
    if (DoesAllHaveSyncBitWrapper(0) == 0) {
        return;
    }
    ClearOwnSyncBitWrapper(0);
    ClearOrderNumbers();
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_RESULT;
    mTimer = 0x60;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0xe000;
    gSubDispcntFlags = gSubDispcntFlags & ~1;
    StartSound2(NCS_SE_MGS_THOJHO);
    if (mIsSuccess != 0) {
        StartSound2(NCS_SE_MGS_TDOWN);
    }
}

void MultiRoamerTrapScene::AdvanceResultThenMessageOrRank() {
    AdvanceReflectingImage();
    AdvanceRoamers();
    AdvanceBursts();
    if (mTimer != 0) {
        mTimer--;
        if ((s16) mTimer > 0) {
            return;
        }
        mTimer = 0;
        if (mSecondsRemaining != 0) {
            mRoundIndex++;
            if ((u32) mRoundIndex > 0x270e) {
                mRoundIndex = 0x270e;
            }
            StartLiveSceneState(4);
            return;
        }
        mRankRows.StartRanking();
        mEntriesAndCounters.StartOffsetMove(0x28000);
        ClearCountdown();
        mStateCounter = 0;
        return;
    }
    mStateCounter++;
    if (mStateCounter <= 32) {
        return;
    }
    if (mStateCounter >= 128) {
        mStateCounter = 128;
    }
    if (mIsRankMessageShown != 0) {
        return;
    }
    u8 ownIndex = gOwnParticipantIndex;
    if (mEntriesAndCounters.DoCounterValuesMatch()) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(ComputeCounterRankIfLive(ownIndex) + 13);
    }
    mIsRankMessageShown++;
}

void MultiRoamerTrapScene::ResetRoundState() {
    for (s32 i = 0; i < 24; i++) {
        mRoamers[i].mPosX = 0;
        mRoamers[i].mPosY = 0;
        mRoamers[i].mCounter = 0;
        mRoamers[i].mImageShownFrames = 0;
        mRoamers[i].mReverseTimer = 0;
        mRoamers[i].mIsActive = 0;
        mRoamers[i].mState = MULTI_ROAMER_STATE_SETUP_THEN_MOVE;
        mRoamers[i].mIsLeaving = 0;
        mRoamers[i].mIsVisible = 0;
        mRoamers[i].mPriority = 0;
        mRoamers[i].mIsTrapped = 0;
        mRoamers[i].mImageIndex = 0;
        mRoamers[i].mIsMovingRight = 0;
        mRoamers[i].mFadeLevel = 0;
    }
    for (s32 i = 0; i < 24; i++) {
        mMarkers[i].mPosX = 0;
        mMarkers[i].mPosY = 0;
        mMarkers[i].mTimer = 0;
        mMarkers[i].mIsActive = 0;
        mMarkers[i].mIsVisible = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        mBursts[i].mIsActive = 0;
        mBursts[i].mIsVisible = 0;
    }
    mTouchPosX = 0;
    mTouchPosY = 0;
    mPrevTouchPosX = 0;
    mPrevTouchPosY = 0;
    mTimer = 0;
    mStateCounter = 0;
    mIsTouching = 0;
    mIsSuccess = 0;
    mIsDrawingEnabled = 0;
    mTrappedCount = 0;
    ClearIntroActor();
    HideIntroImage();
    mBlinkFrames = 0;
    mBlinkStep = 0;
    mPlayingStrokeSoundId = 0;
    mFirstTrappedIndex = 0xff;
    mIsDrawingStopped = 0;
    mIsRankMessageShown = 0;
    SetByte(mUnk_290.mReservedByteIndex, 0);
    SetFourBytes(mTrappedMasks.mReservedByteIndex, 0);
    ClearCountdown();
    mPenMarkers.ClearPositionsAndFlagsWrapper();
    ClearReflectingImage();
    ClearExtra();
}

void MultiRoamerTrapScene::RefreshTouch() {
    u8 ownIndex = gOwnParticipantIndex;
    if (gTouchRecords[ownIndex].mDown != 0) {
        if (mIsTouching == 0) {
            mTouchPosX = gTouchRecords[gTouchRecordIndex].mX;
            mTouchPosY = gTouchRecords[gTouchRecordIndex].mY;
            mPrevTouchPosX = mTouchPosX;
            mPrevTouchPosY = mTouchPosY;
            mIsTouching++;
        }
    }
    if (gTouchRecords[ownIndex].mDown == 0) {
        mIsTouching = 0;
    }
    if (mIsTouching == 0) {
        return;
    }
    mTouchPosX = gTouchRecords[gTouchRecordIndex].mX;
    mTouchPosY = gTouchRecords[gTouchRecordIndex].mY;
}

inline MultiRoamerTrapScene::MultiRoamerTrapScene() {}

void MultiRoamerTrapScene::AdvanceStrokeDrawing() {
    if (mIsDrawingEnabled == 0) {
        return;
    }
    if (mIsDrawingStopped != 0) {
        return;
    }
    BOOL isShortSegment = FALSE;
    RefreshTouch();
    if (mIsTouching != 0) {
        if ((mTouchPosX - mPrevTouchPosX) * (mTouchPosX - mPrevTouchPosX) +
                (mTouchPosY - mPrevTouchPosY) * (mTouchPosY - mPrevTouchPosY) <=
            9) {
            isShortSegment = TRUE;
        }
        if (isShortSegment == 0) {
            DrawLine(mPrevTouchPosX, mPrevTouchPosY, mTouchPosX, mTouchPosY, 0, 8);
            mPlayingStrokeSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingStrokeSoundId, 1, 0x17b, 4, 0, 0,
                                                                      ComputeSoundPanFromFixedX(mTouchPosX << 12), 0);
        }
    }
    if (isShortSegment == 0) {
        mPrevTouchPosX = mTouchPosX;
        mPrevTouchPosY = mTouchPosY;
    }
}

void MultiRoamerTrapScene::SetupRoamersForRound() {
    s32 patternIndex = mRoundIndex;
    if (patternIndex >= 5) {
        patternIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 5 >> 15;
        if (patternIndex == mPatternIndex) {
            patternIndex += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) + 1;
            if (patternIndex >= 5) {
                patternIndex -= 5;
            }
        }
    }
    mPatternIndex = patternIndex;
    s32 playerCountOffset = 0;
    if (gPresentParticipantCount == 3) {
        playerCountOffset = 5;
    } else if (gPresentParticipantCount == 4) {
        playerCountOffset = 10;
    }
    s32 roamerCount = gMultiRoamerCountByPattern[patternIndex + playerCountOffset];
    mRoamerCount = roamerCount;
    u32 startAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 16 >> 15 << 28) >> 16;
    s32 fanCenterColumn = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 << 3) + 0x60 << 12;
    u32 fanCenterRow = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 << 3) + 0x60 << 12;
    s32 roamerIndex = 0;
    if (roamerCount <= 0) {
        return;
    }
    s32 startKind = gMultiRoamerStartKindByPattern[patternIndex];
    s32 speedKind = gMultiRoamerSpeedKindByPattern[patternIndex];
    do {
        if (startKind == 0) {
            mRoamers[roamerIndex].mPosX = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 15 >> 15 << 4) + 16 << 12;
            mRoamers[roamerIndex].mPosY = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 11 >> 15 << 4) + 16 << 12;
            mRoamers[roamerIndex].mAngle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 32 >> 15 << 11;
        } else {
            mRoamers[roamerIndex].mPosX = fanCenterColumn;
            mRoamers[roamerIndex].mPosY = fanCenterRow;
            mRoamers[roamerIndex].mAngle = 0x10000 / roamerCount * roamerIndex + startAngle;
        }
        mRoamers[roamerIndex].mSpeedKind = (s32) speedKind;
        mRoamers[roamerIndex].mCounter = 0;
        mRoamers[roamerIndex].mImageShownFrames = 0;
        mRoamers[roamerIndex].mReverseTimer = 0;
        mRoamers[roamerIndex].mSoundTimer = 0;
        mRoamers[roamerIndex].mIsActive = 1;
        mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_SETUP_THEN_MOVE;
        mRoamers[roamerIndex].mIsLeaving = 0;
        mRoamers[roamerIndex].mPriority = 0;
        mRoamers[roamerIndex].mIsTrapped = 0;
        mRoamers[roamerIndex].mImageIndex = 0;
        if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
            mRoamers[roamerIndex].mIsMovingRight = 1;
        } else {
            mRoamers[roamerIndex].mIsMovingRight = 0;
        }
        roamerIndex++;
    } while (roamerIndex < roamerCount);
}

void MultiRoamerTrapScene::AdvanceRoamers() {
    for (s32 i = 0; i < 24; i++) {
        if (mRoamers[i].mIsActive != 0) {
            (this->*gMultiRoamerStateAdvanceFuncs[mRoamers[i].mState])(i);
            AdvanceRoamerImage(i);
        }
    }
}

void MultiRoamerTrapScene::AdvanceRoamerImage(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mState >= MULTI_ROAMER_STATE_FADE_THEN_REVERSE) {
        return;
    }
    mRoamers[roamerIndex].mImageShownFrames++;
    if (mRoamers[roamerIndex].mImageShownFrames < 15) {
        return;
    }
    mRoamers[roamerIndex].mImageShownFrames = 0;
    mRoamers[roamerIndex].mImageIndex++;
    if (mRoamers[roamerIndex].mImageIndex >= 3) {
        mRoamers[roamerIndex].mImageIndex = 0;
    }
}

void MultiRoamerTrapScene::AdvanceSetupThenEnterMove(s32 roamerIndex) {
    mRoamers[roamerIndex].mIsVisible = 1;
    mRoamers[roamerIndex].mCounter = 0x60;
    mRoamers[roamerIndex].mIsLeaving = 0;
    mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS;
    mRoamers[roamerIndex].mSpeed = 0xc00;
    if (mRoamers[roamerIndex].mSpeedKind == 0) {
        return;
    }
    if (mRoamers[roamerIndex].mSpeedKind == MULTI_ROAMER_SPEED_KIND_SUBTRACT_SPEED) {
        mRoamers[roamerIndex].mSpeed -= 0x200;
    } else {
        mRoamers[roamerIndex].mSpeed += (mRoamers[roamerIndex].mSpeedKind - 1) << 9;
    }
}

void MultiRoamerTrapScene::AdvanceMoveUntilIntroEnds(s32 roamerIndex) {
    mRoamers[roamerIndex].mCounter = 0;
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
}

void MultiRoamerTrapScene::EnterFadeForMovingRoamers() {
    for (s32 i = 0; i < 24; i++) {
        if (mRoamers[i].mIsActive != 0 && mRoamers[i].mState == MULTI_ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS) {
            mRoamers[i].mState = MULTI_ROAMER_STATE_FADE_THEN_MOVE_TRAP;
        }
    }
}

void MultiRoamerTrapScene::MoveAlongAngle(s32 roamerIndex) {
    s16 cosine = *GetSineTableEntryPtr((mRoamers[roamerIndex].mAngle >> 4) * 2 + 1);
    mRoamers[roamerIndex].mPosX += MUL_FIXED12_ROUNDED(cosine, mRoamers[roamerIndex].mSpeed);
    s16 sine = FX_SinIdx(mRoamers[roamerIndex].mAngle);
    mRoamers[roamerIndex].mPosY += MUL_FIXED12_ROUNDED(sine, mRoamers[roamerIndex].mSpeed);
}

void MultiRoamerTrapScene::ReflectAtWalls(s32 roamerIndex) {
    s32 pixelColumn = mRoamers[roamerIndex].mPosX >> 12;
    s32 pixelRow = mRoamers[roamerIndex].mPosY >> 12;
    if (pixelColumn + 8 > 254) {
        mRoamers[roamerIndex].mAngle = 0x8000 - mRoamers[roamerIndex].mAngle;
        mRoamers[roamerIndex].mPosX = 0xf6000;
    } else if (pixelColumn - 8 < 2) {
        mRoamers[roamerIndex].mAngle = 0x8000 - mRoamers[roamerIndex].mAngle;
        mRoamers[roamerIndex].mPosX = 0xa000;
    }
    if (pixelRow + 8 > 190) {
        mRoamers[roamerIndex].mAngle = -mRoamers[roamerIndex].mAngle;
        mRoamers[roamerIndex].mPosY = 0xb6000;
    } else if (pixelRow - 8 < 2) {
        mRoamers[roamerIndex].mAngle = -mRoamers[roamerIndex].mAngle;
        mRoamers[roamerIndex].mPosY = 0xa000;
    }
}

void MultiRoamerTrapScene::AdvanceFadeThenEnterMoveAndTrap(s32 roamerIndex) {
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_SinCosTable_[((mRoamers[roamerIndex].mAngle >> 4) << 1) + 1] >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    mRoamers[roamerIndex].mCounter++;
    if (mRoamers[roamerIndex].mCounter < MULTI_ROAMER_FADE_STEP_FRAMES) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel++;
    mRoamers[roamerIndex].mCounter = 0;
    if (roamerIndex == 0) {
        G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 0, 1, 16 - mRoamers[roamerIndex].mFadeLevel, 16);
    }
    if (mRoamers[roamerIndex].mFadeLevel < MULTI_ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel = 0;
    mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_MOVE_STOP_AND_TRAP;
    mRoamers[roamerIndex].mPriority = 1;
}

void MultiRoamerTrapScene::AdvanceMoveStopAndTrap(s32 roamerIndex) {
    MoveAndReflectIfSpeedKindNonZero(roamerIndex);
    ClearSpeedIfStrokeNear(roamerIndex);
    TrapIfSharedOrStrokeAtPoints(roamerIndex);
    if (FX_SinCosTable_[((mRoamers[roamerIndex].mAngle >> 4) << 1) + 1] >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
}

void MultiRoamerTrapScene::AdvanceMoveAndTrapUntilTimer(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mCounter != 0) {
        mRoamers[roamerIndex].mCounter--;
        if ((s16) mRoamers[roamerIndex].mCounter <= 0) {
            mRoamers[roamerIndex].mCounter = 0;
            mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_MOVE_STOP_AND_TRAP;
            return;
        }
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_SinCosTable_[((mRoamers[roamerIndex].mAngle >> 4) << 1) + 1] >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    TrapIfSharedOrStrokeAtPoints(roamerIndex);
}

void MultiRoamerTrapScene::AdvanceTimerThenAddBurstAndRemove(s32 roamerIndex) {
    if (mState != MULTI_ROAMER_TRAP_SCENE_STATE_RESULT) {
        return;
    }
    if (mRoamers[roamerIndex].mCounter != 0) {
        mRoamers[roamerIndex].mCounter--;
        return;
    }
    AddBurst(roamerIndex);
    mRoamers[roamerIndex].mIsVisible = 0;
    mRoamers[roamerIndex].mIsActive = 0;
    if (mFirstTrappedIndex == roamerIndex) {
        StartSound2(NCS_SE_MGS_KIERU);
    }
}

void MultiRoamerTrapScene::AdvanceFadeThenEnterReverseTimer(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mSoundTimer != 0) {
        mRoamers[roamerIndex].mSoundTimer--;
        if (mRoamers[roamerIndex].mSoundTimer == 0 && mRoamers[roamerIndex].mIsSoundRoamer != 0) {
            StartSound2(NCS_SE_MGS_TFLYING);
        }
    }
    mRoamers[roamerIndex].mImageShownFrames++;
    if (mRoamers[roamerIndex].mImageShownFrames >= 15) {
        mRoamers[roamerIndex].mImageShownFrames = 0;
        mRoamers[roamerIndex].mImageIndex++;
        if (mRoamers[roamerIndex].mImageIndex >= 6) {
            mRoamers[roamerIndex].mImageIndex = 3;
        }
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_SinCosTable_[((mRoamers[roamerIndex].mAngle >> 4) << 1) + 1] >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    if (mRoamers[roamerIndex].mFadeLevel >= MULTI_ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mCounter++;
    if (mRoamers[roamerIndex].mCounter < MULTI_ROAMER_FADE_STEP_FRAMES) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel++;
    mRoamers[roamerIndex].mPriority = 0;
    mRoamers[roamerIndex].mCounter = 0;
    if (roamerIndex == mBlendRoamerIndex) {
        G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 0, 1, mRoamers[roamerIndex].mFadeLevel, 16);
    }
    if (mRoamers[roamerIndex].mFadeLevel < MULTI_ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mReverseTimer = 0x80;
    mRoamers[roamerIndex].mCounter = 0;
    mRoamers[roamerIndex].mFadeLevel = 0;
    mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_REVERSE_AND_FADE;
}

void MultiRoamerTrapScene::AdvanceTimerThenReverseAndFade(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mSoundTimer != 0) {
        mRoamers[roamerIndex].mSoundTimer--;
        if (mRoamers[roamerIndex].mSoundTimer == 0) {
            StartSound2(NCS_SE_MGS_TFLYING);
        }
    }
    if (mRoamers[roamerIndex].mImageIndex != 6) {
        mRoamers[roamerIndex].mImageShownFrames++;
        if (mRoamers[roamerIndex].mImageShownFrames >= 15) {
            mRoamers[roamerIndex].mImageShownFrames = 0;
            mRoamers[roamerIndex].mImageIndex++;
            if (mRoamers[roamerIndex].mImageIndex >= 6) {
                mRoamers[roamerIndex].mImageIndex = 3;
            }
        }
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_SinCosTable_[((mRoamers[roamerIndex].mAngle >> 4) << 1) + 1] >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    if (mRoamers[roamerIndex].mReverseTimer != 0) {
        mRoamers[roamerIndex].mReverseTimer--;
        if (mRoamers[roamerIndex].mReverseTimer != 0) {
            return;
        }
        mRoamers[roamerIndex].mAngle = mRoamers[roamerIndex].mAngle + 0x8000;
        mRoamers[roamerIndex].mImageIndex = 6;
        if (mRoamers[roamerIndex].mIsSoundRoamer != 0) {
            StartSound2(NCS_SE_MGS_TDISAP);
        }
        return;
    }
    mRoamers[roamerIndex].mCounter++;
    if (mRoamers[roamerIndex].mCounter < MULTI_ROAMER_FADE_STEP_FRAMES) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel++;
    mRoamers[roamerIndex].mCounter = 0;
    if (roamerIndex == mBlendRoamerIndex) {
        G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 0, 4, 16 - mRoamers[roamerIndex].mFadeLevel, 16);
    }
    if (mRoamers[roamerIndex].mFadeLevel >= MULTI_ROAMER_FADE_LEVEL_MAX) {
        mRoamers[roamerIndex].mIsActive = 0;
        mRoamers[roamerIndex].mIsVisible = 0;
    }
}

void MultiRoamerTrapScene::MoveAndReflectIfSpeedKindNonZero(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mSpeedKind == 0) {
        return;
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
}

void MultiRoamerTrapScene::ClearSpeedIfStrokeNear(s32 roamerIndex) {
    s32 pixelColumn;
    s32 pixelRow;
    s32 strokeCount = 0;
    s32 boxRow = 0;
    s32 boxColumn;
    for (; boxRow < 8; boxRow++) {
        for (boxColumn = 0; boxColumn < 8; boxColumn++) {
            pixelColumn = boxColumn + ((mRoamers[roamerIndex].mPosX >> 12) - 4);
            pixelRow = boxRow + ((mRoamers[roamerIndex].mPosY >> 12) - 4);
            s32 *tilePtr = (s32 *) (SUB_BG0_CHAR_U8() + ((pixelColumn >> 3) + (pixelRow >> 3 << 5) << 5));
            if ((tilePtr[pixelRow & 7] >> ((pixelColumn & 7) << 2) & 15) == 0) {
                strokeCount++;
            }
        }
    }

    if (strokeCount == 0) {
        return;
    }
    if (mRoamers[roamerIndex].mSpeedKind != 0) {
        mRoamers[roamerIndex].mSpeed = 0;
    }
}

void MultiRoamerTrapScene::TrapIfSharedOrStrokeAtPoints(s32 roamerIndex) {
    s32 playerRank;
    if (mRoamers[roamerIndex].mIsTrapped != 0) {
        return;
    }
    s32 roamerBit = 1 << roamerIndex;
    for (playerRank = 0; playerRank < 4; playerRank++) {
        s32 playerIndex = GetPlayerInOrder(playerRank);
        u32 trappedMask = GetParticipantFourBytes(playerIndex, mTrappedMasks.mReservedByteIndex);
        if ((trappedMask & roamerBit) != 0) {
            mRoamers[roamerIndex].mIsTrapped = 1;
            mRoamers[roamerIndex].mPriority = 0;
            mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_ADD_BURST_AND_REMOVE;
            mRoamers[roamerIndex].mTrapOrder = mTrappedCount;
            mRoamers[roamerIndex].mCounter = 0x40;
            mRoamers[roamerIndex].mTrapperIndex = playerIndex;
            mTrappedCount++;
            if (gOwnParticipantIndex == playerIndex) {
                AddMarker(roamerIndex);
            }
            StartSoundWithPanFromFixedX(NCS_SE_MGS_TFOUND, mRoamers[roamerIndex].mPosX);
            if (mFirstTrappedIndex == 0xff) {
                mFirstTrappedIndex = roamerIndex;
            }
            return;
        }
    }
    s32 pixelColumn;
    s32 pixelRow;
    s32 strokePointCount = 0;
    s32 centerStrokeCount = 0;
    for (s32 pointIndex = 0; pointIndex < 5; pointIndex++) {
        pixelColumn = (mRoamers[roamerIndex].mPosX >> 12) - gMultiTrapPointOffsets[pointIndex * 2];
        pixelRow = (mRoamers[roamerIndex].mPosY >> 12) - gMultiTrapPointOffsets[pointIndex * 2 + 1];
        s32 *tilePtr = (s32 *) (SUB_BG0_CHAR_U8() + (((pixelColumn >> 3) + ((pixelRow >> 3) << 5)) << 5));
        if (((tilePtr[pixelRow & 7] >> ((pixelColumn & 7) << 2)) & 15) == 0) {
            strokePointCount++;
            if (pointIndex == 0) {
                centerStrokeCount++;
            }
        }
    }
    if (strokePointCount < 2) {
        return;
    }
    if (centerStrokeCount == 0) {
        return;
    }
    u32 ownMask = GetParticipantFourBytes(gOwnParticipantIndex, mTrappedMasks.mReservedByteIndex);
    ownMask = roamerBit | ownMask;
    SetFourBytes(mTrappedMasks.mReservedByteIndex, ownMask);
}

void MultiRoamerTrapScene::StartFreeRoamersLeaving() {
    s32 leavingCount = 0;
    for (s32 roamerIndex = 0; roamerIndex < 24; roamerIndex++) {
        if (mRoamers[roamerIndex].mIsActive != 0 &&
            (mRoamers[roamerIndex].mState == MULTI_ROAMER_STATE_MOVE_STOP_AND_TRAP ||
             mRoamers[roamerIndex].mState == MULTI_ROAMER_STATE_MOVE_TRAP_UNTIL_TIMER)) {
            mRoamers[roamerIndex].mState = MULTI_ROAMER_STATE_FADE_THEN_REVERSE;
            mRoamers[roamerIndex].mCounter = 0;
            mRoamers[roamerIndex].mFadeLevel = 0;
            mRoamers[roamerIndex].mIsLeaving = 1;
            mRoamers[roamerIndex].mImageIndex = 3;
            mRoamers[roamerIndex].mIsSoundRoamer = 0;
            mBlendRoamerIndex = roamerIndex;
            mRoamers[roamerIndex].mSoundTimer = 1;
            leavingCount++;
        }
    }
    if (leavingCount != 0) {
        mRoamers[mBlendRoamerIndex].mIsSoundRoamer = 1;
        return;
    }
    mRoamers[mBlendRoamerIndex].mIsSoundRoamer = 0;
}

void MultiRoamerTrapScene::DrawRoamers() {
    for (s32 roamerIndex = 0; roamerIndex < 24; roamerIndex++) {
        if (mRoamers[roamerIndex].mIsVisible != 0) {
            u32 drawArgument;
            s32 pixelRow;
            OamSourceEntry *imagePtr;
            s32 blendFlag;
            u32 ownIndex;
            s32 trapperIndex;
            s32 imageTableIndex;
            u32 tableOffset;
            s32 pixelColumn;
            imageTableIndex = mRoamers[roamerIndex].mIsMovingRight * 7 + mRoamers[roamerIndex].mImageIndex;
            imagePtr = gRoamerEntriesByDirectionAndImage[imageTableIndex];
            tableOffset = imageTableIndex * 4;
            pixelColumn = mRoamers[roamerIndex].mPosX >> 12;
            pixelRow = mRoamers[roamerIndex].mPosY >> 12;
            blendFlag = -1;
            if (mRoamers[roamerIndex].mFadeLevel != 0) {
                blendFlag = 1;
            }
            trapperIndex = mRoamers[roamerIndex].mTrapperIndex;
            ownIndex = gOwnParticipantIndex;
            drawArgument = mRoamers[roamerIndex].mPriority;
            if (trapperIndex != ownIndex && mState == MULTI_ROAMER_TRAP_SCENE_STATE_DRAWING) {
                if (mRoamers[roamerIndex].mState == MULTI_ROAMER_STATE_ADD_BURST_AND_REMOVE) {
                    imagePtr = *(OamSourceEntry **) ((u32) gRoamerBurstImages + tableOffset);
                }
            }
            AddOamEntriesWithScaleAndAngle(1, imagePtr, pixelColumn, pixelRow, -1, drawArgument, 0x1000, 0x1000, 0,
                                           blendFlag);
        }
    }
}

void MultiRoamerTrapScene::EnterNumberingIfTimeUpOrAllTrapped() {
    if (mSecondsRemaining == 0 && mIsDrawingEnabled != 0) {
        mIsSuccess = 0;
        mState = MULTI_ROAMER_TRAP_SCENE_STATE_NUMBERING;
        mTimer = 0x60;
        mIsDrawingStopped = 1;
        StopReflectingImageAndExtra();
        gMainDispcntFlags &= ~4;
        SetMainBg3Scroll(0, 0x100);
        SetLowMusicTargetBigStepFlagOn();
        return;
    }
    s32 hasFreeRoamer = 0;
    s32 roamerIndex = 0;
    u8 isActive;
    s32 trappedCounts[4];
    trappedCounts[3] = 0;
    trappedCounts[2] = 0;
    trappedCounts[1] = 0;
    trappedCounts[0] = 0;
    for (; roamerIndex < 24; roamerIndex++) {
        isActive = mRoamers[roamerIndex].mIsActive;
        isActive = (u8) isActive;
        if (isActive != 0) {
            trappedCounts[mRoamers[roamerIndex].mTrapperIndex]++;
        }
        if (isActive != 0 && mRoamers[roamerIndex].mIsTrapped == 0) {
            hasFreeRoamer++;
            break;
        }
    }

    if (hasFreeRoamer != 0) {
        return;
    }
    s32 highestCount = trappedCounts[0];
    for (s32 playerIndex = 1; playerIndex < 4; playerIndex++) {
        if (trappedCounts[playerIndex] > highestCount) {
            highestCount = trappedCounts[playerIndex];
        }
    }

    if (trappedCounts[gOwnParticipantIndex] >= highestCount) {
        mIsSuccess = 1;
    } else {
        mIsSuccess = 0;
        mIsDrawingStopped = 1;
    }
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_NUMBERING;
    mTimer = 0x60;
    StopReflectingImageAndExtra();
    gMainDispcntFlags &= ~4;
    SetMainBg3Scroll(0, 0x100);
}

void MultiRoamerTrapScene::EnableDrawingAfterFadeIn() {
    if (mIsDrawingEnabled != 0) {
        return;
    }
    s32 hasEarlyStateRoamer = 0;
    for (s32 roamerIndex = 0; roamerIndex < 24; roamerIndex++) {
        if (mRoamers[roamerIndex].mIsActive != 0 &&
            mRoamers[roamerIndex].mState <= MULTI_ROAMER_STATE_FADE_THEN_MOVE_TRAP) {
            hasEarlyStateRoamer++;
            break;
        }
    }
    if (hasEarlyStateRoamer != 0) {
        return;
    }
    RemoveButtonsOfKind(13);
    StartCountdown();
    mIsDrawingEnabled++;
}

void MultiRoamerTrapScene::AddMarker(s32 roamerIndex) {
    for (s32 markerIndex = 0; markerIndex < 24; markerIndex++) {
        if (mMarkers[markerIndex].mIsActive == 0) {
            mMarkers[markerIndex].mIsActive = 1;
            mMarkers[markerIndex].mIsVisible = 1;
            mMarkers[markerIndex].mPosX = mRoamers[roamerIndex].mPosX;
            mMarkers[markerIndex].mPosY = mRoamers[roamerIndex].mPosY - 0x18000;
            mMarkers[markerIndex].mTimer = 0x60;
            return;
        }
    }
}

void MultiRoamerTrapScene::AdvanceMarkers() {
    for (s32 markerIndex = 0; markerIndex < 24; markerIndex++) {
        if (mMarkers[markerIndex].mIsActive != 0) {
            if (mMarkers[markerIndex].mTimer != 0) {
                mMarkers[markerIndex].mTimer--;
                if ((s32) mMarkers[markerIndex].mTimer < 0) {
                    mMarkers[markerIndex].mTimer = 0;
                }
            } else {
                mMarkers[markerIndex].mIsActive = 0;
                mMarkers[markerIndex].mIsVisible = 0;
            }
        }
    }
}

void MultiRoamerTrapScene::DrawMarkers() {
    s32 pixelColumn;
    for (s32 markerIndex = 0; markerIndex < 24; markerIndex++) {
        if (mMarkers[markerIndex].mIsVisible != 0) {
            s32 pixelRow = mMarkers[markerIndex].mPosY;
            s32 horizontalPos = mMarkers[markerIndex].mPosX;
            pixelRow >>= 12;
            if (pixelRow <= 8) {
                pixelRow = 8;
            }
            pixelColumn = horizontalPos >> 12;
            if (pixelRow >= 184) {
                pixelRow = 184;
            }
            DrawEntriesOnLower(gRoamerTrapMarkerEntriesPointer, pixelColumn, pixelRow, -1, -1);
        }
    }
}

void MultiRoamerTrapScene::AddBurst(s32 roamerIndex) {
    for (s32 burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mBursts[burstIndex].mIsActive == 0) {
            mBursts[burstIndex].mPosX = mRoamers[roamerIndex].mPosX;
            mBursts[burstIndex].mPosY = mRoamers[roamerIndex].mPosY;
            mBursts[burstIndex].mImageShownFrames = 0;
            mBursts[burstIndex].mImageIndex = 0;
            mBursts[burstIndex].mIsActive = 1;
            mBursts[burstIndex].mIsVisible = 1;
            return;
        }
    }
}

void MultiRoamerTrapScene::AdvanceBursts() {
    for (s32 burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mBursts[burstIndex].mIsActive != 0) {
            mBursts[burstIndex].mImageShownFrames++;
            if (mBursts[burstIndex].mImageShownFrames >= 4) {
                mBursts[burstIndex].mImageShownFrames = 0;
                mBursts[burstIndex].mImageIndex++;
                if (mBursts[burstIndex].mImageIndex >= 5) {
                    mBursts[burstIndex].mImageIndex = 0;
                    mBursts[burstIndex].mIsVisible = 0;
                    mBursts[burstIndex].mIsActive = 0;
                }
            }
        }
    }
}

void MultiRoamerTrapScene::DrawBursts() {
    for (s32 burstIndex = 0; burstIndex < 16; burstIndex++) {
        if (mBursts[burstIndex].mIsVisible != 0) {
            DrawEntriesOnLower(gBurstEntriesByImageIndex[mBursts[burstIndex].mImageIndex],
                               mBursts[burstIndex].mPosX >> 12, mBursts[burstIndex].mPosY >> 12, -1, -1);
        }
    }
}

void MultiRoamerTrapScene::AddOrderNumbersForTrapped() {
    for (s32 roamerIndex = 0; roamerIndex < 24; roamerIndex++) {
        if (mRoamers[roamerIndex].mIsActive != 0 &&
            mRoamers[roamerIndex].mState == MULTI_ROAMER_STATE_ADD_BURST_AND_REMOVE) {
            AddOrderNumber(roamerIndex);
        }
    }
}

void MultiRoamerTrapScene::AddOrderNumber(s32 roamerIndex) {
    for (s32 orderNumberIndex = 0; orderNumberIndex < 24; orderNumberIndex++) {
        if (mOrderNumbers[orderNumberIndex].mIsActive == 0) {
            mOrderNumbers[orderNumberIndex].mIsActive = 1;
            mOrderNumbers[orderNumberIndex].mIsVisible = 0;
            mOrderNumbers[orderNumberIndex].mPosX = mRoamers[roamerIndex].mPosX;
            mOrderNumbers[orderNumberIndex].mPosY = mRoamers[roamerIndex].mPosY - 0x10000;
            mOrderNumbers[orderNumberIndex].mTimer = mRoamers[roamerIndex].mTrapOrder * 30 + 16;
            mOrderNumbers[orderNumberIndex].mStep = MULTI_ORDER_NUMBER_STEP_START_RISE;
            mOrderNumbers[orderNumberIndex].mOrder = mRoamers[roamerIndex].mTrapOrder;
            mOrderNumbers[orderNumberIndex].mPlayerIndex = mRoamers[roamerIndex].mTrapperIndex;
            return;
        }
    }
}

void MultiRoamerTrapScene::AdvanceOrderNumbers() {
    for (s32 orderNumberIndex = 0; orderNumberIndex < 24; orderNumberIndex++) {
        if (mOrderNumbers[orderNumberIndex].mIsActive != 0) {
            if (mOrderNumbers[orderNumberIndex].mStep == MULTI_ORDER_NUMBER_STEP_START_RISE) {
                if (mOrderNumbers[orderNumberIndex].mTimer != 0) {
                    mOrderNumbers[orderNumberIndex].mTimer--;
                    if ((s16) mOrderNumbers[orderNumberIndex].mTimer < 0) {
                        mOrderNumbers[orderNumberIndex].mTimer = 0;
                    }
                } else {
                    StartSound2(NCS_SE_MGS_TOUCH2);
                    mOrderNumbers[orderNumberIndex].mVelocityY = -0x400;
                    mOrderNumbers[orderNumberIndex].mTimer = 16;
                    mOrderNumbers[orderNumberIndex].mStep++;
                    mOrderNumbers[orderNumberIndex].mIsVisible = 1;
                }
            } else if (mOrderNumbers[orderNumberIndex].mStep == MULTI_ORDER_NUMBER_STEP_RISE) {
                mOrderNumbers[orderNumberIndex].mPosY += mOrderNumbers[orderNumberIndex].mVelocityY;
                mOrderNumbers[orderNumberIndex].mVelocityY -= 128;
                if (mOrderNumbers[orderNumberIndex].mTimer != 0) {
                    mOrderNumbers[orderNumberIndex].mTimer--;
                    if ((s16) mOrderNumbers[orderNumberIndex].mTimer < 0) {
                        mOrderNumbers[orderNumberIndex].mTimer = 0;
                    }
                } else {
                    mOrderNumbers[orderNumberIndex].mTimer = 24;
                    mOrderNumbers[orderNumberIndex].mStep++;
                    AddToCounterIfLive(mOrderNumbers[orderNumberIndex].mPlayerIndex, 1);
                }
            }
        }
    }
}

BOOL MultiRoamerTrapScene::IsAnyOrderNumberBusy() {
    s32 busyCount = 0;
    for (s32 orderNumberIndex = 0; orderNumberIndex < 24; orderNumberIndex++) {
        if (mOrderNumbers[orderNumberIndex].mIsActive != 0 &&
            mOrderNumbers[orderNumberIndex].mStep != MULTI_ORDER_NUMBER_STEP_ADDED_TO_COUNTER) {
            busyCount++;
        }
    }
    return busyCount != 0;
}

void MultiRoamerTrapScene::ClearOrderNumbers() {
    for (s32 orderNumberIndex = 0; orderNumberIndex < 24; orderNumberIndex++) {
        mOrderNumbers[orderNumberIndex].mIsActive = 0;
        mOrderNumbers[orderNumberIndex].mIsVisible = 0;
    }
}

void MultiRoamerTrapScene::DrawOrderNumbers() {
    u32 pixelColumn;
    for (s32 orderNumberIndex = 0; orderNumberIndex < 24; orderNumberIndex++) {
        if (mOrderNumbers[orderNumberIndex].mIsVisible != 0) {
            s32 pixelRow = mOrderNumbers[orderNumberIndex].mPosY;
            s32 horizontalPos = mOrderNumbers[orderNumberIndex].mPosX;
            pixelRow >>= 12;
            if (pixelRow <= 8) {
                pixelRow = 8;
            }
            pixelColumn = horizontalPos >> 12;
            if (pixelRow >= 184) {
                pixelRow = 184;
            }
            DrawEntryByIndex(mOrderNumbers[orderNumberIndex].mPlayerIndex, pixelColumn, pixelRow, 0, -1);
        }
    }
}

void MultiRoamerTrapScene::ClearIntroActor() {
    mIntroActors[0].mIsVisible = 0;
    mIntroActors[0].mIsActive = 0;
}

void MultiRoamerTrapScene::StartIntroActor() {
    mIntroActors[0].mPosX = 0xa0000;
    mIntroActors[0].mPosY = 0x60000;
    mIntroActors[0].mIsActive = 1;
    mIntroActors[0].mIsVisible = 1;
    mIntroActors[0].mState = ROAMER_TRAP_INTRO_ACTOR_STATE_START;
    mIntroActors[0].mImageIndex = 0;
    mIntroActors[0].mAngle = 0;
    mIntroActors[0].mImageShownFrames = 0;
    mIntroActors[0].mCounter = 0;
    mIntroActors[0].mUnk_1b = 0;
    mIntroActors[0].mSequenceIndex = 0;
    mIntroActors[0].mStep = ROAMER_TRAP_INTRO_ACTOR_STEP_LOWER;
}

void MultiRoamerTrapScene::AdvanceIntroActor() {
    if (mIntroActors[0].mIsActive == 0) {
        return;
    }
    (this->*gMultiIntroActorStateAdvanceFuncs[mIntroActors[0].mState])(0);
}

void MultiRoamerTrapScene::AdvanceStartThenEnterMoveIn(s32 actorIndex) {
    mIntroActors[actorIndex].mState = ROAMER_TRAP_INTRO_ACTOR_STATE_MOVE_IN;
    mIntroActors[actorIndex].mCounter = 64;
    mIntroActors[actorIndex].mVelocityX = -0xb00;
}

void MultiRoamerTrapScene::AdvanceMoveInThenEnterPose(s32 actorIndex) {
    mIntroActors[actorIndex].mImageShownFrames++;
    if (mIntroActors[actorIndex].mImageShownFrames >= 8) {
        mIntroActors[actorIndex].mImageShownFrames = 0;
        mIntroActors[actorIndex].mSequenceIndex++;
        if (mIntroActors[actorIndex].mSequenceIndex >= 8) {
            mIntroActors[actorIndex].mSequenceIndex = 0;
        }
        mIntroActors[actorIndex].mImageIndex = gMultiIntroActorMoveImages[mIntroActors[actorIndex].mSequenceIndex];
    }
    if ((mIntroActors[actorIndex].mPosX >> 12) <= 128) {
        mIntroActors[actorIndex].mPosX = 0x80000;
    } else {
        mIntroActors[actorIndex].mPosX += mIntroActors[actorIndex].mVelocityX;
        if (mIntroActors[actorIndex].mVelocityX <= -0x600) {
            mIntroActors[actorIndex].mVelocityX += 32;
        }
    }
    if (mIntroActors[actorIndex].mCounter != 0) {
        mIntroActors[actorIndex].mCounter--;
        return;
    }
    StartSound2(NCS_SE_MGS_TTRICK);
    mIntroActors[actorIndex].mState = ROAMER_TRAP_INTRO_ACTOR_STATE_STAND;
    mIntroActors[actorIndex].mSequenceIndex = 0;
    mIntroActors[actorIndex].mImageIndex = 0;
    mIntroActors[actorIndex].mImageShownFrames = 0;
    mIntroActors[actorIndex].mVelocityX = 0;
}

void MultiRoamerTrapScene::AdvanceStandThenEnterLower(s32 actorIndex) {
    mIntroActors[actorIndex].mImageShownFrames++;
    if (mIntroActors[actorIndex].mImageShownFrames < 8) {
        return;
    }
    mIntroActors[actorIndex].mImageShownFrames = 0;
    mIntroActors[actorIndex].mSequenceIndex++;
    if (mIntroActors[actorIndex].mSequenceIndex < 8) {
        mIntroActors[actorIndex].mImageIndex = gMultiIntroActorStandImages[mIntroActors[actorIndex].mSequenceIndex];
        return;
    }
    mIntroActors[actorIndex].mSequenceIndex = 0;
    mIntroActors[actorIndex].mImageIndex = 0;
    mIntroActors[actorIndex].mState = ROAMER_TRAP_INTRO_ACTOR_STATE_LOWER_RISE;
    mIntroActors[actorIndex].mCounter = 0;
    mIntroActors[actorIndex].mVelocityY = 0x1000;
    StartSound2(NCS_SE_MGS_TURNOFF);
}

void MultiRoamerTrapScene::AdvanceLowerThenRise(s32 actorIndex) {
    if (mIntroActors[actorIndex].mStep == ROAMER_TRAP_INTRO_ACTOR_STEP_LOWER) {
        mIntroActors[actorIndex].mCounter++;
        mIntroActors[actorIndex].mPosY += mIntroActors[actorIndex].mVelocityY;
        mIntroImagePosY += mIntroActors[actorIndex].mVelocityY;
        if (mIntroActors[actorIndex].mVelocityY >= 0x800) {
            mIntroActors[actorIndex].mVelocityY -= 32;
        }
        if (mIntroActors[actorIndex].mCounter < 16) {
            return;
        }
        mIntroActors[actorIndex].mCounter = 0;
        mIntroActors[actorIndex].mStep++;
        mIntroActors[actorIndex].mVelocityY = 0;
    } else if (mIntroActors[actorIndex].mStep == ROAMER_TRAP_INTRO_ACTOR_STEP_RISE) {
        mIntroActors[actorIndex].mCounter++;
        if (mIntroActors[actorIndex].mCounter == 16) {
            mIntroActors[actorIndex].mVelocityY = -0x1000;
        }
        mIntroActors[actorIndex].mPosY += mIntroActors[actorIndex].mVelocityY;
        mIntroImagePosY += mIntroActors[actorIndex].mVelocityY;
        if (mIntroActors[actorIndex].mVelocityY <= -0x800) {
            mIntroActors[actorIndex].mVelocityY += 32;
        }
        if (mIntroActors[actorIndex].mCounter < 32) {
            return;
        }
        mIntroActors[actorIndex].mCounter = 32;
        mIntroActors[actorIndex].mStep = ROAMER_TRAP_INTRO_ACTOR_STEP_LOWER;
        mIntroActors[actorIndex].mState = ROAMER_TRAP_INTRO_ACTOR_STATE_END_INTRO;
    }
}

void MultiRoamerTrapScene::AdvanceTimerThenEndIntro(s32 actorIndex) {
    if (mIntroActors[actorIndex].mCounter != 0) {
        mIntroActors[actorIndex].mCounter--;
        if (mIntroActors[actorIndex].mCounter == 0) {
            gMainDispcntFlags |= 4;
        }
        return;
    }
    mIntroActors[actorIndex].mIsVisible = 0;
    mIntroActors[actorIndex].mIsActive = 0;
    HideIntroImage();
    gSubDispcntFlags |= 1;
    StartSound2(NCS_SE_MGS_TOFF);
    mState = MULTI_ROAMER_TRAP_SCENE_STATE_DRAWING;
    EnterFadeForMovingRoamers();
    OpenButton(13, 128, 96, 1, -1, 16);
    StartSound2(NCS_SE_MGS_TKIERU);
    mPenMarkers.ShowMarkers(-1);
    SetMainBg3Scroll(0, 0x100);
    StartReflectingImage();
}

void MultiRoamerTrapScene::DrawIntroActor() {
    if (mIntroActors[0].mIsVisible == 0) {
        return;
    }
    AddOamEntriesWithScaleAndAngle(0, gIntroActorEntriesByImageIndex[mIntroActors[0].mImageIndex],
                                   mIntroActors[0].mPosX >> 12, mIntroActors[0].mPosY >> 12, -1, 0, 0x1000, 0x1000,
                                   mIntroActors[0].mAngle, -1);
}

void MultiRoamerTrapScene::HideIntroImage() {
    mUnk_a88 = 0;
    mIsIntroImageVisible = 0;
}

void MultiRoamerTrapScene::ShowIntroImage() {
    mIntroImagePosX = 0x50000;
    mIntroImagePosY = 0x40000;
    mUnk_a88 = 1;
    mIsIntroImageVisible = 1;
}

void MultiRoamerTrapScene::NopIntro() {}

void MultiRoamerTrapScene::DrawIntroImage() {
    if (mIsIntroImageVisible == 0) {
        return;
    }
    DrawEntriesOnUpper(gIntroImageEntriesPointer, mIntroImagePosX >> 12, mIntroImagePosY >> 12, -1, -1);
}

void MultiRoamerTrapScene::AdvanceBlink() {
    if (mBlinkStep >= 8) {
        return;
    }
    mBlinkFrames++;
    if (mBlinkFrames >= gMultiBlinkStepFrameCounts[mBlinkStep]) {
        mBlinkStep++;
        mBlinkFrames = 0;
        if (mBlinkStep & 1) {
            SetMainBg3Scroll(0, 0);
        } else {
            SetMainBg3Scroll(0, 0x100);
        }
    }
    if (mBlinkStep >= 8) {
        SetMainBg3Scroll(0, 0);
    }
}

void MultiRoamerTrapScene::ResetCountdown() {
    mIsCountdownStarted = 0;
    if (gPresentParticipantCount == 2) {
        mSecondsRemaining = 20;
    } else if (gPresentParticipantCount == 3) {
        mSecondsRemaining = 15;
    } else {
        mSecondsRemaining = 10;
    }
    mSecondFrames = 0;
}

void MultiRoamerTrapScene::AdvanceCountdown() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames < FRAMES_PER_SECOND) {
        return;
    }
    mSecondFrames = 0;
    mSecondsRemaining--;
    if (mSecondsRemaining == 0) {
        mIsCountdownStarted = 0;
        StartSound2(NCS_SE_VS_TIMEUP_B);
        return;
    }
    s16 seconds = mSecondsRemaining;
    if (seconds >= 11) {
        return;
    }
    if (seconds >= 7) {
        StartSound2(NCS_SE_VS_COUNT_B2);
    } else if (seconds >= 4) {
        StartSound2(NCS_SE_VS_COUNT_B1);
    } else {
        StartSound2(NCS_SE_VS_COUNT_B0);
    }
}

void MultiRoamerTrapScene::DrawCountdown() {
    if (mIsCountdownShown == 0) {
        return;
    }
    DrawFourDigitNumberWithMatrix(128, 96, mSecondsRemaining, 1, 0, 0x800, 0, 0);
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 128, 72, NULL);
}

void MultiRoamerTrapScene::StartCountdown() {
    mIsCountdownStarted = 1;
    mIsCountdownShown = 1;
}

void MultiRoamerTrapScene::ClearCountdown() {
    mIsCountdownStarted = 0;
    mIsCountdownShown = 0;
}

void MultiRoamerTrapScene::ClearReflectingImage() {
    mReflectingImages[0].mIsActive = 0;
    mReflectingImages[0].mIsVisible = 0;
    mReflectingImages[0].mState = REFLECTING_IMAGE_STATE_START;
}

void MultiRoamerTrapScene::StartReflectingImage() {
    u32 windowControl;

    mReflectingImages[0].mIsActive = 1;
    mReflectingImages[0].mIsVisible = 0;
    mReflectingImages[0].mState = REFLECTING_IMAGE_STATE_START;
    mReflectingImages[0].mClearedOnStart = 0;
    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15 & 1) {
        mReflectingImages[0].mPosX = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 4 >> 15) << 16;
        if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15 & 1) {
            mReflectingImages[0].mPosY = -0x40000;
            mReflectingImages[0].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) + 1 << 12;
        } else {
            mReflectingImages[0].mPosY = 0x100000;
            mReflectingImages[0].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) + 9 << 12;
        }
    } else {
        mReflectingImages[0].mPosY = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 12 >> 15) << 16;
        if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15 & 1) {
            mReflectingImages[0].mPosX = -0x40000;
            mReflectingImages[0].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) + 13 << 12;
        } else {
            mReflectingImages[0].mPosX = 0x140000;
            mReflectingImages[0].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15) + 3 << 12;
        }
    }
    if ((mReflectingImages[0].mAngle & 0x3fff) == 0) {
        if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15 & 1) {
            mReflectingImages[0].mAngle += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1 >> 15) + 1 << 28 >> 16;
        } else {
            mReflectingImages[0].mAngle -= ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1 >> 15) + 1 << 28 >> 16;
        }
    }
    mReflectingImages[0].mSpeed = 0x4000;
    mReflectingImages[0].mUnk_0e = 16;
    windowControl = (reg_G2_WINOUT & ~0x3f00) | 0x1800;
    reg_G2_WINOUT = windowControl | 0x2000;
    reg_G2_WINOUT = (reg_G2_WINOUT & ~0x3f) | 0x14;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | 0x8000;
    gMainDispcntBits13to15 = 4;
}

void MultiRoamerTrapScene::AdvanceReflectingImage() {
    if (mReflectingImages[0].mIsActive == 0) {
        return;
    }
    (this->*gReflectingImageStateAdvanceFuncs[mReflectingImages[0].mState])(0);
}

void MultiRoamerTrapScene::DrawReflectingImage() {
    if (mReflectingImages[0].mIsVisible == 0) {
        return;
    }
    DrawEntriesOnUpper(gReflectingImageEntriesPointer, mReflectingImages[0].mPosX >> 12,
                       mReflectingImages[0].mPosY >> 12, -1, -1);
}

void MultiRoamerTrapScene::AdvanceStartThenEnterMove(s32 reflectingImageIndex) {
    mReflectingImages[reflectingImageIndex].mIsVisible = 1;
    mReflectingImages[reflectingImageIndex].mState = REFLECTING_IMAGE_STATE_MOVE_AND_REFLECT;
}

void MultiRoamerTrapScene::AdvanceMoveAndReflect(s32 reflectingImageIndex) {
    s16 sine;
    s16 cosine;
    cosine = FX_CosIdx(mReflectingImages[reflectingImageIndex].mAngle);
    mReflectingImages[reflectingImageIndex].mPosX +=
        MUL_FIXED12_ROUNDED(mReflectingImages[reflectingImageIndex].mSpeed, cosine);
    sine = FX_SinIdx(mReflectingImages[reflectingImageIndex].mAngle);
    mReflectingImages[reflectingImageIndex].mPosY +=
        MUL_FIXED12_ROUNDED(mReflectingImages[reflectingImageIndex].mSpeed, sine);
    s32 pixelColumn = mReflectingImages[reflectingImageIndex].mPosX >> 12;
    s32 pixelRow = mReflectingImages[reflectingImageIndex].mPosY >> 12;
    s32 reflectCount = 0;
    u16 angleCopy = mReflectingImages[reflectingImageIndex].mAngle;
    if (pixelColumn - 0x40 > 0x100) {
        mReflectingImages[reflectingImageIndex].mPosX = 0x140000;
        reflectCount++;
        angleCopy = 0x8000 - angleCopy;
    } else if (pixelColumn + 0x40 < 0) {
        mReflectingImages[reflectingImageIndex].mPosX = -0x40000;
        reflectCount++;
        angleCopy = 0x8000 - angleCopy;
    }
    if (pixelRow - 0x40 > 0xc0) {
        mReflectingImages[reflectingImageIndex].mPosY = 0x100000;
        reflectCount++;
        angleCopy = -angleCopy;
    } else if (pixelRow + 0x40 < 0) {
        mReflectingImages[reflectingImageIndex].mPosY = -0x40000;
        reflectCount++;
        angleCopy = -angleCopy;
    }
    mReflectingImages[reflectingImageIndex].mAngle = angleCopy;
    if (reflectCount == 0) {
        return;
    }
    ClearExtra();
    if ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 3 >> 15 & 1) {
        StartExtra();
    }
}

void MultiRoamerTrapScene::AdvanceStopReflectingImage(s32 reflectingImageIndex) {
    mReflectingImages[reflectingImageIndex].mIsVisible = 0;
    mReflectingImages[reflectingImageIndex].mIsActive = 0;
    reg_GX_DISPCNT &= ~0xe000;
}

void MultiRoamerTrapScene::StopReflectingImageAndExtra() {
    mReflectingImages[0].mIsVisible = 0;
    mReflectingImages[0].mIsActive = 0;
    ClearExtra();
    reg_GX_DISPCNT &= ~0xe000;
}

void MultiRoamerTrapScene::ClearExtra() {
    mIsExtraActive = 0;
    mIsExtraVisible = 0;
    mExtraImageShownFrames = 0;
    mExtraSequenceIndex = 0;
    mExtraImageIndex = 0;
}

void MultiRoamerTrapScene::StartExtra() {
    mIsExtraActive = 1;
    mIsExtraVisible = 1;
    mExtraPosX = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15 << 4) + 64) << 12;
    mExtraPosY = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 7 >> 15 << 4) + 48) << 12;
}

void MultiRoamerTrapScene::AdvanceExtra() {
    if (mIsExtraActive == 0) {
        return;
    }
    mExtraImageShownFrames++;
    if (mExtraImageShownFrames < 6) {
        return;
    }
    mExtraImageShownFrames = 0;
    mExtraSequenceIndex++;
    if (mExtraSequenceIndex >= 8) {
        mExtraSequenceIndex = 0;
    }
    mExtraImageIndex = gExtraImageIndices[mExtraSequenceIndex];
}

void MultiRoamerTrapScene::DrawExtra() {
    if (mIsExtraVisible == 0) {
        return;
    }
    DrawEntriesOnUpper(gExtraEntriesByImageIndex[mExtraImageIndex], mExtraPosX >> 12, mExtraPosY >> 12, -1, -1);
}

