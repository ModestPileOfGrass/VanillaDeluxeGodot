#include "ov128/roamer_trap_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/ribbon_scene.h"
#include "types.h"
#include "ov128/common.h"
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
#include "ov128/grid_scene.h"
#include "autoload_2/vector.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_cycle_actor_frames.h"
#include "ov127/burst_entries_by_image_index.h"
#include "ov127/intro_image_entries.h"
#include "ov127/intro_actor_entries_by_image_index.h"
#include "ov127/roamer_entries_by_direction_and_image.h"
#include "ov128/shot_scene_catchers.h"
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
#include "main/line_attachment.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "ov128/oam_source_entries.h"
#include "timing.h"

template <class T> struct RoamerStartKindByPattern {
    static const s32 sValues[15];
};
template <class T> const s32 RoamerStartKindByPattern<T>::sValues[15] = {0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 2, 0, 2, 0, 0};

u32 gStampMask[8] = {0x00111100, 0x01111110, 0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x01111110, 0x00111100};
const u16 gBlinkStepFrameCounts[8] = {24, 24, 8, 8, 4, 4, 4, 4};
RoamerTrapSceneVoidNoArgFn gRoundStateAdvanceFuncs[5] = {
    &RoamerTrapScene::AdvanceStartThenEnterIntro, &RoamerTrapScene::AdvanceIntro,
    &RoamerTrapScene::AdvanceDrawingAndCountdown, &RoamerTrapScene::AdvanceNumberingThenEnterResult,
    &RoamerTrapScene::AdvanceResultTimerThenChangeTally};

static inline s32 MultiplyFx32Rounded(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

const u8 gDasherFirstRunStates[4] = {DASHER_STATE_RUN_LEFT, DASHER_STATE_RUN_RIGHT, 0, 0};

const u8 gIntroActorMoveImages[8] = {0, 1, 2, 3, 4, 3, 2, 1};

Process *CreateRoamerTrapScene(void) {
    return new RoamerTrapScene();
}

s32 RoamerTrapScene::TryInitOnCreate() {
    reg_G2_BG2CNT &= ~3;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = reg_G2_BG2CNT & 0x43 | 0x1210;
    MIi_CpuClear16(0x5300, G2_GetBG2ScrPtr(), 2048);
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = reg_G2_BG3CNT & 0x43 | 0x9310;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_NCL_BIN);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_ON_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA1_OFF_NSC_BIN);
    GX_LoadBG3Scr(fileData, 2048, 2048);
    FreeBlockIfNotNull(fileData);
    void *objImageData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_TERESA_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_TERESA_NCL_BIN);
    UncompressToHalfwords(objImageData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 256);
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & 0x43 | 0x218;
    reg_G2S_DB_BG0CNT &= ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT &= ~3;
    MIi_CpuClear16(0, G2S_GetBG0ScrPtr(), 2048);
    ResetDrawingBg(0, 0, 0);
    MIi_CpuClear16(0x1111, G2S_GetBG0CharPtr(), 0x6000);
    gSubDispcntFlags |= 4;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3 | 1;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & 0x43 | 0x408;
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NCL_BIN);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_BG_TERESA2_NSC_BIN);
    GXS_LoadBG2Scr(fileData, 0, 2048);
    FreeBlockIfNotNull(fileData);
    UncompressToHalfwords(objImageData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteData, 0, 256);
    FreeBlockIfNotNull(objImageData);
    FreeBlockIfNotNull(objPaletteData);
    SetScreenGap(32);
    ResetRoundState();
    mPatternIndex = 255;
    ShowIntroImage();
    StartIntroActor();
    SetupRoamersForRound();
    mState = ROAMER_TRAP_SCENE_STATE_INTRO;
    mEntryTimer = 32;
    OpenButton(14, 128, 168, 1, -1, 16);
    gOverridableKindX = 128;
    gOverridableKindY = -128;
    mTallyCount = 0;
    return 1;
}

s32 RoamerTrapScene::AdvanceOnExecute() {
    (this->*gRoundStateAdvanceFuncs[mState])();
    AdvanceMarkers();
    return 1;
}

const u16 gDasherStandFrameCounts[2] = {8, 12};

RoamerTrapSceneIndexFn gRoamerStateAdvanceFuncs[8] = {
    &RoamerTrapScene::AdvanceSetupThenEnterMove,        &RoamerTrapScene::AdvanceMoveUntilIntroEnds,
    &RoamerTrapScene::AdvanceFadeThenEnterMoveAndTrap,  &RoamerTrapScene::AdvanceMoveReverseAndTrap,
    &RoamerTrapScene::AdvanceMoveAndTrapUntilTimer,     &RoamerTrapScene::AdvanceTimerThenAddBurstAndRemove,
    &RoamerTrapScene::AdvanceFadeThenEnterReverseTimer, &RoamerTrapScene::AdvanceTimerThenReverseAndFade};

s32 RoamerTrapScene::DrawObject() {
    DrawTally(224, 20, 1);
    DrawOrderNumbers();
    DrawCountdown();
    DrawMarkers();
    DrawBursts();
    DrawRoamers();
    DrawIntroActor();
    DrawIntroImage();
    DrawDasher();
    return 1;
}

void RoamerTrapScene::ResetForStartCode(s32 isReset) {
    if (isReset == 0) {
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    } else {
        mTallyCount = 0;
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
    }
    ResetRoundState();
    StartIntroActor();
    ShowIntroImage();
    SetupRoamersForRound();
    MIi_CpuClear16(0x1111, G2S_GetBG0CharPtr(), 0x6000);
    mState = ROAMER_TRAP_SCENE_STATE_START;
    RemoveButtonsOfKind(47);
    mEntryTimer = 32;
    OpenButton(14, 128, 168, 1, -1, 16);
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_TERESA_NCG_BIN);
    UncompressToHalfwords(fileData, OBJ_VRAM_PTR);
    FreeBlockIfNotNull(fileData);
}

void RoamerTrapScene::NotifyKindButtonOpening() {
    RemoveButtonsOfKind(8);
}

void RoamerTrapScene::StampLinePoint(s32 stampCenterColumn, s32 stampCenterRow, s32 colorIndex, s32 stampSize) {
    s32 pixelColumn;
    s32 pixelRow;
    u32 rowBits;
    s32 halfSize;
    u32 *rowPtr;
    s32 j;
    s32 k;
    halfSize = stampSize / 2;
    for (j = 0; j < stampSize; j++) {
        for (k = 0; k < stampSize; k++) {
            if ((gStampMask[j] & 1 << k * 4) != 0) {
                pixelColumn = k + (stampCenterColumn - halfSize);
                pixelRow = j + (stampCenterRow - halfSize);
                if (pixelColumn >= 0 && pixelColumn < 256 && pixelRow >= -0xc0 - gScreenGap && pixelRow >= 0 &&
                    pixelRow < 192) {
                    rowPtr = (u32 *) (SUB_BG0_CHAR_U8() + ((pixelColumn / 8 + pixelRow / 8 * 32) * 32));
                    rowPtr += pixelRow & 7;
                    MIi_CpuCopy32(rowPtr, &rowBits, 4);
                    rowBits = rowBits & (-1 ^ 15 << (pixelColumn & 7) * 4) | colorIndex << (pixelColumn & 7) * 4;
                    MIi_CpuCopy32(&rowBits, rowPtr, 4);
                }
            }
        }
    }
}

void RoamerTrapScene::AdvanceStartThenEnterIntro() {
    mState = ROAMER_TRAP_SCENE_STATE_INTRO;
}

void RoamerTrapScene::AdvanceIntro() {
    AdvanceIntroActor();
    NopIntro();
    AdvanceRoamers();
}

void RoamerTrapScene::AdvanceDrawingAndCountdown() {
    if (mEntryTimer != 0) {
        mEntryTimer--;
        if (mEntryTimer == 0) {
            RemoveButtonsOfKind(14);
            if (mBlinkCycles == 0) {
                mIsEntryEnabled = 1;
                mBlinkCycles = 1;
                mEntryBlinkFrames = 0;
            }
        }
    }
    AdvanceCountdown();
    AdvanceStrokeDrawing();
    AdvanceRoamers();
    EnableDrawingAfterFadeIn();
    StartCountdownIfDrawingEnabled();
    AdvanceDasher();
    EnterNumberingIfTimeUpOrAllTrapped();
}

const s32 gTrapPointOffsets[10] = {0, 0, -6, -6, -6, 6, 6, -6, 6, 6};

void RoamerTrapScene::AdvanceNumberingThenEnterResult() {
    AdvanceDasher();
    AdvanceStrokeDrawing();
    if (mTimer != 0) {
        mTimer--;
        if ((s16) mTimer > 0) {
            return;
        }
        if (mIsSuccess != 0) {
            AddOrderNumbersForTrapped();
            mBlinkTimer = 96;
            return;
        }
        AddOrderNumbersForTrapped();
        StartFreeRoamersLeaving();
        mBlinkTimer = 96;
        return;
    }
    AdvanceOrderNumbers();
    AdvanceRoamers();
    if (IsAnyOrderNumberBusy() != 0) {
        return;
    }
    if (mBlinkTimer != 0) {
        AdvanceBlink();
        mBlinkTimer--;
        if ((s16) mBlinkTimer < 0) {
            mBlinkTimer = 0;
        }
        return;
    }
    ClearOrderNumbers();
    mState = ROAMER_TRAP_SCENE_STATE_RESULT;
    mTimer = 96;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    gSubDispcntFlags &= ~1;
    StartSound2(NCS_SE_MGS_THOJHO);
    EnterDasherEndPose();
    if (mIsSuccess == 0) {
        return;
    }
    StartSound2(NCS_SE_MGS_TDOWN);
}

void RoamerTrapScene::AdvanceResultTimerThenChangeTally() {
    AdvanceDasher();
    AdvanceRoamers();
    AdvanceBursts();
    if (mTimer == 0) {
        return;
    }
    mTimer--;
    if ((s16) mTimer > 0) {
        return;
    }
    mTimer = 0;
    if (mIsSuccess != 0) {
        StartStateAndClearRevealIfLive(0);
        ValueTableScene *liveObject = gLiveObject;
        if (liveObject != NULL) {
            if (liveObject->mTallyCount < VALUE_TABLE_SCENE_TALLY_COUNT_MAX) {
                liveObject->mTallyCount++;
            }
            if (liveObject->mTallyCount > liveObject->mHighestTallyCount) {
                liveObject->mHighestTallyCount = liveObject->mTallyCount;
            }
        }
        SetLatestValueAndBeatBestIfLive(gLiveObject != NULL ? gLiveObject->mTallyCount : 0);
    } else {
        if (IsTopValueBeatenIfLive() != 0) {
            mIsCountdownShown = 0;
        }
        gButtonColumn = 128;
        gButtonRow = -128;
        StartStateAndClearRevealIfLive(18);
    }
    mIsEntryEnabled = 0;
}

void RoamerTrapScene::ResetRoundState() {
    for (s32 i = 0; i < 16; i++) {
        mRoamers[i].mPosX = 0;
        mRoamers[i].mPosY = 0;
        mRoamers[i].mCounter = 0;
        mRoamers[i].mImageShownFrames = 0;
        mRoamers[i].mReverseTimer = 0;
        mRoamers[i].mIsActive = 0;
        mRoamers[i].mState = ROAMER_STATE_SETUP_THEN_MOVE;
        mRoamers[i].mIsLeaving = 0;
        mRoamers[i].mIsVisible = 0;
        mRoamers[i].mPriority = 0;
        mRoamers[i].mIsTrapped = 0;
        mRoamers[i].mImageIndex = 0;
        mRoamers[i].mIsMovingRight = 0;
        mRoamers[i].mFadeLevel = 0;
    }
    for (s32 i = 0; i < 16; i++) {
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
    mUnk_2abc = 0;
    mUnk_2ac0 = 0;
    mUnk_2ad0 = 0;
    mTimer = 0;
    mBlinkTimer = 0;
    mIsTouching = 0;
    mIsSuccess = 0;
    mIsDrawingEnabled = 0;
    mSecondsRemaining = 0;
    mSecondFrames = 0;
    mIsCountdownShown = 0;
    mIsCountdownStarted = 0;
    mTrappedCount = 0;
    ClearIntroActor();
    HideIntroImage();
    mBlinkFrames = 0;
    mBlinkStep = 0;
    ClearDasher();
    mPlayingStrokeSoundId = 0;
    mFirstTrappedIndex = 255;
    mIsTimeUp = 0;
}

void RoamerTrapScene::RefreshTouch() {
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        if (mIsTouching == 0) {
            mTouchPosX = gTouchRecords[gTouchRecordIndex].mX;
            mTouchPosY = gTouchRecords[gTouchRecordIndex].mY;
            mPrevTouchPosX = mTouchPosX;
            mPrevTouchPosY = mTouchPosY;
            mIsTouching++;
        }
    }
    if (gTouchRecords[gTouchRecordIndex].mDown == 0) {
        mIsTouching = 0;
    }
    if (mIsTouching != 0) {
        mTouchPosX = gTouchRecords[gTouchRecordIndex].mX;
        mTouchPosY = gTouchRecords[gTouchRecordIndex].mY;
    }
}

void RoamerTrapScene::AdvanceStrokeDrawing() {
    if (mIsDrawingEnabled == 0) {
        return;
    }
    if (mIsTimeUp != 0) {
        return;
    }
    BOOL isShortSegment = FALSE;
    RefreshTouch();
    if (mIsTouching != 0) {
        s32 deltaColumn = mTouchPosX - mPrevTouchPosX;
        s32 deltaRow = mTouchPosY - mPrevTouchPosY;
        if (ComputeSquareRoot(deltaColumn * deltaColumn + deltaRow * deltaRow) <= 3) {
            isShortSegment = TRUE;
        }
        if (isShortSegment == FALSE) {
            DrawLine(mPrevTouchPosX, mPrevTouchPosY, mTouchPosX, mTouchPosY, 0, 8);
            mPlayingStrokeSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingStrokeSoundId, 1, 0x17b, 4, 0, 0,
                                                                      ComputeSoundPanFromFixedX(mTouchPosX << 12), 0);
        }
    }
    if (isShortSegment == FALSE) {
        mPrevTouchPosX = mTouchPosX;
        mPrevTouchPosY = mTouchPosY;
    }
}

void RoamerTrapScene::SetupRoamersForRound() {
    s32 patternIndex = mRoundIndex;
    if (patternIndex >= 15) {
        s32 randomPick = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        if (randomPick + 10 == mPatternIndex) {
            randomPick += ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 1;
            if (randomPick >= 4) {
                randomPick -= 4;
            }
        }
        patternIndex = randomPick + 10;
    }
    mPatternIndex = patternIndex;
    s32 roamerCount = gRoamerCountByPattern[patternIndex];
    mRoamerCount = roamerCount;
    u16 startAngle = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 16 >> 15 << 12;
    s32 fanCenterColumn = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15 << 3) + 96
                          << 12;
    s32 startKind;
    s32 fanCenterRow = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 8 >> 15 << 3) + 96
                       << 12;
    s32 roamerIndex = 0;
    if (roamerIndex < roamerCount) {
        startKind = RoamerStartKindByPattern<int>::sValues[patternIndex];
        s32 speedKind = gRoamerSpeedKindByPattern[patternIndex];
        s32 fullTurn = 0x10000;
        do {
            if (startKind == 0) {
                mRoamers[roamerIndex].mPosX =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 15 >> 15 << 4) + 16
                    << 12;
                mRoamers[roamerIndex].mPosY =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 11 >> 15 << 4) + 16
                    << 12;
                mRoamers[roamerIndex].mAngle =
                    (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 32 >> 15 << 11;
            } else {
                mRoamers[roamerIndex].mPosX = fanCenterColumn;
                mRoamers[roamerIndex].mPosY = fanCenterRow;
                s32 angleStep = fullTurn / roamerCount;
                mRoamers[roamerIndex].mAngle = angleStep * roamerIndex + startAngle;
            }
            mRoamers[roamerIndex].mSpeedKind = speedKind;
            mRoamers[roamerIndex].mCounter = 0;
            mRoamers[roamerIndex].mImageShownFrames = 0;
            mRoamers[roamerIndex].mReverseTimer = 0;
            mRoamers[roamerIndex].mSoundTimer = 0;
            mRoamers[roamerIndex].mIsActive = 1;
            mRoamers[roamerIndex].mState = ROAMER_STATE_SETUP_THEN_MOVE;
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
}

void RoamerTrapScene::AdvanceRoamers() {
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0) {
            (this->*gRoamerStateAdvanceFuncs[mRoamers[i].mState])(i);
            AdvanceRoamerImage(i);
        }
    }
}

void RoamerTrapScene::AdvanceRoamerImage(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mState >= ROAMER_STATE_FADE_THEN_REVERSE) {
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

void RoamerTrapScene::AdvanceSetupThenEnterMove(s32 roamerIndex) {
    mRoamers[roamerIndex].mIsVisible = 1;
    mRoamers[roamerIndex].mCounter = 96;
    mRoamers[roamerIndex].mIsLeaving = 0;
    mRoamers[roamerIndex].mState = ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS;
    mRoamers[roamerIndex].mSpeed = 0xc00;
    if (mRoamers[roamerIndex].mSpeedKind != 0) {
        if (mRoamers[roamerIndex].mSpeedKind == ROAMER_SPEED_KIND_SUBTRACT_SPEED) {
            mRoamers[roamerIndex].mSpeed -= 512;
        } else {
            mRoamers[roamerIndex].mSpeed += (mRoamers[roamerIndex].mSpeedKind - 1) << 9;
        }
    }
}

void RoamerTrapScene::AdvanceMoveUntilIntroEnds(s32 roamerIndex) {
    mRoamers[roamerIndex].mCounter = 0;
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
}

void RoamerTrapScene::EnterFadeForMovingRoamers() {
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0) {
            if (mRoamers[i].mState == ROAMER_STATE_MOVE_UNTIL_INTRO_ENDS) {
                mRoamers[i].mState = ROAMER_STATE_FADE_THEN_MOVE_TRAP;
            }
        }
    }
}

void RoamerTrapScene::MoveAlongAngle(s32 roamerIndex) {
    s32 tableOffset;
    tableOffset = (mRoamers[roamerIndex].mAngle >> 4) * 2;
    tableOffset += 1;
    mRoamers[roamerIndex].mPosX += MultiplyFx32Rounded(*(FX_SinCosTable_ + tableOffset), mRoamers[roamerIndex].mSpeed);
    mRoamers[roamerIndex].mPosY +=
        MultiplyFx32Rounded(FX_SinIdx(mRoamers[roamerIndex].mAngle), mRoamers[roamerIndex].mSpeed);
}

void RoamerTrapScene::ReflectAtWalls(s32 roamerIndex) {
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

void RoamerTrapScene::AdvanceFadeThenEnterMoveAndTrap(s32 roamerIndex) {
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    mRoamers[roamerIndex].mCounter++;
    if (mRoamers[roamerIndex].mCounter < 4) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel++;
    mRoamers[roamerIndex].mCounter = 0;
    if (roamerIndex == 0) {
        G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 0, 1, 16 - mRoamers[roamerIndex].mFadeLevel, 16);
    }
    if (mRoamers[roamerIndex].mFadeLevel < ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel = 0;
    mRoamers[roamerIndex].mState = ROAMER_STATE_MOVE_REVERSE_AND_TRAP;
    mRoamers[roamerIndex].mPriority = 1;
}

void RoamerTrapScene::AdvanceMoveReverseAndTrap(s32 roamerIndex) {
    MoveAndReflectIfSpeedKindNonZero(roamerIndex);
    ReverseAngleIfStrokeNear(roamerIndex);
    TrapIfStrokeAtPoints(roamerIndex);
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
}

RoamerTrapSceneIndexFn gIntroActorStateAdvanceFuncs[5] = {
    &RoamerTrapScene::AdvanceStartThenEnterMoveIn, &RoamerTrapScene::AdvanceMoveInThenEnterPose,
    &RoamerTrapScene::AdvanceStandThenEnterLower, &RoamerTrapScene::AdvanceLowerThenRise,
    &RoamerTrapScene::AdvanceTimerThenEndIntro};

void RoamerTrapScene::AdvanceMoveAndTrapUntilTimer(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mCounter != 0) {
        mRoamers[roamerIndex].mCounter--;
        if ((s16) mRoamers[roamerIndex].mCounter <= 0) {
            mRoamers[roamerIndex].mCounter = 0;
            mRoamers[roamerIndex].mState = ROAMER_STATE_MOVE_REVERSE_AND_TRAP;
            return;
        }
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    TrapIfStrokeAtPoints(roamerIndex);
}

void RoamerTrapScene::AdvanceTimerThenAddBurstAndRemove(s32 roamerIndex) {
    if (mState != ROAMER_TRAP_SCENE_STATE_RESULT) {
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

void RoamerTrapScene::AdvanceFadeThenEnterReverseTimer(s32 roamerIndex) {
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
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
        mRoamers[roamerIndex].mIsMovingRight = 1;
    } else {
        mRoamers[roamerIndex].mIsMovingRight = 0;
    }
    if (mRoamers[roamerIndex].mFadeLevel >= ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mCounter++;
    if (mRoamers[roamerIndex].mCounter < 4) {
        return;
    }
    mRoamers[roamerIndex].mFadeLevel++;
    mRoamers[roamerIndex].mPriority = 0;
    mRoamers[roamerIndex].mCounter = 0;
    if (roamerIndex == mBlendRoamerIndex) {
        G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 0, 1, mRoamers[roamerIndex].mFadeLevel, 16);
    }
    if (mRoamers[roamerIndex].mFadeLevel < ROAMER_FADE_LEVEL_MAX) {
        return;
    }
    mRoamers[roamerIndex].mReverseTimer = 128;
    mRoamers[roamerIndex].mCounter = 0;
    mRoamers[roamerIndex].mFadeLevel = 0;
    mRoamers[roamerIndex].mState = ROAMER_STATE_REVERSE_AND_FADE;
}

void RoamerTrapScene::AdvanceTimerThenReverseAndFade(s32 roamerIndex) {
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
    if (FX_CosIdx(mRoamers[roamerIndex].mAngle) >= 0) {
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
    } else {
        mRoamers[roamerIndex].mCounter++;
        if (mRoamers[roamerIndex].mCounter < 4) {
            return;
        }
        mRoamers[roamerIndex].mFadeLevel++;
        mRoamers[roamerIndex].mCounter = 0;
        if (roamerIndex == mBlendRoamerIndex) {
            G2x_SetBlendAlpha_(&(reg_G2S_DB_BLDCNT), 0, 4, 16 - mRoamers[roamerIndex].mFadeLevel, 16);
        }
        if (mRoamers[roamerIndex].mFadeLevel >= ROAMER_FADE_LEVEL_MAX) {
            mRoamers[roamerIndex].mIsActive = 0;
            mRoamers[roamerIndex].mIsVisible = 0;
        }
    }
}

const s32 gRoamerCountByPattern[15] = {1, 2, 3, 2, 3, 4, 3, 5, 4, 2, 5, 4, 6, 4, 8};

void RoamerTrapScene::MoveAndReflectIfSpeedKindNonZero(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mSpeedKind == 0) {
        return;
    }
    MoveAlongAngle(roamerIndex);
    ReflectAtWalls(roamerIndex);
}

void RoamerTrapScene::ReverseAngleIfStrokeNear(s32 roamerIndex) {
    s32 pixelColumn;
    s32 pixelRow;
    s32 strokeCount = 0;
    for (s32 i = 0; i < 8; i++) {
        for (s32 j = 0; j < 8; j++) {
            pixelColumn = j + ((mRoamers[roamerIndex].mPosX >> 12) - 4);
            pixelRow = i + ((mRoamers[roamerIndex].mPosY >> 12) - 4);
            u8 *charBase = SUB_BG0_CHAR_U8();
            s32 *tilePtr = (s32 *) ((s32) charBase + ((pixelColumn >> 3) + (pixelRow >> 3 << 5) << 5));
            if ((tilePtr[pixelRow & 7] >> (pixelColumn & 7) * 4 & 15) == 0) {
                strokeCount++;
            }
        }
    }

    if (strokeCount == 0) {
        return;
    }
    if (mRoamers[roamerIndex].mSpeedKind == 0) {
        return;
    }
    mRoamers[roamerIndex].mAngle = mRoamers[roamerIndex].mAngle + 0x8000;
}

void RoamerTrapScene::TrapIfStrokeAtPoints(s32 roamerIndex) {
    if (mRoamers[roamerIndex].mIsTrapped != 0) {
        return;
    }
    s32 pixelColumn;
    s32 pixelRow;
    s32 strokePointCount = 0;
    s32 centerStrokeCount = 0;
    for (s32 i = 0; i < 5; i++) {
        pixelColumn = (mRoamers[roamerIndex].mPosX >> 12) - gTrapPointOffsets[i * 2];
        pixelRow = (mRoamers[roamerIndex].mPosY >> 12) - gTrapPointOffsets[i * 2 + 1];
        u8 *charBase = SUB_BG0_CHAR_U8();
        s32 tileColumn = pixelColumn & 7;
        s32 *tilePtr = (s32 *) (charBase + ((pixelColumn >> 3) + ((vu32) (pixelRow >> 3) << 5) << 5));
        if ((tilePtr[pixelRow & 7] >> tileColumn * 4 & 15) == 0) {
            strokePointCount++;
            if (i == 0) {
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
    mRoamers[roamerIndex].mIsTrapped = 1;
    mRoamers[roamerIndex].mPriority = 0;
    mRoamers[roamerIndex].mState = ROAMER_STATE_ADD_BURST_AND_REMOVE;
    mRoamers[roamerIndex].mTrapOrder = mTrappedCount;
    mRoamers[roamerIndex].mCounter = 64;
    mTrappedCount++;
    AddMarker(roamerIndex);
    StartSoundWithPanFromFixedX(NCS_SE_MGS_TFOUND, mRoamers[roamerIndex].mPosX);
    if (mFirstTrappedIndex == 255) {
        mFirstTrappedIndex = roamerIndex;
    }
}

void RoamerTrapScene::StartFreeRoamersLeaving() {
    s32 leavingCount = 0;
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0 && (u8) (mRoamers[i].mState + 253) <= 1) {
            mRoamers[i].mState = ROAMER_STATE_FADE_THEN_REVERSE;
            mRoamers[i].mCounter = 0;
            mRoamers[i].mFadeLevel = 0;
            mRoamers[i].mIsLeaving = 1;
            mRoamers[i].mImageIndex = 3;
            mRoamers[i].mIsSoundRoamer = 0;
            mBlendRoamerIndex = i;
            mRoamers[i].mSoundTimer = 1;
            leavingCount++;
        }
    }
    if (leavingCount != 0) {
        mRoamers[mBlendRoamerIndex].mIsSoundRoamer = 1;
    } else {
        mRoamers[mBlendRoamerIndex].mIsSoundRoamer = 0;
    }
}

void RoamerTrapScene::DrawRoamers() {
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsVisible != 0) {
            s32 pixelRow;
            s32 pixelColumn;
            s32 lowerField;
            s32 isMovingRight;
            u8 rowImageIndex;
            s32 imageTableIndex;
            u8 fadeLevel;
            s32 sign = -1;
            pixelColumn = mRoamers[i].mPosX >> 12;
            isMovingRight = mRoamers[i].mIsMovingRight;
            lowerField = mRoamers[i].mPriority;
            fadeLevel = mRoamers[i].mFadeLevel;
            rowImageIndex = mRoamers[i].mImageIndex;
            pixelRow = mRoamers[i].mPosY >> 12;
            imageTableIndex = isMovingRight * 7 + rowImageIndex;
            if (fadeLevel != 0) {
                sign = 1;
            }
            AddOamEntriesWithScaleAndAngle(1, gRoamerEntriesByDirectionAndImage[imageTableIndex], pixelColumn, pixelRow,
                                           -1, lowerField, 4096, 4096, 0, sign);
        }
    }
}

const u8 gIntroActorStandImages[8] = {0, 1, 2, 3, 4, 3, 2, 1};

void RoamerTrapScene::EnterNumberingIfTimeUpOrAllTrapped() {
    if (mSecondsRemaining == 0 && mIsDrawingEnabled != 0) {
        mIsSuccess = 0;
        mState = ROAMER_TRAP_SCENE_STATE_NUMBERING;
        mTimer = 96;
        RequestDasherStop();
        mIsTimeUp = 1;
        return;
    }
    s32 freeFound = 0;
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0 && mRoamers[i].mIsTrapped == 0) {
            freeFound++;
            break;
        }
    }
    if (freeFound != 0) {
        return;
    }
    mState = ROAMER_TRAP_SCENE_STATE_NUMBERING;
    mTimer = 96;
    RequestDasherStop();
    mIsSuccess = 1;
}

void RoamerTrapScene::EnableDrawingAfterFadeIn() {
    if (mIsDrawingEnabled != 0) {
        return;
    }
    s32 hasEarlyStateRoamer = 0;
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0 && mRoamers[i].mState <= ROAMER_STATE_FADE_THEN_MOVE_TRAP) {
            hasEarlyStateRoamer++;
            break;
        }
    }
    if (hasEarlyStateRoamer != 0) {
        return;
    }
    RemoveButtonsOfKind(13);
    mIsDrawingEnabled++;
}

void RoamerTrapScene::AddMarker(s32 roamerIndex) {
    for (s32 i = 0; i < 16; i++) {
        if (mMarkers[i].mIsActive == 0) {
            mMarkers[i].mIsActive = 1;
            mMarkers[i].mIsVisible = 1;
            mMarkers[i].mPosX = mRoamers[roamerIndex].mPosX;
            mMarkers[i].mPosY = mRoamers[roamerIndex].mPosY - 0x18000;
            mMarkers[i].mTimer = 96;
            return;
        }
    }
}

void RoamerTrapScene::AdvanceMarkers() {
    for (s32 i = 0; i < 16; i++) {
        if (mMarkers[i].mIsActive != 0) {
            if (mMarkers[i].mTimer != 0) {
                mMarkers[i].mTimer--;
                if (mMarkers[i].mTimer < (s8) 0) {
                    mMarkers[i].mTimer = 0;
                }
            } else {
                mMarkers[i].mIsActive = 0;
                mMarkers[i].mIsVisible = 0;
            }
        }
    }
}

void RoamerTrapScene::DrawMarkers() {
    for (s32 i = 0; i < 16; i++) {
        if (mMarkers[i].mIsVisible != 0) {
            s32 pixelColumn = mMarkers[i].mPosX >> 12;
            s32 pixelRow = mMarkers[i].mPosY >> 12;
            if (pixelRow <= 8) {
                pixelRow = 8;
            }
            if (pixelRow >= 184) {
                pixelRow = 184;
            }
            DrawEntriesOnLower(gRoamerTrapMarkerEntriesPointer, pixelColumn, pixelRow, -1, -1);
        }
    }
}

KindTableRecord gRoamerTrapSceneRecord = {{CreateRoamerTrapScene, 354, 354}, 1, 11, gRoamerTrapSceneArchiveSlots};

void RoamerTrapScene::StartCountdownIfDrawingEnabled() {
    if (mIsDrawingEnabled == 0) {
        return;
    }
    if (mIsCountdownStarted != 0) {
        return;
    }
    if ((u32) mRoundIndex >= 15) {
        mSecondsRemaining = 2;
    } else {
        mSecondsRemaining = 3;
    }
    mSecondFrames = 0;
    mIsCountdownShown = 1;
    mIsCountdownStarted = 1;
    StartSound2(NCS_SE_MGT_COUNT_TIMER_1);
}

void RoamerTrapScene::AdvanceCountdown() {
    if (mIsCountdownStarted == 0) {
        return;
    }
    if (mSecondsRemaining == 0) {
        return;
    }
    mSecondFrames++;
    if (mSecondFrames >= FRAMES_PER_SECOND) {
        mSecondFrames = 0;
        mSecondsRemaining--;
        if ((s16) mSecondsRemaining < 0) {
            mSecondsRemaining = 0;
        }
        if (mSecondsRemaining != 0) {
            StartSound2(NCS_SE_MGT_COUNT_TIMER_1);
        } else {
            StartSound2(NCS_SE_MGT_COUNT_TIMER_0);
        }
    }
    if (mSecondsRemaining == 0) {
        mSecondsRemaining = 0;
        mSecondFrames = 0;
    }
}

void RoamerTrapScene::DrawCountdown() {
    if (mIsCountdownShown == 0) {
        return;
    }
    DrawNumberWithMatrix(128, 96, mSecondsRemaining, 1, 0, 2048, 0);
    DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[3], 128, 72, NULL);
}

void RoamerTrapScene::AddBurst(s32 roamerIndex) {
    for (s32 i = 0; i < 16; i++) {
        if (mBursts[i].mIsActive == 0) {
            mBursts[i].mPosX = mRoamers[roamerIndex].mPosX;
            mBursts[i].mPosY = mRoamers[roamerIndex].mPosY;
            mBursts[i].mImageShownFrames = 0;
            mBursts[i].mImageIndex = 0;
            mBursts[i].mIsActive = 1;
            mBursts[i].mIsVisible = 1;
            return;
        }
    }
}

void RoamerTrapScene::AdvanceBursts() {
    for (s32 i = 0; i < 16; i++) {
        if (mBursts[i].mIsActive != 0) {
            mBursts[i].mImageShownFrames++;
            if (mBursts[i].mImageShownFrames >= 4) {
                mBursts[i].mImageShownFrames = 0;
                mBursts[i].mImageIndex++;
                if (mBursts[i].mImageIndex >= 5) {
                    mBursts[i].mImageIndex = 0;
                    mBursts[i].mIsVisible = 0;
                    mBursts[i].mIsActive = 0;
                }
            }
        }
    }
}

void RoamerTrapScene::DrawBursts() {
    for (s32 i = 0; i < 16; i++) {
        if (mBursts[i].mIsVisible != 0) {
            DrawEntriesOnLower(gBurstEntriesByImageIndex[mBursts[i].mImageIndex], mBursts[i].mPosX >> 12,
                               mBursts[i].mPosY >> 12, -1, -1);
        }
    }
}

void RoamerTrapScene::AddOrderNumbersForTrapped() {
    for (s32 i = 0; i < 16; i++) {
        if (mRoamers[i].mIsActive != 0 && mRoamers[i].mState == ROAMER_STATE_ADD_BURST_AND_REMOVE) {
            AddOrderNumber(i);
        }
    }
}

RoamerTrapSceneIndexFn gDasherStateAdvanceFuncs[9] = {&RoamerTrapScene::AdvanceRiseThenEnterTimer,
                                                      &RoamerTrapScene::AdvanceTimerThenEnterRandomRun,
                                                      &RoamerTrapScene::AdvanceRunLeft,
                                                      &RoamerTrapScene::AdvanceRunRight,
                                                      &RoamerTrapScene::AdvanceTimerThenEnterOppositeRun,
                                                      &RoamerTrapScene::AdvanceRunOutThenEnterStop,
                                                      &RoamerTrapScene::AdvanceStopAndLoadImages,
                                                      &RoamerTrapScene::NopDasherStateAdvance,
                                                      &RoamerTrapScene::AdvanceEndPoseRiseThenImages};

void RoamerTrapScene::AddOrderNumber(s32 roamerIndex) {
    for (s32 i = 0; i < 16; i++) {
        if (mOrderNumbers[i].mIsActive == 0) {
            mOrderNumbers[i].mIsActive = 1;
            mOrderNumbers[i].mIsVisible = 0;
            mOrderNumbers[i].mPosX = mRoamers[roamerIndex].mPosX;
            mOrderNumbers[i].mPosY = mRoamers[roamerIndex].mPosY - 0x10000;
            mOrderNumbers[i].mTimer = mRoamers[roamerIndex].mTrapOrder * 60 + 16;
            mOrderNumbers[i].mStep = ORDER_NUMBER_STEP_TIMER_THEN_START_RISE;
            mOrderNumbers[i].mOrder = mRoamers[roamerIndex].mTrapOrder;
            return;
        }
    }
}

void RoamerTrapScene::AdvanceOrderNumbers() {
    for (s32 i = 0; i < 16; i++) {
        if (mOrderNumbers[i].mIsActive != 0) {
            if (mOrderNumbers[i].mStep == ORDER_NUMBER_STEP_TIMER_THEN_START_RISE) {
                if (mOrderNumbers[i].mTimer != 0) {
                    mOrderNumbers[i].mTimer--;
                    if ((s16) mOrderNumbers[i].mTimer < 0) {
                        mOrderNumbers[i].mTimer = 0;
                    }
                } else {
                    StartSound2(NCS_SE_MGS_TOUCH2);
                    mOrderNumbers[i].mVelocityY = -1024;
                    mOrderNumbers[i].mTimer = 16;
                    mOrderNumbers[i].mStep++;
                    mOrderNumbers[i].mIsVisible = 1;
                }
            } else if (mOrderNumbers[i].mStep == ORDER_NUMBER_STEP_RISE_UNTIL_TIMER_ENDS) {
                mOrderNumbers[i].mPosY += mOrderNumbers[i].mVelocityY;
                mOrderNumbers[i].mVelocityY -= 128;
                if (mOrderNumbers[i].mTimer != 0) {
                    mOrderNumbers[i].mTimer--;
                    if ((s16) mOrderNumbers[i].mTimer < 0) {
                        mOrderNumbers[i].mTimer = 0;
                    }
                } else {
                    mOrderNumbers[i].mTimer = 24;
                    mOrderNumbers[i].mStep++;
                }
            }
        }
    }
}

BOOL RoamerTrapScene::IsAnyOrderNumberBusy() {
    s32 busyCount = 0;
    for (s32 i = 0; i < 16; i++) {
        if (mOrderNumbers[i].mIsActive != 0 && mOrderNumbers[i].mStep != ORDER_NUMBER_STEP_RISE_TIMER_ENDED) {
            busyCount++;
        }
    }
    return busyCount != 0;
}

void RoamerTrapScene::ClearOrderNumbers() {
    for (s32 i = 0; i < 16; i++) {
        mOrderNumbers[i].mIsActive = 0;
        mOrderNumbers[i].mIsVisible = 0;
    }
}

void RoamerTrapScene::DrawOrderNumbers() {
    for (s32 i = 0; i < 16; i++) {
        if (mOrderNumbers[i].mIsVisible != 0) {
            s32 pixelColumn = mOrderNumbers[i].mPosX >> 12;
            s32 pixelRow = mOrderNumbers[i].mPosY >> 12;
            if (pixelRow <= 8) {
                pixelRow = 8;
            }
            if (pixelRow >= 184) {
                pixelRow = 184;
            }
            DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[mOrderNumbers[i].mOrder + 1], pixelColumn, pixelRow, NULL);
        }
    }
}

void RoamerTrapScene::ClearIntroActor() {
    mIntroActors[0].mIsVisible = 0;
    mIntroActors[0].mIsActive = 0;
}

void RoamerTrapScene::StartIntroActor() {
    mIntroActors[0].mPosX = 0xa0000;
    mIntroActors[0].mPosY = 0x60000;
    mIntroActors[0].mIsActive = 1;
    mIntroActors[0].mIsVisible = 1;
    mIntroActors[0].mState = INTRO_ACTOR_STATE_START;
    mIntroActors[0].mImageIndex = 0;
    mIntroActors[0].mAngle = 0;
    mIntroActors[0].mImageShownFrames = 0;
    mIntroActors[0].mCounter = 0;
    mIntroActors[0].mUnk_1b = 0;
    mIntroActors[0].mSequenceIndex = 0;
    mIntroActors[0].mStep = INTRO_ACTOR_STEP_LOWER;
}

void RoamerTrapScene::AdvanceIntroActor() {
    if (mIntroActors[0].mIsActive == 0) {
        return;
    }
    (this->*gIntroActorStateAdvanceFuncs[mIntroActors[0].mState])(0);
}

void RoamerTrapScene::AdvanceStartThenEnterMoveIn(s32 actorIndex) {
    mIntroActors[actorIndex].mState = INTRO_ACTOR_STATE_MOVE_IN;
    mIntroActors[actorIndex].mCounter = 64;
    mIntroActors[actorIndex].mVelocityX = -0xb00;
}

void RoamerTrapScene::AdvanceMoveInThenEnterPose(s32 actorIndex) {
    mIntroActors[actorIndex].mImageShownFrames++;
    if (mIntroActors[actorIndex].mImageShownFrames >= 8) {
        mIntroActors[actorIndex].mImageShownFrames = 0;
        mIntroActors[actorIndex].mSequenceIndex++;
        if (mIntroActors[actorIndex].mSequenceIndex >= 8) {
            mIntroActors[actorIndex].mSequenceIndex = 0;
        }
        mIntroActors[actorIndex].mImageIndex = gIntroActorMoveImages[mIntroActors[actorIndex].mSequenceIndex];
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
    mIntroActors[actorIndex].mState = INTRO_ACTOR_STATE_STAND;
    mIntroActors[actorIndex].mSequenceIndex = 0;
    mIntroActors[actorIndex].mImageIndex = 0;
    mIntroActors[actorIndex].mImageShownFrames = 0;
    mIntroActors[actorIndex].mVelocityX = 0;
}

void RoamerTrapScene::AdvanceStandThenEnterLower(s32 actorIndex) {
    mIntroActors[actorIndex].mImageShownFrames++;
    if (mIntroActors[actorIndex].mImageShownFrames < 8) {
        return;
    }
    mIntroActors[actorIndex].mImageShownFrames = 0;
    mIntroActors[actorIndex].mSequenceIndex++;
    if (mIntroActors[actorIndex].mSequenceIndex < 8) {
        mIntroActors[actorIndex].mImageIndex = gIntroActorStandImages[mIntroActors[actorIndex].mSequenceIndex];
        return;
    }
    mIntroActors[actorIndex].mSequenceIndex = 0;
    mIntroActors[actorIndex].mImageIndex = 0;
    mIntroActors[actorIndex].mState = INTRO_ACTOR_STATE_LOWER_RISE;
    mIntroActors[actorIndex].mCounter = 0;
    mIntroActors[actorIndex].mVelocityY = 0x1000;
    StartSound2(NCS_SE_MGS_TURNOFF);
}

void RoamerTrapScene::AdvanceLowerThenRise(s32 actorIndex) {
    if (mIntroActors[actorIndex].mStep == INTRO_ACTOR_STEP_LOWER) {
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
    } else if (mIntroActors[actorIndex].mStep == INTRO_ACTOR_STEP_RISE) {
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
        mIntroActors[actorIndex].mStep = INTRO_ACTOR_STEP_LOWER;
        mIntroActors[actorIndex].mState = INTRO_ACTOR_STATE_END_INTRO;
    }
}

void RoamerTrapScene::AdvanceTimerThenEndIntro(s32 actorIndex) {
    if (mIntroActors[actorIndex].mCounter != 0) {
        mIntroActors[actorIndex].mCounter--;
        return;
    }
    mIntroActors[actorIndex].mIsVisible = 0;
    mIntroActors[actorIndex].mIsActive = 0;
    HideIntroImage();
    gMainDispcntFlags |= 4;
    gSubDispcntFlags |= 1;
    StartSound2(NCS_SE_MGS_TOFF);
    mState = ROAMER_TRAP_SCENE_STATE_DRAWING;
    EnterFadeForMovingRoamers();
    StartDasher();
    StartSound2(NCS_SE_MGS_TKIERU);
}

void RoamerTrapScene::DrawIntroActor() {
    if (mIntroActors[0].mIsVisible == 0) {
        return;
    }
    AddOamEntriesWithScaleAndAngle(0, gIntroActorEntriesByImageIndex[mIntroActors[0].mImageIndex],
                                   mIntroActors[0].mPosX >> 12, mIntroActors[0].mPosY >> 12, -1, 0, 0x1000, 0x1000,
                                   mIntroActors[0].mAngle, -1);
}

void RoamerTrapScene::HideIntroImage() {
    mUnk_2a88 = 0;
    mIsIntroImageVisible = 0;
}

void RoamerTrapScene::ShowIntroImage() {
    mIntroImagePosX = 0x50000;
    mIntroImagePosY = 0x40000;
    mUnk_2a88 = 1;
    mIsIntroImageVisible = 1;
}

void RoamerTrapScene::NopIntro() {}

void RoamerTrapScene::DrawIntroImage() {
    if (mIsIntroImageVisible == 0) {
        return;
    }
    DrawEntriesOnUpper(gIntroImageEntriesPointer, mIntroImagePosX >> 12, mIntroImagePosY >> 12, -1, -1);
}

void RoamerTrapScene::AdvanceBlink() {
    if (mBlinkStep >= 8) {
        return;
    }
    mBlinkFrames++;
    if (mBlinkFrames >= gBlinkStepFrameCounts[mBlinkStep]) {
        mBlinkStep++;
        mBlinkFrames = 0;
        if (mBlinkStep & 1) {
            SetMainBg3Scroll(0, 0);
        } else {
            SetMainBg3Scroll(0, 256);
        }
    }
    if (mBlinkStep >= 8) {
        SetMainBg3Scroll(0, 0);
    }
}

void RoamerTrapScene::ClearDasher() {
    mDashers[0].mIsActive = 0;
    mDashers[0].mIsVisible = 0;
}

void RoamerTrapScene::StartDasher() {
    mDashers[0].mIsActive = 1;
    mDashers[0].mPosX = 0x80000;
    mDashers[0].mPosY = 0x100000;
    mDashers[0].mVelocityX = 0;
    mDashers[0].mVelocityY = -0x1800;
    mDashers[0].mImageShownFrames = 0;
    mDashers[0].mTimer = 0;
    mDashers[0].mState = DASHER_STATE_RISE_THEN_TIMER;
    mDashers[0].mImageIndex = 8;
    mDashers[0].mIsMovingRight = 0;
    mDashers[0].mIsStopRequested = 0;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 0, 12, 12, 16);
}

void RoamerTrapScene::AdvanceDasher() {
    if (mDashers[0].mIsActive == 0) {
        return;
    }
    (this->*gDasherStateAdvanceFuncs[mDashers[0].mState])(0);
}

s32 gRoamerTrapSceneArchiveSlots[2] = {0x19, 0x2f};

void RoamerTrapScene::AdvanceRiseThenEnterTimer(s32 dasherIndex) {
    mDashers[dasherIndex].mIsVisible = 1;
    mDashers[dasherIndex].mPosY += mDashers[dasherIndex].mVelocityY;
    mDashers[dasherIndex].mVelocityY -= 0x100;
    if ((mDashers[dasherIndex].mPosY >> 12) > 192) {
        return;
    }
    mDashers[dasherIndex].mPosY = 0xc0000;
    mDashers[dasherIndex].mVelocityY = 0;
    mDashers[dasherIndex].mState = DASHER_STATE_TIMER_THEN_RANDOM_RUN;
    mDashers[dasherIndex].mTimer = 48;
    OpenButton(13, 128, 64, 1, -1, 16);
}

void RoamerTrapScene::AdvanceTimerThenEnterRandomRun(s32 dasherIndex) {
    u8 standIndex = mDashers[dasherIndex].mImageIndex - 8;
    if (standIndex < 2) {
        mDashers[dasherIndex].mImageShownFrames++;
        if (mDashers[dasherIndex].mImageShownFrames >= gDasherStandFrameCounts[standIndex]) {
            mDashers[dasherIndex].mImageShownFrames = 0;
            mDashers[dasherIndex].mImageIndex++;
        }
    }
    if (mDashers[dasherIndex].mTimer != 0) {
        mDashers[dasherIndex].mTimer--;
        return;
    }
    gMainDispcntFlags &= ~4;
    SetMainBg3Scroll(0, 256);
    u32 randomValue = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
    mDashers[dasherIndex].mState = gDasherFirstRunStates[(randomValue >> 16 & 0x7fff) * 2 >> 15];
    mDashers[dasherIndex].mImageShownFrames = 0;
    mDashers[dasherIndex].mImageIndex = 0;
    if (mDashers[dasherIndex].mState == DASHER_STATE_RUN_LEFT) {
        mDashers[dasherIndex].mIsMovingRight = 0;
        mDashers[dasherIndex].mVelocityX = -0x4800;
        mDashers[dasherIndex].mPosX = 0x180000;
    } else {
        mDashers[dasherIndex].mIsMovingRight = 1;
        mDashers[dasherIndex].mVelocityX = 0x4800;
        mDashers[dasherIndex].mPosX = -0x80000;
    }
    if (mDashers[dasherIndex].mIsStopRequested != 0) {
        mDashers[dasherIndex].mState = DASHER_STATE_RUN_OUT_THEN_STOP;
    }
}

void RoamerTrapScene::AdvanceRunLeft(s32 dasherIndex) {
    mDashers[dasherIndex].mImageShownFrames++;
    if (mDashers[dasherIndex].mImageShownFrames >= 4) {
        mDashers[dasherIndex].mImageShownFrames = 0;
        mDashers[dasherIndex].mImageIndex++;
        if (mDashers[dasherIndex].mImageIndex >= 4) {
            mDashers[dasherIndex].mImageIndex = 0;
        }
    }
    mDashers[dasherIndex].mPosX += mDashers[dasherIndex].mVelocityX;
    s32 pixelColumn = mDashers[dasherIndex].mPosX >> 12;
    if (pixelColumn <= 64) {
        if (mDashers[dasherIndex].mVelocityX <= -0x800) {
            mDashers[dasherIndex].mVelocityX += 0x80;
        }
    } else {
        if (mDashers[dasherIndex].mVelocityX >= -0x7000) {
            mDashers[dasherIndex].mVelocityX -= 0x400;
        }
    }
    if (pixelColumn > -32) {
        return;
    }
    mDashers[dasherIndex].mPosX = -0x20000;
    mDashers[dasherIndex].mVelocityX = 0;
    mDashers[dasherIndex].mState = DASHER_STATE_TIMER_THEN_OPPOSITE_RUN;
    mDashers[dasherIndex].mTimer = 8;
    mDashers[dasherIndex].mIsVisible = 0;
    if (mDashers[dasherIndex].mIsStopRequested != 0) {
        mDashers[dasherIndex].mState = DASHER_STATE_STOP_AND_LOAD_IMAGES;
    }
}

void RoamerTrapScene::AdvanceRunRight(s32 dasherIndex) {
    mDashers[dasherIndex].mImageShownFrames++;
    if (mDashers[dasherIndex].mImageShownFrames >= 4) {
        mDashers[dasherIndex].mImageShownFrames = 0;
        mDashers[dasherIndex].mImageIndex++;
        if (mDashers[dasherIndex].mImageIndex >= 4) {
            mDashers[dasherIndex].mImageIndex = 0;
        }
    }
    mDashers[dasherIndex].mPosX += mDashers[dasherIndex].mVelocityX;
    s32 pixelColumn = mDashers[dasherIndex].mPosX >> 12;
    if (pixelColumn >= 192) {
        if (mDashers[dasherIndex].mVelocityX >= 0x800) {
            mDashers[dasherIndex].mVelocityX -= 0x80;
        }
    } else {
        if (mDashers[dasherIndex].mVelocityX <= 0x7000) {
            mDashers[dasherIndex].mVelocityX += 0x400;
        }
    }
    if (pixelColumn < 288) {
        return;
    }
    mDashers[dasherIndex].mVelocityX = 0;
    mDashers[dasherIndex].mPosX = 0x120000;
    mDashers[dasherIndex].mState = DASHER_STATE_TIMER_THEN_OPPOSITE_RUN;
    mDashers[dasherIndex].mTimer = 8;
    mDashers[dasherIndex].mIsVisible = 0;
    if (mDashers[dasherIndex].mIsStopRequested != 0) {
        mDashers[dasherIndex].mState = DASHER_STATE_STOP_AND_LOAD_IMAGES;
    }
}

void RoamerTrapScene::AdvanceTimerThenEnterOppositeRun(s32 dasherIndex) {
    if (mDashers[dasherIndex].mIsStopRequested != 0) {
        mDashers[dasherIndex].mState = DASHER_STATE_STOP_AND_LOAD_IMAGES;
        return;
    }
    if (mDashers[dasherIndex].mTimer != 0) {
        mDashers[dasherIndex].mTimer--;
        return;
    }
    mDashers[dasherIndex].mIsVisible = 1;
    if ((mDashers[dasherIndex].mPosX >> 12) < 0) {
        mDashers[dasherIndex].mIsMovingRight = 1;
        mDashers[dasherIndex].mPosX = -0x80000;
        mDashers[dasherIndex].mVelocityX = 0x4800;
        mDashers[dasherIndex].mState = DASHER_STATE_RUN_RIGHT;
    } else {
        mDashers[dasherIndex].mIsMovingRight = 0;
        mDashers[dasherIndex].mPosX = 0x180000;
        mDashers[dasherIndex].mVelocityX = -0x4800;
        mDashers[dasherIndex].mState = DASHER_STATE_RUN_LEFT;
    }
}

void RoamerTrapScene::AdvanceRunOutThenEnterStop(s32 dasherIndex) {
    mDashers[dasherIndex].mImageShownFrames++;
    if (mDashers[dasherIndex].mImageShownFrames >= 8) {
        mDashers[dasherIndex].mImageShownFrames = 0;
        mDashers[dasherIndex].mImageIndex++;
        if (mDashers[dasherIndex].mImageIndex >= 4) {
            mDashers[dasherIndex].mImageIndex = 0;
        }
    }
    mDashers[dasherIndex].mPosX += mDashers[dasherIndex].mVelocityX;
    s32 pixelColumn = mDashers[dasherIndex].mPosX >> 12;
    if (mDashers[dasherIndex].mIsMovingRight != 0) {
        if (pixelColumn >= 288) {
            mDashers[dasherIndex].mState = DASHER_STATE_STOP_AND_LOAD_IMAGES;
            return;
        }
        if (mDashers[dasherIndex].mVelocityX <= 0x3000) {
            mDashers[dasherIndex].mVelocityX += 0x200;
        }
    } else {
        if (pixelColumn <= -32) {
            mDashers[dasherIndex].mState = DASHER_STATE_STOP_AND_LOAD_IMAGES;
            return;
        }
        if (mDashers[dasherIndex].mVelocityX >= -0x3000) {
            mDashers[dasherIndex].mVelocityX -= 0x200;
        }
    }
}

const s32 gRoamerSpeedKindByPattern[15] = {1, 1, 1, 3, 3, 1, 5, 1, 2, 6, 3, 4, 1, 5, 8};

void RoamerTrapScene::AdvanceStopAndLoadImages(s32 dasherIndex) {
    mDashers[dasherIndex].mVelocityX = 0;
    mDashers[dasherIndex].mVelocityY = 0;
    mDashers[dasherIndex].mIsVisible = 0;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MG_TERESA_D_2D_MG_TERESA_TEN_NCG_BIN);
    UncompressToHalfwords(fileData, OBJ_VRAM_PTR);
    mDashers[dasherIndex].mState = DASHER_STATE_NOP;
    FreeBlockIfNotNull(fileData);
}

void RoamerTrapScene::NopDasherStateAdvance(s32 dasherIndex) {}

void RoamerTrapScene::AdvanceEndPoseRiseThenImages(s32 dasherIndex) {
    if ((mDashers[dasherIndex].mPosY >> 12) == 192) {
        mDashers[dasherIndex].mImageShownFrames++;
        if (mIsSuccess != 0) {
            if (mDashers[dasherIndex].mImageIndex >= 3) {
                return;
            }
            if (mDashers[dasherIndex].mImageShownFrames < 4) {
                return;
            }
            mDashers[dasherIndex].mImageShownFrames = 0;
            mDashers[dasherIndex].mImageIndex++;
        } else {
            if (mDashers[dasherIndex].mImageIndex >= 6) {
                return;
            }
            if (mDashers[dasherIndex].mImageShownFrames < 8) {
                return;
            }
            mDashers[dasherIndex].mImageShownFrames = 0;
            mDashers[dasherIndex].mImageIndex++;
        }
        return;
    }
    mDashers[dasherIndex].mIsVisible = 1;
    mDashers[dasherIndex].mPosY += mDashers[dasherIndex].mVelocityY;
    mDashers[dasherIndex].mVelocityY -= 0x200;
    if ((mDashers[dasherIndex].mPosY >> 12) > 192) {
        return;
    }
    mDashers[dasherIndex].mPosY = 0xc0000;
    mDashers[dasherIndex].mVelocityY = 0;
    mDashers[dasherIndex].mImageShownFrames = 0;
    if (mIsSuccess != 0) {
        mDashers[dasherIndex].mImageIndex = 0;
    }
}

void RoamerTrapScene::DrawDasher() {
    if (mDashers[0].mIsVisible == 0) {
        return;
    }
    s32 pixelColumn = mDashers[0].mPosX >> 12;
    s32 pixelRow = mDashers[0].mPosY >> 12;
    s32 imageIndex = mDashers[0].mImageIndex;
    if (mDashers[0].mIsMovingRight != 0) {
        imageIndex += 4;
    }
    DrawEntriesOnUpper(mDashers[0].mState == DASHER_STATE_END_POSE_RISE_THEN_IMAGES ? gDasherEndPoseImages[imageIndex]
                                                                                    : gDasherImages[imageIndex],
                       pixelColumn, pixelRow, -1, -1);
}

void RoamerTrapScene::RequestDasherStop() {
    if (mDashers[0].mIsActive != 0) {
        mDashers[0].mIsStopRequested = 1;
    }
}

void RoamerTrapScene::EnterDasherEndPose() {
    if (mIsSuccess != 0) {
        mDashers[0].mImageIndex = 3;
    } else {
        mDashers[0].mImageIndex = 4;
    }
    mDashers[0].mPosX = 0x80000;
    mDashers[0].mPosY = 0x100000;
    mDashers[0].mVelocityY = -0x1800;
    mDashers[0].mImageShownFrames = 0;
    mDashers[0].mIsMovingRight = 0;
    mDashers[0].mState = DASHER_STATE_END_POSE_RISE_THEN_IMAGES;
    mDashers[0].mIsVisible = 1;
    mIsCountdownShown = 0;
}
