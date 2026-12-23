#include "ov129/card_hand_scene.h"
#include "main/course_table.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov129/local_marker_hand_result_entries.h"
#include "ov129/card_hand_scene_after_lines_entries.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "timing.h"
#include "ov129/multi_scene_state_machine.h"

s32 gCardHandSceneArchiveSlots[5] = {0x12, 0xe, 0xd, 0x21, 0x2f};
KindTableRecord gCardHandSceneRecord = {{CreateCardHandScene, 0x176, 0x176}, 2, 6, gCardHandSceneArchiveSlots};

DrawPosCard::DrawPosCard() {}

Process *CreateCardHandScene(void) {
    return new CardHandScene();
}

void MovingImage::StopMove() {
    mIsActive = 0;
}

void MovingImage::AdvanceMove() {
    if (mIsActive == 0) {
        return;
    }
    mPos.mX = mPos.mX + mSpeedPerCall.mX;
    mPos.mY = mPos.mY + mSpeedPerCall.mY;
    mCallsRemaining--;
    if (mCallsRemaining <= 0) {
        mIsActive = 0;
    }
}

void MovingImage::DrawIfActive() {
    if (mIsActive == 0) {
        return;
    }
    DrawMultiEntryList2(mPos.mX / 0x1000, mPos.mY / 0x1000, -1, -1);
}

void MovingImage::StartMoveBetween(PlaneVector *startPos, PlaneVector *targetPos, s32 callCount) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    s32 speedPerCallY = (targetPos->mY - startPos->mY) / callCount;
    mSpeedPerCall.mX = (targetPos->mX - startPos->mX) / callCount;
    mSpeedPerCall.mY = speedPerCallY;
    mCallsRemaining = callCount;
    mIsActive = 1;
}

PlaneVector DrawPosCard::GetDrawPos() {
    if (mOwnerPlayer == gOwnParticipantIndex) {
        return mPos;
    }
    return mDrawPos;
}

void DrawPosCard::ResetAfterSetup() {
    mOpenSpeedPerCall = 0x400;
    mDrawPos.mX = mPos.mX;
    mDrawPos.mY = mPos.mY;
    mDrawFramesRemaining = 0;
    mDrawSpeedPerCall.mX = 0;
    mDrawSpeedPerCall.mY = 0;
    mDrawTargetPos.mX = mPos.mX;
    mDrawTargetPos.mY = mPos.mY;
    mDrawPriority = 1;
}

void DrawPosCard::AdvanceAfterMove() {
    if (mDrawFramesRemaining <= 0) {
        return;
    }
    mDrawFramesRemaining--;
    if (mDrawFramesRemaining == 0) {
        mDrawPos.mX = mDrawTargetPos.mX;
        mDrawPos.mY = mDrawTargetPos.mY;
        mDrawSpeedPerCall.mX = 0;
        mDrawSpeedPerCall.mY = 0;
        return;
    }
    mDrawPos.mX = mDrawPos.mX + mDrawSpeedPerCall.mX;
    mDrawPos.mY = mDrawPos.mY + mDrawSpeedPerCall.mY;
}

void DrawPosCard::StartDrawMoveToPosInFrames(PlaneVector *targetPos, s32 callCount) {
    mDrawTargetPos.mX = targetPos->mX;
    mDrawTargetPos.mY = targetPos->mY;
    mDrawFramesRemaining = callCount;
    s32 callDivisor = mDrawFramesRemaining;
    s32 speedPerCallY = (mDrawTargetPos.mY - mDrawPos.mY) / callDivisor;
    mDrawSpeedPerCall.mX = (mDrawTargetPos.mX - mDrawPos.mX) / callDivisor;
    mDrawSpeedPerCall.mY = speedPerCallY;
}

s32 CardHandScene::TryInitOnCreate() {
    LoadMainBg3();
    LoadSubBg3();
    void *backgroundChars = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_BG_CARD_ROLE_NCG_BIN);
    void *backgroundPalette = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_ROLE_NCL_BIN);
    void *bgScreenMap = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_RESULT_NSC_BIN);
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x410;
    UncompressToHalfwords(backgroundChars, G2S_GetBG2CharPtr());
    GXS_LoadBGPltt(backgroundPalette, 0x1c0, 0x40);
    GXS_LoadBG2Scr(bgScreenMap, 0, 0x800);
    FreeBlockIfNotNull(backgroundChars);
    FreeBlockIfNotNull(backgroundPalette);
    FreeBlockIfNotNull(bgScreenMap);
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0x1d80000;
    SetSubBg2Scroll(0, -0x28);
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
    G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 4, 24, 14, 4);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    void *objChars = LoadFileToHeapAndStoreCache(FILE_TRANPU_US_D_2D_MGVS_TORANPU_NCG_BIN);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_TRANPU_D_2D_MGVS_TORANPU_NCL_BIN);
    void *subObjChars = LoadFileToHeapAndStoreCache(FILE_TRANPU_US_D_2D_MGVS_TORANPU_NCG_BIN);
    void *subObjPalette = LoadFileToHeapAndStoreCache(FILE_TRANPU_D_2D_MGVS_TORANPU_NCL_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPalette, 0, 0x100);
    UncompressToHalfwords(subObjChars, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(subObjPalette, 0, 0x100);
    FreeBlockIfNotNull(objChars);
    FreeBlockIfNotNull(objPalette);
    FreeBlockIfNotNull(subObjChars);
    FreeBlockIfNotNull(subObjPalette);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return 0;
    }
    for (s32 i = 0; i < 4; i++) {
        mScores[i] = 30;
    }
    mScoredRoundCount = 0;
    mRoundIndex = 0;
    mIsRoundNumberVisible = 1;
    gThirdKindX = 128;
    gThirdKindY = 160;
    mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
    ResetForStartCode(-1);
    return 1;
}

void CardHandScene::ResetForStartCode(s32 startCode) {
    mHandedOutCardCount = 0;
    mHandlerFunc = &CardHandScene::StartAdvanceUntilPlayerCycleEnds;
    mPlacedCardCount = 0;
    mExcludedPlayer = 4;
    for (s32 i = 0; i < 4; i++) {
        mIsDoneByPlayer[i] = 0;
        mIsTotalVisibleByPlayer[i] = 0;
        mTotalPosX[i] = 0x78000;
        mTotalTargetPosX[i] = 0x78000;
        mIsHandVisibleByPlayer[i] = 1;
        mIsWinnerByPlayer[i] = 0;
    }
    mRevealTimer = 0;
    mCurrentPlayer = mFirstPlayer;
    mBannerPlayer = mFirstPlayer - 1;
    mAfterActionTimer = 0;
    mNextRoundTimer = 0;
    mIsOtherPlayersShown = 0;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            mPlayerEntryPositions[i].mX = 0x10000;
            if (i == gOwnParticipantIndex) {
                mPlayerEntryPositions[i].mY = 0x10000;
            } else {
                mPlayerEntryPositions[i].mY = ComputePlayerEntryPosY(i) - 0x10000;
            }
        }
    }
    StopTransferImage();
    SetupShuffledDeck();
}

BOOL CardHandScene::IsAnotherRoundAllowed() {
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (mScores[i] <= 0) {
                return FALSE;
            }
        }
    }
    u32 roundLimit = 3;
    switch (gSelectedLevel) {
        case 1:
            roundLimit = 5;
            break;
        case 2:
            roundLimit = 7;
            break;
    }
    return mScoredRoundCount < roundLimit;
}

BOOL CardHandScene::TryAllowSceneFinish(s32 callerState) {
    if (IsValueBetweenInclusive(callerState, 13, 16) || callerState == 12) {
        return TRUE;
    }
    if (mHandlerFunc == &CardHandScene::AdvanceTimersThenNextRoundOrEnd) {
        if (IsAnotherRoundAllowed()) {
            return TRUE;
        }
        StartFinalEntryMove();
    }
    return FALSE;
}

void CardHandScene::SetupShuffledDeck() {
    mDeckCount = 0;
    for (s32 i = 0; i < 208; i++) {
        mDeck[i] = NULL;
        for (s32 j = 0; j < 4; j++) {
            mHandCards[i][j] = NULL;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        mHandCounts[i] = 0;
    }
    PlaneVector offscreenPos(0x80000, -0x120000);
    for (s32 deckIndex = 0; deckIndex < 4; deckIndex++) {
        for (s32 j = 0; j < 4; j++) {
            for (s32 k = 0; k < 13; k++) {
                mCards[mDeckCount].SetupSuitRankAtPos(&offscreenPos, j, k + 1, 0);
                mDeck[mDeckCount] = &mCards[mDeckCount];
                mDeckCount++;
            }
        }
    }
    ShuffleCards(mDeck, 208);
}

void CardHandScene::StopTransferImage() {
    for (s32 i = 0; i < 4; i++) {
        mTransferImage.StopMove();
    }
}

void CardHandScene::ShuffleCards(DrawPosCard **cards, s32 count) {
    for (s32 i = 0; i < count; i++) {
        s32 firstIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * count >> 15;
        s32 secondIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * count >> 15;
        DrawPosCard *swapped = cards[firstIndex];
        cards[firstIndex] = cards[secondIndex];
        cards[secondIndex] = swapped;
    }
}

BOOL CardHandScene::IsTwoCardHandAtLimit(s32 playerIndex) {
    if (mHandCounts[playerIndex] == 2) {
        if (ComputeHandTotal(playerIndex) == 21) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 CardHandScene::ComputeHandTotal(s32 playerIndex) {
    s32 total = 0;
    s32 aceCount = 0;
    for (s32 i = 0; i < mHandCounts[playerIndex]; i++) {
        s32 rank = mHandCards[i][playerIndex]->mRank;
        if (rank == 1) {
            total += 11;
            aceCount++;
        } else if (rank <= 10) {
            total += rank;
        } else {
            total += 10;
        }
    }
    if (total < 22) {
        return total;
    }
    do {
        if (aceCount > 0) {
            aceCount--;
            total -= 10;
        } else {
            return total;
        }
    } while (total >= 22);
    return total;
}

DrawPosCard *CardHandScene::PopDeckCard() {
    DrawPosCard *topCard = mDeck[0];
    for (s32 i = 0; i < 207; i++) {
        if (mDeck[i + 1] != NULL) {
            mDeck[i] = mDeck[i + 1];
        } else {
            mDeck[i] = NULL;
            break;
        }
    }
    return topCard;
}

void CardHandScene::NotifyDealCycleReached() {}

s32 CardHandScene::AdvanceOnExecute() {
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    mDealer.AdvanceHandlerLightsAndPathModel();
    if (mHandlerFunc) {
        (this->*mHandlerFunc)();
    }
    AdvanceCardsAndTotalPosX();
    AdvanceTransferImage();
    return 1;
}

void CardHandScene::AdvanceCardsAndTotalPosX() {
    for (s32 i = 0; i < 208; i++) {
        mCards[i].AdvanceOpenProgressAndMove();
    }
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            ApproachTargetValue(&mTotalPosX[i], mTotalTargetPosX[i], 0x4000);
        }
    }
}

void CardHandScene::AdvanceTransferImage() {
    for (s32 i = 0; i < 4; i++) {
        mTransferImage.AdvanceMove();
    }
}

s32 CardHandScene::DrawObject() {
    mCamera.ResetView();
    mDealer.DrawModelsWithLights();
    DrawTransferImage();
    mPlayerCycle.DrawCurrentPlayer();
    if (mIsRoundNumberVisible == 1) {
        DrawNumberPlusOneAndEntry(mRoundIndex, 222, 36, -1, 1);
    }
    DrawCardAndDoneButtons();
    DrawPlayerEntriesAndScores();
    DrawHandsAndTotals();
    DrawResult();
    return 1;
}

void CardHandScene::DrawHandsAndTotals() {
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (mIsTotalVisibleByPlayer[i] != 0 && mHandCounts[i] >= 1) {
                s32 totalColumn = mTotalPosX[i] / 4096;
                if (totalColumn >= 232) {
                    totalColumn = 232;
                }
                if (IsTwoCardHandAtLimit(i)) {
                    DrawEntriesOnBoth(gCardHandPlayerEntryPointer, totalColumn + 64, ComputePlayerEntryPosY(i) >> 12,
                                      -1, -1);
                } else {
                    s32 entryFixedY = ComputePlayerEntryPosY(i);
                    DrawNumberByDivision(totalColumn, entryFixedY >> 12, ComputeHandTotal(i), -1, 1,
                                         NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, 60);
                }
            }
            if (mIsHandVisibleByPlayer[i] != 0) {
                for (s32 j = 207; j >= 0; j--) {
                    if (mHandCards[j][i] != NULL) {
                        mHandCards[j][i]->DrawIfVisible();
                    }
                }
            }
        }
    }
}

void CardHandScene::DrawPlayerEntriesAndScores() {
    s32 *entryMatrix = NULL;
    s32 glyphBase = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) && (i == gOwnParticipantIndex || mIsOtherPlayersShown != 0)) {
            s32 entryColumn = mPlayerEntryPositions[i].mX >> 12;
            s32 entryRow = mPlayerEntryPositions[i].mY >> 12;
            DrawEntryByIndex(i, entryColumn, entryRow, -1, -1);
            DrawMultiEntryList2(entryColumn - 8, entryRow + 24, -1, -1);
            entryColumn += 8;
            s32 score = mScores[i];
            if (score < 0) {
                DrawMatrixEntryOnBothAsIs(gMultiEntryLists[16], entryColumn, entryRow + 24, entryMatrix);
                entryColumn += 16;
            }
            if (score < 0) {
                score = -score;
            }
            DrawNumberByDivision(entryColumn, entryRow + 24, score, -1, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X,
                                 glyphBase);
        }
    }
}

void CardHandScene::DrawCardAndDoneButtons() {
    if (mExcludedPlayer == gOwnParticipantIndex) {
        return;
    }
    if (!IsInputOpenForPlayer(gOwnParticipantIndex)) {
        return;
    }
    if (mCurrentPlayer != gOwnParticipantIndex) {
        return;
    }
    if (mAfterActionTimer > 0) {
        return;
    }
    if (mAutoDoneTimers[mCurrentPlayer] > 0) {
        return;
    }
    if (mIsDoneByPlayer[mCurrentPlayer] == 1) {
        return;
    }
    DrawEntriesOnLower(gCardHandSceneEntryTable[1], 128, 32, -1, -1);
    DrawEntriesOnLower(gCardHandSceneEntryTable[0], 128, 72, -1, -1);
}

void CardHandScene::DrawTransferImage() {
    for (s32 i = 0; i < 4; i++) {
        mTransferImage.DrawIfActive();
    }
}

void CardHandScene::DrawResult() {
    if (mResultFrames > 0) {
        if (mIsTie == 1) {
            DrawTieResult();
        } else {
            DrawResultLinesAndNet();
        }
        DrawNetAmountsByPlayer();
    }
}

void CardHandScene::DrawResultLinesAndNet() {
    s32 visibleLineCount = mResultFrames / 30 + 1;
    s32 lineCount = 0;
    s32 lineRow = 60;
    s32 localPlayer;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) == 0) {
            continue;
        }
        if (i == gOwnParticipantIndex) {
            continue;
        }
        s32 totalColumn = 48;
        s32 difference;
        if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1 && mIsWinnerByPlayer[i] == 0 ||
            mIsWinnerByPlayer[gOwnParticipantIndex] == 0 && mIsWinnerByPlayer[i] == 1) {
            s32 digitShift = 0;
            if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1 && ComputeHandTotal(i) <= 21 ||
                mIsWinnerByPlayer[gOwnParticipantIndex] == 0 && ComputeHandTotal(gOwnParticipantIndex) <= 21) {
                DrawNumberByDivision(48, lineRow, ComputeHandTotal(gOwnParticipantIndex), 0, 0,
                                     NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 60);
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[19], 64, lineRow, NULL);
                DrawEntriesOnLower(gHandResultEntries[i], 80, lineRow, -1, -1);
                DrawNumberByDivision(112, lineRow, ComputeHandTotal(i), 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 60);
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[29], 128, lineRow, NULL);
                totalColumn += 96;
                localPlayer = gOwnParticipantIndex;
                difference = ComputeHandTotal(localPlayer) - ComputeHandTotal(i);
                if (difference < 0) {
                    difference = -difference;
                }
            } else {
                if (ComputeHandTotal(i) > 21) {
                    DrawEntriesOnLower(gHandResultEntries[i], 64, lineRow, -1, -1);
                } else {
                    DrawEntriesOnLower(gHandResultEntries[gOwnParticipantIndex], 64, lineRow, -1, -1);
                }
                DrawEntriesOnLower(gHandResultEntries[4], 104, lineRow, -1, -1);
                difference = 5;
                totalColumn += 96;
            }
            if (difference < 10) {
                digitShift += 16;
            }
            DrawMultiEntryList2(totalColumn, lineRow, -1, -1);
            if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1) {
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[10], totalColumn + 16 + digitShift, lineRow, NULL);
            } else {
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[16], totalColumn + 16 + digitShift, lineRow, NULL);
            }
            DrawNumberByDivision(totalColumn + 48, lineRow, difference, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
            if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1 && ComputeHandTotal(gOwnParticipantIndex) == 21) {
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[23], totalColumn + 64, lineRow, NULL);
                if (IsTwoCardHandAtLimit(gOwnParticipantIndex)) {
                    DrawNumberByDivision(totalColumn + 80, lineRow, 3, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
                } else {
                    DrawNumberByDivision(totalColumn + 80, lineRow, 2, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
                }
            } else if (mIsWinnerByPlayer[i] == 1 && ComputeHandTotal(i) == 21) {
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[23], totalColumn + 64, lineRow, NULL);
                if (IsTwoCardHandAtLimit(i)) {
                    DrawNumberByDivision(totalColumn + 80, lineRow, 3, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
                } else {
                    DrawNumberByDivision(totalColumn + 80, lineRow, 2, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
                }
            }
            lineCount++;
            lineRow += 18;
        }
        if (lineCount >= visibleLineCount) {
            break;
        }
    }

    if (lineCount < 2 || lineCount >= visibleLineCount) {
        return;
    }
    DrawEntriesOnLower(gAfterLinesEntries, 128, lineRow - 10, -1, -1);
    DrawMultiEntryList2(144, lineRow + 4, -1, -1);
    s32 netAmount = mLocalNetAmount;
    OamSourceEntry *signEntry = gMultiEntryLists[10];
    if (netAmount < 0) {
        netAmount = -netAmount;
        signEntry = gMultiEntryLists[16];
    }
    if (netAmount < 10) {
        DrawMatrixEntryOnLowerAsIs(signEntry, 176, lineRow + 4, NULL);
    } else {
        DrawMatrixEntryOnLowerAsIs(signEntry, 160, lineRow + 4, NULL);
    }
    DrawNumberByDivision(192, lineRow + 4, netAmount, 0, -1, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
}

void CardHandScene::DrawTieResult() {
    DrawMultiEntryList2(112, 60, -1, -1);
    DrawMatrixEntryOnBothAsIs(gMultiEntryLists[10], 128, 60, NULL);
    DrawNumberByDivision(144, 60, 0, -1, -1, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, 0);
}

void CardHandScene::DrawNetAmountsByPlayer() {
    s32 unusedValue = 0;
    s32 *matrixAtColumn232 = NULL;
    s32 *matrixAtColumn216 = NULL;
    s32 glyphBase = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) && i != gOwnParticipantIndex) {
            s32 netAmount = 0;
            for (s32 j = 0; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) && i != j) {
                    netAmount = netAmount + mAmountByWinnerAndLoser[i][j] - mAmountByWinnerAndLoser[j][i];
                }
            }
            s32 entryRow = ComputePlayerEntryPosY(i) / 4096 + 16;
            DrawMultiEntryList2(200, entryRow, -1, -1);
            OamSourceEntry *signEntry = gMultiEntryLists[10];
            if (netAmount < 0) {
                netAmount = -netAmount;
                signEntry = gMultiEntryLists[16];
            }
            if (netAmount < 10) {
                DrawMatrixEntryOnBothAsIs(signEntry, 232, entryRow, matrixAtColumn232);
            } else {
                DrawMatrixEntryOnBothAsIs(signEntry, 216, entryRow, matrixAtColumn216);
            }
            DrawNumberByDivision(248, entryRow, netAmount, -1, -1, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, glyphBase);
        }
    }
}

s32 CardHandScene::Release() {
    return 1;
}

void CardHandScene::StartAdvanceUntilPlayerCycleEnds() {
    mHandlerFunc = &CardHandScene::AdvanceUntilPlayerCycleEnds;
}

void CardHandScene::AdvanceUntilPlayerCycleEnds() {
    s32 isCycleDone = mPlayerCycle.mTimer < 0;
    if (isCycleDone) {
        mHandlerFunc = &CardHandScene::StartInitialHandOut;
    }
}

void CardHandScene::StartInitialHandOut() {
    mDealer.StartShuffleThenDeal(4, gPresentParticipantCount * 2, &mHandedOutCardCount);
    mDealer.mUnk_2ea = 1;
    mDealer.mMode = DEALER_MODE_DEAL_END_SECOND;
    mHandlerFunc = &CardHandScene::AdvanceInitialHandOut;
    mHandOutIntroTimer = 2 * FRAMES_PER_SECOND;
    mPlacedCardCount = 0;
    gMainDispcntFlags |= 1;
    gMainDispcntFlags &= ~8;
    mIsOtherPlayersShown = 0;
}

void CardHandScene::AdvanceInitialHandOut() {
    if (mHandedOutCardCount > 0 && mIsOtherPlayersShown == 0) {
        gMainDispcntFlags &= ~1;
        gMainDispcntFlags |= 8;
        mIsOtherPlayersShown = 1;
    }
    if (!ApproachTargetValue(&mHandOutIntroTimer, 0, 1)) {
        if (mHandOutIntroTimer == 1) {
            RemoveButtonsOfKind(47);
        } else if (mHandOutIntroTimer == 119) {
            OpenButton(mScoredRoundCount + 32, 128, 96, 0, -1, 4);
        }
    }
    s32 playerCount = gPresentParticipantCount;
    s32 placedCount = mPlacedCardCount;
    s32 receivingPlayer = placedCount % playerCount;
    if (receivingPlayer == playerCount) {
        receivingPlayer = 0;
    }
    if (placedCount != mHandedOutCardCount) {
        AddDeckCardToHand(receivingPlayer);
        return;
    }
    if (!mDealer.IsReady()) {
        return;
    }
    if (mHandOutIntroTimer <= 0) {
        mHandlerFunc = &CardHandScene::StartCardRequests;
    }
}

void CardHandScene::StartCardRequests() {
    mHandlerFunc = &CardHandScene::AdvanceCardRequestOrDone;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (ComputeHandTotal(i) < 21) {
                mAutoDoneTimers[i] = 0;
            } else {
                mAutoDoneTimers[i] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15) + 50;
            }
            mIsDoneByPlayer[i] = 0;
        }
    }
    mPlacedCardCount = 0;
    mHandedOutCardCount = 0;
    mAfterActionTimer = 0;
    ShowPlayerBanner(mCurrentPlayer);
    mIsTotalVisibleByPlayer[gOwnParticipantIndex] = 1;
}

void CardHandScene::AdvanceCardRequestOrDone() {
    if (mAfterActionTimer > 0) {
        mAfterActionTimer--;
        if (mAfterActionTimer != 0) {
            return;
        }
        s32 previousPlayer = mCurrentPlayer;
        BOOL isAllDone = TRUE;
        for (s32 i = 0; i < gPresentParticipantCount; i++) {
            if (ComputeHandTotal(i) < 21) {
                if (mIsDoneByPlayer[i] == 0) {
                    isAllDone = FALSE;
                    break;
                }
            }
        }
        if (isAllDone == FALSE) {
            do {
                mCurrentPlayer++;
                if (mCurrentPlayer >= gPresentParticipantCount) {
                    mCurrentPlayer = 0;
                }
            } while (mIsDoneByPlayer[mCurrentPlayer] == 1 && previousPlayer != mCurrentPlayer);
        }
        if (isAllDone == TRUE || (previousPlayer == mCurrentPlayer && mIsDoneByPlayer[mCurrentPlayer] == 1)) {
            mHandlerFunc = &CardHandScene::StartRevealHands;
        } else {
            ShowPlayerBanner(mCurrentPlayer);
        }
        return;
    }
    if (mPlacedCardCount < mHandedOutCardCount) {
        AddDeckCardToHand(mCurrentPlayer);
        if (ComputeHandTotal(mCurrentPlayer) >= 21) {
            mAutoDoneTimers[mCurrentPlayer] = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15) + 50;
        }
        mAfterActionTimer = FRAMES_PER_SECOND;
        return;
    }
    if (!mDealer.IsReady()) {
        return;
    }
    if (mAutoDoneTimers[mCurrentPlayer] > 0) {
        mAutoDoneTimers[mCurrentPlayer]--;
        if (mAutoDoneTimers[mCurrentPlayer] > 0) {
            BOOL isPressed = FALSE;
            if (gTouchRecords[mCurrentPlayer].mDown != 0) {
                if (gTouchRecords[mCurrentPlayer].mDownChanged != 0) {
                    isPressed = TRUE;
                }
            }
            if (isPressed == 0) {
                return;
            }
        }
        mAutoDoneTimers[mCurrentPlayer] = 0;
        mIsDoneByPlayer[mCurrentPlayer] = 1;
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
        mAfterActionTimer = FRAMES_PER_SECOND;
        return;
    }
    if (IsPressedOnCardButton(mCurrentPlayer)) {
        mDealer.mUnk_2ea = 0;
        mDealer.StartDeal(1, &mHandedOutCardCount);
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
        return;
    }
    if (IsPressedOnDoneButton(mCurrentPlayer)) {
        mIsDoneByPlayer[mCurrentPlayer] = 1;
        StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
        mAfterActionTimer = FRAMES_PER_SECOND;
    }
}

void CardHandScene::StartRevealHands() {
    mRevealTimer = 76;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            for (s32 j = 0; j < 208; j++) {
                if (mHandCards[j][i] != NULL) {
                    mHandCards[j][i]->SetFaceUpForAllPlayers();
                }
            }
        }
    }
    mHandlerFunc = &CardHandScene::AdvanceTimerThenShowTotals;
}

void CardHandScene::AdvanceTimerThenShowTotals() {
    if (mRevealTimer > 0) {
        mRevealTimer--;
        if (mRevealTimer != FRAMES_PER_SECOND) {
            return;
        }
        for (s32 i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                mIsTotalVisibleByPlayer[i] = 1;
            }
        }
    } else {
        mHandlerFunc = &CardHandScene::RefreshWinnersAndAmounts;
    }
}

void CardHandScene::RefreshWinnersAndAmounts() {
    s32 winnerIndex;
    mScoredRoundCount++;
    s32 bestTotal = 0;
    BOOL hasTwoCardBest = FALSE;
    mIsTie = 1;
    for (s32 i = 0; i < 4; i++) {
        mIsWinnerByPlayer[i] = 0;
        if (gParticipantFlags[i] & 2) {
            s32 total = ComputeHandTotal(i);
            if (total <= 21 && total >= bestTotal) {
                bestTotal = total;
                if (total == 21) {
                    if (IsTwoCardHandAtLimit(i)) {
                        hasTwoCardBest = TRUE;
                    }
                }
            }
        }
    }

    if (bestTotal != 0) {
        for (s32 i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                if (ComputeHandTotal(i) != bestTotal || hasTwoCardBest != IsTwoCardHandAtLimit(i)) {
                    mIsTie = 0;
                    break;
                }
            }
        }
    }
    RemoveButtonsOfKind(47);
    mHandlerFunc = &CardHandScene::StartLocalResultSound;
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) {
            mAmountByWinnerAndLoser[i][j] = 0;
        }
    }

    if (mIsTie == 0) {
        for (s32 i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                if (ComputeHandTotal(i) == 21) {
                    if (hasTwoCardBest == FALSE || IsTwoCardHandAtLimit(i) == TRUE) {
                        mIsWinnerByPlayer[i] = 1;
                    }
                } else if (ComputeHandTotal(i) < 21) {
                    if (ComputeHandTotal(i) >= bestTotal) {
                        mIsWinnerByPlayer[i] = 1;
                    }
                }
            }
        }

        for (s32 i = 0; i < 4; i++) {
            if (gParticipantFlags[i] & 2) {
                for (s32 j = 0; j < 4; j++) {
                    if (gParticipantFlags[j] & 2 && i != j && mIsWinnerByPlayer[i] == 1 && mIsWinnerByPlayer[j] == 0) {
                        if (ComputeHandTotal(j) > 21) {
                            mAmountByWinnerAndLoser[i][j] = 5;
                        } else {
                            mAmountByWinnerAndLoser[i][j] = ComputeHandTotal(i) - ComputeHandTotal(j);
                        }
                        if (IsTwoCardHandAtLimit(i)) {
                            mAmountByWinnerAndLoser[i][j] = mAmountByWinnerAndLoser[i][j] * 3;
                        } else if (ComputeHandTotal(i) == 21) {
                            mAmountByWinnerAndLoser[i][j] = mAmountByWinnerAndLoser[i][j] << 1;
                        }
                    }
                }
            }
        }

        s32 netAmount = 0;
        s32 j;
        s32 localPlayer = gOwnParticipantIndex;
        if (mIsWinnerByPlayer[localPlayer] == 1) {
            for (j = 0; j < 4; j++) {
                if (gParticipantFlags[j] & 2 && j != localPlayer) {
                    if (mIsWinnerByPlayer[j] == 0) {
                        netAmount += mAmountByWinnerAndLoser[localPlayer][j];
                    }
                }
            }

            mHasLocalNetAmount = 1;
            mLocalNetAmount = netAmount;
        } else {
            for (winnerIndex = 0; winnerIndex < 4; winnerIndex++) {
                if (gParticipantFlags[winnerIndex] & 2 && winnerIndex != localPlayer) {
                    if (mIsWinnerByPlayer[winnerIndex] == 1) {
                        netAmount += mAmountByWinnerAndLoser[winnerIndex][localPlayer];
                    }
                }
            }

            mHasLocalNetAmount = 1;
            mLocalNetAmount = -netAmount;
        }
    } else {
        StartSound2(NCS_SE_MGM_CASINO_DRAW);
    }
}

void CardHandScene::StartLocalResultSound() {
    mHandlerFunc = &CardHandScene::StartWinnerHandBlink;
    if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1) {
        StartSound2(NCS_SE_MGM_CASINO_WIN);
    } else {
        StartSound2(NCS_SE_MGM_CASINO_BAD);
    }
}

void CardHandScene::StartWinnerHandBlink() {
    mBlinkTimer = 3 * FRAMES_PER_SECOND;
    mHandlerFunc = &CardHandScene::AdvanceWinnerHandBlink;
}

void CardHandScene::AdvanceWinnerHandBlink() {
    mBlinkTimer--;
    if (mBlinkTimer <= 0) {
        mHandlerFunc = &CardHandScene::StartResultFrames;
        for (s32 i = 0; i < 4; i++) {
            mIsHandVisibleByPlayer[i] = 1;
        }
        return;
    }
    mBlinkTimer--;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (mIsWinnerByPlayer[i] == 1) {
                if (mBlinkTimer % 60 < 30) {
                    mIsHandVisibleByPlayer[i] = 1;
                } else {
                    mIsHandVisibleByPlayer[i] = 0;
                }
            } else {
                mIsHandVisibleByPlayer[i] = 1;
            }
        }
    }
}

void CardHandScene::StartResultFrames() {
    mResultFrames = 0;
    gSubDispcntFlags |= 4;
    mHandlerFunc = &CardHandScene::AdvanceResultFramesThenStartPayout;
}

void CardHandScene::AdvanceResultFramesThenStartPayout() {
    mResultFrames++;
    if (mResultFrames < 3 * FRAMES_PER_SECOND) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        mIsHandVisibleByPlayer[i] = 0;
        mIsTotalVisibleByPlayer[i] = 0;
    }
    if (mIsTie == 0) {
        mHandlerFunc = &CardHandScene::StartMoveWinnerEntries;
        return;
    }
    mHandlerFunc = &CardHandScene::StartNextRoundTimers;
}

void CardHandScene::StartMoveWinnerEntries() {
    mHandlerFunc = &CardHandScene::AdvanceWinnerEntriesRight;
}

void CardHandScene::AdvanceWinnerEntriesRight() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) && mIsWinnerByPlayer[i] == 1) {
            mPlayerEntryPositions[i].mX += 0x4000;
            if (mPlayerEntryPositions[i].mX >= 0x80000) {
                mPlayerEntryPositions[i].mX = 0x80000;
                mHandlerFunc = &CardHandScene::StartAmountTransfers;
            }
        }
    }
}

void CardHandScene::StartAmountTransfers() {
    mHandlerFunc = &CardHandScene::AdvanceAmountTransfers;
    mPendingLoser = -1;
    mPendingWinner = -1;
    mTimer = FRAMES_PER_SECOND / 2;
}

void CardHandScene::AdvanceAmountTransfers() {
    if (mTimer > 0) {
        mTimer--;
        return;
    }
    if (mTransferImage.mIsActive != 0) {
        return;
    }
    if (mPendingLoser >= 0) {
        mScores[mPendingLoser]--;
        mScores[mPendingWinner]++;
    }
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) {
            if (mAmountByWinnerAndLoser[i][j] > 0) {
                {
                    PlaneVector startPos(0x8000, mPlayerEntryPositions[j].mY + 0x18000);
                    PlaneVector targetPos(0x70000, mPlayerEntryPositions[i].mY + 0x18000);
                    mTransferImage.StartMoveBetween(&startPos, &targetPos, 64);
                }
                mAmountByWinnerAndLoser[i][j]--;
                mPendingWinner = i;
                mPendingLoser = j;
                StartSound(NCS_SE_MGM_COIN_GET);
                return;
            }
        }
    }
    mHandlerFunc = &CardHandScene::StartEntriesBackTimer;
}

void CardHandScene::StartEntriesBackTimer() {
    mHandlerFunc = &CardHandScene::AdvanceTimerThenWinnerEntriesLeft;
    mTimer = FRAMES_PER_SECOND;
}

void CardHandScene::AdvanceTimerThenWinnerEntriesLeft() {
    if (mTimer > 0) {
        mTimer--;
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) && mIsWinnerByPlayer[i] == 1) {
            mPlayerEntryPositions[i].mX -= 0x4000;
            if (mPlayerEntryPositions[i].mX <= 0x10000) {
                mPlayerEntryPositions[i].mX = 0x10000;
                mHandlerFunc = &CardHandScene::StartNextRoundTimers;
            }
        }
    }
}

void CardHandScene::StartNextRoundTimers() {
    mResultFrames = 0;
    gSubDispcntFlags &= ~4;
    mNextRoundTimer = FRAMES_PER_SECOND;
    mHandlerFunc = &CardHandScene::AdvanceTimersThenNextRoundOrEnd;
    mTimer = FRAMES_PER_SECOND / 2;
}

void CardHandScene::AdvanceTimersThenNextRoundOrEnd() {
    if (mTimer > 0) {
        mTimer--;
        if (mTimer <= 0) {
            mHasLocalNetAmount = 0;
        }
        return;
    }
    if (mNextRoundTimer > 0) {
        mNextRoundTimer--;
        return;
    }
    if (IsAnotherRoundAllowed()) {
        if (mIsTie == 1) {
            ResetForStartCode(3);
        } else if (mIsWinnerByPlayer[gOwnParticipantIndex] == 1) {
            ResetForStartCode(1);
        } else {
            ResetForStartCode(2);
        }
        mRoundIndex++;
    } else {
        mHandlerFunc = &CardHandScene::StartFinalEntryMove;
        mIsRoundNumberVisible = 0;
    }
}

void CardHandScene::StartFinalEntryMove() {
    SetLowMusicTargetBigStepFlagOn();
    for (s32 i = 0; i < 4; i++) {
        mIsHandVisibleByPlayer[i] = 0;
        mIsTotalVisibleByPlayer[i] = 0;
    }
    mFinalTimer = 32;
    mHandlerFunc = &CardHandScene::AdvanceFinalEntryMove;
}

void CardHandScene::AdvanceFinalEntryMove() {
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            s32 finalFixedX = (16 + i * 64) << 12;
            mPlayerEntryPositions[i].mX += (finalFixedX - 0x10000) / 32;
            if (i != gOwnParticipantIndex) {
                s32 entryFixedY = ComputePlayerEntryPosY(i) - 0x10000;
                mPlayerEntryPositions[i].mY += (0x10000 - entryFixedY) / 32;
            }
        }
    }
    mFinalTimer--;
    if (mFinalTimer > 0) {
        return;
    }
    mHandlerFunc = &CardHandScene::StartFinalTimer;
    for (s32 i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            mPlayerEntryPositions[i].mX = (16 + i * 64) << 12;
            mPlayerEntryPositions[i].mY = 0x10000;
        }
    }
}

void CardHandScene::StartFinalTimer() {
    gMainDispcntFlags |= 1;
    gMainDispcntFlags &= ~8;
    mFinalTimer = 64;
    mHandlerFunc = &CardHandScene::AdvanceFinalTimer;
}

void CardHandScene::AdvanceFinalTimer() {
    mFinalTimer--;
    if (mFinalTimer <= 0) {
        mHandlerFunc = &CardHandScene::StartFinalRankMessage;
    }
}

static s32 data_ov129_unused;

void CardHandScene::StartFinalRankMessage() {
    RemoveButtonsOfKind(47);
    BOOL isAllEqual = TRUE;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) && i != gOwnParticipantIndex) {
            if (mScores[i] != mScores[gOwnParticipantIndex]) {
                isAllEqual = FALSE;
            }
        }
    }
    if (isAllEqual) {
        StartLiveSceneState(12);
    } else {
        s32 messageIndex = 13;
        for (s32 i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) && i != gOwnParticipantIndex) {
                if (mScores[gOwnParticipantIndex] < mScores[i]) {
                    messageIndex++;
                }
            }
        }
        StartLiveSceneState(messageIndex);
        if (messageIndex == 13) {
            mDealer.StartWin();
        } else {
            mDealer.StartFail();
        }
    }
    mHandlerFunc = &CardHandScene::NopHandler;
}

void CardHandScene::NopHandler() {}

s32 CardHandScene::ComputePlayerEntryPosY(s32 playerIndex) {
    if (playerIndex == gOwnParticipantIndex) {
        return 0x90000;
    }
    if (playerIndex < gOwnParticipantIndex) {
        return ((gPresentParticipantCount - 1 - playerIndex) * -64 + 32) << 12;
    }
    return ((gPresentParticipantCount - 1 - playerIndex) * -64 - 32) << 12;
}

BOOL CardHandScene::IsInputOpenForPlayer(s32 playerIndex) {
    if (mHandlerFunc != &CardHandScene::AdvanceCardRequestOrDone) {
        return FALSE;
    }
    if (playerIndex != mCurrentPlayer) {
        return FALSE;
    }
    if (mDealer.IsReady()) {
        return TRUE;
    }
    return FALSE;
}

BOOL CardHandScene::IsPressedOnCardButton(s32 playerIndex) {
    BOOL isPressed = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isPressed = TRUE;
        }
    }
    if (isPressed == 0) {
        return FALSE;
    }
    if (!IsInputOpenForPlayer(playerIndex)) {
        return FALSE;
    }
    s32 deltaColumn = gTouchRecords[playerIndex].mX - 128;
    s32 deltaRow = gTouchRecords[playerIndex].mY - 32;
    if (deltaColumn >= -64 && deltaColumn <= 64 && deltaRow >= -16 && deltaRow <= 16) {
        return TRUE;
    }
    return FALSE;
}

BOOL CardHandScene::IsPressedOnDoneButton(s32 playerIndex) {
    BOOL isPressed = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isPressed = TRUE;
        }
    }
    if (isPressed == 0) {
        return FALSE;
    }
    if (!IsInputOpenForPlayer(playerIndex)) {
        return FALSE;
    }
    s32 deltaColumn = gTouchRecords[playerIndex].mX - 128;
    s32 deltaRow = gTouchRecords[playerIndex].mY - 72;
    if (deltaColumn >= -64 && deltaColumn <= 64 && deltaRow >= -16 && deltaRow <= 16) {
        return TRUE;
    }
    return FALSE;
}

void CardHandScene::AddDeckCardToHand(s32 playerIndex) {
    mHandCards[mHandCounts[playerIndex]][playerIndex] = PopDeckCard();
    DrawPosCard *card = mHandCards[mHandCounts[playerIndex]][playerIndex];
    if (mHandCounts[playerIndex] >= 6) {
        {
            PlaneVector handCardPos((((mHandCounts[playerIndex] << 4) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartMoveToPosInFrames(&handCardPos, 16);
        }
        {
            PlaneVector drawCardPos((((mHandCounts[playerIndex] << 4) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartDrawMoveToPosInFrames(&drawCardPos, 16);
        }
    } else if (mHandCounts[playerIndex] == 5) {
        for (s32 i = 0; i < 5; i++) {
            DrawPosCard *handCard = mHandCards[i][playerIndex];
            {
                PlaneVector handSlotPos(((64 + i * 16) << 12), ComputePlayerEntryPosY(playerIndex));
                handCard->StartMoveToPosInFrames(&handSlotPos, 16);
            }
            {
                PlaneVector drawSlotPos(((64 + i * 16) << 12), ComputePlayerEntryPosY(playerIndex));
                handCard->StartDrawMoveToPosInFrames(&drawSlotPos, 16);
            }
        }
        {
            PlaneVector handCardPos((((mHandCounts[playerIndex] << 4) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartMoveToPosInFrames(&handCardPos, 16);
        }
        {
            PlaneVector drawCardPos((((mHandCounts[playerIndex] << 4) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartDrawMoveToPosInFrames(&drawCardPos, 16);
        }
    } else {
        {
            PlaneVector handCardPos((((mHandCounts[playerIndex] << 5) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartMoveToPosInFrames(&handCardPos, 16);
        }
        {
            PlaneVector drawCardPos((((mHandCounts[playerIndex] << 5) + 64) << 12),
                                    ComputePlayerEntryPosY(playerIndex));
            card->StartDrawMoveToPosInFrames(&drawCardPos, 16);
        }
    }
    card->SetVisibleForAllPlayers();
    card->mOwnerPlayer = playerIndex;
    if (mHandCounts[playerIndex] < 2) {
        card->ClearFaceUpForAllPlayers();
    } else {
        card->SetFaceUpForAllPlayers();
    }
    if (playerIndex == gOwnParticipantIndex) {
        card->SetFaceUpForOwner();
    }
    mHandCounts[playerIndex]++;
    mPlacedCardCount++;
    if (mHandCounts[playerIndex] >= 6) {
        mTotalTargetPosX[playerIndex] = ((mHandCounts[playerIndex] << 4) + 72) << 12;
    } else {
        mTotalTargetPosX[playerIndex] = ((mHandCounts[playerIndex] << 5) + 56) << 12;
    }
}

void CardHandScene::ShowPlayerBanner(s32 playerIndex) {
    if (playerIndex == mBannerPlayer) {
        return;
    }
    mBannerPlayer = playerIndex;
    RemoveButtonsOfKind(47);
    OpenButton(playerIndex + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 104, 0, -1, 4);
}

DrawPosCard::~DrawPosCard() {}

