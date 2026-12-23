#include "ov129/multi_chain_scene.h"
#include "main/course_table.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "types.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "autoload_2/approach_target_values.h"
#include "main/connection_callback_queue.h"
#include "main/common.h"
#include "autoload_2/sine_table.h"
#include "ov129/live_scene.h"
#include "ov129/player_counter_tally.h"
#include "ov129/entries_and_counters.h"
#include "main/nameplate_screen.h"
#include "registers.h"
#include "main/file_loading.h"
#include "main/textured_strip.h"
#include "main/minigames_text_screen.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "background_pointer_getters.h"
#include "linked_list_ops.h"
// MultiChain.mSegmentPos[1]: the anchor position is clamped to these values.
#define MULTI_CHAIN_ANCHOR_MAX_POS_X 950272
// MultiChain.mSegmentPos[1]: the anchor position is clamped to these values.
#define MULTI_CHAIN_ANCHOR_MIN_POS_X 98304
// MultiChain.mSegmentPos[1]: the anchor position is clamped to these values.
#define MULTI_CHAIN_ANCHOR_MAX_POS_Y 688128
// MultiChain.mSegmentPos[1]: the anchor position is clamped to these values.
#define MULTI_CHAIN_ANCHOR_MIN_POS_Y 98304
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "ov127/chain_oam_entries_by_image_index.h"
#include "ov127/flyer_entries_for_index.h"
#include "ov127/segment_image0_entries.h"
#include "ov127/segment_image1_image3_entries.h"
#include "ov127/segment_image2_entry.h"
#include "ov127/segment_image4_image7_entries.h"
#include "ov129/multi_scene_state_machine.h"

static inline BOOL IsTouchDownAndChanged(s32 touchRecordIndex) {
    if (gTouchRecords[touchRecordIndex].mDown != 0 && gTouchRecords[touchRecordIndex].mDownChanged != 0) {
        return TRUE;
    }
    return FALSE;
}

static inline void CopyPlaneVector(PlaneVector *destination, const PlaneVector &source) {
    destination->mX = source.mX;
    destination->mY = source.mY;
}

static inline void AddPlaneVectorInPlace(PlaneVector *destination, const PlaneVector &addend) {
    destination->mX += addend.mX;
    destination->mY += addend.mY;
}

MultiChain::MultiChain() {}

CounterAddToken::CounterAddToken() {}

CounterRemoveToken::CounterRemoveToken() {}

Process *CreateMultiChainScene(void) {
    return new MultiChainScene();
}

void MultiChainScene::LoadMainAndSubBg3() {
    void *backgroundChars = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN);
    void *bgScreen = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN);
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x614;
    UncompressToHalfwords(backgroundChars, G2_GetBG3CharPtr());
    GX_LoadBG3Scr(bgScreen, 0, 2048);
    GX_LoadBGPltt(backgroundPalette, 96, 416);
    gMainDispcntFlags |= 8;
    FreeBlockIfNotNull(backgroundChars);
    FreeBlockIfNotNull(bgScreen);
    FreeBlockIfNotNull(backgroundPalette);
    backgroundChars = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN);
    bgScreen = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN);
    backgroundPalette = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x614;
    UncompressToHalfwords(backgroundChars, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(bgScreen, 0, 2048);
    GXS_LoadBGPltt(backgroundPalette, 96, 416);
    gSubDispcntFlags |= 8;
    FreeBlockIfNotNull(backgroundChars);
    FreeBlockIfNotNull(bgScreen);
    FreeBlockIfNotNull(backgroundPalette);
}

s32 MultiChainScene::TryInitOnCreate() {
    LoadMainAndSubBg3();
    void *objChars = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_HANA_SAGASE_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_HANASAGASE_D_2D_MG_HANA_SAGASE_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    UncompressToHalfwords(objChars, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPalette, 0, 192);
    GX_LoadOBJPltt(objPalette, 0, 192);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    SetScreenGap(32);
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    mEntriesAndCounters.mIsSigned = 1;
    mCounterAddTokenPool.InitSlots(&mCounterAddTokens, 48, 4);
    mCounterRemoveTokenPool.InitSlots(&mCounterRemoveTokens, 48, 8);
    gThirdKindX = 128;
    gThirdKindY = 160;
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

void MultiChainScene::ResetForStartCode(s32 resultCode) {
    if (resultCode == 4) {
        mRoundIndex++;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
    } else {
        mSecondsRemaining = 30;
        mSecondTimer = 60;
    }
    InitChainsAndTarget();
}

void MultiChainScene::InitChainsAndTarget() {
    s32 latestValue = mRoundIndex;
    s32 targetIndex;
    s32 randomValue;
    if (latestValue < 8) {
        s16 tableMoveKind = gMultiMoveKindByLatestValue[latestValue];
        gMultiMoveKind = tableMoveKind;
        s32 tableChainCount = gMultiChainCountByLatestValue[latestValue];
        if (tableMoveKind != MULTI_MOVE_KIND_THREE_COLUMN_GRID) {
            switch (gSelectedLevel) {
                case 1:
                    tableChainCount += 1;
                    break;

                case 2:
                    tableChainCount += 2;
                    break;
            }
        }
        gMultiChainCount = tableChainCount;
    } else {
        s32 randomMoveKind = ComputeMultiMoveKind();
        gMultiMoveKind = randomMoveKind;
        if (randomMoveKind == MULTI_MOVE_KIND_THREE_COLUMN_GRID) {
            gMultiChainCount = 15;
        } else {
            s32 randomChainCount = (AdvanceRandomAndSetCallerShifted() * 2 >> 12) + 3;
            switch (gSelectedLevel) {
                case 1:
                    randomChainCount += 1;
                    break;

                case 2:
                    randomChainCount += 2;
                    break;
            }

            gMultiChainCount = randomChainCount;
        }
    }
    if ((u32) mRoundIndex < 10) {
        RefreshMultiSharedAppearanceIndices(2);
    } else {
        RefreshMultiSharedAppearanceIndices(3);
    }
    s32 i;
    MultiChain *chain;
    s32 chainCount;
    i = 0;
    chain = mChains;
    if (i < (chainCount = gMultiChainCount)) {
        chain = mChains;
        do {
            chain->InitForMoveKind(i, mRoundIndex);
            i++;
            chain++;
        } while (i < (chainCount = gMultiChainCount));
    }
    randomValue = AdvanceRandomAndSetCallerShifted();
    targetIndex = randomValue * chainCount >> 12;
    targetIndex = (u32) targetIndex;
    mTargetChain = &mChains[targetIndex];
    mTargetChain->mIsSilent = 0;
    mStartTimer = 60;
    for (i = 0; i < 4; i++) {
        mPlayerMissTimers[i] = 0;
    }

    mIsTargetTouched = 0;
    mHandlerFunc = &MultiChainScene::AdvanceStartTimerThenEnterTouch;
}

void MultiChainScene::AdvanceStartTimerThenEnterTouch() {
    if (ApproachTargetValue(&mStartTimer, 0, 1)) {
        EnterTouch();
    }
}

void MultiChainScene::EnterTouch() {
    mTimer = 1200;
    mHandlerFunc = AdvanceTouchOrCountdownFunc();
}

BOOL MultiChainScene::TryTargetChainTouchByPlayer(s32 playerIndex) {
    if (!ApproachTargetValue(&mPlayerMissTimers[playerIndex], 0, 1)) {
        return FALSE;
    }
    if (IsTouchDownAndChanged(playerIndex)) {
        PlaneVector touchPos(gTouchRecords[playerIndex].mX << 12, gTouchRecords[playerIndex].mY << 12);
        PlaneVector headPos = *&mTargetChain->mSegmentPos[0];
        if (mTargetChain->IsTouchable() && mTargetChain->IsAnySegmentNearPoint(&touchPos)) {
            mIsTargetTouched = 1;
            if (playerIndex == gOwnParticipantIndex) {
                StartSound(NCS_SE_SYS_CORRECT_CHIME);
            } else {
                StartSound2(NCS_SE_VS_RIVAL_POINT);
            }
            if (mTargetChain->mHandlerFunc == &MultiChain::AdvanceHeadAngleToTargetAngle) {
                StartSound2(NCS_SE_MGS_HNIKO);
            } else {
                StartSound2(NCS_SE_MGS_HNIKORI);
            }
            if (gMultiMoveKind == MULTI_MOVE_KIND_AT_ALTERNATING_SIDE) {
                headPos.mX -= 163840;
            }
            {
                PlaneVector tokenPos(headPos.mX, headPos.mY);
                mCounterAddTokenPool.StartFirstFreeSlotAtPos(&tokenPos, playerIndex);
            }
            EnterReveal();
            return TRUE;
        }
        s32 nearIndex = -1;
        for (s32 i = 0; i < gMultiChainCount; i++) {
            if (mChains[i].IsTouchable() && mChains[i].IsAnySegmentNearPoint(&touchPos)) {
                nearIndex = i;
                break;
            }
        }
        if (nearIndex != -1) {
            StartSound(NCS_SE_SYS_BUZZER);
            mPlayerMissTimers[playerIndex] = 60;
            PlaneVector missPos(touchPos.mX, touchPos.mY);
            mCounterRemoveTokenPool.StartFirstFreeSlotAtPos(&missPos, playerIndex);
        }
    }
    return FALSE;
}

void MultiChainScene::AdvanceTouchOrCountdown() {
    for (s32 i = 0; i < 4; i++) {
        s32 playerIndex = GetPlayerInOrder(i);
        if ((gParticipantFlags[playerIndex] & 2) && TryTargetChainTouchByPlayer(playerIndex)) {
            break;
        }
    }
    if (!ApproachTargetValue(&mSecondTimer, 0, 1)) {
        return;
    }
    mSecondTimer = 60;
    if (ApproachTargetValue(&mSecondsRemaining, 0, 1)) {
        StartSound2(NCS_SE_VS_HANA_TIMEUP);
        SetLowMusicTargetBigStepFlagOn();
        EnterReveal();
        return;
    }
    if (mSecondsRemaining <= 3) {
        StartSound2(NCS_SE_VS_COUNT_B0);
    } else if (mSecondsRemaining <= 6) {
        StartSound2(NCS_SE_VS_COUNT_B1);
    } else if (mSecondsRemaining <= 10) {
        StartSound2(NCS_SE_VS_COUNT_B2);
    }
}

void MultiChainScene::EnterReveal() {
    for (s32 i = 0; i < gMultiChainCount; i++) {
        mChains[i].mEnabled = 0;
    }
    if (mIsTargetTouched != 0) {
        mTimer = 180;
    } else {
        mTimer = 228;
    }
    mHandlerFunc = &MultiChainScene::AdvanceRevealThenEnterByTouch;
}

inline MultiChainFn MultiChain::AdvanceReactionStartTimerThenShrinkFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiChain::AdvanceReactionStartTimerThenShrink;
}
OamSourceEntry *gMultiSegmentImages[11] = {gSegmentImage0EntriesPointer,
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
void MultiChainScene::AdvanceRevealThenEnterByTouch() {
    mTimer--;
    if (mTimer == 0) {
        if (mIsTargetTouched != 0) {
            StartLiveSceneState(4);
            EnterNopHandler();
            return;
        }
        mTargetChain->mIsSilent = 1;
        if (mEntriesAndCounters.DoCounterValuesMatch()) {
            StartLiveSceneState(12);
        } else {
            StartLiveSceneState(ComputeCounterRankIfLive(gOwnParticipantIndex) + 13);
        }
        EnterNopTargetUntouchedHandler();
    } else if (mIsTargetTouched != 0) {
        if (mTimer == 90) {
            mTargetChain->StartShrinkOrHeadBlink();
        }
    } else if (mTimer == 138) {
        mEntriesAndCounters.StartOffsetMove(163840);
        mTargetChain->StartShrinkOrHeadBlinkAfterMiss();
    }
}

void MultiChainScene::EnterNopHandler() {
    mHandlerFunc = &MultiChainScene::NopHandler;
}

const s16 gMultiMoveKindByLatestValue[8] = {0, 0, 1, 1, 2, 2, 3, 3};
inline MultiChainFn MultiChain::AdvanceReactionStartTimerThenShrinkFunc2() {  // PORT: by value, was a reference to a temporary
    return &MultiChain::AdvanceReactionStartTimerThenShrink;
}
void MultiChainScene::NopHandler() {}

void MultiChainScene::EnterNopTargetUntouchedHandler() {
    mHandlerFunc = &MultiChainScene::NopTargetUntouchedHandler;
}

const s32 gMultiChainCountByLatestValue[8] = {3, 4, 3, 4, 3, 4, 0xf, 0xf};
u16 gMultiAppearanceByIndex[16];
s16 gMultiSharedAppearanceCount;
u16 gUnreadMultiChainExecuteSum;
u16 gMultiSharedAppearanceBits;
s32 gMultiChainCount = 3;
void MultiChainScene::NopTargetUntouchedHandler() {}

s32 MultiChainScene::AdvanceOnExecute() {
    gUnreadMultiChainExecuteSum += 2048;
    (this->*mHandlerFunc)();
    for (s32 i = 0; i < gMultiChainCount; i++) {
        mChains[i].UpdateSpeedAndHandlerFunc();
    }
    for (s32 i = 0; i < gMultiChainCount; i++) {
        mChains[i].AdvanceWaveAngle();
    }
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mCounterAddTokenPool.UpdateLiveItems();
    mCounterRemoveTokenPool.UpdateLiveItems();
    return 1;
}

s32 MultiChainScene::DrawObject() {
    mEntriesAndCounters.DrawEntriesAndCounters();
    mCounterAddTokenPool.DrawLiveItems();
    mCounterRemoveTokenPool.DrawLiveItems();
    if (mHandlerFunc == &MultiChainScene::AdvanceTouchOrCountdown) {
        for (s32 i = 0; i < gMultiChainCount; i++) {
            mChains[i].DrawSegments();
        }
    } else if (mHandlerFunc == &MultiChainScene::AdvanceRevealThenEnterByTouch) {
        if ((mIsTargetTouched != 0 && mTimer < 90) || (mIsTargetTouched == 0 && mTimer < 138)) {
            mTargetChain->DrawSegments();
        } else {
            for (s32 i = 0; i < gMultiChainCount; i++) {
                mChains[i].DrawSegments();
            }
        }
    } else if (mHandlerFunc == &MultiChainScene::NopHandler ||
               mHandlerFunc == &MultiChainScene::NopTargetUntouchedHandler) {
        mTargetChain->DrawSegments();
    }
    mTargetChain->DrawSegmentsInRow();
    if (mHandlerFunc != &MultiChainScene::AdvanceStartTimerThenEnterTouch) {
        DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 128, 16, NULL);
        DrawFourDigitNumberWithMatrix(128, 40, mSecondsRemaining, 1, 0, 2048, 0, 0);
    }
    return 1;
}

s32 MultiChainScene::Release() {
    return 1;
}

void MultiChain::InitForMoveKind(s32 chainIndex, s32 latestValue) {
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
    mUnk_9c = latestValue;
    mEnabled = 1;
    for (s32 i = 0; i < 5; i++) {
        mSegmentLength[i] = 65536;
    }
    mAppearance = RefreshMultiAppearance(chainIndex, 255);
    switch (gMultiMoveKind) {
        case MULTI_MOVE_KIND_AT_ALTERNATING_SIDE:
            InitAtAlternatingSide(chainIndex);
            break;
        case MULTI_MOVE_KIND_ROW_RANDOM_TARGET_ANGLE:
            InitRowWithRandomTargetAngle(chainIndex);
            break;
        case MULTI_MOVE_KIND_RANDOM_POSITIONS:
            InitRandomPositions(chainIndex);
            break;
        case MULTI_MOVE_KIND_THREE_COLUMN_GRID:
        default:
            InitInThreeColumnGrid(chainIndex);
            break;
    }
}

void MultiChain::InitAtAlternatingSide(s32 chainIndex) {
    mIsStiff = 1;
    mStiffLevel = 12288;
    mHeadImageIndex = 0;
    mWaveAnglePerCall = 512;
    mSpeed = 0;
    mTargetSpeed = 0;
    s32 lastIndex = gMultiChainCount - 1;
    s32 fractionFromStart = FX_Div(chainIndex << 12, lastIndex << 12);
    s32 fractionFromEnd = FX_Div((lastIndex - chainIndex) << 12, lastIndex << 12);
    s32 rowSpread = (lastIndex - 2) * 8;
    PlaneVector headPos(0, 0);
    headPos.mY = (s32) (((s64) ((64 - rowSpread) << 12) * fractionFromStart + 0x800) >> 12) +
                 (s32) (((s64) ((rowSpread + 152) << 12) * fractionFromEnd + 0x800) >> 12);
    if (chainIndex & 1) {
        headPos.mX = 688128;
    } else {
        headPos.mX = 229376;
    }
    mTargetAngle = -32768;
    mSegmentPos[0].mX = headPos.mX;
    mSegmentPos[0].mY = headPos.mY;
    mSegmentAngle[0] = mTargetAngle - 8192;
    for (s32 i = 1; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector linkVector(0, (16 + i * 2) << 12);
        linkVector.Rotate((mSegmentAngle[j] + 8192));
        mSegmentAngle[i] = mSegmentAngle[j] + 8192;
        CopyPlaneVector(&mSegmentPos[i], mSegmentPos[j].ComputeSum(&linkVector.mX));
    }
    RefreshSegmentsFromAnchor();
    PlaneVector headOffset(0, -65536);
    mSegmentAngle[0] = mTargetAngle - 8192;
    headOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], mSegmentPos[1].ComputeSum(&headOffset.mX));
    mHandlerFunc = &MultiChain::AdvanceHeadAngleToTargetAngle;
    mMoveHandlerFunc = mHandlerFunc;
}

void MultiChain::AdvanceHeadAngleToTargetAngle() {
    ApproachTargetAngle(&mSegmentAngle[0], mTargetAngle - 8192, 256);
}

void MultiChain::InitRowWithRandomTargetAngle(s32 chainIndex) {
    mSpeed = 2560;
    mTargetSpeed = 2560;
    s32 lastIndex = gMultiChainCount - 1;
    s32 fractionFromStart = FX_Div(chainIndex << 12, lastIndex << 12);
    s32 fractionFromEnd = FX_Div((lastIndex - chainIndex) << 12, lastIndex << 12);
    s32 rowSpread = (lastIndex - 2) * 8;
    PlaneVector headPos(0, 0);
    headPos.mY = (s32) (((s64) ((40 - rowSpread) << 12) * fractionFromStart + 0x800) >> 12) +
                 (s32) (((s64) ((rowSpread + 152) << 12) * fractionFromEnd + 0x800) >> 12);
    if (AdvanceRandomAndSetCaller() & 0x8000000) {
        mTargetAngle = -16384;
        headPos.mX = 524288;
        headPos.mX += AdvanceRandomAndSetCallerShifted() << 7;
    } else {
        mTargetAngle = 16384;
        headPos.mX = 524288;
        headPos.mX -= AdvanceRandomAndSetCallerShifted() << 7;
    }
    for (s32 i = 0; i < 5; i++) {
        mSegmentPos[i].mX = headPos.mX;
        mSegmentPos[i].mY = headPos.mY;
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
    mHandlerFunc = &MultiChain::WrapRandomRowAtEdges;
    mMoveHandlerFunc = mHandlerFunc;
}

s32 gMultiChainSceneArchiveSlotList[2] = {0x10, 0x2f};
void MultiChain::WrapRandomRowAtEdges() {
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

void MultiChain::InitRandomPositions(s32 chainIndex) {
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
    mTimer = 30;
    mPlayingSoundId = 0;
    mSoundId = 367;
    mHandlerFunc = &MultiChain::AdvanceTargetAngleToRandomPoint;
    mMoveHandlerFunc = mHandlerFunc;
}

inline MultiChainSceneFn MultiChainScene::AdvanceTouchOrCountdownFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiChainScene::AdvanceTouchOrCountdown;
}
void MultiChain::AdvanceTargetAngleToRandomPoint() {
    u8 edgeBits = ClampAnchorPosAndGetEdges();
    if (edgeBits != 0) {
        s32 targetHorizontal = mSegmentPos[1].mX;
        s32 targetVertical = mSegmentPos[1].mY;
        if (edgeBits | 3) {
            targetHorizontal = 524288;
        }
        if (edgeBits | 12) {
            targetVertical = 393216;
        }
        s16 angleDelta =
            ComputeAngleFromComponents(targetHorizontal - mSegmentPos[1].mX, -(targetVertical - mSegmentPos[1].mY)) -
            mSegmentAngle[0];
        if (angleDelta > 8192) {
            angleDelta = 8192;
        } else if (angleDelta < -8192) {
            angleDelta = -8192;
        }
        mTargetAngle = mSegmentAngle[1] + angleDelta;
    } else {
        mTimer--;
        if (mTimer < 0) {
            mTimer = ((AdvanceRandomAndSetCallerShifted() * 30) >> 12) + 60;
            s32 randomHorizontal = AdvanceRandomAndSetCallerShifted() << 8;
            s32 randomVertical = AdvanceRandomAndSetCallerShifted() * 192;
            s16 randomAngleDelta = ComputeAngleFromComponents(randomHorizontal - mSegmentPos[1].mX,
                                                              -(randomVertical - mSegmentPos[1].mY)) -
                                   mSegmentAngle[0];
            if (randomAngleDelta > 8192) {
                randomAngleDelta = 8192;
            } else if (randomAngleDelta < -8192) {
                randomAngleDelta = -8192;
            }
            mTargetAngle = mSegmentAngle[1] + randomAngleDelta;
        }
    }
}

void MultiChain::InitInThreeColumnGrid(s32 chainIndex) {
    s32 column = chainIndex % 3;
    s32 row = chainIndex / 3;
    mSpeed = 2560;
    mTargetSpeed = 2560;
    s32 lastRow = gMultiChainCount / 3 - 1;
    s32 rowFractionFromStart = FX_Div(row << 12, lastRow << 12);
    s32 rowFractionFromEnd = FX_Div((lastRow - row) << 12, lastRow << 12);
    s32 columnFractionFromStart = FX_Div(column << 12, 8192);
    s32 columnFractionFromEnd = FX_Div((2 - column) << 12, 8192);
    s32 startHorizontal;
    s32 endHorizontal;
    if (row & 1) {
        mTargetAngle = -16384;
        mWaveAngle = -32768;
        startHorizontal = 32768;
        endHorizontal = 1040384;
    } else {
        mTargetAngle = 16384;
        mWaveAngle = 0;
        startHorizontal = 1048576;
        endHorizontal = 40960;
    }
    PlaneVector startPos(0, 0);
    startPos.mX = MUL_FIXED12_ROUNDED(startHorizontal, columnFractionFromStart) +
                  MUL_FIXED12_ROUNDED(endHorizontal, columnFractionFromEnd);
    startPos.mY =
        (s32) ((((s64) rowFractionFromStart << 16) + 0x800) >> 12) + MUL_FIXED12_ROUNDED(rowFractionFromEnd, 720896);
    for (s32 i = 0; i < 5; i++) {
        mSegmentPos[i].mX = startPos.mX;
        mSegmentPos[i].mY = startPos.mY;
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
    mHandlerFunc = WrapRowAtEdgesFunc();
    mMoveHandlerFunc = mHandlerFunc;
}

void MultiChain::WrapRowAtEdges() {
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

void MultiChain::RefreshSegmentsFromAnchor() {
    for (s32 i = 2; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector linkVector = ComputePairDifference(&mSegmentPos[i], &mSegmentPos[j].mX);
        if (linkVector.TryNormalize()) {
            linkVector.MultiplyInPlace((16 + i * 2) << 12);
            s16 linkAngle = -ComputeAngleFromComponents(linkVector.mX, linkVector.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 bendOverflow = 0;
            s16 angleDifference = previousAngle - linkAngle;
            if (angleDifference > 8192) {
                bendOverflow = angleDifference - 8192;
                linkAngle = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                bendOverflow = angleDifference + 8192;
                linkAngle = previousAngle + 8192;
            }
            mSegmentAngle[i] = linkAngle;
            linkVector.Rotate(bendOverflow - (linkAngle - mSegmentAngle[i]));
        }
        CopyPlaneVector(&mSegmentPos[i], (*(&mSegmentPos[0] + j)).ComputeSum(&linkVector.mX));
    }
    PlaneVector headOffset(0, -65536);
    mSegmentAngle[0] = mSegmentAngle[1] + (((mSegmentAngle[1] - mSegmentAngle[2]) << 14) >> 16);
    headOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) &mSegmentPos[0] + 1)).ComputeSum(&headOffset.mX));
}

void MultiChain::RefreshSegmentsFromTail() {
    for (s32 i = 4; i >= 1; i--) {
        s32 j = i - 1;
        PlaneVector linkVector = ComputePairDifference(&mSegmentPos[i], &mSegmentPos[j].mX);
        if (linkVector.TryNormalize()) {
            linkVector.MultiplyInPlace(mSegmentLength[i] + i * 8192);
            s16 linkAngle = -ComputeAngleFromComponents(linkVector.mX, linkVector.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 bendOverflow = 0;
            s16 angleDifference = previousAngle - linkAngle;
            if (angleDifference > 8192) {
                bendOverflow = angleDifference - 8192;
                linkAngle = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                bendOverflow = angleDifference + 8192;
                linkAngle = previousAngle + 8192;
            }
            linkVector.Rotate(bendOverflow - (linkAngle - mSegmentAngle[i]));
        }
        CopyPlaneVector(&mSegmentPos[j], ComputePairDifference(&mSegmentPos[i], &linkVector.mX));
    }
    PlaneVector headOffset(0, -65536);
    headOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) &mSegmentPos[0] + 1)).ComputeSum(&headOffset.mX));
}

void MultiChain::UpdateSegmentAngles() {
    s16 settledAngle;
    if (mIsStiff != 0) {
        return;
    }
    ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[1], mTargetAngle, 8, 256);
    for (s32 i = 2; i < 5; i++) {
        s32 j = i - 1;
        PlaneVector linkVector = ComputePairDifference((&mSegmentPos[i]), &mSegmentPos[j].mX);
        if (((&linkVector))->TryNormalize()) {
            ((&linkVector))->MultiplyInPlace(mSegmentLength[i] + i * 8192);
            s16 linkAngle = -ComputeAngleFromComponents(linkVector.mX, linkVector.mY);
            s16 previousAngle = mSegmentAngle[j];
            s16 bendOverflow = 0;
            s16 angleDifference = previousAngle - linkAngle;
            if (angleDifference > 8192) {
                bendOverflow = angleDifference - 8192;
                linkAngle = previousAngle - 8192;
            } else if (angleDifference < -8192) {
                bendOverflow = angleDifference + 8192;
                linkAngle = previousAngle + 8192;
            }
            ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[i], linkAngle, 2, 256);
            settledAngle = mSegmentAngle[i];
            settledAngle = (s16) settledAngle;
            linkVector.Rotate(bendOverflow - (linkAngle - settledAngle));
        }
        CopyPlaneVector(&mSegmentPos[i], (*((&mSegmentPos[j]))).ComputeSum(&linkVector.mX));
    }

    s16 targetDifference = mTargetAngle - mSegmentAngle[1];
    PlaneVector headOffset(0, -65536);
    ApproachTargetAngleByDivisorNoMin(&mSegmentAngle[0], (s16) (mSegmentAngle[1] + targetDifference), 8, 256);
    headOffset.Rotate(mSegmentAngle[0]);
    CopyPlaneVector(&mSegmentPos[0], (*((PlaneVector *) (&mSegmentPos[0]) + 1)).ComputeSum(&headOffset.mX));
}

u8 MultiChain::ClampAnchorPosAndGetEdges() {
    u8 edgeBits = 0;
    if (mSegmentPos[1].mX >= MULTI_CHAIN_ANCHOR_MAX_POS_X) {
        edgeBits |= 1;
        mSegmentPos[1].mX = MULTI_CHAIN_ANCHOR_MAX_POS_X;
    } else if (mSegmentPos[1].mX <= MULTI_CHAIN_ANCHOR_MIN_POS_X) {
        edgeBits |= 2;
        mSegmentPos[1].mX = MULTI_CHAIN_ANCHOR_MIN_POS_X;
    }
    if (mSegmentPos[1].mY >= MULTI_CHAIN_ANCHOR_MAX_POS_Y) {
        edgeBits |= 8;
        mSegmentPos[1].mY = MULTI_CHAIN_ANCHOR_MAX_POS_Y;
    } else if (mSegmentPos[1].mY <= MULTI_CHAIN_ANCHOR_MIN_POS_Y) {
        edgeBits |= 4;
        mSegmentPos[1].mY = MULTI_CHAIN_ANCHOR_MIN_POS_Y;
    }
    return edgeBits;
}

s32 ComputeMultiMoveKind(void) {
    s32 moveKind = 3;
    s32 randomValue = AdvanceRandomAndSetCallerShifted();
    if (randomValue < 512) {
        moveKind = 0;
    } else if (randomValue < 1024) {
        moveKind = 1;
    } else if (randomValue < 2560) {
        moveKind = 2;
    }
    return moveKind;
}

void RefreshMultiSharedAppearanceIndices(s32 entryCount) {
    gMultiSharedAppearanceBits = AdvanceRandomAndSetCaller() & 15;
    gMultiSharedAppearanceCount = entryCount;
    for (s32 i = 0; i < entryCount; i++) {
        s32 chainCount = gMultiChainCount;
        s32 randomValue = AdvanceRandomAndSetCallerShifted();
        gMultiSharedAppearanceIndices[i] = randomValue * chainCount >> 12;
        s32 j = 0;
        while (j < i) {
            if (gMultiSharedAppearanceIndices[j] != gMultiSharedAppearanceIndices[i]) {
                j++;
            } else {
                chainCount = gMultiChainCount;
                randomValue = AdvanceRandomAndSetCallerShifted();
                gMultiSharedAppearanceIndices[i] = randomValue * chainCount >> 12;
                j = 0;
            }
        }
    }
}

u32 RefreshMultiAppearance(s32 chainIndex, s32 randomMask) {
    s32 isSharedIndex = 0;
    for (s32 i = isSharedIndex; i < gMultiSharedAppearanceCount; i++) {
        if (chainIndex == gMultiSharedAppearanceIndices[i]) {
            isSharedIndex = 1;
            break;
        }
    }
    u32 appearance = (u16) (randomMask & AdvanceRandomAndSetCaller());
    if (isSharedIndex != 0) {
        appearance = gMultiSharedAppearanceBits | (u16) (appearance & 240);
    }
    for (s32 j = 0; j < chainIndex; j++) {
        if (appearance == gMultiAppearanceByIndex[j]) {
            appearance = (u16) (randomMask & AdvanceRandomAndSetCaller());
            if (isSharedIndex != 0) {
                appearance = gMultiSharedAppearanceBits | (u16) (appearance & 240);
            }
            j = -1;
        }
    }
    gMultiAppearanceByIndex[chainIndex] = appearance;
    return appearance;
}

s32 MultiChain::GetSegmentImageIndex(s32 segmentIndex) {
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

s32 MultiChain::ComputeSegmentDrawArg(s32 segmentIndex) {
    s32 drawArg = 0;
    if (mIsReacting != 0) {
        s16 reactionTimeLeft = mReactionTimer;
        if (reactionTimeLeft > 32) {
            drawArg = 1;
        } else if (reactionTimeLeft > 16) {
            mHeadImageIndex = 3;
            drawArg = 5;
        } else if (reactionTimeLeft > 0) {
            drawArg = 4;
        }
    } else if (mHandlerFunc == &MultiChain::AdvanceReactionStartTimerThenReact ||
               mHandlerFunc == AdvanceReactionStartTimerThenShrinkFunc()) {
        s16 reactionStartTimerValue = mReactionStartTimer;
        if (reactionStartTimerValue < 16) {
            drawArg = 5;
        } else if (reactionStartTimerValue < 32) {
            drawArg = 4;
        } else {
            drawArg = 0;
        }
    } else {
        drawArg = 0;
    }
    return drawArg;
}

KindTableRecord gMultiChainSceneRecord = {
    {CreateMultiChainScene, 0x166, 0x166}, 1, 0xe, gMultiChainSceneArchiveSlotList};
s16 gMultiMoveKind;
inline MultiChainFn MultiChain::AdvanceHeadAngleAndBlinkFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiChain::AdvanceHeadAngleAndBlink;
}
void MultiChain::ResetAfterReaction() {
    mTargetSpeed = 2560;
    mWaveAnglePerCall = 1536;
    mReactionTimer = 0;
    mIsReacting = 0;
    mIsStiff = 0;
    mHeadImageIndex = 2;
}

void MultiChain::StartShrinkOrHeadBlink() {
    if (mHandlerFunc == &MultiChain::AdvanceHeadAngleToTargetAngle) {
        mIsReacting = 0;
        mTimer = 96;
        if (mIsSilent == 0) {
            StartSound2(NCS_SE_MGS_HAJIKE);
        }
        mHandlerFunc = &MultiChain::AdvanceHeadAngleAndBlink;
        return;
    }
    mHeadImageIndex = 5;
    mShrinkFrames = 0;
    mResumeHandlerFunc = mMoveHandlerFunc;
    mHandlerFunc = &MultiChain::AdvanceMoveThenShrink;
}

u16 gMultiSharedAppearanceIndices[4];
void MultiChain::StartShrinkOrHeadBlinkAfterMiss() {
    if (mHandlerFunc == &MultiChain::AdvanceHeadAngleToTargetAngle) {
        mIsReacting = 0;
        mTimer = 96;
        if (mIsSilent == 0) {
            StartSound2(NCS_SE_MGS_HAJIKE);
        }
        mHandlerFunc = AdvanceHeadAngleAndBlinkFunc();
        return;
    }
    if (mHandlerFunc != &MultiChain::AdvanceReactionStartTimerThenReact) {
        mReactionStartTimer = 49;
        mResumeHandlerFunc = mMoveHandlerFunc;
        StartSound2(NCS_SE_MGS_HDAMAGE);
    }
    mShrinkFrames = 0;
    mHandlerFunc = AdvanceReactionStartTimerThenShrinkFunc2();
}

BOOL MultiChain::IsTouchable() {
    if (mIsReacting == 0 && mHandlerFunc == mMoveHandlerFunc) {
        return TRUE;
    }
    return FALSE;
}

BOOL MultiChain::IsAnySegmentNearPoint(PlaneVector *point) {
    for (s32 i = 0; i < 5; i++) {
        if (mSegmentPos[i].ComputeDistanceTo(&point->mX) < 81920) {
            return TRUE;
        }
    }
    return FALSE;
}

void MultiChain::UpdateSpeedAndHandlerFunc() {
    if (mEnabled != 0) {
        s32 speedPerCall = 4096;
        if (mSpeed < 2560) {
            speedPerCall >>= 2;
        }
        ApproachTargetValue(&mSpeed, mTargetSpeed, speedPerCall);
        PlaneVector pushVector(0, -mSpeed);
        pushVector.Rotate(mSegmentAngle[1]);
        mSegmentPos[1].mX += pushVector.mX;
        mSegmentPos[1].mY += pushVector.mY;
        if (mIsReacting != 0) {
            mReactionTimer--;
            if (mReactionTimer == 0) {
                ResetAfterReaction();
            }
        }
    }
    if (mSoundId != 0 && mIsSilent == 0) {
        s32 reactingValue = 0;
        if (mIsReacting != 0) {
            reactingValue = 500;
        }
        mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, mSoundId, 2, 0, reactingValue, 0, 0);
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

void MultiChain::AdvanceWaveAngle() {
    if (mHandlerFunc == &MultiChain::AdvanceHeadAngleToTargetAngle && mIsSilent == 0) {
        s16 waveAngleBefore = mWaveAngle;
        if (waveAngleBefore < 0 && (s16) (waveAngleBefore + mWaveAnglePerCall) > 0) {
            StartSound2(NCS_SE_MGS_HANABUE);
        } else if (waveAngleBefore > 0 && (s16) (waveAngleBefore + mWaveAnglePerCall) < 0) {
            StartSound2(NCS_SE_MGS_IBIKIH);
        }
    }
    mWaveAngle += mWaveAnglePerCall;
}

inline MultiChainFn MultiChain::WrapRowAtEdgesFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiChain::WrapRowAtEdges;
}
void MultiChain::AdvanceReactionStartTimerThenReact() {
    mReactionStartTimer--;
    if (mReactionStartTimer == 0) {
        mIsStiff = 0;
        mIsReacting = 1;
        mTargetSpeed = 4096;
        mWaveAnglePerCall = 2304;
        mHeadImageIndex = 4;
        mReactionTimer = 120;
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

void MultiChain::AdvanceHeadAngleAndBlink() {
    ApproachTargetValue(&mStiffLevel, 0, 512);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        if (mResumeHandlerFunc == &MultiChain::AdvanceHeadAngleToTargetAngle) {
            mIsStiff = 1;
            mStiffLevel = 12288;
            mIsReacting = 0;
            mHeadImageIndex = 0;
        }
    } else {
        PlaneVector headOffset(0, -65536);
        ApproachTargetAngle(mSegmentAngle, mTargetAngle - 4096, 1024);
        headOffset.Rotate(mSegmentAngle[0]);
        {
            PlaneVector headPos = mSegmentPos[1].ComputeSum(&headOffset.mX);
            mSegmentPos[0].mX = headPos.mX;
            mSegmentPos[0].mY = headPos.mY;
        }
        if ((mTimer & 16) == 0 || mTimer < 56) {
            mHeadImageIndex = 1;
        } else {
            mHeadImageIndex = 0;
        }
    }
}

void MultiChain::AdvanceReactionStartTimerThenShrink() {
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

void MultiChain::AdvanceMoveThenShrink() {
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

void MultiChain::DrawSegments() {
    s32 puffImageIndex;
    for (s32 i = 0; i < 5; i++) {
        s16 segmentAngle = mSegmentAngle[i];
        PlaneVector segmentPos(mSegmentPos[i]);
        PlaneVector waveOffset(0, 4096);
        s16 waveAngle = mWaveAngle - i * 6144;
        waveOffset.Rotate(segmentAngle);
        if (mIsStiff == 0) {
            if (i == 0) {
                segmentAngle += (s16) (FX_SinIdx((u16) waveAngle) >> 1);
            } else {
                segmentAngle += (s16) ComputeFixed12ProductForSineTable(LookupSine(waveAngle), 6144 - i * 512);
            }
        }
        if (gMultiChainCount >= 6) {
            segmentAngle = (segmentAngle & 0xfc00);
        }
        AddPlaneVectorInPlace(&segmentPos,
                                   waveOffset.ComputeMultiplied(FX_SinIdx((u16) (waveAngle << 1))));
        s32 drawArg = ComputeSegmentDrawArg(i);
        s32 screenVertical = segmentPos.mY >> 12;
        s32 screenHorizontal = segmentPos.mX >> 12;
        s32 imageIndex = GetSegmentImageIndex(i);
        AddOamEntryWithScaleAndAngle(1, gMultiSegmentImages[imageIndex], screenHorizontal, screenVertical, drawArg, -1,
                                     4096, (u16) segmentAngle);
        if (i == 0) {
            if (mIsStiff != 0 && mStiffLevel > 0) {
                puffImageIndex = (12288 - mStiffLevel) >> 12;
                PlaneVector puffPos(8192, -98304);
                puffPos.Rotate(segmentAngle);
                puffPos.mX += segmentPos.mX;
                puffPos.mY += segmentPos.mY;
                s32 puffScale =
                    puffImageIndex != 0 ? 4096 : FX_Inv((FX_SinIdx((u16) waveAngle) >> 2) + 3072);
                AddOamEntryWithScaleAndAngle(1, gOamEntriesByImageIndex[puffImageIndex], puffPos.mX >> 12,
                                             puffPos.mY >> 12, -1, -1, puffScale, (u16) segmentAngle);
            } else if (mHandlerFunc == &MultiChain::AdvanceReactionStartTimerThenReact) {
                if (mReactionStartTimer > 26 && mReactionStartTimer < 48) {
                    PlaneVector puffPos(0, -81920);
                    s32 cloudImageIndex = 0;
                    if (mReactionStartTimer < 38) {
                        puffPos.mY -= (48 - mReactionStartTimer) * 1536;
                        cloudImageIndex = 1;
                    }
                    puffPos.Rotate(segmentAngle);
                    puffPos.mX += segmentPos.mX;
                    puffPos.mY += segmentPos.mY;
                    AddOamEntryWithScaleAndAngle(1, gCloudOamEntriesByImageIndex[cloudImageIndex], puffPos.mX >> 12,
                                                 puffPos.mY >> 12, -1, -1, 4096, (segmentAngle & 0xf800));
                }
            }
        }
    }
}

void MultiChain::DrawSegmentsInRow() {
    PlaneVector rowPositions[5];
    rowPositions[4].mX = 737280;
    rowPositions[4].mY = 425984;
    for (s32 j = 3; j >= 1; j--) {
        rowPositions[j].mX = rowPositions[j + 1].mX;
        rowPositions[j].mY = rowPositions[j + 1].mY;
        rowPositions[j].mX -= mSegmentLength[j] + ((j + 1) << 13);
    }
    rowPositions[0].mX = rowPositions[1].mX;
    rowPositions[0].mY = rowPositions[1].mY;
    rowPositions[0].mX -= mSegmentLength[0] + 8192;
    for (s32 i = 0; i < 5; i++) {
        s16 segmentAngle = -16384;
        PlaneVector segmentPos(rowPositions[i].mX, rowPositions[i].mY);
        PlaneVector waveOffset(0, 4096);
        s16 waveAngle = mWaveAngle - i * 6144;
        waveOffset.Rotate(segmentAngle);
        if (mIsStiff == 0) {
            if (i == 0) {
                segmentAngle += (s16) (FX_SinIdx((u16) waveAngle) >> 1);
            } else {
                segmentAngle += (s16) ComputeFixed12ProductForSineTable(LookupSine(waveAngle), 6144 - i * 512);
            }
        }
        AddPlaneVectorInPlace(&segmentPos,
                                   waveOffset.ComputeMultiplied(FX_SinIdx((u16) (waveAngle << 1))));
        s32 drawArg = ComputeSegmentDrawArg(i);
        s32 screenVertical = segmentPos.mY >> 12;
        s32 screenHorizontal = segmentPos.mX >> 12;
        s32 imageIndex = GetSegmentImageIndex(i);
        AddOamEntryWithScaleAndAngle(0, gMultiSegmentImages[imageIndex], screenHorizontal, screenVertical, drawArg, -1,
                                     4096, (u16) segmentAngle);
        if (i == 0 && mIsStiff != 0 && IsTouchable()) {
            PlaneVector puffPos(8192, -98304);
            puffPos.Rotate(segmentAngle);
            puffPos.mX += segmentPos.mX;
            puffPos.mY += segmentPos.mY;
            s32 puffScale = FX_Inv((FX_SinIdx((u16) waveAngle) >> 2) + 3072);
            AddOamEntryWithScaleAndAngle(0, gOamEntriesByImageIndex[0], puffPos.mX >> 12, puffPos.mY >> 12, -1, -1,
                                         puffScale, (u16) segmentAngle);
        }
    }
}

void CounterAddToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY -= 65536;
    mPlayerIndex = playerIndex;
    mIsActive = 1;
    mTimer = 64;
}

void CounterAddToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        AddToCounterIfLive(mPlayerIndex, 1);
        StartBlinkingIfLive(mPlayerIndex, 4);
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void CounterAddToken::DrawLiveItem() {
    s32 screenHorizontal = mPos.mX >> 12;
    s32 screenVertical = mPos.mY >> 12;
    DrawEntryByIndex(mPlayerIndex, screenHorizontal, screenVertical, -1, -1);
    s32 iconVertical = screenVertical + 16;
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 8], screenHorizontal - 8, iconVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;
        case 1:
            glyphBase = 80;
            break;
        case 2:
            glyphBase = 0;
            break;
        case 3:
            glyphBase = 40;
            break;
        default:
            glyphBase = 60;
            break;
    }
    DrawNumberByDivision(screenHorizontal + 8, iconVertical, 1, 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, glyphBase);
    if (mPlayerIndex == gOwnParticipantIndex) {
        return;
    }
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[30], mTargetPos.mX >> 12, (mTargetPos.mY - 32768) >> 12, NULL);
}

void CounterRemoveToken::StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    mTargetPos.mY += 65536;
    mPlayerIndex = playerIndex;
    mIsActive = 1;
    mTimer = 64;
    RemoveFromCounterIfLive(mPlayerIndex, 1);
}

void CounterRemoveToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    ApproachTargetPairByFractionNoMin(&mPos, &mTargetPos, 2048, 4096);
}

void CounterRemoveToken::DrawLiveItem() {
    s32 screenHorizontal = mPos.mX >> 12;
    s32 screenVertical = mPos.mY >> 12;
    DrawEntryByIndex(mPlayerIndex, screenHorizontal, screenVertical, -1, -1);
    screenVertical = (s32) (screenVertical + 16);
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[mPlayerIndex + 14], screenHorizontal - 8, screenVertical, NULL);
    s32 glyphBase;
    switch (mPlayerIndex) {
        case 0:
            glyphBase = 20;
            break;

        case 1:
            glyphBase = 80;
            break;

        case 2:
            glyphBase = 0;
            break;

        case 3:
            glyphBase = 40;
            break;

        default:
            glyphBase = 60;
            break;
    }

    DrawNumberByDivision(screenHorizontal + 8, screenVertical, 1, 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, glyphBase);
    if (mPlayerIndex == gOwnParticipantIndex) {
        return;
    }
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[30], mTargetPos.mX >> 12, mTargetPos.mY - 163840 >> 12, NULL);
}

CounterRemoveToken::~CounterRemoveToken() {}

CounterAddToken::~CounterAddToken() {}

MultiChain::~MultiChain() {}

