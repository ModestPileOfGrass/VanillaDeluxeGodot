#include "ov128/chain.h"
#include "ov128/jump_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/ribbon_scene.h"
#include "ov128/find_scene.h"
#include "types.h"
#include "ov128/common.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov127/common.h"
#include "ov127/character.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov128/drop_bin_scene.h"
#include "autoload_2/sine_table.h"
#include "main/touch_record.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov128/value_table_scene.h"
#include "fixed_vector_math_3.h"
#include "ov130/frame_sequence.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/common.h"
#include "ov128/oam_source_entries.h"
#include "fixed12.h"
#include "timing.h"
#include "ov127/chain_oam_entries_by_image_index.h"
#include "ov127/flyer_entries_for_index.h"
#include "ov127/segment_image0_entries.h"
#include "ov127/segment_image1_image3_entries.h"
#include "ov127/segment_image2_entry.h"
#include "ov127/segment_image4_image7_entries.h"

extern const s32 gChainCountByLatestValue[10];

KindTableRecord gChainSceneRecord = {{CreateChainScene, 353, 353}, 2, 14, gChainSceneArchiveSlots};
s32 gChainCount = 3;
const s16 gMoveKindByLatestValue[10] = {0x0, 0x0, 0x0, 0x1, 0x1, 0x2, 0x2, 0x2, 0x3, 0x3};

s32 gInitialTargetAmount = 10;

u16 gUnreadChainExecuteSum;

u16 gSharedAppearanceIndices[4];

s32 gChainSceneArchiveSlots[2] = {0x10, 0x2f};

u16 gAppearanceByIndex[16];

RiseMarker gRiseMarker[1];

s16 gMoveKind;

OamSourceEntry *gSegmentImages[11] = {gSegmentImage0EntriesPointer,
                                      gSegmentImage1EntriesPointer,
                                      gSegmentImageEntry2Pointer,
                                      gSegmentImage3EntryTable[0],
                                      gSegmentImage4EntriesPointer,
                                      gChainHeadShrinkEntries.mHeadMoveShrinkEntries,
                                      gChainHeadShrinkEntries.mHeadReactionShrinkEntries,
                                      gSegmentImageEntryTable[0],
                                      gSegmentImageEntryTable[3],
                                      gSegmentImageEntryTable[6],
                                      gSegmentImageEntryTable[9]};

u16 gSharedAppearanceBits;
// Not read. The data order of this file needs this object here; what it held is not known.
static const s16 sUnreadPair[2] = {1, 2};

Chain::Chain() {}

Process *CreateChainScene(void) {
    return new ChainScene();
}

void ChainScene::LoadMainAndSubBg3() {
    void *charData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN);
    void *screenData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN);
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1214;
    UncompressToHalfwords(charData, G2_GetBG3CharPtr());
    GX_LoadBG3Scr(screenData, 0, 2048);
    GX_LoadBGPltt(paletteData, 96, 416);
    gMainDispcntFlags |= 8;
    FreeBlockIfNotNull(charData);
    FreeBlockIfNotNull(screenData);
    FreeBlockIfNotNull(paletteData);
    charData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN);
    screenData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN);
    paletteData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x614;
    UncompressToHalfwords(charData, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(screenData, 0, 2048);
    GXS_LoadBGPltt(paletteData, 96, 416);
    gSubDispcntFlags |= 8;
    FreeBlockIfNotNull(charData);
    FreeBlockIfNotNull(screenData);
    FreeBlockIfNotNull(paletteData);
}

static inline void CopyPlaneVector(PlaneVector *destination, const PlaneVector &source) {
    destination->mX = source.mX;
    destination->mY = source.mY;
}

static inline void AddPlaneVectorInPlace(PlaneVector *destination, const PlaneVector &addend) {
    destination->mX += addend.mX;
    destination->mY += addend.mY;
}

s32 ChainScene::TryInitOnCreate() {
    LoadMainAndSubBg3();
    u8 *objNcgData = (u8 *) LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_HANA_SAGASE_NCG_BIN);
    void *objNclData = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_HANA_SAGASE_NCL_BIN);
    UncompressToHalfwords(objNcgData, OBJ_VRAM_PTR);
    UncompressToHalfwords(objNcgData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objNclData, 0, 192);
    GX_LoadOBJPltt(objNclData, 0, 192);
    FreeBlockIfNotNull(objNcgData);
    FreeBlockIfNotNull(objNclData);
    mTargetAmount = gInitialTargetAmount;
    mShownAmount = mTargetAmount;
    SetScreenGap(32);
    ResetForStartCode(-1);
    gSegmentImageEntryTable[0]->mUnk_00 = (gSegmentImageEntryTable[0]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[1]->mUnk_00 = (gSegmentImageEntryTable[1]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[2]->mUnk_00 = (gSegmentImageEntryTable[2]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[3]->mUnk_00 = (gSegmentImageEntryTable[3]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[4]->mUnk_00 = (gSegmentImageEntryTable[4]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[5]->mUnk_00 = (gSegmentImageEntryTable[5]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[6]->mUnk_00 = (gSegmentImageEntryTable[6]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[7]->mUnk_00 = (gSegmentImageEntryTable[7]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[8]->mUnk_00 = (gSegmentImageEntryTable[8]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[9]->mUnk_00 = (gSegmentImageEntryTable[9]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[10]->mUnk_00 = (gSegmentImageEntryTable[10]->mUnk_00 & 0xc1fffcff) | 0x100;
    gSegmentImageEntryTable[11]->mUnk_00 = (gSegmentImageEntryTable[11]->mUnk_00 & 0xc1fffcff) | 0x100;
    return 1;
}

void ChainScene::ResetForStartCode(s32 startCode) {
    if (startCode == 1) {
        mRoundIndex++;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
    } else if (startCode == 18) {
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
        if (gLiveObject != NULL) {
            gLiveObject->mTallyCount = 0;
        }
        SetLatestValueAndBeatBestIfLive(mTallyCount);
        mSecondsRemaining = 20;
    } else {
        s32 roundIndex = mRoundIndex;
        if (gLiveObject != NULL) {
            gLiveObject->mTallyCount = roundIndex;
        }
        mSecondsRemaining = 20;
    }
    ClearInactiveDropMarkers();
    ClearRiseMarker();
    InitChainsAndTarget();
}

void ChainScene::InitChainsAndTarget() {
    s32 roundIndex = mRoundIndex;
    s32 randomValue;
    if (roundIndex < 10) {
        gMoveKind = gMoveKindByLatestValue[roundIndex];
        gChainCount = gChainCountByLatestValue[roundIndex];
    } else {
        s32 moveKind = ComputeRandomMoveKind();
        gMoveKind = moveKind;
        if (moveKind == MOVE_KIND_THREE_COLUMN_GRID) {
            gChainCount = 15;
        } else {
            gChainCount = (AdvanceRandomAndSetCallerShifted() * 3 >> 12) + 3;
        }
    }
    if ((u32) mRoundIndex < 10) {
        RefreshSharedAppearanceIndices(2);
    } else {
        RefreshSharedAppearanceIndices(3);
    }
    s32 i;
    Chain *chain;
    i = 0;
    chain = mChains;
    if (i < (roundIndex = gChainCount)) {
        chain = mChains;
        do {
            chain->InitForMoveKind(i, mRoundIndex);
            i++;
            chain++;
        } while (i < (roundIndex = gChainCount));
    }
    randomValue = AdvanceRandomAndSetCallerShifted();
    roundIndex = randomValue * roundIndex >> 12;
    mTargetChain = &mChains[roundIndex];
    mTargetChain->mIsSilent = 0;
    mStartTimer = FRAMES_PER_SECOND;
    OpenButton(14, 128, 80, 1, -1, 16);
    mSecondTimer = FRAMES_PER_SECOND;
    mIsTargetTouched = 0;
    mHandlerFunc = &ChainScene::AdvanceStartTimerThenEnterTouch;
}

void ChainScene::AdvanceStartTimerThenEnterTouch() {
    if (!ApproachTargetValue(&mStartTimer, 0, 1)) {
        return;
    }
    RemoveButtonsOfKind(47);
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    EnterTouch();
}

void ChainScene::EnterTouch() {
    mTimer = 20 * FRAMES_PER_SECOND;
    mHandlerFunc = &ChainScene::AdvanceTouchOrCountdown;
}

void ChainScene::AdvanceTouchOrCountdown() {
    BOOL isNewlyDown = FALSE;
    u8 touchRecordIndex = gTouchRecordIndex;
    if (gTouchRecords[touchRecordIndex].mDown != 0) {
        if (gTouchRecords[touchRecordIndex].mDownChanged != 0) {
            isNewlyDown = TRUE;
        }
    }
    if (isNewlyDown != FALSE) {
        PlaneVector touchPoint(gTouchRecords[touchRecordIndex].mX << 12, gTouchRecords[touchRecordIndex].mY << 12);
        PlaneVector firstSegmentPos = mTargetChain->mSegmentPos[0];
        if (mTargetChain->IsTouchable() && mTargetChain->IsAnySegmentNearPoint(&touchPoint)) {
            mIsTargetTouched = 1;
            StartSound(NCS_SE_SYS_CORRECT_CHIME);
            if (mTargetChain->mHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle) {
                StartSound2(NCS_SE_MGS_HNIKO);
            } else {
                StartSound2(NCS_SE_MGS_HNIKORI);
            }
            if (gMoveKind == MOVE_KIND_AT_ALTERNATING_SIDE) {
                firstSegmentPos.mX -= 163840;
            }
            StartRiseMarker(firstSegmentPos.mX, firstSegmentPos.mY);
            EnterReveal();
            return;
        }
        s32 touchedChainIndex = -1;
        Chain *touchedChain;
        for (s32 i = 0; i < gChainCount; i++) {
            if (mChains[i].IsTouchable() && mChains[i].IsAnySegmentNearPoint(&touchPoint)) {
                touchedChainIndex = i;
                break;
            }
        }

        if (touchedChainIndex != -1) {
            touchedChain = &mChains[touchedChainIndex];
            if (mChains[touchedChainIndex].mHandlerFunc ==
                &Chain::AdvanceHeadAngleToTargetAngle) {
                StartSound2(NCS_SE_MGS_HMEZAME);
            } else {
                StartSound2(NCS_SE_MGS_HDAMAGE);
            }
            for (s32 i = 0; i < gChainCount; i++) {
                Chain *chainToReact = &mChains[i];
                PlaneVector *chainFirstSegment = &chainToReact->mSegmentPos[0];
                firstSegmentPos = *chainFirstSegment;
                chainToReact->StartReactionOrHeadBlink(firstSegmentPos.ComputeDistanceTo(&touchPoint.mX));
            }

            StartSound(NCS_SE_SYS_BUZZER);
            PlaneVector *touchedFirstSegment = &touchedChain->mSegmentPos[0];
            PlaneVector dropPos = *touchedFirstSegment;
            if (gMoveKind == MOVE_KIND_AT_ALTERNATING_SIDE) {
                dropPos.mX -= 163840;
            }
            AddDropMarker(dropPos.mX, dropPos.mY);
            s32 newSecondsRemaining = mSecondsRemaining - 10;
            if (newSecondsRemaining < 0) {
                newSecondsRemaining = 0;
            }
            mSecondsRemaining = newSecondsRemaining;
        }
    }
    if (!ApproachTargetValue(&mSecondTimer, 0, 1)) {
        return;
    }
    mSecondTimer = FRAMES_PER_SECOND;
    if (ApproachTargetValue(&mSecondsRemaining, 0, 1)) {
        StartSound(NCS_SE_SYS_BUZZER);
        EnterReveal();
    }
    if (mSecondsRemaining > 2) {
        StartSound2(NCS_SE_MGT_COUNT_TIMER_1);
    } else {
        StartSound2(NCS_SE_MGT_COUNT_TIMER_0);
    }
}

void ChainScene::EnterReveal() {
    for (s32 i = 0; i < gChainCount; i++) {
        mChains[i].mEnabled = 0;
    }
    if (mIsTargetTouched != 0) {
        mTimer = 3 * FRAMES_PER_SECOND;
    } else {
        mTimer = 228;
    }
    mHandlerFunc = &ChainScene::AdvanceRevealThenEnterByTouch;
}

void ChainScene::AdvanceRevealThenEnterByTouch() {
    mTimer--;
    if (mTimer == 0) {
        if (mIsTargetTouched != 0) {
            StartStateAndClearRevealIfLive(1);
            EnterNopHandler();
        } else {
            mTargetChain->mIsSilent = 1;
            StartStateAndClearRevealIfLive(18);
            EnterUntilTimerOrTouch();
        }
        mIsEntryEnabled = 0;
    } else if (mIsTargetTouched != 0) {
        if (mTimer == 90) {
            mTargetChain->StartShrinkOrHeadBlink();
        }
    } else if (mTimer == 138) {
        mTargetChain->StartShrinkOrHeadBlinkAfterMiss();
    }
}

void ChainScene::EnterNopHandler() {
    mHandlerFunc = &ChainScene::NopHandlerFromRevealTouched;
}

void ChainScene::NopHandlerFromRevealTouched() {}

void ChainScene::EnterUntilTimerOrTouch() {
    mTimer = 3 * FRAMES_PER_SECOND;
    mHandlerFunc = &ChainScene::AdvanceUntilTimerOrTouch;
}

void ChainScene::AdvanceUntilTimerOrTouch() {
    ApproachTargetValue(&mTimer, 0, 1);
    if (mTimer >= 2 * FRAMES_PER_SECOND) {
        return;
    }
    if (mTimer != 0) {
        BOOL isNewlyDown = FALSE;
        u8 touchRecordIndex = gTouchRecordIndex;
        if (gTouchRecords[touchRecordIndex].mDown != 0) {
            if (gTouchRecords[touchRecordIndex].mDownChanged != 0) {
                isNewlyDown = TRUE;
            }
        }
        if (isNewlyDown == FALSE) {
            return;
        }
    }
    mHandlerFunc = &ChainScene::NopHandler;
}

void ChainScene::NopHandler() {}

s32 ChainScene::AdvanceOnExecute() {
    gUnreadChainExecuteSum += 2048;
    (this->*mHandlerFunc)();
    for (s32 i = 0; i < gChainCount; i++) {
        mChains[i].UpdateSpeedAndHandlerFunc();
    }
    for (s32 i = 0; i < gChainCount; i++) {
        mChains[i].AdvanceWaveAngle();
    }
    UpdateDropMarkers();
    UpdateRiseMarker(&mSecondsRemaining);
    return 1;
}

s32 ChainScene::DrawObject() {
    DrawTally(224, 20, 1);
    DrawDropMarkers();
    DrawRiseMarker();
    if (mHandlerFunc == &ChainScene::AdvanceTouchOrCountdown) {
        for (s32 i = 0; i < gChainCount; i++) {
            mChains[i].DrawSegments();
        }
    } else if (mHandlerFunc == &ChainScene::AdvanceRevealThenEnterByTouch) {
        if ((mIsTargetTouched != 0 && mTimer < 90) || (mIsTargetTouched == 0 && mTimer < 138)) {
            mTargetChain->DrawSegments();
        } else {
            for (s32 i = 0; i < gChainCount; i++) {
                mChains[i].DrawSegments();
            }
        }
    } else if (mHandlerFunc == &ChainScene::NopHandlerFromRevealTouched ||
               mHandlerFunc == &ChainScene::AdvanceUntilTimerOrTouch) {
        mTargetChain->DrawSegments();
    }
    mTargetChain->DrawSegmentsInRow();
    if (mHandlerFunc != &ChainScene::AdvanceStartTimerThenEnterTouch) {
        DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[3], 128, 16, NULL);
        DrawNumberWithMatrix(128, 40, mSecondsRemaining, 1, -1, 2048, 0);
    }
    return 1;
}

s32 ChainScene::Release() {
    AddToTableIfLive();
    return 1;
}

void Chain::InitForMoveKind(s32 chainIndex, s32 roundIndex) {
    mPlayingSoundId = 0;
    mSoundId = 0;
    mIsSilent = 1;
    mIndex = chainIndex;
    mReactionCount = 0;
    mWaveAngle = AdvanceRandomAndSetCaller() & 0xfff0;
    mWaveAnglePerCall = 1536;
    mIsReacting = 0;
    mIsStiff = 0;
    mHeadImageIndex = 2;
    mUnk_9c = roundIndex;
    mEnabled = 1;
    for (s32 i = 0; i < 5; i++) {
        mSegmentLength[i] = 65536;
    }
    mAppearance = RefreshAppearance(chainIndex, 255);
    switch (gMoveKind) {
        case MOVE_KIND_AT_ALTERNATING_SIDE:
            InitAtAlternatingSide(chainIndex);
            break;
        case MOVE_KIND_ROW_RANDOM_TARGET_ANGLE:
            InitRowWithRandomTargetAngle(chainIndex);
            break;
        case MOVE_KIND_RANDOM_POSITIONS:
            InitRandomPositions(chainIndex);
            break;
        case MOVE_KIND_THREE_COLUMN_GRID:
        default:
            InitInThreeColumnGrid(chainIndex);
            break;
    }
}

void Chain::InitAtAlternatingSide(s32 chainIndex) {
    mIsStiff = 1;
    mHeadExtraImageRemaining = 12288;
    mHeadImageIndex = 0;
    mWaveAnglePerCall = 512;
    mSpeed = 0;
    mTargetSpeed = 0;
    s32 lastChainIndex = gChainCount - 1;
    s32 chainFraction = FX_Div(chainIndex << 12, lastChainIndex << 12);
    s32 complementFraction = FX_Div((lastChainIndex - chainIndex) << 12, lastChainIndex << 12);
    s32 spanGrowth = (lastChainIndex - 2) * 8;
    PlaneVector basePos(0, 0);
    basePos.mY = (s32) (((s64) ((64 - spanGrowth) << 12) * chainFraction + 0x800) >> 12) +
                 (s32) (((s64) ((spanGrowth + 152) << 12) * complementFraction + 0x800) >> 12);
    if (chainIndex & 1) {
        basePos.mX = 688128;
    } else {
        basePos.mX = 229376;
    }
    mTargetAngle = -32768;
    mSegmentPos[0].mX = basePos.mX;
    mSegmentPos[0].mY = basePos.mY;
    mSegmentAngle[0] = mTargetAngle - 8192;
    for (s32 i = 1; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector segmentOffset(0, (16 + i * 2) << 12);
        segmentOffset.Rotate((mSegmentAngle[j] + 8192));
        mSegmentAngle[i] = mSegmentAngle[j] + 8192;
        CopyPlaneVector(&mSegmentPos[i], mSegmentPos[j].ComputeSum(&segmentOffset.mX));
    }
    RefreshSegmentsFromAnchor();
    PlaneVector firstSegmentOffset(0, -65536);
    mSegmentAngle[0] = mTargetAngle - 8192;
    firstSegmentOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], mSegmentPos[1].ComputeSum(&firstSegmentOffset.mX));
    mHandlerFunc = &Chain::AdvanceHeadAngleToTargetAngle;
    mMoveHandlerFunc = mHandlerFunc;
}

void Chain::AdvanceHeadAngleToTargetAngle() {
    ApproachTargetAngle(mSegmentAngle, mTargetAngle - 8192, 256);
}

void Chain::InitRowWithRandomTargetAngle(s32 chainIndex) {
    mSpeed = 2560;
    mTargetSpeed = 2560;
    s32 lastChainIndex = gChainCount - 1;
    s32 chainFraction = FX_Div(chainIndex << 12, lastChainIndex << 12);
    s32 complementFraction = FX_Div((lastChainIndex - chainIndex) << 12, lastChainIndex << 12);
    s32 spanGrowth = (lastChainIndex - 2) * 8;
    PlaneVector basePos(0, 0);
    basePos.mY = (s32) (((s64) ((40 - spanGrowth) << 12) * chainFraction + 0x800) >> 12) +
                 (s32) (((s64) ((spanGrowth + 152) << 12) * complementFraction + 0x800) >> 12);
    if (AdvanceRandomAndSetCaller() & 0x8000000) {
        mTargetAngle = -16384;
        basePos.mX = 524288;
        basePos.mX += AdvanceRandomAndSetCallerShifted() << 7;
    } else {
        mTargetAngle = 16384;
        basePos.mX = 524288;
        basePos.mX -= AdvanceRandomAndSetCallerShifted() << 7;
    }
    for (s32 i = 0; i < 5; i++) {
        mSegmentPos[i].mX = basePos.mX;
        mSegmentPos[i].mY = basePos.mY;
        if (mTargetAngle < 0) {
            mSegmentPos[i].mX += i * 131072;
        } else {
            mSegmentPos[i].mX -= i * 131072;
        }
        mSegmentAngle[i] = mTargetAngle;
    }
    RefreshSegmentsFromAnchor();
    mPlayingSoundId = 0;
    mSoundId = 367;
    mHandlerFunc = &Chain::WrapRowAtEdges2;
    mMoveHandlerFunc = mHandlerFunc;
}

void Chain::WrapRowAtEdges2() {
    if (mTargetAngle < 0 && mSegmentPos[0].mX < -393216) {
        for (s32 i = 0; i < 5; i++) {
            mSegmentPos[i].mX += 1507328;
        }
    } else if (mTargetAngle > 0 && mSegmentPos[0].mX > 1441792) {
        for (s32 i = 0; i < 5; i++) {
            mSegmentPos[i].mX -= 1507328;
        }
    }
}

void Chain::InitRandomPositions(s32 chainIndex) {
    mSpeed = 2560;
    mTargetSpeed = 2560;
    for (s32 i = 0; i < 5; i++) {
        mSegmentPos[i].mX = AdvanceRandomAndSetCallerShifted() << 8;
        mSegmentPos[i].mY = AdvanceRandomAndSetCallerShifted() * 192;
        mSegmentAngle[i] = AdvanceRandomAndSetCaller() >> 16;
    }
    mTargetAngle = (mSegmentAngle[0] + mSegmentAngle[1]) >> 1;
    ClampAnchorPosAndGetEdges();
    RefreshSegmentsFromAnchor();
    mTimer = FRAMES_PER_SECOND / 2;
    mPlayingSoundId = 0;
    mSoundId = 367;
    mHandlerFunc = &Chain::AdvanceTargetAngleToRandomPoint;
    mMoveHandlerFunc = mHandlerFunc;
}

void Chain::AdvanceTargetAngleToRandomPoint() {
    u8 edgeBits = ClampAnchorPosAndGetEdges();
    if (edgeBits != 0) {
        s32 goalX;
        s32 goalY;
        s32 anchorY;
        s32 anchorX;
        anchorX = mSegmentPos[1].mX;
        anchorY = mSegmentPos[1].mY;
        goalX = anchorX;
        goalY = anchorY;
        if ((edgeBits | 3) != 0) {
            goalX = 524288;
        }
        if ((edgeBits | 12) != 0) {
            goalY = 393216;
        }
        s16 angleOffset = ComputeAngleFromComponents(goalX - anchorX, -(goalY - anchorY)) - mSegmentAngle[0];
        if (angleOffset > 8192) {
            angleOffset = 8192;
        } else if (angleOffset < -8192) {
            angleOffset = -8192;
        }
        mTargetAngle = mSegmentAngle[1] + angleOffset;
    } else {
        mTimer--;
        if (mTimer >= 0) {
            return;
        }
        mTimer = (AdvanceRandomAndSetCallerShifted() * 30 >> 12) + 60;
        s32 randomX = AdvanceRandomAndSetCallerShifted() << 8;
        s32 randomY = AdvanceRandomAndSetCallerShifted() * 192;
        s16 randomAngleOffset =
            ComputeAngleFromComponents(randomX - mSegmentPos[1].mX, -(randomY - mSegmentPos[1].mY)) - mSegmentAngle[0];
        if (randomAngleOffset > 8192) {
            randomAngleOffset = 8192;
        } else if (randomAngleOffset < -8192) {
            randomAngleOffset = -8192;
        }
        mTargetAngle = mSegmentAngle[1] + randomAngleOffset;
    }
}

const s32 gChainCountByLatestValue[10] = {0x3, 0x4, 0x5, 0x4, 0x6, 0x3, 0x4, 0x5, 0xf, 0xf};

void Chain::InitInThreeColumnGrid(s32 chainIndex) {
    s32 columnIndex = chainIndex % 3;
    s32 rowIndex = chainIndex / 3;
    mSpeed = 2560;
    mTargetSpeed = 2560;
    s32 k = gChainCount / 3 - 1;
    s32 rowFraction = FX_Div(rowIndex << 12, k << 12);
    s32 rowComplement = FX_Div((k - rowIndex) << 12, k << 12);
    s32 columnFraction = FX_Div(columnIndex << 12, 8192);
    s32 columnComplement = FX_Div((2 - columnIndex) << 12, 8192);
    s32 lastColumnPosX;
    s32 firstColumnPosX;
    if (rowIndex & 1) {
        mTargetAngle = -16384;
        mWaveAngle = -32768;
        lastColumnPosX = 32768;
        firstColumnPosX = 1040384;
    } else {
        mTargetAngle = 16384;
        mWaveAngle = 0;
        lastColumnPosX = 1048576;
        firstColumnPosX = 40960;
    }
    PlaneVector basePos(0, 0);
    basePos.mX =
        MUL_FIXED12_ROUNDED(lastColumnPosX, columnFraction) + MUL_FIXED12_ROUNDED(firstColumnPosX, columnComplement);
    basePos.mY = (s32) ((((s64) rowFraction << 16) + 0x800) >> 12) + MUL_FIXED12_ROUNDED(rowComplement, 720896);
    for (s32 i = 0; i < 5; i++) {
        mSegmentPos[i].mX = basePos.mX;
        mSegmentPos[i].mY = basePos.mY;
        if (mTargetAngle < 0) {
            mSegmentPos[i].mX += i * 131072;
        } else {
            mSegmentPos[i].mX -= i * 131072;
        }
        mSegmentAngle[i] = mTargetAngle;
    }
    RefreshSegmentsFromAnchor();
    mPlayingSoundId = 0;
    mSoundId = 367;
    mHandlerFunc = &Chain::WrapRowAtEdges;
    mMoveHandlerFunc = mHandlerFunc;
}

void Chain::WrapRowAtEdges() {
    if (mTargetAngle < 0 && mSegmentPos[0].mX < -393216) {
        for (s32 i = 0; i < 5; i++) {
            mSegmentPos[i].mX += 1507328;
        }
    } else if (mTargetAngle > 0 && mSegmentPos[0].mX > 1441792) {
        for (s32 i = 0; i < 5; i++) {
            mSegmentPos[i].mX -= 1507328;
        }
    }
}

void Chain::RefreshSegmentsFromAnchor() {
    for (s32 i = 2; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector segmentOffset = ComputePairDifference(&mSegmentPos[i], &mSegmentPos[j].mX);
        if (segmentOffset.TryNormalize()) {
            segmentOffset.MultiplyInPlace((16 + i * 2) << 12);
            s16 y = -ComputeAngleFromComponents(segmentOffset.mX, segmentOffset.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 x = 0;
            s16 angleDifference = previousAngle - y;
            if (angleDifference > 8192) {
                x = angleDifference - 8192;
                y = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                x = angleDifference + 8192;
                y = previousAngle + 8192;
            }
            mSegmentAngle[i] = y;
            segmentOffset.Rotate(x - (y - mSegmentAngle[i]));
        }
        CopyPlaneVector(&mSegmentPos[i], (*(&mSegmentPos[0] + j)).ComputeSum(&segmentOffset.mX));
    }
    PlaneVector firstSegmentOffset(0, -65536);
    mSegmentAngle[0] = mSegmentAngle[1] + (((mSegmentAngle[1] - mSegmentAngle[2]) << 14) >> 16);
    firstSegmentOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) &mSegmentPos[0] + 1)).ComputeSum(&firstSegmentOffset.mX));
}

void Chain::RefreshSegmentsFromTail() {
    for (s32 i = 4; i >= 1; i--) {
        s32 j = i - 1;
        PlaneVector segmentOffset = ComputePairDifference(&mSegmentPos[i], &mSegmentPos[j].mX);
        if (segmentOffset.TryNormalize()) {
            segmentOffset.MultiplyInPlace(mSegmentLength[i] + i * 8192);
            s16 y = -ComputeAngleFromComponents(segmentOffset.mX, segmentOffset.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 x = 0;
            s16 angleDifference = previousAngle - y;
            if (angleDifference > 8192) {
                x = angleDifference - 8192;
                y = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                x = angleDifference + 8192;
                y = previousAngle + 8192;
            }
            segmentOffset.Rotate(x - (y - mSegmentAngle[i]));
        }
        CopyPlaneVector(&mSegmentPos[j], ComputePairDifference(&mSegmentPos[i], &segmentOffset.mX));
    }
    PlaneVector firstSegmentOffset(0, -65536);
    firstSegmentOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) &mSegmentPos[0] + 1)).ComputeSum(&firstSegmentOffset.mX));
}

void Chain::UpdateSegmentAngles() {
    s16 approachedAngle;
    if (mIsStiff != 0) {
        return;
    }
    ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[1], mTargetAngle, 8, 256);
    for (s32 i = 2; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector segmentOffset = ComputePairDifference(&mSegmentPos[i], &mSegmentPos[j].mX);
        if (segmentOffset.TryNormalize()) {
            segmentOffset.MultiplyInPlace(mSegmentLength[i] + i * 8192);
            s16 y = -ComputeAngleFromComponents(segmentOffset.mX, segmentOffset.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 x = 0;
            s16 angleDifference = previousAngle - y;
            if (angleDifference > 8192) {
                x = angleDifference - 8192;
                y = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                x = angleDifference + 8192;
                y = previousAngle + 8192;
            }
            ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[i], y, 2, 256);
            approachedAngle = mSegmentAngle[i];
            approachedAngle = (s16) approachedAngle;
            segmentOffset.Rotate(x - (y - approachedAngle));
        }
        CopyPlaneVector(&mSegmentPos[i], mSegmentPos[j].ComputeSum(&segmentOffset.mX));
    }

    s16 targetAngleDelta = mTargetAngle - mSegmentAngle[1];
    PlaneVector firstSegmentOffset(0, -65536);
    ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[0], (s16) (mSegmentAngle[1] + targetAngleDelta), 8, 256);
    firstSegmentOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) &mSegmentPos[0] + 1)).ComputeSum(&firstSegmentOffset.mX));
}

u8 Chain::ClampAnchorPosAndGetEdges() {
    u8 edgeBits = 0;
    if (mSegmentPos[1].mX >= 950272) {
        edgeBits |= 1;
        mSegmentPos[1].mX = 950272;
    } else if (mSegmentPos[1].mX <= 98304) {
        edgeBits |= 2;
        mSegmentPos[1].mX = 98304;
    }
    if (mSegmentPos[1].mY >= 688128) {
        edgeBits |= 8;
        mSegmentPos[1].mY = 688128;
    } else if (mSegmentPos[1].mY <= 98304) {
        edgeBits |= 4;
        mSegmentPos[1].mY = 98304;
    }
    return edgeBits;
}

s32 ComputeRandomMoveKind(void) {
    s32 kind = 3;
    s32 roll = AdvanceRandomAndSetCallerShifted();
    if (roll < 1024) {
        kind = 0;
    } else if (roll < 2048) {
        kind = 1;
    } else if (roll < 3072) {
        kind = 2;
    }
    return kind;
}

void RefreshSharedAppearanceIndices(s32 sharedCount) {
    gSharedAppearanceBits = AdvanceRandomAndSetCaller() & 15;
    gSharedAppearanceCount = sharedCount;
    for (s32 i = 0; i < sharedCount; i++) {
        s32 chainCount = gChainCount;
        s32 roll = AdvanceRandomAndSetCallerShifted();
        gSharedAppearanceIndices[i] = roll * chainCount >> 12;
        s32 j = 0;
        while (j < i) {
            if (gSharedAppearanceIndices[j] != gSharedAppearanceIndices[i]) {
                j++;
            } else {
                chainCount = gChainCount;
                roll = AdvanceRandomAndSetCallerShifted();
                gSharedAppearanceIndices[i] = roll * chainCount >> 12;
                j = 0;
            }
        }
    }
}

u32 RefreshAppearance(s32 index, s32 mask) {
    s32 isShared = 0;
    for (s32 i = isShared; i < gSharedAppearanceCount; i++) {
        if (index == gSharedAppearanceIndices[i]) {
            isShared = 1;
            break;
        }
    }
    u32 value = (u16) (mask & AdvanceRandomAndSetCaller());
    if (isShared != 0) {
        value = gSharedAppearanceBits | (u16) (value & 240);
    }
    for (s32 j = 0; j < index; j++) {
        if (value == gAppearanceByIndex[j]) {
            value = (u16) (mask & AdvanceRandomAndSetCaller());
            if (isShared != 0) {
                value = gSharedAppearanceBits | (u16) (value & 240);
            }
            j = -1;
        }
    }
    gAppearanceByIndex[index] = value;
    return value;
}

s32 Chain::GetSegmentImageIndex(s32 segmentIndex) {
    switch (segmentIndex) {
        case 0:
            return mHeadImageIndex;
        case 1:
            return mSecondSegmentImageOffset + 7;
        case 2:
            return mThirdSegmentImageOffset + 7;
        case 3:
            return mFourthSegmentImageOffset + 7;
        default:
            return mFifthSegmentImageOffset + 7;
    }
}

s32 Chain::ComputeSegmentDrawArg(s32 segmentIndex) {
    s32 drawArg = 0;
    if (mIsReacting != 0) {
        s16 reactionTimer = mReactionTimer;
        if (reactionTimer > 32) {
            drawArg = 1;
        } else if (reactionTimer > 16) {
            mHeadImageIndex = 3;
            drawArg = 5;
        } else if (reactionTimer > 0) {
            drawArg = 4;
        }
    } else if (mHandlerFunc == &Chain::AdvanceReactionStartTimerThenReact ||
               mHandlerFunc == &Chain::AdvanceReactionStartTimerThenShrink) {
        s16 reactionStartTimer = mReactionStartTimer;
        if (reactionStartTimer < 16) {
            drawArg = 5;
        } else if (reactionStartTimer < 32) {
            drawArg = 4;
        } else {
            drawArg = 0;
        }
    } else {
        drawArg = 0;
    }
    return drawArg;
}

void Chain::StartReactionOrHeadBlink(s32 distance) {
    mReactionCount++;
    if (mMoveHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle && mReactionCount < 3) {
        mIsReacting = 0;
        mTimer = (AdvanceRandomAndSetCaller() & 32) + 96;
        if (mReactionCount == 1) {
            mResumeHandlerFunc = &Chain::AdvanceHeadAngleToTargetAngle;
            mMoveHandlerFunc = mResumeHandlerFunc;
        } else {
            mResumeHandlerFunc = &Chain::AdvanceTargetAngleToRandomPoint;
            mMoveHandlerFunc = mResumeHandlerFunc;
        }
        if (mIsSilent == 0) {
            StartSound2(NCS_SE_MGS_HAJIKE);
        }
        mHandlerFunc = &Chain::AdvanceHeadAngleAndBlinkThenResume;
        return;
    }
    s32 distanceInteger = distance >> 12;
    mSpeed = 0;
    mReactionStartTimer = distanceInteger / 4 + 49;
    mResumeHandlerFunc = mMoveHandlerFunc;
    mHandlerFunc = &Chain::AdvanceReactionStartTimerThenReact;
}

void Chain::ResetAfterReaction() {
    mTargetSpeed = 2560;
    mWaveAnglePerCall = 1536;
    mReactionTimer = 0;
    mIsReacting = 0;
    mIsStiff = 0;
    mHeadImageIndex = 2;
}

void Chain::StartShrinkOrHeadBlink() {
    if (mHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle) {
        mIsReacting = 0;
        mTimer = 96;
        if (mIsSilent == 0) {
            StartSound2(NCS_SE_MGS_HAJIKE);
        }
        mHandlerFunc = &Chain::AdvanceHeadAngleAndBlink;
        return;
    }
    mHeadImageIndex = 5;
    mShrinkFrames = 0;
    mResumeHandlerFunc = mMoveHandlerFunc;
    mHandlerFunc = &Chain::AdvanceMoveThenShrink;
}

void Chain::StartShrinkOrHeadBlinkAfterMiss() {
    if (mHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle) {
        mIsReacting = 0;
        mTimer = 96;
        if (mIsSilent == 0) {
            StartSound2(NCS_SE_MGS_HAJIKE);
        }
        mHandlerFunc = &Chain::AdvanceHeadAngleAndBlink;
        return;
    }
    if (mHandlerFunc != &Chain::AdvanceReactionStartTimerThenReact) {
        mReactionStartTimer = 49;
        mResumeHandlerFunc = mMoveHandlerFunc;
        StartSound2(NCS_SE_MGS_HDAMAGE);
    }
    mShrinkFrames = 0;
    mHandlerFunc = &Chain::AdvanceReactionStartTimerThenShrink;
}

BOOL Chain::IsTouchable() {
    if (mIsReacting == 0 && mHandlerFunc == mMoveHandlerFunc) {
        return TRUE;
    }
    return FALSE;
}

BOOL Chain::IsAnySegmentNearPoint(PlaneVector *point) {
    for (s32 i = 0; i < 5; i++) {
        if (mSegmentPos[i].ComputeDistanceTo(&point->mX) < 81920) {
            return TRUE;
        }
    }
    return FALSE;
}

void Chain::UpdateSpeedAndHandlerFunc() {
    if (mEnabled != 0) {
        s32 speedAmount = 4096;
        if (mSpeed < 2560) {
            speedAmount >>= 2;
        }
        ApproachTargetValue(&mSpeed, mTargetSpeed, speedAmount);
        PlaneVector moveOffset(0, -mSpeed);
        moveOffset.Rotate(mSegmentAngle[1]);
        mSegmentPos[1].mX += moveOffset.mX;
        mSegmentPos[1].mY += moveOffset.mY;
        if (mIsReacting != 0) {
            mReactionTimer--;
            if (mReactionTimer == 0) {
                ResetAfterReaction();
            }
        }
    }
    if (mSoundId != 0 && mIsSilent == 0) {
        s32 pitch = 0;
        if (mIsReacting != 0) {
            pitch = 500;
        }
        mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, mSoundId, 2, 0, pitch, 0, 0);
    } else {
        mPlayingSoundId = 0;
    }
    if (mHandlerFunc) {
        (this->*mHandlerFunc)();
    }
    if (mEnabled != 0) {
        UpdateSegmentAngles();
    }
}

void Chain::AdvanceWaveAngle() {
    if (mHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle && mIsSilent == 0) {
        s16 waveAngle = mWaveAngle;
        if (waveAngle < 0 && (s16) (waveAngle + mWaveAnglePerCall) > 0) {
            StartSound2(NCS_SE_MGS_HANABUE);
        } else if (waveAngle > 0 && (s16) (waveAngle + mWaveAnglePerCall) < 0) {
            StartSound2(NCS_SE_MGS_IBIKIH);
        }
    }
    mWaveAngle += mWaveAnglePerCall;
}

void Chain::AdvanceHeadAngleAndBlinkThenResume() {
    ApproachTargetValue(&mHeadExtraImageRemaining, 0, 512);
    mTimer--;
    if (mTimer == 0) {
        if (mResumeHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle) {
            mIsStiff = 1;
            mHeadExtraImageRemaining = 12288;
            mIsReacting = 0;
            mHeadImageIndex = 0;
        } else {
            mIsStiff = 0;
            mIsReacting = 0;
            mTargetSpeed = 2560;
            mWaveAnglePerCall = 1536;
            mHeadImageIndex = 2;
            mPlayingSoundId = 0;
            mSoundId = 367;
        }
        mHandlerFunc = mResumeHandlerFunc;
        return;
    }
    PlaneVector firstSegmentOffset(0, -65536);
    ApproachTargetAngle(mSegmentAngle, mTargetAngle - 4096, 1024);
    firstSegmentOffset.Rotate(mSegmentAngle[0]);
    {
        PlaneVector firstSegmentPos = mSegmentPos[1].ComputeSum(&firstSegmentOffset.mX);
        mSegmentPos[0].mX = firstSegmentPos.mX;
        mSegmentPos[0].mY = firstSegmentPos.mY;
    }
    if ((mTimer & 16) == 0 || mTimer < 56) {
        mHeadImageIndex = 1;
    } else {
        mHeadImageIndex = 0;
    }
}

void Chain::AdvanceReactionStartTimerThenReact() {
    mReactionStartTimer--;
    if (mReactionStartTimer == 0) {
        mIsStiff = 0;
        mIsReacting = 1;
        mTargetSpeed = 4096;
        mWaveAnglePerCall = 2304;
        mHeadImageIndex = 4;
        mReactionTimer = 2 * FRAMES_PER_SECOND;
        mHandlerFunc = mResumeHandlerFunc;
        return;
    }
    (this->*mResumeHandlerFunc)();
    if (mReactionStartTimer != 48) {
        return;
    }
    if (mIsSilent == 0) {
        StartSound2(NCS_SE_MGS_HGEKIDO);
    }
    mHeadImageIndex = 3;
}

void Chain::AdvanceHeadAngleAndBlink() {
    ApproachTargetValue(&mHeadExtraImageRemaining, 0, 512);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        if (mResumeHandlerFunc == &Chain::AdvanceHeadAngleToTargetAngle) {
            mIsStiff = 1;
            mHeadExtraImageRemaining = 12288;
            mIsReacting = 0;
            mHeadImageIndex = 0;
        }
    } else {
        PlaneVector firstSegmentOffset(0, -65536);
        ApproachTargetAngle(mSegmentAngle, mTargetAngle - 4096, 1024);
        firstSegmentOffset.Rotate(mSegmentAngle[0]);
        {
            PlaneVector firstSegmentPos = mSegmentPos[1].ComputeSum(&firstSegmentOffset.mX);
            mSegmentPos[0].mX = firstSegmentPos.mX;
            mSegmentPos[0].mY = firstSegmentPos.mY;
        }
        if ((mTimer & 16) == 0 || mTimer < 56) {
            mHeadImageIndex = 1;
        } else {
            mHeadImageIndex = 0;
        }
    }
}

void Chain::AdvanceReactionStartTimerThenShrink() {
    if (ApproachTargetValueHalfword(&mReactionStartTimer, 0, 1)) {
        mIsStiff = 0;
        mIsReacting = 1;
        mReactionTimer = 33;
        mTargetSpeed = 4096;
        mWaveAnglePerCall = 2304;
        mHeadImageIndex = 6;
    } else {
        (this->*mResumeHandlerFunc)();
        if (mReactionStartTimer == 48) {
            if (mHeadImageIndex != 4) {
                mHeadImageIndex = 3;
            }
        }
    }
    if (mHeadImageIndex != 6) {
        return;
    }
    mShrinkFrames++;
    for (s32 i = 0; i < 5; i++) {
        if (mShrinkFrames > (5 - i) * 3) {
            ApproachTargetValueByFractionNoMin(&mSegmentLength[i], 0x9800, 0x400, 0x200 + i * 320);
        }
    }
    RefreshSegmentsFromTail();
}

void Chain::AdvanceMoveThenShrink() {
    (this->*mResumeHandlerFunc)();
    if (mHeadImageIndex != 5) {
        return;
    }
    mShrinkFrames++;
    for (s32 i = 0; i < 5; i++) {
        if (mShrinkFrames > (5 - i) * 3) {
            ApproachTargetValueByFractionNoMin(&mSegmentLength[i], 0x9800, 0x400, 0x200 + i * 320);
        }
    }
    RefreshSegmentsFromTail();
}

void Chain::DrawSegments() {
    s32 extraImageIndex;
    for (s32 i = 0; i < 5; i++) {
        s16 drawAngle = mSegmentAngle[i];
        PlaneVector drawPos(mSegmentPos[i]);
        PlaneVector offsetDirection(0, 4096);
        s16 segmentWaveAngle = mWaveAngle - i * 6144;
        offsetDirection.Rotate(drawAngle);
        if (mIsStiff == 0) {
            if (i == 0) {
                drawAngle += (FX_SinIdx((u16) segmentWaveAngle) >> 1);
            } else {
                drawAngle += (s16) ComputeFixed12ProductForSineTable(LookupSine(segmentWaveAngle), 6144 - i * 512);
            }
        }
        if (gChainCount >= 6) {
            drawAngle = (drawAngle & 0xfc00);
        }
        AddPlaneVectorInPlace(
            &drawPos, offsetDirection.ComputeMultiplied(FX_SinIdx((u16) (segmentWaveAngle << 1))));
        s32 drawArg = ComputeSegmentDrawArg(i);
        s32 x = drawPos.mY >> 12;
        s32 y = drawPos.mX >> 12;
        s32 segmentImageIndex = GetSegmentImageIndex(i);
        AddOamEntryWithScaleAndAngle(1, gSegmentImages[segmentImageIndex], y, x, drawArg, -1, 4096, (u16) drawAngle);
        if (i == 0) {
            if (mIsStiff != 0 && mHeadExtraImageRemaining > 0) {
                extraImageIndex = (12288 - mHeadExtraImageRemaining) >> 12;
                PlaneVector headExtraImagePos(8192, -98304);
                headExtraImagePos.Rotate(drawAngle);
                headExtraImagePos.mX += drawPos.mX;
                headExtraImagePos.mY += drawPos.mY;
                s32 extraImageScale = extraImageIndex != 0
                                          ? 4096
                                          : FX_Inv((FX_SinIdx((u16) segmentWaveAngle) >> 2) + 3072);
                AddOamEntryWithScaleAndAngle(1, gOamEntriesByImageIndex[extraImageIndex], headExtraImagePos.mX >> 12,
                                             headExtraImagePos.mY >> 12, -1, -1, extraImageScale, (u16) drawAngle);
            } else if (mHandlerFunc == &Chain::AdvanceReactionStartTimerThenReact) {
                if (mReactionStartTimer > 26 && mReactionStartTimer < 48) {
                    PlaneVector headReactionImagePos(0, -81920);
                    s32 reactionImageIndex = 0;
                    if (mReactionStartTimer < 38) {
                        headReactionImagePos.mY -= (48 - mReactionStartTimer) * 1536;
                        reactionImageIndex = 1;
                    }
                    headReactionImagePos.Rotate(drawAngle);
                    headReactionImagePos.mX += drawPos.mX;
                    headReactionImagePos.mY += drawPos.mY;
                    AddOamEntryWithScaleAndAngle(1, gCloudOamEntriesByImageIndex[reactionImageIndex],
                                                 headReactionImagePos.mX >> 12, headReactionImagePos.mY >> 12, -1, -1,
                                                 4096, (drawAngle & 0xf800));
                }
            }
        }
    }
}

s16 gSharedAppearanceCount;

void Chain::DrawSegmentsInRow() {
    PlaneVector rowPositions[5];
    rowPositions[4].mX = 737280;
    rowPositions[4].mY = 524288;
    for (s32 j = 3; j >= 1; j--) {
        rowPositions[j].mX = rowPositions[j + 1].mX;
        rowPositions[j].mY = rowPositions[j + 1].mY;
        rowPositions[j].mX -= mSegmentLength[j] + ((j + 1) << 13);
    }
    rowPositions[0].mX = rowPositions[1].mX;
    rowPositions[0].mY = rowPositions[1].mY;
    rowPositions[0].mX -= mSegmentLength[0] + 8192;
    for (s32 i = 0; i < 5; i++) {
        s16 drawAngle = -16384;
        PlaneVector drawPos(rowPositions[i].mX, rowPositions[i].mY);
        PlaneVector offsetDirection(0, 4096);
        s16 segmentWaveAngle = mWaveAngle - i * 6144;
        offsetDirection.Rotate(drawAngle);
        if (mIsStiff == 0) {
            if (i == 0) {
                drawAngle += (FX_SinIdx((u16) segmentWaveAngle) >> 1);
            } else {
                drawAngle += (s16) ComputeFixed12ProductForSineTable(LookupSine(segmentWaveAngle), 6144 - i * 512);
            }
        }
        AddPlaneVectorInPlace(
            &drawPos, offsetDirection.ComputeMultiplied(FX_SinIdx((u16) (segmentWaveAngle << 1))));
        s32 drawArg = ComputeSegmentDrawArg(i);
        s32 x = drawPos.mY >> 12;
        s32 y = drawPos.mX >> 12;
        s32 segmentImageIndex = GetSegmentImageIndex(i);
        AddOamEntryWithScaleAndAngle(0, gSegmentImages[segmentImageIndex], y, x, drawArg, -1, 4096, (u16) drawAngle);
        if (i == 0 && mIsStiff != 0 && IsTouchable()) {
            PlaneVector headExtraImagePos(8192, -98304);
            headExtraImagePos.Rotate(drawAngle);
            headExtraImagePos.mX += drawPos.mX;
            headExtraImagePos.mY += drawPos.mY;
            s32 extraImageScale = FX_Inv((FX_SinIdx((u16) segmentWaveAngle) >> 2) + 3072);
            AddOamEntryWithScaleAndAngle(0, gOamEntriesByImageIndex[0], headExtraImagePos.mX >> 12,
                                         headExtraImagePos.mY >> 12, -1, -1, extraImageScale, (u16) drawAngle);
        }
    }
}

void ClearInactiveDropMarkers(void) {
    for (s32 i = 0; i < 16; i++) {
        if (gDropMarkers[i].mIsActive == 0) {
            gDropMarkers[i].mIsActive = 0;
            gDropMarkers[i].mIsShown = 0;
        }
    }
}

void AddDropMarker(s32 markerX, s32 markerY) {
    if (0) {
        StartSound(NCS_SE_PCS_ICON);
    }
    for (s32 i = 0; i < 16; i++) {
        if (gDropMarkers[i].mIsActive == 0) {
            gDropMarkers[i].mIsActive = 1;
            gDropMarkers[i].mIsShown = 1;
            gDropMarkers[i].mTimer = 24;
            if (markerX < 81920) {
                markerX = 81920;
            } else if (markerX > 983040) {
                markerX = 983040;
            }
            gDropMarkers[i].mPosX = markerX;
            gDropMarkers[i].mPosY = markerY;
            gDropMarkers[i].mVelocityY = 2048;
            gDropMarkers[i].mIsHolding = 0;
            return;
        }
    }
}

void UpdateDropMarkers(void) {
    for (s32 i = 0; i < 16; i++) {
        if (gDropMarkers[i].mIsActive != 0) {
            if (gDropMarkers[i].mPosY > 753664) {
                gDropMarkers[i].mPosY = 753664;
            }
            if (gDropMarkers[i].mIsHolding == 0) {
                if (gDropMarkers[i].mTimer != 0) {
                    gDropMarkers[i].mTimer--;
                    if ((s16) gDropMarkers[i].mTimer < 0) {
                        gDropMarkers[i].mTimer = 0;
                    }
                    gDropMarkers[i].mPosY += gDropMarkers[i].mVelocityY;
                    gDropMarkers[i].mVelocityY += 256;
                } else {
                    gDropMarkers[i].mTimer = 64;
                    gDropMarkers[i].mIsHolding++;
                }
            } else if (gDropMarkers[i].mTimer != 0) {
                gDropMarkers[i].mTimer--;
                if ((s16) gDropMarkers[i].mTimer < 0) {
                    gDropMarkers[i].mTimer = 0;
                }
            } else {
                gDropMarkers[i].mTimer = 0;
                gDropMarkers[i].mIsActive = 0;
                gDropMarkers[i].mIsShown = 0;
            }
        }
    }
}

DropMarker gDropMarkers[16];

void DrawDropMarkers(void) {
    for (s32 i = 0; i < 16; i++) {
        if (gDropMarkers[i].mIsShown != 0) {
            s32 drawColumn = gDropMarkers[i].mPosX >> 12;
            s32 drawRow = gDropMarkers[i].mPosY >> 12;
            DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[11], drawColumn - 16, drawRow, NULL);
            DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[41], drawColumn, drawRow, NULL);
            DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[40], drawColumn + 16, drawRow, NULL);
        }
    }
}

void ClearRiseMarker(void) {
    RiseMarker *riseMarker;
    riseMarker = (RiseMarker *) (&gRiseMarker[0]);
    riseMarker->mIsActive = 0;
    riseMarker->mIsShown = 0;
}

void StartRiseMarker(s32 markerX, s32 markerY) {
    RiseMarker *marker = gRiseMarker;
    if (marker->mIsActive != 0) {
        return;
    }
    marker->mIsActive = 1;
    if (markerX < 0x10000) {
        markerX = 0x10000;
    } else if (markerX > 999424) {
        markerX = 999424;
    }
    marker->mPosX = markerX;
    marker->mPosY = markerY;
    marker->mCounter = 24;
    marker->mStep = 0;
    marker->mIsShown = 1;
    marker->mBonusSecondsRemaining = 5;
    marker->mVelocityY = -2048;
}

void UpdateRiseMarker(s32 *secondsRemaining) {
    for (s32 i = 0; i < 1; i++) {
        if (gRiseMarker[i].mIsActive == 1) {
            if (gRiseMarker[i].mPosY < 0x8000) {
                gRiseMarker[i].mPosY = 0x8000;
            }
            if (gRiseMarker[i].mStep == 0) {
                gRiseMarker[i].mPosY += gRiseMarker[i].mVelocityY;
                gRiseMarker[i].mVelocityY -= 0x100;
                if (gRiseMarker[i].mCounter != 0) {
                    gRiseMarker[i].mCounter--;
                    if ((s32) gRiseMarker[i].mCounter < 0) {
                        gRiseMarker[i].mCounter = 0;
                    }
                    return;
                }
                gRiseMarker[i].mCounter = 64;
                gRiseMarker[i].mStep++;
            } else if (gRiseMarker[i].mStep == 1) {
                if (gRiseMarker[i].mCounter != 0) {
                    gRiseMarker[i].mCounter--;
                    if ((s32) gRiseMarker[i].mCounter < 0) {
                        gRiseMarker[i].mCounter = 0;
                    }
                    return;
                }
                gRiseMarker[i].mIsShown = 0;
                gRiseMarker[i].mStep++;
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
            } else if (gRiseMarker[i].mBonusSecondsRemaining != 0) {
                gRiseMarker[i].mCounter++;
                if (gRiseMarker[i].mCounter >= 8) {
                    gRiseMarker[i].mCounter = 0;
                    gRiseMarker[i].mBonusSecondsRemaining--;
                    if (secondsRemaining != NULL) {
                        ApproachTargetValue(secondsRemaining, 50, 1);
                    }
                }
            } else {
                gRiseMarker[i].mIsActive = 0;
            }
        }
    }
}

void DrawRiseMarker(void) {
    RiseMarker *riseMarker = gRiseMarker;
    if (riseMarker->mIsShown != 1) {
        return;
    }
    s32 drawColumn = riseMarker->mPosX >> 12;
    s32 drawRow = riseMarker->mPosY >> 12;
    DrawMatrixEntryOnLowerAsIs(gOamSourceEntries[10], drawColumn - 8, drawRow, NULL);
    DrawMatrixEntryOnLowerAsIs(gDigitGlyphEntryLists[25], drawColumn + 8, drawRow, NULL);
}

Chain::~Chain() {}
