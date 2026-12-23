#include "ov129/multi_pair_scene.h"
#include "main/course_table.h"
#include "ov129/multi_rising_target_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/entries_and_counters.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "ov129/multi_piece_scene.h"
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
#include "main/common.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "timing.h"

static inline BOOL IsPlayerCycleTimerNegative(PlayerCycle *playerCycle) {
    if (playerCycle->mTimer < 0) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateMultiPairScene(void) {
    return new MultiPairScene();
}

u16 gMultiCardSlotsTwenty[40] = {0x40, 0xa8, 0x60, 0xa8, 0x80, 0xa8, 0xa0, 0xa8, 0xc0, 0xa8, 0x40, 0x78, 0x60, 0x78,
                                 0x80, 0x78, 0xa0, 0x78, 0xc0, 0x78, 0x40, 0x48, 0x60, 0x48, 0x80, 0x48, 0xa0, 0x48,
                                 0xc0, 0x48, 0x40, 0x18, 0x60, 0x18, 0x80, 0x18, 0xa0, 0x18, 0xc0, 0x18};
const s32 gMultiSlideRowLengths[3] = {4, 6, 5};
s32 gMultiPairSceneArchiveSlots[4] = {0x12, 0xe, 0xd, 0x2f};
u16 gMultiCardSlotsSixteen[32] = {0x50, 0xa8, 0x70, 0xa8, 0x90, 0xa8, 0xb0, 0xa8, 0x50, 0x78, 0x70,
                                  0x78, 0x90, 0x78, 0xb0, 0x78, 0x50, 0x48, 0x70, 0x48, 0x90, 0x48,
                                  0xb0, 0x48, 0x50, 0x18, 0x70, 0x18, 0x90, 0x18, 0xb0, 0x18};
OamSourceEntry *gMultiCardImages[23] = {
    gImageEntryLists.mFirstFrameEntries, gImageEntryLists.mSecondFrameEntries, gImageEntryLists.mThirdFrameEntries,
    gImageEntryLists.mImageEntryLists[8],   gImageEntryLists.mImageEntryLists[9],    gImageEntryLists.mImageEntryLists[10],
    gImageEntryLists.mImageEntryLists[11],  gImageEntryLists.mImageEntryLists[0],    gImageEntryLists.mImageEntryLists[1],
    gImageEntryLists.mImageEntryLists[2],   gImageEntryLists.mImageEntryLists[3],    gImageEntryLists.mImageEntryLists[6],
    gImageEntryLists.mImageEntryLists[7],   gImageEntryLists.mImageEntryLists[4],    gImageEntryLists.mImageEntryLists[5],
    gImageEntryLists.mImageEntryLists[12],  gImageEntryLists.mImageEntryLists[13],   gImageEntryLists.mImageEntryLists[14],
    gImageEntryLists.mImageEntryLists[15],  gImageEntryLists.mImageEntryLists[16],   gImageEntryLists.mImageEntryLists[17],
    gImageEntryLists.mImageEntryLists[18],  gImageEntryLists.mImageEntryLists[19]};
u16 *gMultiCardSlotTables[3] = {gMultiCardSlotsSixteen, gMultiCardSlotsEighteen, gMultiCardSlotsTwenty};
const s32 gMultiFirstRowEndCounts[3] = {4, 6, 5};
const s32 gMultiSecondRowEndCounts[3] = {8, 0xc, 0xa};
const s32 gMultiThirdRowEndCounts[3] = {0xc, 0x12, 0xf};
MultiPairSceneVoidNoArgFn gMultiPairStateAdvanceFuncs[5] = {
    &MultiPairScene::SetupCardsAndEnterDealState, &MultiPairScene::AdvanceDealStepAndCards,
    &MultiPairScene::AdvanceCardsAndResolvePair, &MultiPairScene::AdvanceResultStep,
    &MultiPairScene::AdvanceCardsAndTimer};
MultiPairSceneVoidNoArgFn gMultiPairDealStepAdvanceFuncs[6] = {
    &MultiPairScene::StartDealSequenceAfterCycle, &MultiPairScene::AdvanceDealFirstRow,
    &MultiPairScene::AdvanceDealSecondRow,        &MultiPairScene::AdvanceDealThirdRow,
    &MultiPairScene::AdvanceDealFourthRow,        &MultiPairScene::EnterMatchStateAndBlinkEntry};
KindTableRecord gMultiPairSceneRecord = {{CreateMultiPairScene, 0x16e, 0x16e}, 2, 6, gMultiPairSceneArchiveSlots};
u16 gMultiCardImageIndices[56] = {0,    0,   0, 0, 0,   0,    1,    2, 4, 3,   0,    1,    2, 6, 5,   0,    1,    2, 8,
                                  7,    0,   1, 2, 0xa, 9,    0,    1, 2, 0xc, 0xb,  0,    1, 2, 0xe, 0xd,  0,    1, 2,
                                  0x10, 0xf, 0, 1, 2,   0x12, 0x11, 0, 1, 2,   0x14, 0x13, 0, 1, 2,   0x16, 0x15, 0};
u16 gMultiCardImageShownFrames[6] = {8, 6, 4, 6, 0x18, 0x18};
const s32 gMultiFourthRowEndCounts[3] = {0x10, 0x12, 0x14};
MultiPairSceneVoidNoArgFn gMultiPairResultStepAdvanceFuncs[2] = {&MultiPairScene::AdvanceResultTimerThenShowRank,
                                                                 &MultiPairScene::NopResultStepAdvance};
MultiPairSceneIndexFn gMultiPairCardStateAdvanceFuncs[7] = {
    &MultiPairScene::AdvanceCardToSlot,       &MultiPairScene::NopCardStateHandler,
    &MultiPairScene::AdvanceCardUntilPressed, &MultiPairScene::AdvanceCardOpenThenHideMarkers,
    &MultiPairScene::NopCardStateHandler2,    &MultiPairScene::AdvanceCardClose,
    &MultiPairScene::AdvanceCardSlideOff};
u16 gMultiCardSlotsEighteen[36] = {0x30, 0x90, 0x50, 0x90, 0x70, 0x90, 0x90, 0x90, 0xb0, 0x90, 0xd0, 0x90,
                                   0x30, 0x60, 0x50, 0x60, 0x70, 0x60, 0x90, 0x60, 0xb0, 0x60, 0xd0, 0x60,
                                   0x30, 0x30, 0x50, 0x30, 0x70, 0x30, 0x90, 0x30, 0xb0, 0x30, 0xd0, 0x30};

s32 MultiPairScene::TryInitOnCreate() {
    gMainDispcntFlags = 17;
    LoadSubBg3();
    void *objectChars = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_CARD_NCG_BIN);
    void *objectPalette = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_NCL_BIN);
    UncompressToHalfwords(objectChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objectPalette, 0, 256);
    UncompressToHalfwords(objectChars, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objectPalette, 0, 256);
    FreeBlockIfNotNull(objectChars);
    FreeBlockIfNotNull(objectPalette);
    gSubDispcntFlags = 24;
    ResetCardsAndCounters();
    mEntriesAndCounters.ResetAll();
    mPenMarkers.ResetMarkers();
    mCamera.ResetView();
    if (!mDealer.LoadModelsAndStart()) {
        return 0;
    }
    gThirdKindX = 128;
    gThirdKindY = 160;
    gSlideSpeedPerCall = 8;
    return 1;
}

s32 MultiPairScene::AdvanceOnExecute() {
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    (this->*gMultiPairStateAdvanceFuncs[mState])();
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPenMarkers.AdvanceFollowPensWrapper();
    mDealer.AdvanceHandlerLightsAndPathModel();
    return 1;
}

s32 MultiPairScene::DrawObject() {
    mPlayerCycle.DrawCurrentPlayer();
    mCamera.ResetView();
    mEntriesAndCounters.DrawEntriesAndCounters();
    mPenMarkers.DrawMarkers();
    DrawCards();
    mDealer.DrawModelsWithLights();
    return 1;
}

void MultiPairScene::ResetForStartCode(s32 startCode) {
    ResetCardsAndCounters();
    mEntriesAndCounters.ClearBlinkValuesAndOffset();
    mState = MULTI_PAIR_STATE_SETUP_CARDS;
}

void MultiPairScene::SetTierAndPairCount() {
    mTier = 2;
    mPairCount = 10;
}

void MultiPairScene::SetupCardsAndEnterDealState() {
    SetTierAndPairCount();
    AssignCardKinds();
    RemoveButtonsOfKind(47);
    mDealer.EnterReadyState();
    mState = MULTI_PAIR_STATE_DEAL_STEP_AND_CARDS;
    mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
}

void MultiPairScene::AdvanceDealStepAndCards() {
    (this->*gMultiPairDealStepAdvanceFuncs[mStep])();
    AdvanceCards();
}

void MultiPairScene::AdvanceCardsAndResolvePair() {
    AdvanceCards();
    ResolveOpenedPair();
    EnterResultWhenAllPairsMatched();
}

void MultiPairScene::AdvanceResultStep() {
    (this->*gMultiPairResultStepAdvanceFuncs[mStep])();
}

void MultiPairScene::AdvanceCardsAndTimer() {
    AdvanceCards();
    if (mTimer != 0) {
        mTimer--;
    }
}

void MultiPairScene::ResetCardsAndCounters() {
    for (s32 i = 0; i < 20; i++) {
        mCards[i].mPosX = 0;
        mCards[i].mPosY = 0;
        mCards[i].mSpeedPerCall = 0;
        mCards[i].mAngle = 0;
        mCards[i].mImageShownFrames = 0;
        mCards[i].mKind = 0;
        mCards[i].mUnk_11 = 0;
        mCards[i].mIsVisible = 0;
        mCards[i].mIsPresent = 0;
        mCards[i].mState = MULTI_PAIR_CARD_STATE_TO_SLOT;
        mCards[i].mImageIndex = 0;
        mCards[i].mIsPushed = 0;
    }
    for (s32 j = 0; j < 3; j++) {
        mMistakeIcons[j].mPosX = 0;
        mMistakeIcons[j].mPosY = 0;
        mMistakeIcons[j].mSpeedPerCall = 0;
        mMistakeIcons[j].mTimer = 0;
        mMistakeIcons[j].mAngle = 0;
        mMistakeIcons[j].mIsWithinMistakeLimit = 0;
        mMistakeIcons[j].mHasStartedFlying = 0;
        mMistakeIcons[j].mState = 0;
    }
    mIsPromptBlinking = 0;
    mIsPromptShown = 0;
    mPromptBlinkPhase = 0;
    mState = MULTI_PAIR_STATE_SETUP_CARDS;
    mStep = 0;
    mUnk_1074 = 0;
    mTimer = 0;
    mResultTimer = 0;
    mMatchedPairCount = 0;
    mOpenedCount = 0;
    mUnk_109f = 0;
    for (s32 k = 0; k < 2; k++) {
        mOpenedKinds[k] = 0;
        mOpenedIndices[k] = 0;
    }
    for (s32 kindIndex = 0; kindIndex < 11; kindIndex++) {
        mKindUseCounts[kindIndex] = 0;
    }
    mCurrentPlayer = mFirstPlayer;
}

void MultiPairScene::AssignCardKinds() {
    for (s32 i = 0; i < 11; i++) {
        mKindUseCounts[i] = 0;
    }
    for (s32 j = 0; j < 8; j++) {
        mUnk_1091[j] = 255;
    }
    if (mTier == 0) {
        for (s32 k = 0; k < 16; k++) {
            s32 kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 8 >> 15) + 1;
            for (;;) {
                if (mKindUseCounts[kind] < 2) {
                    mCards[k].mKind = kind;
                    mKindUseCounts[kind]++;
                    break;
                }
                kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 8 >> 15) + 1;
            }
        }
        for (s32 cardIndex = 0; cardIndex < 16; cardIndex++) {
            mCards[cardIndex].mPosX = 524288;
            mCards[cardIndex].mPosY = -524288;
            mCards[cardIndex].mSpeedPerCall = 32768;
            mCards[cardIndex].mIsVisible = 1;
            mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_TO_SLOT;
        }
    } else if (mTier == 1) {
        for (s32 k = 0; k < 18; k++) {
            s32 kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 9 >> 15) + 1;
            for (;;) {
                if (mKindUseCounts[kind] < 2) {
                    mCards[k].mKind = kind;
                    mKindUseCounts[kind]++;
                    break;
                }
                kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 9 >> 15) + 1;
            }
        }
        for (s32 cardIndex = 0; cardIndex < 18; cardIndex++) {
            mCards[cardIndex].mPosX = 524288;
            mCards[cardIndex].mPosY = -524288;
            mCards[cardIndex].mSpeedPerCall = 32768;
            mCards[cardIndex].mIsVisible = 1;
            mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_TO_SLOT;
        }
    } else {
        for (s32 k = 0; k < 20; k++) {
            s32 kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 10 >> 15) + 1;
            for (;;) {
                if (mKindUseCounts[kind] < 2) {
                    mCards[k].mKind = kind;
                    mKindUseCounts[kind]++;
                    break;
                }
                kind = (((AdvanceRandomAndSetCaller() >> 16) & 0x7fff) * 10 >> 15) + 1;
            }
        }
        for (s32 cardIndex = 0; cardIndex < 20; cardIndex++) {
            mCards[cardIndex].mPosX = 524288;
            mCards[cardIndex].mPosY = -524288;
            mCards[cardIndex].mSpeedPerCall = 32768;
            mCards[cardIndex].mIsVisible = 1;
            mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_TO_SLOT;
        }
    }
}

void MultiPairScene::StartDealSequenceAfterCycle() {
    if (!IsPlayerCycleTimerNegative(&mPlayerCycle)) {
        return;
    }
    mDealSequenceCount = 0;
    mDealtCount = 0;
    if (mTier == 1) {
        mDealer.StartShuffleThenDeal(4, 3, &mDealSequenceCount);
    } else {
        mDealer.StartShuffleThenDeal(4, 4, &mDealSequenceCount);
    }
    mDealer.mUnk_2ea = 1;
    mStep = MULTI_PAIR_DEAL_STEP_FIRST_ROW;
}

void MultiPairScene::AdvanceDealFirstRow() {
    if (mDealSequenceCount < 1) {
        return;
    }
    mCards[mPairCount * 2 - 1 - mDealtCount].mIsPresent = 1;
    mDealtCount++;
    if (mDealtCount >= gMultiFirstRowEndCounts[mTier]) {
        mStep = MULTI_PAIR_DEAL_STEP_SECOND_ROW;
    }
}

void MultiPairScene::AdvanceDealSecondRow() {
    if (mDealSequenceCount < 2) {
        return;
    }
    mCards[mPairCount * 2 - 1 - mDealtCount].mIsPresent = 1;
    mDealtCount++;
    if (mDealtCount >= gMultiSecondRowEndCounts[mTier]) {
        mStep = MULTI_PAIR_DEAL_STEP_THIRD_ROW;
    }
}

void MultiPairScene::AdvanceDealThirdRow() {
    if (mDealSequenceCount < 3) {
        return;
    }
    mCards[mPairCount * 2 - 1 - mDealtCount].mIsPresent = 1;
    mDealtCount++;
    if (mDealtCount < gMultiThirdRowEndCounts[mTier]) {
        return;
    }
    if (mTier == 1) {
        mStep = MULTI_PAIR_DEAL_STEP_ENTER_MATCH_STATE;
    } else {
        mStep = MULTI_PAIR_DEAL_STEP_FOURTH_ROW;
    }
}

void MultiPairScene::AdvanceDealFourthRow() {
    if (mDealSequenceCount < 4) {
        return;
    }
    mCards[mPairCount * 2 - 1 - mDealtCount].mIsPresent = 1;
    mDealtCount++;
    if (mDealtCount >= gMultiFourthRowEndCounts[mTier]) {
        mStep = MULTI_PAIR_DEAL_STEP_ENTER_MATCH_STATE;
    }
}

void MultiPairScene::EnterMatchStateAndBlinkEntry() {
    s32 hasCardNotAtSlot = 0;
    for (s32 i = 0; i < 20; i++) {
        if (mCards[i].mIsPresent != 0) {
            if (mCards[i].mState != MULTI_PAIR_CARD_STATE_WAIT) {
                hasCardNotAtSlot++;
                break;
            }
        }
    }
    if (hasCardNotAtSlot != 0) {
        return;
    }
    for (s32 i = 0; i < 20; i++) {
        mCards[i].mState = MULTI_PAIR_CARD_STATE_UNTIL_PRESSED;
    }
    mStep = 0;
    mState = MULTI_PAIR_STATE_CARDS_AND_RESOLVE_PAIR;
    mEntriesAndCounters.StartEntryBlinking(mCurrentPlayer);
    OpenButton(mCurrentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 176, 1, -1, 4);
}

void MultiPairScene::AdvanceResultTimerThenShowRank() {
    if (mResultTimer != 0) {
        mResultTimer--;
        if ((s16) mResultTimer > 0) {
            return;
        }
        mResultTimer = 0;
        u8 localPlayer = gOwnParticipantIndex;
        if (mEntriesAndCounters.DoCounterValuesMatch()) {
            StartLiveSceneState(12);
            mDealer.StartWin();
            return;
        }
        StartLiveSceneState(ComputeCounterRankIfLive(localPlayer) + 13);
        if (ComputeCounterRankIfLive(localPlayer) != 0) {
            mDealer.StartFail();
            return;
        }
        mDealer.StartWin();
    } else {
        mStep++;
    }
}

void MultiPairScene::NopResultStepAdvance() {}

void MultiPairScene::AdvanceCardToSlot(s32 cardIndex) {
    s32 slotOffset = cardIndex * 2;
    u16 *slotTable = gMultiCardSlotTables[mTier];
    u16 targetHorizontal = slotTable[slotOffset];
    s32 horizontalDelta = targetHorizontal - (mCards[cardIndex].mPosX >> 12);
    u16 targetVertical = slotTable[slotOffset + 1];
    s32 verticalDelta = targetVertical - (mCards[cardIndex].mPosY >> 12);
    mCards[cardIndex].mAngle = ComputeAngleFromComponents(verticalDelta, horizontalDelta);
    s32 horizontalIndex = mCards[cardIndex].mAngle >> 4;
    s64 horizontalMove = (s64) FX_SinCosTable_[(horizontalIndex << 1) + 1] * mCards[cardIndex].mSpeedPerCall;
    mCards[cardIndex].mPosX += (s32) (horizontalMove + 0x800 >> 12);
    s32 verticalIndex = mCards[cardIndex].mAngle >> 4;
    s32 verticalMove =
        (s32) ((s64) FX_SinCosTable_[verticalIndex << 1] * mCards[cardIndex].mSpeedPerCall + 0x800 >> 12);
    mCards[cardIndex].mPosY += verticalMove;
    if (horizontalDelta < -6) {
        return;
    }
    if (horizontalDelta > 6) {
        return;
    }
    if (verticalDelta < -6) {
        return;
    }
    if (verticalDelta > 6) {
        return;
    }
    mCards[cardIndex].mPosX = targetHorizontal << 12;
    mCards[cardIndex].mPosY = targetVertical << 12;
    mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_WAIT;
}

void MultiPairScene::NopCardStateHandler(s32 cardIndex) {}

void MultiPairScene::AdvanceCardUntilPressed(s32 cardIndex) {
    if (mOpenedCount >= 2) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if (i == mCurrentPlayer) {
            BOOL isNewPress = FALSE;
            if (gTouchRecords[i].mDown != 0 && gTouchRecords[i].mDownChanged != 0) {
                isNewPress = TRUE;
            }
            if (isNewPress == 0) {
                return;
            }
            if (mOpenedThisCallByPlayer[i] != 0) {
                return;
            }
            s32 horizontalDelta = gTouchRecords[i].mX - (mCards[cardIndex].mPosX >> 12);
            s32 verticalDelta = gTouchRecords[i].mY - (mCards[cardIndex].mPosY >> 12);
            if (horizontalDelta < -16) {
                return;
            }
            if (horizontalDelta > 16) {
                return;
            }
            if (verticalDelta < -22) {
                return;
            }
            if (verticalDelta > 22) {
                return;
            }
            mOpenedKinds[mOpenedCount] = mCards[cardIndex].mKind;
            mOpenedIndices[mOpenedCount] = cardIndex;
            mOpenedCount++;
            mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_OPEN_HIDE_MARKERS;
            mCards[cardIndex].mOpenedByPlayer = i;
            StartSoundWithPanFromFixedX(NCS_SE_MGM_C_TURN, mCards[cardIndex].mPosX);
            mPenMarkers.PlaceMarker(i, gTouchRecords[i].mX, gTouchRecords[i].mY);
            mOpenedThisCallByPlayer[i]++;
            return;
        }
    }
}

void MultiPairScene::AdvanceCardOpenThenHideMarkers(s32 cardIndex) {
    mCards[cardIndex].mImageShownFrames++;
    if (mCards[cardIndex].mImageShownFrames < (gMultiCardImageShownFrames[mCards[cardIndex].mImageIndex] & 255)) {
        return;
    }
    mCards[cardIndex].mImageShownFrames = 0;
    mCards[cardIndex].mImageIndex++;
    if (mCards[cardIndex].mImageIndex <= MULTI_PAIR_CARD_IMAGE_FULLY_OPEN) {
        return;
    }
    mCards[cardIndex].mImageIndex = MULTI_PAIR_CARD_IMAGE_FULLY_OPEN;
    if (mState == MULTI_PAIR_STATE_RESULT_STEP) {
        mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_OPEN_FINISHED;
    } else {
        mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_OPEN_FINISHED;
        mPenMarkers.HideMarkers(mCurrentPlayer);
    }
}

void MultiPairScene::NopCardStateHandler2(s32 cardIndex) {}

void MultiPairScene::AdvanceCardClose(s32 cardIndex) {
    mCards[cardIndex].mImageShownFrames++;
    if (mCards[cardIndex].mImageShownFrames < (gMultiCardImageShownFrames[mCards[cardIndex].mImageIndex] & 255)) {
        return;
    }
    mCards[cardIndex].mImageShownFrames = 0;
    mCards[cardIndex].mImageIndex--;
    if (mCards[cardIndex].mImageIndex == 0) {
        mCards[cardIndex].mState = MULTI_PAIR_CARD_STATE_UNTIL_PRESSED;
    }
}

void MultiPairScene::AdvanceCardSlideOff(s32 cardIndex) {
    mCards[cardIndex].mPosX -= 65536;
    if (mCards[cardIndex].mIsPushed == 0) {
        s32 rowLength = gMultiSlideRowLengths[mTier];
        s32 columnInRow = cardIndex;
        while (columnInRow >= rowLength) {
            columnInRow -= rowLength;
        }
        if (columnInRow == 0) {
            mCards[cardIndex].mIsPushed = 1;
            return;
        }
        for (s32 i = 1; i < columnInRow + 1; i++) {
            if (mCards[cardIndex - i].mIsPresent != 0) {
                if (((mCards[cardIndex].mPosX - mCards[cardIndex - i].mPosX) >> 12) <= 4) {
                    mCards[cardIndex].mIsPushed = 1;
                    mCards[cardIndex - i].mState = MULTI_PAIR_CARD_STATE_SLIDE_OFF;
                }
            }
        }
    }
    if ((mCards[cardIndex].mPosX >> 12) <= -24) {
        mCards[cardIndex].mIsPresent = 0;
        mCards[cardIndex].mIsVisible = 0;
    }
}

void MultiPairScene::AdvanceCards() {
    mOpenedThisCallByPlayer[3] = 0;
    mOpenedThisCallByPlayer[2] = mOpenedThisCallByPlayer[3];
    mOpenedThisCallByPlayer[1] = mOpenedThisCallByPlayer[2];
    mOpenedThisCallByPlayer[0] = mOpenedThisCallByPlayer[1];
    for (s32 i = 0; i < 20; i++) {
        if (mCards[i].mIsPresent != 0) {
            (this->*gMultiPairCardStateAdvanceFuncs[mCards[i].mState])(i);
        }
    }
}

void MultiPairScene::DrawCards() {
    for (s32 i = 0; i < 20; i++) {
        if (mCards[i].mIsVisible != 0) {
            BOOL isNotMatchState = FALSE;
            if (mState != MULTI_PAIR_STATE_CARDS_AND_RESOLVE_PAIR) {
                isNotMatchState = TRUE;
            }
            *((void *volatile
                   *) (&gMultiCardImages[gMultiCardImageIndices[mCards[i].mKind * 5 + mCards[i].mImageIndex]]));
            *((void *volatile
                   *) (&gMultiCardImages[gMultiCardImageIndices[mCards[i].mKind * 5 + mCards[i].mImageIndex]]));
            DrawEntriesOnLower(gMultiCardImages[gMultiCardImageIndices[mCards[i].mKind * 5 + mCards[i].mImageIndex]],
                               mCards[i].mPosX >> 12, mCards[i].mPosY >> 12, -1, isNotMatchState);
        }
    }
}

void MultiPairScene::ResolveOpenedPair() {
    if (mOpenedCount < 2) {
        return;
    }
    s32 firstIndex = mOpenedIndices[0];
    s32 secondIndex = mOpenedIndices[1];
    u8 *firstStatePtr = &mCards[firstIndex].mState;
    if (*firstStatePtr != 4) {
        return;
    }
    u8 *secondStatePtr = &mCards[secondIndex].mState;
    if (*secondStatePtr != 4) {
        return;
    }
    if (mCards[firstIndex].mKind == mCards[secondIndex].mKind) {
        mCards[firstIndex].mIsPresent = 0;
        mCards[firstIndex].mIsVisible = 0;
        mCards[secondIndex].mIsPresent = 0;
        mCards[secondIndex].mIsVisible = 0;
        StartSound(NCS_SE_SYS_CORRECT_CHIME);
        StartSound2(NCS_SE_MGM_L_PAIR);
        mMatchedPairCount++;
        mOpenedCount = 0;
        AddToCounterIfLive(mCards[firstIndex].mOpenedByPlayer, 2);
    } else {
        mOpenedCount = 0;
        StartSound(NCS_SE_SYS_BUZZER);
        StartSound2(NCS_SE_MGM_L_NOPAIR);
        *firstStatePtr = 5;
        *secondStatePtr = 5;
        mEntriesAndCounters.StopEntryBlinking(mCurrentPlayer);
        RemoveButtonsOfKind(mCurrentPlayer + 28);
        do {
            mCurrentPlayer++;
            if (mCurrentPlayer >= 4) {
                mCurrentPlayer = 0;
            }
        } while ((gParticipantFlags[mCurrentPlayer] & 2) == 0);
        mEntriesAndCounters.StartEntryBlinking(mCurrentPlayer);
        OpenButton(mCurrentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 176, 1, -1, 4);
    }
}

void MultiPairScene::EnterResultWhenAllPairsMatched() {
    if (mMatchedPairCount < mPairCount) {
        return;
    }
    mResultTimer = 64;
    mState = MULTI_PAIR_STATE_RESULT_STEP;
    mStep = MULTI_PAIR_RESULT_STEP_SHOW_RANK;
    RemoveButtonsOfKind(47);
    mEntriesAndCounters.StopEntryBlinking(-1);
    mEntriesAndCounters.StartOffsetMove(786432);
    SetLowMusicTargetBigStepFlagOn();
}
