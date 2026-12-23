#include "ov129/multi_draggable_card_scene.h"
#include "main/course_table.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/card.h"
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
#include "ov130/mgvs_sound_ids.h"
#include "ov129/playable_card_hint_alternating_touch_entries.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/upper_entry_records.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "ov129/multi_scene_state_machine.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "timing.h"

static inline u8 GetTouchRecordDown(const TouchRecord *touchRecord) {
    return touchRecord->mDown;
}

s32 gMultiDraggableCardSceneArchiveSlots[5] = {0x12, 0xe, 0xd, 0x21, 0x2f};
KindTableRecord gMultiDraggableCardSceneRecord = {
    {CreateMultiDraggableCardScene, 0x175, 0x175}, 2, 6, gMultiDraggableCardSceneArchiveSlots};

DraggableCard::DraggableCard() {}

Process *CreateMultiDraggableCardScene() {
    return new MultiDraggableCardScene();
}

PlaneVector DraggableCard::GetDrawPos() {
    if (mOwnerPlayer == gOwnParticipantIndex) {
        return mPos;
    }
    return mDrawPos;
}

void DraggableCard::StartDrag() {
    s32 vertical = mPos.mY;
    s32 horizontal = mPos.mX;
    mHomePos.mX = horizontal;
    mHomePos.mY = vertical;
    s32 drawVertical = mDrawPos.mY;
    s32 drawHorizontal = mDrawPos.mX;
    mHomeDrawPos.mX = drawHorizontal;
    mHomeDrawPos.mY = drawVertical;
    mPrevPenPos.mX = gTouchRecords[mOwnerPlayer].mX;
    mPrevPenPos.mY = gTouchRecords[mOwnerPlayer].mY;
    mFramesRemaining = 0;
    mSpeedPerCall.mX = 0;
    mSpeedPerCall.mY = 0;
    mDrawFramesRemaining = 0;
    mDrawSpeedPerCall.mX = 0;
    mDrawSpeedPerCall.mY = 0;
    mTargetPos.mX = mPos.mX;
    mTargetPos.mY = mPos.mY;
    PlaneVector *targetPosPtr = &mTargetPos;
    mDrawTargetPos.mX = targetPosPtr->mX;
    mDrawTargetPos.mY = targetPosPtr->mY;
}

void DraggableCard::AdvanceDrag() {
    s32 scaled;
    s32 product;
    mPos.mX = mPos.mX + ((gTouchRecords[mOwnerPlayer].mX - mPrevPenPos.mX) << 12);
    mPos.mY = mPos.mY + ((gTouchRecords[mOwnerPlayer].mY - mPrevPenPos.mY) << 12);
    if (mOwnerPlayer == gOwnParticipantIndex) {
        s32 ownVertical = mPos.mY;
        s32 ownHorizontal = mPos.mX;
        mDrawPos.mX = ownHorizontal;
        mDrawPos.mY = ownVertical;
    } else if (mOwnerPlayer < gOwnParticipantIndex) {
        s32 earlierVertical = mPos.mY;
        s32 earlierHorizontal = mPos.mX;
        product = (earlierVertical - 0x28000) * (((gPresentParticipantCount - 1 - mOwnerPlayer) << 3) + 1);
        mDrawPos.mX = ((((earlierHorizontal >> 12) - 116) * (72 - (earlierVertical >> 12)) / 32) << 12) + 0x74000;
        mDrawPos.mY = 0x28000 - product / 8;
    } else {
        s32 laterVertical = mPos.mY;
        s32 laterHorizontal = mPos.mX;
        scaled = (gPresentParticipantCount - 1 - mOwnerPlayer) << 3;
        mDrawPos.mX = ((((laterHorizontal >> 12) - 116) * (72 - (laterVertical >> 12)) / 32) << 12) + 0x74000;
        mDrawPos.mY = 0x28000 - (laterVertical - 0x28000) * (scaled + 9) / 8;
    }
    mPrevPenPos.mX = gTouchRecords[mOwnerPlayer].mX;
    mPrevPenPos.mY = gTouchRecords[mOwnerPlayer].mY;
}

void DraggableCard::StartMoveToHome() {
    StartMoveToPosInFrames(&mHomePos, 16);
    StartDrawMoveToPosInFrames(&mHomeDrawPos, 16);
}

void DraggableCard::ResetAfterSetup() {
    mState = 0;
    ClearVisibleForAllPlayers();
    mOpenSpeedPerCall = 0x400;
    mHomePos.mX = mPos.mX;
    mHomePos.mY = mPos.mY;
    mHomeDrawPos.mX = mPos.mX;
    mHomeDrawPos.mY = mPos.mY;
    mDrawPos.mX = mPos.mX;
    mDrawPos.mY = mPos.mY;
    mDrawFramesRemaining = 0;
    mDrawSpeedPerCall.mX = 0;
    mDrawSpeedPerCall.mY = 0;
    mDrawTargetPos.mX = mPos.mX;
    mDrawTargetPos.mY = mPos.mY;
    mCardBelow = NULL;
}

void DraggableCard::AdvanceAfterMove() {
    if (mDrawFramesRemaining > 0) {
        mDrawFramesRemaining--;
        if (mDrawFramesRemaining == 0) {
            mDrawPos.mX = mDrawTargetPos.mX;
            mDrawPos.mY = mDrawTargetPos.mY;
            mDrawSpeedPerCall.mX = 0;
            mDrawSpeedPerCall.mY = 0;
        } else {
            mDrawPos.mX = mDrawPos.mX + mDrawSpeedPerCall.mX;
            mDrawPos.mY = mDrawPos.mY + mDrawSpeedPerCall.mY;
        }
    }
    if (mFramesRemaining == 0) {
        switch (mState) {
            case DRAGGABLE_CARD_STATE_DRAGGED:
                if (IsOwnerTouchOverCard() == 0) {
                    mState = DRAGGABLE_CARD_STATE_IN_HAND_SLOT;
                }
                break;
            case 1:
                mState = DRAGGABLE_CARD_STATE_IN_DECK;
                break;
            case DRAGGABLE_CARD_STATE_MOVE_TO_HAND_SLOT:
                mState = DRAGGABLE_CARD_STATE_IN_HAND_SLOT;
                break;
            case DRAGGABLE_CARD_STATE_MOVE_TO_CENTER_PILE:
                if (mOpenProgressByPlayer[gOwnParticipantIndex] == 0x4000) {
                    mState = DRAGGABLE_CARD_STATE_ON_CENTER_PILE;
                    if (mCardBelow != NULL) {
                        mCardBelow = NULL;
                    }
                }
                break;
        }
    }
    if (mState == 0) {
        ClearVisibleForAllPlayers();
    } else {
        SetVisibleForAllPlayers();
    }
}

void DraggableCard::StartDrawMoveToPosInFrames(PlaneVector *targetPosPtr, s32 frameCount) {
    mDrawTargetPos.mX = targetPosPtr->mX;
    mDrawTargetPos.mY = targetPosPtr->mY;
    mDrawFramesRemaining = frameCount;
    s32 divisor = mDrawFramesRemaining;
    s32 speedVertical = (mDrawTargetPos.mY - mDrawPos.mY) / divisor;
    mDrawSpeedPerCall.mX = (mDrawTargetPos.mX - mDrawPos.mX) / divisor;
    mDrawSpeedPerCall.mY = speedVertical;
}

s32 MultiDraggableCardScene::TryInitOnCreate() {
    LoadMainBg3();
    LoadSubBg3();
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    void *objectCharsFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_US_D_2D_MGVS_TORANPU_NCG_BIN);
    void *objectPaletteFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_D_2D_MGVS_TORANPU_NCL_BIN);
    void *subObjectCharsFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_US_D_2D_MGVS_TORANPU_NCG_BIN);
    void *subObjectPaletteFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_D_2D_MGVS_TORANPU_NCL_BIN);
    UncompressToHalfwords(objectCharsFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objectPaletteFile, 0, 0x100);
    UncompressToHalfwords(subObjectCharsFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(subObjectPaletteFile, 0, 0x100);
    FreeBlockIfNotNull(objectCharsFile);
    FreeBlockIfNotNull(objectPaletteFile);
    FreeBlockIfNotNull(subObjectCharsFile);
    FreeBlockIfNotNull(subObjectPaletteFile);
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 0, 1, 16, 8);
    reg_G2S_DB_BLDCNT = 0;
    OamSourceEntry *recordPtr = gUpperEntryRecordsPointer;
    s32 endMarker;
    do {
        recordPtr->mUnk_00 = (recordPtr->mUnk_00 & ~0xc00) | 0x400;
        recordPtr->mTileBits &= ~TILE_BITS_PALETTE_MASK;
        endMarker = recordPtr->mUnk_06;
        recordPtr++;
    } while (endMarker != 0xffff);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return 0;
    }
    mRankRows.ResetAll();
    mRankRows.EnableTimeMode();
    ResetForStartCode(-1);
    return 1;
}

void MultiDraggableCardScene::ResetForStartCode(s32 startCode) {
    mDealSequenceCount = 0;
    mDealer.StartShuffleThenDeal(4, gPresentParticipantCount, &mDealSequenceCount);
    mDealer.mUnk_2ea = 1;
    mDealer.mMode = DEALER_MODE_DEAL_END_SECOND;
    mHandlerFunc = &MultiDraggableCardScene::StartIntroDecks;
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) {
            mHandCards[i][j] = NULL;
        }
        mCenterPiles[i] = NULL;
        mDraggedCards[i] = NULL;
        mIsFinishedByPlayer[i] = 0;
        mRevealSlotByPlayer[i] = -1;
        mIsRevealReadyByPlayer[i] = 0;
        mDragSlotByPlayer[i] = -1;
        mNoTouchFramesByPlayer[i] = 0;
        mFramesToFinishByPlayer[i] = 0;
        mRankByPlayer[i] = 0;
        mIsEntryShownByPlayer[i] = 0;
    }
    mRevealTimer = 0;
    mIntroDeckIndex = 0;
    mIsDisplayMaskSet = 0;
    mFinishedCount = 0;
    mLocalUnplayableFrames = 0;
    mUnplayableFrames = 0;
    SetupShuffledDecks();
}

void MultiDraggableCardScene::SetupShuffledDecks() {
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 104; j++) {
            mDecks[i][j] = NULL;
        }
    }
    mCardCount = 0;
    PlaneVector deckStartPos(0x80000, -0x120000);
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        s32 deckIndex = 0;
        for (s32 j = 0; j < 13; j++) {
            for (s32 k = 0; k < 2; k++) {
                if (gPresentParticipantCount <= 2) {
                    mCards[mCardCount].SetupSuitRankAtPos(&deckStartPos, k + i * 2, j + 1, 0);
                } else {
                    mCards[mCardCount].SetupSuitRankAtPos(&deckStartPos, i, j + 1, 0);
                }
                mDecks[i][deckIndex] = &mCards[mCardCount];
                mDecks[i][deckIndex]->mOwnerPlayer = i;
                mCardCount++;
                deckIndex++;
            }
        }
        ShuffleCards(mDecks[i], CountDeckCards(i));
    }
}

BOOL MultiDraggableCardScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MultiDraggableCardScene::NotifyDealCycleReached() {}

s32 MultiDraggableCardScene::AdvanceOnExecute() {
    mRankRows.AdvanceHandlerFunc();
    mDealer.AdvanceHandlerLightsAndPathModel();
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    AdvanceCards();
    return 1;
}

void MultiDraggableCardScene::AdvanceCards() {
    for (s32 i = 0; i < 4; i++) {
        if (mCenterPiles[i] != NULL) {
            mCenterPiles[i]->AdvanceOpenProgressAndMove();
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) {
            if (mHandCards[i][j] != NULL) {
                mHandCards[i][j]->AdvanceOpenProgressAndMove();
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 104; j++) {
            if (mDecks[i][j] != NULL) {
                mDecks[i][j]->AdvanceOpenProgressAndMove();
            }
        }
    }
}

s32 MultiDraggableCardScene::DrawObject() {
    mCamera.ResetView();
    mDealer.DrawModelsWithLights();
    mRankRows.DrawRows();
    DrawPlayableCardHints();
    DrawRevealCountdown();
    DrawEntriesCardsAndDeckCounts();
    return 1;
}

void MultiDraggableCardScene::DrawRevealCountdown() {
    if (mIsFinishedByPlayer[gOwnParticipantIndex] == 1) {
        return;
    }
    s32 timer = mRevealTimer;
    if (timer > 240) {
        return;
    }
    if (timer <= 60) {
        return;
    }
    s32 digit = timer / 60;
    if (digit >= 4) {
        digit = 3;
    }
    DrawFourDigitNumberWithMatrix(128, 96, digit, -1, -1, 2048, 0, 60);
}

void MultiDraggableCardScene::DrawEntriesCardsAndDeckCounts() {
    for (s32 i = 0; i < 4; i++) {
        if (mIsEntryShownByPlayer[i] == 1) {
            PlaneVector entryHorizontalPos = ComputeDeckPos(i);
            PlaneVector entryVerticalPos = ComputeDeckPos(i);
            DrawEntryByIndex(i, entryHorizontalPos.mX >> 12, (entryVerticalPos.mY >> 12) - 24, -1, -1);
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 3; j >= 0; j--) {
            if (mHandCards[i][j] != NULL) {
                mHandCards[i][j]->DrawIfVisible();
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        for (DraggableCard *cardPtr = mCenterPiles[i]; cardPtr != NULL; cardPtr = cardPtr->mCardBelow) {
            cardPtr->DrawIfVisible();
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (mDecks[i][0] != NULL) {
            if (mDecks[i][0]->mState == DRAGGABLE_CARD_STATE_IN_DECK) {
                PlaneVector countHorizontalPos = ComputeDeckPos(i);
                PlaneVector countVerticalPos = ComputeDeckPos(i);
                s32 deckCount = CountDeckCards(i);
                DrawNumberByDivision((countHorizontalPos.mX >> 12) + 8, countVerticalPos.mY >> 12, deckCount, -1, 0,
                                     NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 60);
            }
            mDecks[i][0]->DrawIfVisible();
        }
    }
}

void MultiDraggableCardScene::DrawPlayableCardHints() {
    if (mHandlerFunc != &MultiDraggableCardScene::AdvanceCardDragsAndFinishes) {
        return;
    }
    s32 ownIndex = gOwnParticipantIndex;
    if (mNoTouchFramesByPlayer[ownIndex] < 180) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < gPresentParticipantCount; j++) {
            if (mHandCards[ownIndex][i] != NULL && mCenterPiles[j] != NULL &&
                IsRankAdjacent(mHandCards[ownIndex][i], mCenterPiles[j]) != 0) {
                PlaneVector cardHorizontalPos = mHandCards[ownIndex][i]->GetDrawPos();
                PlaneVector cardVerticalPos = mHandCards[ownIndex][i]->GetDrawPos();
                DrawEntriesOnBoth(gPlayableCardHintEntry, cardHorizontalPos.mX >> 12, (cardVerticalPos.mY >> 12) + 32,
                                  -1, -1);
            }
        }
    }
}

s32 MultiDraggableCardScene::Release() {
    return 1;
}

DraggableCard *MultiDraggableCardScene::PopDeckCard(s32 playerIndex) {
    DraggableCard *topCard = mDecks[playerIndex][0];
    for (s32 i = 0; i < 103; i++) {
        if (mDecks[playerIndex][i + 1] != NULL) {
            mDecks[playerIndex][i] = mDecks[playerIndex][i + 1];
        } else {
            mDecks[playerIndex][i] = NULL;
            return topCard;
        }
    }
    return topCard;
}

void MultiDraggableCardScene::StartIntroDecks() {
    mHandlerFunc = &MultiDraggableCardScene::AdvanceIntroDecksThenDealHands;
    mIntroDeckIndex = 0;
    mIsDisplayMaskSet = 0;
}

void MultiDraggableCardScene::AdvanceIntroDecksThenDealHands() {
    if (mDealSequenceCount > 0 && mIsDisplayMaskSet == 0) {
        gMainDispcntFlags = gMainDispcntFlags & ~1;
        gMainDispcntFlags = gMainDispcntFlags | 8;
        mIsDisplayMaskSet = 1;
    }
    if (mIntroDeckIndex != mDealSequenceCount) {
        if ((gParticipantFlags[mIntroDeckIndex] & 2) != 0) {
            mIsEntryShownByPlayer[mIntroDeckIndex] = 1;
            for (s32 i = 0; i < 104; i++) {
                if (mDecks[mIntroDeckIndex][i] != NULL) {
                    {
                        PlaneVector deckPos = ComputeDeckPos(mIntroDeckIndex);
                        mDecks[mIntroDeckIndex][i]->StartMoveToPosInFrames(&deckPos, 16);
                    }
                    {
                        PlaneVector deckDrawPos = ComputeDeckPos(mIntroDeckIndex);
                        mDecks[mIntroDeckIndex][i]->StartDrawMoveToPosInFrames(&deckDrawPos, 16);
                    }
                    mDecks[mIntroDeckIndex][i]->mState = 1;
                }
            }
        }
        mIntroDeckIndex++;
        return;
    }
    if (mDealer.IsReady() == 0) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = 0; j < 4; j++) {
                if (mHandCards[i][j] == NULL) {
                    mHandCards[i][j] = PopDeckCard(i);
                    {
                        PlaneVector slotPos = ComputeHandSlotPos(i, j);
                        mHandCards[i][j]->StartMoveToPosInFrames(&slotPos, 16);
                    }
                    {
                        PlaneVector slotDrawPos = ComputeHandSlotDrawPos(i, j);
                        mHandCards[i][j]->StartDrawMoveToPosInFrames(&slotDrawPos, 16);
                    }
                    mHandCards[i][j]->mState = DRAGGABLE_CARD_STATE_MOVE_TO_HAND_SLOT;
                    mHandCards[i][j]->SetFaceUpForAllPlayers();
                }
            }
        }
    }
    mHandlerFunc = &MultiDraggableCardScene::StartRevealCountdown;
    mRevealTimer = 241;
}

void MultiDraggableCardScene::SetupRevealCards() {
    RemoveButtonsOfKind(23);
    for (s32 i = 0; i < 4; i++) {
        mRevealSlotByPlayer[i] = -1;
        if ((gParticipantFlags[i] & 2) == 0) {
            mIsRevealReadyByPlayer[i] = 0;
            continue;
        }
        if (IsOutOfCards(i) != 0) {
            mIsRevealReadyByPlayer[i] = 0;
            continue;
        }
        if (CountDeckCards(i) > 0) {
            if (i == gOwnParticipantIndex) {
                OpenButton(23, 128, 72, 0, -1, 16);
            }
            mIsRevealReadyByPlayer[i] = 1;
            continue;
        }
        if (CountHandCards(i) >= 2) {
            if (i == gOwnParticipantIndex) {
                OpenButton(20, 128, 72, 0, -1, 16);
            }
            mIsRevealReadyByPlayer[i] = 0;
            continue;
        }
        for (s32 j = 0; j < 4; j++) {
            if (mHandCards[i][j] != NULL) {
                mRevealSlotByPlayer[i] = j;
                {
                    PlaneVector slotHorizontalPos = ComputeHandSlotPos(i, j);
                    PlaneVector slotVerticalPos = ComputeHandSlotPos(i, j);
                    PlaneVector raisedPos(slotHorizontalPos.mX, slotVerticalPos.mY - 0x8000);
                    mHandCards[i][j]->StartMoveToPosInFrames(&raisedPos, 16);
                }
                {
                    PlaneVector slotDrawHorizontalPos = ComputeHandSlotDrawPos(i, j);
                    PlaneVector slotDrawVerticalPos = ComputeHandSlotDrawPos(i, j);
                    PlaneVector raisedDrawPos(slotDrawHorizontalPos.mX, slotDrawVerticalPos.mY - 0x8000);
                    mHandCards[i][j]->StartDrawMoveToPosInFrames(&raisedDrawPos, 16);
                }
                mIsRevealReadyByPlayer[i] = 1;
                break;
            }
        }
    }
    mHandlerFunc = &MultiDraggableCardScene::AdvanceUntilRevealCardsReady;
}

void MultiDraggableCardScene::AdvanceUntilRevealCardsReady() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && IsOutOfCards(i) == 0 && mIsRevealReadyByPlayer[i] == 0) {
            for (s32 j = 0; j < 4; j++) {
                if (mHandCards[i][j] != NULL && mHandCards[i][j]->IsOwnerTouchOverCard() != 0) {
                    mRevealSlotByPlayer[i] = j;
                    {
                        PlaneVector slotHorizontalPos = ComputeHandSlotPos(i, j);
                        PlaneVector slotVerticalPos = ComputeHandSlotPos(i, j);
                        PlaneVector raisedPos(slotHorizontalPos.mX, slotVerticalPos.mY - 0x8000);
                        mHandCards[i][j]->StartMoveToPosInFrames(&raisedPos, 16);
                    }
                    {
                        PlaneVector slotDrawHorizontalPos = ComputeHandSlotDrawPos(i, j);
                        PlaneVector slotDrawVerticalPos = ComputeHandSlotDrawPos(i, j);
                        PlaneVector raisedDrawPos(slotDrawHorizontalPos.mX, slotDrawVerticalPos.mY - 0x8000);
                        mHandCards[i][j]->StartDrawMoveToPosInFrames(&raisedDrawPos, 16);
                    }
                    if (i == gOwnParticipantIndex) {
                        StartSound(NCS_SE_MGM_C_UP);
                        RemoveButtonsOfKind(20);
                    }
                    mIsRevealReadyByPlayer[i] = 1;
                    break;
                }
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && IsOutOfCards(i) == 0 && mIsRevealReadyByPlayer[i] == 0) {
            return;
        }
    }
    mRevealTimer = 271;
    mHandlerFunc = &MultiDraggableCardScene::StartRevealCountdown;
}

void MultiDraggableCardScene::StartRevealCountdown() {
    RemoveButtonsOfKind(23);
    mHandlerFunc = &MultiDraggableCardScene::AdvanceRevealCountdownThenReveal;
}

void MultiDraggableCardScene::AdvanceRevealCountdownThenReveal() {
    mRevealTimer--;
    if (mRevealTimer == FRAMES_PER_SECOND) {
        if (mIsFinishedByPlayer[gOwnParticipantIndex] == 0) {
            OpenButton(13, 128, 96, 0, -1, 16);
        }
        StartSound(NCS_SE_SYS_START_COUNT_0);
        return;
    }
    if (mRevealTimer == 2 * FRAMES_PER_SECOND || mRevealTimer == 3 * FRAMES_PER_SECOND ||
        mRevealTimer == 4 * FRAMES_PER_SECOND) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
        return;
    }
    if (mRevealTimer > 0) {
        return;
    }
    RemoveButtonsOfKind(13);
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && IsOutOfCards(i) == 0) {
            if (CountDeckCards(i) > 0) {
                DraggableCard *deckCard = PopDeckCard(i);
                if (deckCard != NULL) {
                    deckCard->mCardBelow = mCenterPiles[i];
                }
                mCenterPiles[i] = deckCard;
            } else {
                DraggableCard *handCard = mHandCards[i][mRevealSlotByPlayer[i]];
                if (handCard != NULL) {
                    handCard->mCardBelow = mCenterPiles[i];
                }
                mCenterPiles[i] = handCard;
                mHandCards[i][mRevealSlotByPlayer[i]] = NULL;
            }
            if (mCenterPiles[i] != NULL) {
                {
                    PlaneVector pilePos = ComputeCenterPilePos(i);
                    mCenterPiles[i]->StartMoveToPosInFrames(&pilePos, 16);
                }
                {
                    PlaneVector pileDrawPos = ComputeCenterPilePos(i);
                    mCenterPiles[i]->StartDrawMoveToPosInFrames(&pileDrawPos, 16);
                }
                mCenterPiles[i]->mState = DRAGGABLE_CARD_STATE_MOVE_TO_CENTER_PILE;
                mCenterPiles[i]->SetFaceUpForAllPlayers();
            }
        }
    }
    mHandlerFunc = &MultiDraggableCardScene::StartCardDrags;
}

void MultiDraggableCardScene::StartCardDrags() {
    mHandlerFunc = &MultiDraggableCardScene::AdvanceCardDragsAndFinishes;
    for (s32 i = 0; i < 4; i++) {
        mNoTouchFramesByPlayer[i] = 0;
    }
    mLocalUnplayableFrames = 0;
    mUnplayableFrames = 0;
}

void MultiDraggableCardScene::AdvanceCardDragsAndFinishes() {
    s32 finishedCountAtStart = mFinishedCount;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (IsOutOfCards(i) == 0) {
                if (gTouchRecords[i].mDown != 0) {
                    mNoTouchFramesByPlayer[i] = 0;
                } else if (mNoTouchFramesByPlayer[i] < 180) {
                    mNoTouchFramesByPlayer[i] += 1;
                }
                if (mDraggedCards[i] == NULL) {
                    for (s32 j = 0; j < 4; j++) {
                        if (mHandCards[i][j] != NULL && mHandCards[i][j]->IsOwnerTouchOverCard() != 0) {
                            mDraggedCards[i] = mHandCards[i][j];
                            mDraggedCards[i]->StartDrag();
                            mDraggedCards[i]->mState = DRAGGABLE_CARD_STATE_DRAGGED;
                            mDragSlotByPlayer[i] = j;
                            StartSound(NCS_SE_MGM_C_UP);
                            break;
                        }
                    }
                } else if (GetTouchRecordDown(&gTouchRecords[i]) != 0) {
                    mDraggedCards[i]->AdvanceDrag();
                } else {
                    PlaneVector cardPos = mDraggedCards[i]->mPos;
                    for (s32 k = 0; k < gPresentParticipantCount; k++) {
                        BOOL isRightOfPileLeft;
                        BOOL isLeftOfPileRight;
                        BOOL isBelowPileTop;
                        BOOL isAbovePileBottom;
                        {
                            PlaneVector pilePosForLeft = ComputeCenterPilePos(k);
                            isRightOfPileLeft = cardPos.mX >= pilePosForLeft.mX - 0x20000;
                        }
                        if (!isRightOfPileLeft) {
                            continue;
                        }
                        {
                            PlaneVector pilePosForRight = ComputeCenterPilePos(k);
                            isLeftOfPileRight = cardPos.mX <= pilePosForRight.mX + 0x20000;
                        }
                        if (!isLeftOfPileRight) {
                            continue;
                        }
                        {
                            PlaneVector pilePosForTop = ComputeCenterPilePos(k);
                            isBelowPileTop = cardPos.mY >= pilePosForTop.mY - 0x30000;
                        }
                        if (!isBelowPileTop) {
                            continue;
                        }
                        {
                            PlaneVector pilePosForBottom = ComputeCenterPilePos(k);
                            isAbovePileBottom = cardPos.mY <= pilePosForBottom.mY + 0x30000;
                        }
                        if (!isAbovePileBottom) {
                            continue;
                        }
                        if (IsRankAdjacent(mDraggedCards[i], mCenterPiles[k]) != 0) {
                            {
                                PlaneVector pilePos = ComputeCenterPilePos(k);
                                mDraggedCards[i]->StartMoveToPosInFrames(&pilePos, 16);
                            }
                            {
                                PlaneVector pileDrawPos = ComputeCenterPilePos(k);
                                mDraggedCards[i]->StartDrawMoveToPosInFrames(&pileDrawPos, 16);
                            }
                            mDraggedCards[i]->mState = DRAGGABLE_CARD_STATE_MOVE_TO_CENTER_PILE;
                            mDraggedCards[i]->mCardBelow = mCenterPiles[k];
                            mCenterPiles[k] = mDraggedCards[i];
                            mDraggedCards[i] = NULL;
                            mHandCards[i][mDragSlotByPlayer[i]] = NULL;
                            StartSound2(NCS_SE_MGM_C_KUBARU);
                            for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
                                mNoTouchFramesByPlayer[playerIndex] = 0;
                            }
                            mHandCards[i][mDragSlotByPlayer[i]] = PopDeckCard(i);
                            if (mHandCards[i][mDragSlotByPlayer[i]] != NULL) {
                                {
                                    PlaneVector slotPos = ComputeHandSlotPos(i, mDragSlotByPlayer[i]);
                                    mHandCards[i][mDragSlotByPlayer[i]]->StartMoveToPosInFrames(&slotPos, 16);
                                }
                                {
                                    PlaneVector slotDrawPos = ComputeHandSlotDrawPos(i, mDragSlotByPlayer[i]);
                                    (mHandCards[i][mDragSlotByPlayer[i]])->StartDrawMoveToPosInFrames(&slotDrawPos, 16);
                                }
                                mHandCards[i][mDragSlotByPlayer[i]]->mState = DRAGGABLE_CARD_STATE_IN_HAND_SLOT;
                                mHandCards[i][mDragSlotByPlayer[i]]->SetFaceUpForAllPlayers();
                                mDragSlotByPlayer[i] = -1;
                            }
                            break;
                        }
                    }
                    if (mDraggedCards[i] != NULL) {
                        mDraggedCards[i]->StartMoveToHome();
                        mDraggedCards[i] = NULL;
                        mDragSlotByPlayer[i] = -1;
                    }
                }
            }
            if (mIsFinishedByPlayer[i] == 0) {
                mFramesToFinishByPlayer[i]++;
            }
            if (mIsFinishedByPlayer[i] == 0 && IsOutOfCards(i) != 0) {
                mIsFinishedByPlayer[i] = 1;
                if (i == gOwnParticipantIndex) {
                    OpenButton(24, 128, 96, 0, -1, 9);
                    SetLowMusicTargetBigStepFlagOn();
                    StartSound2(NCS_SE_VS_FINISH);
                }
                mRankRows.SetRowValue(i, mFramesToFinishByPlayer[i]);
                mRankByPlayer[i] = finishedCountAtStart;
                mFinishedCount++;
            }
        }
    }
    if (mFinishedCount >= gPresentParticipantCount - 1) {
        mHandlerFunc = &MultiDraggableCardScene::StartEndTimer;
        if (mIsFinishedByPlayer[gOwnParticipantIndex] == 0) {
            SetLowMusicTargetBigStepFlagOn();
        }
        for (s32 i = 0; i < 4; i++) {
            if (mIsFinishedByPlayer[i] == 0) {
                mRankByPlayer[i] = gPresentParticipantCount - 1;
                mRankRows.SetRowValue(i, -1);
            }
        }
    }
    if (mHandlerFunc == &MultiDraggableCardScene::AdvanceCardDragsAndFinishes && IsAnyHandCardPlayable() == 0) {
        mUnplayableFrames++;
        if (mUnplayableFrames == FRAMES_PER_SECOND / 2) {
            if (mIsFinishedByPlayer[gOwnParticipantIndex] != 0) {
                return;
            }
            OpenButton(23, 128, 72, 0, -1, 16);
            return;
        }
        if (mUnplayableFrames != 3 * FRAMES_PER_SECOND) {
            return;
        }
        mHandlerFunc = &MultiDraggableCardScene::SetupRevealCards;
        for (s32 i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) != 0 && mDraggedCards[i] != NULL) {
                mDraggedCards[i]->StartMoveToHome();
                mDraggedCards[i] = NULL;
                mDragSlotByPlayer[i] = -1;
            }
        }
        return;
    }
    mUnplayableFrames = 0;
    if (mIsFinishedByPlayer[gOwnParticipantIndex] == 1 || IsPlayerHandCardPlayable(gOwnParticipantIndex) != 0) {
        RemoveButtonsOfKind(23);
        mLocalUnplayableFrames = 0;
        return;
    }
    mLocalUnplayableFrames++;
    if (mLocalUnplayableFrames < 90) {
        return;
    }
    if (mLocalUnplayableFrames != 90) {
        mLocalUnplayableFrames = 90;
        return;
    }
    OpenButton(23, 128, 72, 0, -1, 16);
}

void MultiDraggableCardScene::StartEndTimer() {
    mEndTimer = 2 * FRAMES_PER_SECOND;
    RemoveButtonsOfKind(23);
    mHandlerFunc = &MultiDraggableCardScene::AdvanceEndTimerThenStartRanking;
}

void MultiDraggableCardScene::AdvanceEndTimerThenStartRanking() {
    mEndTimer--;
    if (mEndTimer <= 0) {
        mHandlerFunc = &MultiDraggableCardScene::StartRankingAndClearEntries;
    }
}

void MultiDraggableCardScene::StartRankingAndClearEntries() {
    RemoveButtonsOfKind(24);
    for (s32 i = 0; i < 4; i++) {
        mIsEntryShownByPlayer[i] = 0;
    }
    mHandlerFunc = &MultiDraggableCardScene::AdvanceUntilRankingDone;
    mRankRows.StartRanking();
}

void MultiDraggableCardScene::AdvanceUntilRankingDone() {
    if (mRankRows.mIsRevealDone != 0) {
        mHandlerFunc = &MultiDraggableCardScene::StartFinalRankMessage;
    }
}

void MultiDraggableCardScene::StartFinalRankMessage() {
    mHandlerFunc = &MultiDraggableCardScene::NopHandler;
    s32 isTied = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && mRankByPlayer[i] > 0) {
            isTied = 0;
            break;
        }
    }
    SetKindLayer(1);
    if (isTied == 1) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(mRankByPlayer[gOwnParticipantIndex] + 21);
    }
}

void MultiDraggableCardScene::NopHandler() {}

PlaneVector ComputeDeckPos(s32 playerIndex) {
    if (playerIndex == gOwnParticipantIndex) {
        return PlaneVector(0x80000, 0xa0000);
    }
    if (playerIndex < gOwnParticipantIndex) {
        return PlaneVector(0xe0000, ((gPresentParticipantCount - 1) * -64 + 32 + (playerIndex << 6)) << 12);
    }
    return PlaneVector(0xe0000, (gPresentParticipantCount * -64 + 32 + (playerIndex << 6)) << 12);
}

PlaneVector ComputeHandSlotPos(s32 playerIndex, s32 slot) {
    return PlaneVector((slot * 48 + 56) << 12, 0x68000);
}

PlaneVector ComputeHandSlotDrawPos(s32 playerIndex, s32 slot) {
    if (playerIndex == gOwnParticipantIndex) {
        return PlaneVector((slot * 48 + 56) << 12, 0x68000);
    }
    if (playerIndex < gOwnParticipantIndex) {
        return PlaneVector((176 - slot * 48) << 12, ((gPresentParticipantCount - 1) * -64 + 32 + (playerIndex << 6))
                                                        << 12);
    }
    return PlaneVector((176 - slot * 48) << 12, (gPresentParticipantCount * -64 + 32 + (playerIndex << 6)) << 12);
}

PlaneVector ComputeCenterPilePos(s32 pileIndex) {
    if (gPresentParticipantCount <= 2) {
        return PlaneVector((pileIndex * 96 + 80) << 12, 0x28000);
    }
    if (gPresentParticipantCount == 3) {
        return PlaneVector((pileIndex * 80 + 48) << 12, 0x28000);
    }
    return PlaneVector(((pileIndex << 6) + 32) << 12, 0x28000);
}

s32 MultiDraggableCardScene::CountDeckCards(s32 playerIndex) {
    s32 count = 0;
    for (s32 i = 0; i < 104; i++) {
        if (mDecks[playerIndex][i] == NULL) {
            return count;
        }
        count++;
    }
    return count;
}

s32 MultiDraggableCardScene::CountHandCards(s32 playerIndex) {
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mHandCards[playerIndex][i] != NULL) {
            count++;
        }
    }
    return count;
}

BOOL MultiDraggableCardScene::IsRankAdjacent(DraggableCard *card, DraggableCard *centerCard) {
    u8 rank = card->mRank;
    if (rank == 1) {
        return centerCard->mRank == 2 || centerCard->mRank == MAX_CARD_RANK;
    }
    if (rank == MAX_CARD_RANK) {
        return centerCard->mRank == 1 || centerCard->mRank == 12;
    }
    return centerCard->mRank == rank - 1 || centerCard->mRank == rank + 1;
}

void MultiDraggableCardScene::ShuffleCards(DraggableCard **cardList, s32 cardCount) {
    for (s32 i = 0; i < cardCount; i++) {
        u32 firstIndex = (cardCount * ((AdvanceRandomAndSetCaller() >> 16) & 0x7fff)) >> 15;
        u32 secondIndex = (cardCount * ((AdvanceRandomAndSetCaller() >> 16) & 0x7fff)) >> 15;
        DraggableCard *firstCard = cardList[firstIndex];
        DraggableCard *secondCard = cardList[secondIndex];
        cardList[firstIndex] = secondCard;
        cardList[secondIndex] = firstCard;
    }
}

BOOL MultiDraggableCardScene::IsOutOfCards(s32 playerIndex) {
    if (CountDeckCards(playerIndex) > 0) {
        return FALSE;
    }
    for (s32 i = 0; i < 4; i++) {
        if (mHandCards[playerIndex][i] != NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL MultiDraggableCardScene::IsPlayerHandCardPlayable(s32 playerIndex) {
    if ((gParticipantFlags[playerIndex] & 2) == 0) {
        return FALSE;
    }
    for (s32 j = 0; j < 4; j++) {
        if (mHandCards[playerIndex][j] != NULL) {
            for (s32 k = 0; k < gPresentParticipantCount; k++) {
                if (IsRankAdjacent(mHandCards[playerIndex][j], mCenterPiles[k]) == 1) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

BOOL MultiDraggableCardScene::IsAnyHandCardPlayable() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = 0; j < 4; j++) {
                if (mHandCards[i][j] != NULL) {
                    for (s32 k = 0; k < gPresentParticipantCount; k++) {
                        if (IsRankAdjacent(mHandCards[i][j], mCenterPiles[k]) == 1) {
                            return TRUE;
                        }
                    }
                }
            }
        }
    }
    return FALSE;
}

DraggableCard::~DraggableCard() {}

