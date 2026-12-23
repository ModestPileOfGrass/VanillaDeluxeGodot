#include "ov129/multi_rising_target_scene.h"
#include "main/course_table.h"
#include "ov129/multi_pair_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_piece_scene.h"
#include "ov129/entries_and_counters.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"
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
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/wireless_connection_stages.h"
#include "main/nameplate_screen.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/line_attachment.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "ov129/live_scene.h"
#include "ov129/multi_find_scene.h"
#include "ov127/matrix_entry.h"
#include "ov129/multi_jump_scene.h"
#include "main/textured_strip.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_catcher_scene.h"
#include "registers.h"
#include "main/file_loading.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov129/catcher_marker_entries.h"
#include "ov129/catcher_entries.h"
#include "main/main_oam_entries.h"
#include "main/text_reader_and_canvas.h"
#include "main/minigames_text_screen.h"
#include "timing.h"

OamSourceEntry *gMultiPieceImages[38] = {gImageEntryLists.mFirstFrameEntries,
                                         gImageEntryLists.mSecondFrameEntries,
                                         gImageEntryLists.mThirdFrameEntries,
                                         gImageEntryLists.mImageEntryLists[8],
                                         gImageEntryLists.mImageEntryLists[9],
                                         gImageEntryLists.mImageEntryLists[10],
                                         gImageEntryLists.mImageEntryLists[11],
                                         gImageEntryLists.mImageEntryLists[0],
                                         gImageEntryLists.mImageEntryLists[1],
                                         gImageEntryLists.mImageEntryLists[2],
                                         gImageEntryLists.mImageEntryLists[3],
                                         gImageEntryLists.mImageEntryLists[6],
                                         gImageEntryLists.mImageEntryLists[7],
                                         gImageEntryLists.mImageEntryLists[4],
                                         gImageEntryLists.mImageEntryLists[5],
                                         gImageEntryLists.mImageEntryLists[12],
                                         gImageEntryLists.mImageEntryLists[13],
                                         gImageEntryLists.mImageEntryLists[14],
                                         gImageEntryLists.mImageEntryLists[15],
                                         gImageEntryLists.mOpponentFirstFrameEntries,
                                         gImageEntryLists.mOpponentSecondFrameEntries,
                                         gImageEntryLists.mOpponentThirdFrameEntries,
                                         gImageEntryLists.mOpponentImageEntryLists[8],
                                         gImageEntryLists.mOpponentImageEntryLists[9],
                                         gImageEntryLists.mOpponentImageEntryLists[10],
                                         gImageEntryLists.mOpponentImageEntryLists[11],
                                         gImageEntryLists.mOpponentImageEntryLists[0],
                                         gImageEntryLists.mOpponentImageEntryLists[1],
                                         gImageEntryLists.mOpponentImageEntryLists[2],
                                         gImageEntryLists.mOpponentImageEntryLists[3],
                                         gImageEntryLists.mOpponentImageEntryLists[6],
                                         gImageEntryLists.mOpponentImageEntryLists[7],
                                         gImageEntryLists.mOpponentImageEntryLists[4],
                                         gImageEntryLists.mOpponentImageEntryLists[5],
                                         gImageEntryLists.mOpponentImageEntryLists[12],
                                         gImageEntryLists.mOpponentImageEntryLists[13],
                                         gImageEntryLists.mOpponentImageEntryLists[14],
                                         gImageEntryLists.mOpponentImageEntryLists[15]};
s32 gMultiPiecesPerKind;
u16 gMultiPieceImageIndices[46] = {0, 0,   0,   0, 0, 0, 1,    2,   4, 3, 0, 1,    2,    6,   5, 0,
                                   1, 2,   8,   7, 0, 1, 2,    0xa, 9, 0, 1, 2,    0xc,  0xb, 0, 1,
                                   2, 0xe, 0xd, 0, 1, 2, 0x10, 0xf, 0, 1, 2, 0x12, 0x11, 0};

// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair[2] = {1, 2};
s32 gMultiKindCount;

s32 gMultiPieceSceneArchiveSlotList[4] = {0x12, 0xe, 0xd, 0x2f};

KindTableRecord gKindRecord383 = {{CreateMultiPieceScene, 0x17f, 0x17f}, 2, 6, gMultiPieceSceneArchiveSlotList};

MultiPiece::MultiPiece() : mPrevPiece(NULL), mNextPiece(NULL) {}

Process *CreateMultiPieceScene(void) {
    return new MultiPieceScene();
}

s32 MultiPieceScene::TryInitOnCreate() {
    SetScreenGap(32);
    LoadMainBg3();
    LoadSubBg3();
    void *compressedFileData = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_CARD_NCG_BIN);
    void *paletteFileData = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_NCL_BIN);
    UncompressToHalfwords(compressedFileData, SUB_OBJ_VRAM_PTR);
    UncompressToHalfwords(compressedFileData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(paletteFileData, 0, 256);
    GXS_LoadOBJPltt(paletteFileData, 0, 256);
    FreeBlockIfNotNull(compressedFileData);
    FreeBlockIfNotNull(paletteFileData);
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG1CNT &= ~3;
    mCamera.ResetView();
    if (!mDealer.LoadModelsAndStart()) {
        return 0;
    }
    ResetForStartCode(-1);
    mTimer = 0;
    return 1;
}

void MultiPieceScene::ResetForStartCode(s32 startCode) {
    mPlayerPieces[0].mOtherPlayerPieces = &mPlayerPieces[1];
    mPlayerPieces[1].mOtherPlayerPieces = &mPlayerPieces[0];
    mPlayerPieces[0].mPlayerIndex = 0;
    mPlayerPieces[0].InitPiecesUntilPairExists(&mPiecesOfFirstPlayer[0]);
    mPlayerPieces[0].mHasMatchingPair = 0;
    mPlayerPieces[0].mIsRefillDone = 1;
    mPlayerPieces[0].mActivePieceCountPerCall = 0;
    mPlayerPieces[1].mPlayerIndex = 1;
    mPlayerPieces[1].InitPiecesWithKindsOf(&mPiecesOfFirstPlayer[0], &mPiecesOfSecondPlayer[0]);
    mPlayerPieces[1].mHasMatchingPair = 0;
    mPlayerPieces[1].mIsRefillDone = 1;
    mPlayerPieces[1].mActivePieceCountPerCall = 0;
    mDealProgress = 0;
    mDealer.mUnk_2ea = 1;
    mDealer.StartShuffleThenDeal(4, 5, &mDealProgress);
    mDealer.mMode = DEALER_MODE_READY_WAIT;
    mTimer = 0;
    ResetTimersAndEnterDealState();
}

BOOL MultiPieceScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MultiPieceScene::ResetTimersAndEnterDealState() {
    mSecondsRemaining = 60;
    mSecondsUntilRefill = 6;
    mSecondTimer = 20;
    mCountdownSecondsRemaining = 4;
    mTimer = FRAMES_PER_SECOND / 2;
    mCountPos.mX = 458752;
    mCountPos.mY = -196608;
    mHandlerFunc = &MultiPieceScene::AdvanceDealThenCountdown;
}

void MultiPieceScene::AdvanceDealThenCountdown() {
    static PlaneVector countPanelTarget(0xe8000, 0x60000);
    if (mDealProgress < 1) {
        return;
    }
    if ((gMainDispcntFlags & 8) == 0) {
        gMainDispcntFlags &= ~1;
        gMainDispcntFlags |= 8;
    }
    if (ApproachTargetPairByDistance(&mCountPos, &countPanelTarget, 0x10000) == 0) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    mPlayerPieces[0].mActivePieceCountFixed = (mDealProgress - 1) * 5 << 12;
    mPlayerPieces[1].mActivePieceCountFixed = (mDealProgress - 1) * 5 << 12;
    if (mDealProgress != 5) {
        return;
    }
    if (mPlayerPieces[0].IsAnyPieceBusy() != 0) {
        return;
    }
    if (mPlayerPieces[1].IsAnyPieceBusy() != 0) {
        return;
    }
    if (ApproachTargetValue(&mSecondTimer, 0, 1) == 0) {
        return;
    }
    mSecondTimer = FRAMES_PER_SECOND;
    if (ApproachTargetValue(&mCountdownSecondsRemaining, 0, 1) != 0) {
        StartSound(NCS_SE_SYS_START_COUNT_0);
        mPlayerPieces[0].mActivePieceCountPerCall = 4096;
        mPlayerPieces[1].mActivePieceCountPerCall = 4096;
        OpenButton(13, 128, 96, 1, -1, 16);
        EnterRoundState();
    } else {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    }
}

void MultiPieceScene::EnterRoundState() {
    mDealProgress = 0;
    mHandlerFunc = &MultiPieceScene::AdvanceSecondsAndPieces;
}

void MultiPieceScene::AdvanceSecondsAndPieces() {
    if (ApproachTargetValue(&mSecondTimer, 0, 1) != 0) {
        mSecondTimer = FRAMES_PER_SECOND;
        if (ApproachTargetValue(&mSecondsRemaining, 0, 1) != 0) {
            StartSound2(NCS_SE_VS_TIMEUP_A);
            EndRound();
            return;
        }
        s32 secondsRemaining = mSecondsRemaining;
        if (secondsRemaining == 59) {
            RemoveButtonsOfKind(47);
        } else if (secondsRemaining <= 3) {
            StartSound2(NCS_SE_VS_COUNT_A0);
        } else if (secondsRemaining <= 6) {
            StartSound2(NCS_SE_VS_COUNT_A1);
        } else if (secondsRemaining <= 10) {
            StartSound2(NCS_SE_VS_COUNT_A2);
        }
        if (ApproachTargetValue(&mSecondsUntilRefill, 0, 1) != 0) {
            mSecondsUntilRefill = 8;
            mPlayerPieces[0].mIsRefillDone = 0;
            mPlayerPieces[1].mIsRefillDone = 0;
        }
    }
    for (s32 playerIndex = 0; playerIndex < 2; playerIndex++) {
        if (mPlayerPieces[playerIndex].IsEveryPieceReady() == 0) {
            if (mPlayerPieces[playerIndex].mHasMatchingPair != 0) {
                mPlayerPieces[playerIndex].mHasMatchingPair = 0;
            }
            s32 laidOutCount = mPlayerPieces[playerIndex].mActivePieceCountFixed >> 12;
            if (mPlayerPieces[playerIndex].mPiecesToStartRemaining != 0 && laidOutCount > 10 && laidOutCount <= 18) {
            } else if (laidOutCount >= 20) {
                BOOL areBothTouched;
                if (mPlayerPieces[playerIndex].mFirstTouchedPiece != NULL &&
                    mPlayerPieces[playerIndex].mSecondTouchedPiece != NULL) {
                    areBothTouched = TRUE;
                } else {
                    areBothTouched = FALSE;
                }
                if (areBothTouched == 0) {
                    mPlayerPieces[playerIndex].mActivePieceCountFixed = 81920;
                }
            }
        } else if (mPlayerPieces[playerIndex].mHasMatchingPair == 0) {
            if (mPlayerPieces[playerIndex].DoesAnyPiecePairMatch() != 0) {
                mPlayerPieces[playerIndex].mHasMatchingPair = 1;
            } else {
                if (mPlayerPieces[playerIndex].mPiecesRemaining == 0 &&
                    mPlayerPieces[playerIndex].mFirstFlyingPiece == NULL) {
                    PlayerPieces *otherPlayerPieces = mPlayerPieces[playerIndex].mOtherPlayerPieces;
                    BOOL areBothOtherPiecesTouched;
                    if (otherPlayerPieces->mFirstTouchedPiece != NULL &&
                        otherPlayerPieces->mSecondTouchedPiece != NULL) {
                        areBothOtherPiecesTouched = TRUE;
                    } else {
                        areBothOtherPiecesTouched = FALSE;
                    }
                    if (areBothOtherPiecesTouched == 0) {
                        s32 isOpponent = 0;
                        if (playerIndex != gOwnParticipantIndex) {
                            isOpponent = 1;
                        }
                        OpenButton(24, 128, 96, isOpponent, -1, 9);
                        StartSound2(NCS_SE_VS_FINISH);
                        EndRound();
                        return;
                    }
                }
                mPlayerPieces[playerIndex].mHasMatchingPair = 0;
            }
        }
        if (mPlayerPieces[playerIndex].IsAnyPieceBusy() == 0) {
            if (mPlayerPieces[playerIndex].mIsRefillDone == 0) {
                mPlayerPieces[playerIndex].AddReservePiecesToBoard();
                mPlayerPieces[playerIndex].mIsRefillDone = 1;
            }
        }
    }
}

void MultiPieceScene::EndRound() {
    mPlayerPieces[0].mHasMatchingPair = 0;
    mPlayerPieces[1].mHasMatchingPair = 0;
    mPlayerPieces[0].mIsEnded = 1;
    mPlayerPieces[1].mIsEnded = 1;
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = &MultiPieceScene::EnterClearingWhenNoneFlyingOrBusy;
}

void MultiPieceScene::EnterClearingWhenNoneFlyingOrBusy() {
    if (mPlayerPieces[0].mFirstFlyingPiece != NULL) {
        return;
    }
    if (mPlayerPieces[1].IsAnyPieceBusy() != 0) {
        return;
    }
    if (mPlayerPieces[1].mFirstFlyingPiece != NULL) {
        return;
    }
    if (mPlayerPieces[1].IsAnyPieceBusy() != 0) {
        return;
    }
    EnterClearingState();
}

void MultiPieceScene::EnterClearingState() {
    mTimer = 4;
    mHandlerFunc = &MultiPieceScene::AdvanceClearingPieces;
}

void MultiPieceScene::AdvanceClearingPieces() {
    s32 clearedFlags[2] = {0, 0};
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
        for (s32 playerIndex = 0; playerIndex < 2; playerIndex++) {
            clearedFlags[playerIndex] = mPlayerPieces[playerIndex].RemoveLastVisiblePieceUnlessEmpty();
            if (clearedFlags[playerIndex] != 0) {
                if (mPlayerPieces[playerIndex].mFirstFlyingPiece != NULL) {
                    clearedFlags[playerIndex] = 0;
                }
            }
        }
        mTimer = 4;
    }
    if (clearedFlags[0] == 0) {
        return;
    }
    if (clearedFlags[1] == 0) {
        return;
    }
    RemoveButtonsOfKind(47);
    EnterResultState();
}

void MultiPieceScene::EnterResultState() {
    mTimer = FRAMES_PER_SECOND;
    mHandlerFunc = &MultiPieceScene::AdvanceTimerThenShowResult;
}

void MultiPieceScene::AdvanceTimerThenShowResult() {
    static PlaneVector countPanelTarget(0x80000, 0x20000);
    if (ApproachTargetPairByDistance(&mCountPos, &countPanelTarget, 0x4000) == 0) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    s32 winnerIndex = -1;
    if (mPlayerPieces[0].mPiecesRemaining < mPlayerPieces[1].mPiecesRemaining) {
        winnerIndex = 0;
    } else if (mPlayerPieces[1].mPiecesRemaining < mPlayerPieces[0].mPiecesRemaining) {
        winnerIndex = 1;
    }
    if (winnerIndex == -1) {
        StartLiveSceneState(12);
    } else if (winnerIndex == gOwnParticipantIndex) {
        mDealer.StartWin();
        StartLiveSceneState(9);
    } else {
        mDealer.StartFail();
        StartLiveSceneState(11);
    }
    EnterNopState();
}

void MultiPieceScene::EnterNopState() {
    mHandlerFunc = &MultiPieceScene::NopHandler;
}

void MultiPieceScene::NopHandler() {}

s32 MultiPieceScene::AdvanceOnExecute() {
    (this->*mHandlerFunc)();
    mDealer.AdvanceHandlerLightsAndPathModel();
    for (s32 playerIndex = 0; playerIndex < 2; playerIndex++) {
        mPlayerPieces[playerIndex].AdvancePieces();
    }
    return 1;
}

s32 MultiPieceScene::DrawObject() {
    mCamera.ResetView();
    if (IsValueBetweenInclusive(mCountdownSecondsRemaining, 1, 3) != 0) {
        DrawFourDigitNumberWithMatrix(128, 96, mCountdownSecondsRemaining, 1, -1, 2048, 0, 60);
    }
    DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[3], 24, 16, NULL);
    DrawNumberByDivision(24, 32, mSecondsRemaining, 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X, 0);
    DrawEntriesAndPiecesToStart();
    for (s32 flyingPlayerIndex = 0; flyingPlayerIndex < 2; flyingPlayerIndex++) {
        mPlayerPieces[flyingPlayerIndex].DrawFlyingPieces();
    }
    for (s32 visiblePlayerIndex = 0; visiblePlayerIndex < 2; visiblePlayerIndex++) {
        mPlayerPieces[visiblePlayerIndex].DrawVisiblePieces();
    }
    DrawCountPanels();
    mDealer.DrawModelsWithLights();
    return 1;
}

void MultiPieceScene::DrawCountPanels() {
    if ((gMainDispcntFlags & 8) == 0) {
        return;
    }
    for (s32 playerIndex = 0; playerIndex < 2; playerIndex++) {
        s32 panelHorizontal = (s16) (mCountPos.mX >> 12);
        s32 panelVertical = (s16) (mCountPos.mY >> 12);
        if (playerIndex == gOwnParticipantIndex) {
            DrawEntriesOnLower(gImageEntryLists.mFirstFrameEntries, panelHorizontal, panelVertical, -1, -1);
        } else {
            panelVertical = (s16) (192 - panelVertical);
            DrawEntriesOnUpper(gImageEntryLists.mFirstFrameEntries, panelHorizontal, panelVertical, -1, -1);
        }
    }
}

void MultiPieceScene::DrawEntriesAndPiecesToStart() {
    s16 entryHorizontal;
    s32 playerIndex;
    s16 entryVertical;
    s32 panelVerticalFixed;
    s32 panelHorizontalFixed;
    s32 piecesToStart;
    if ((gMainDispcntFlags & 8) == 0) {
        return;
    }
    for (playerIndex = 0; playerIndex < 2; playerIndex++) {
        piecesToStart = mPlayerPieces[playerIndex].mPiecesToStartRemaining;
        panelHorizontalFixed = mCountPos.mX;
        panelVerticalFixed = mCountPos.mY;
        entryHorizontal = panelHorizontalFixed >> 12;
        entryVertical = panelVerticalFixed >> 12;
        if (playerIndex == gOwnParticipantIndex) {
            DrawEntryByIndex(playerIndex, entryHorizontal, entryVertical - 24, 0, -1);
            DrawNumberByDivision(entryHorizontal, entryVertical, piecesToStart, 0, -1, NUMBER_ALIGNMENT_CENTERED_ON_X,
                                 60);
        } else {
            entryVertical = 192 - entryVertical;
            DrawEntryByIndex(playerIndex, entryHorizontal, entryVertical - 24, 1, -1);
            DrawNumberByDivision(entryHorizontal, entryVertical, piecesToStart, 1, -1, NUMBER_ALIGNMENT_CENTERED_ON_X,
                                 60);
        }
    }
}

void MultiPiece::InitWithSlotIndex(s32 slotIndex) {
    mSlotIndex = slotIndex;
    if (slotIndex >= MULTI_PIECE_SLOT_COUNT) {
        mTimer = 1;
    } else {
        mTimer = slotIndex % 5 * 2 + 1;
    }
    mImageIndexFixed = 0;
    if (mPlayerPieces->mPlayerIndex == gOwnParticipantIndex) {
        mIsOpponent = 0;
    } else {
        mIsOpponent = 1;
    }
    mIsShown = 1;
    mSpeedPerCall.mX = 0;
    mSpeedPerCall.mY = 0;
    mState = MULTI_PIECE_STATE_TIMER_THEN_MOVE;
    mNextPiece = NULL;
    mPrevPiece = mNextPiece;
}

void MultiPiece::StartMoveToSlot(s32 slotIndex) {
    if (slotIndex >= MULTI_PIECE_SLOT_COUNT) {
        return;
    }
    if (mSlotIndex >= MULTI_PIECE_SLOT_COUNT) {
        if (mIsOpponent == 0) {
            mPos.mX = 884736;
            mPos.mY = 294912;
        } else {
            mPos.mX = 32768;
            mPos.mY = 294912;
        }
        mPlayerPieces->mLastVisiblePiece = this;
        mState = MULTI_PIECE_STATE_MOVE_FROM_OUTSIDE;
    } else if (mState == MULTI_PIECE_STATE_TIMER_THEN_MOVE) {
        if (mIsOpponent == 0) {
            mPos.mX = 884736;
            mPos.mY = 294912;
        } else {
            mPos.mX = 32768;
            mPos.mY = 294912;
        }
        mState = MULTI_PIECE_STATE_MOVE_TO_SLOT;
        mPlayerPieces->mMovingPieceCount++;
    } else {
        mState = MULTI_PIECE_STATE_MOVE_TO_SLOT;
        mPlayerPieces->mMovingPieceCount++;
    }
    mTargetPos.mX = (slotIndex % 5 * 32 + 48) << 12;
    mTargetPos.mY = (slotIndex / 5 * 48) << 12;
    mSlotIndex = slotIndex;
    {
        PlaneVector stepSizes = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall.mX = stepSizes.mX;
        mSpeedPerCall.mY = stepSizes.mY;
    }
    mSpeedPerCall.MultiplyInPlace(292);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    if (mSpeedPerCall.mY < 0) {
        mSpeedPerCall.mY = -mSpeedPerCall.mY;
    }
}

void MultiPiece::StartFlyToReserve(PlayerPieces *receivingPlayerPieces, s32 timer) {
    mTimer = timer;
    mTargetPos.mX = 884736;
    mTargetPos.mY = 294912;
    s32 receivingPlayerIndex = receivingPlayerPieces->mPlayerIndex;
    if (mIsOpponent != 0) {
        mPos.mX = 950272 - mPos.mX;
        mPos.mY = 688128 - mPos.mY;
        mPos.mY -= (GetScreenGap() + 192) << 12;
    }
    if (receivingPlayerIndex != gOwnParticipantIndex) {
        mTargetPos.mY -= (GetScreenGap() + 192) << 12;
    }
    {
        PlaneVector stepSizes = ComputePairDifference(&mTargetPos, &mPos.mX);
        mSpeedPerCall.mX = stepSizes.mX;
        mSpeedPerCall.mY = stepSizes.mY;
    }
    mSpeedPerCall.MultiplyInPlace(4096 / timer);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    if (mSpeedPerCall.mY < 0) {
        mSpeedPerCall.mY = -mSpeedPerCall.mY;
    }
    mPrevPiece = NULL;
    mNextPiece = NULL;
    mState = MULTI_PIECE_STATE_FLY_TO_RESERVE;
    receivingPlayerPieces->AddFlyingPiece(this);
}

BOOL MultiPiece::IsAdjacentWithSameKind(MultiPiece *otherPiece) {
    if (otherPiece->mKind == mKind) {
        s32 columnDifference = mSlotIndex % 5 - otherPiece->mSlotIndex % 5;
        s32 rowDifference = mSlotIndex / 5 - otherPiece->mSlotIndex / 5;
        if (columnDifference < 0) {
            columnDifference = -columnDifference;
        }
        if (columnDifference < 2) {
            if (rowDifference < 0) {
                rowDifference = -rowDifference;
            }
            if (rowDifference < 2) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL MultiPiece::IsTouchedWhenReady() {
    if (mPlayerPieces->mIsEnded != 0) {
        return FALSE;
    }
    if (mPlayerPieces->mHasMatchingPair == 0) {
        return FALSE;
    }
    s32 playerIndex = mPlayerPieces->mPlayerIndex;
    if (mPlayerPieces->IsAnyPieceBusy() == 0) {
        BOOL isPointerDown;
        if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0) {
            isPointerDown = TRUE;
        } else {
            isPointerDown = FALSE;
        }
        if (isPointerDown != 0) {
            s32 penOffsetHorizontal = gTouchRecords[playerIndex].mX - (mPos.mX >> 12);
            s32 penOffsetVertical = gTouchRecords[playerIndex].mY - (mPos.mY >> 12);
            if (penOffsetHorizontal > 7 && penOffsetHorizontal < 40 && penOffsetVertical > 0 &&
                penOffsetVertical < 49) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void MultiPiece::RemovePieceFromList() {
    if (mPlayerPieces->mFirstPiece == this) {
        mPlayerPieces->mFirstPiece = mNextPiece;
    }
    if (mPlayerPieces->mLastVisiblePiece == this) {
        mPlayerPieces->mLastVisiblePiece = mPrevPiece;
    }
    if (mPlayerPieces->mFirstReservePiece == this) {
        mPlayerPieces->mFirstReservePiece = mNextPiece;
    }
    if (mPlayerPieces->mFirstFlyingPiece == this) {
        mPlayerPieces->mFirstFlyingPiece = mNextPiece;
    }
    if (mPlayerPieces->mLastFlyingPiece == this) {
        mPlayerPieces->mLastFlyingPiece = mPrevPiece;
    }
    if (mPrevPiece != NULL) {
        mPrevPiece->mNextPiece = mNextPiece;
    }
    if (mNextPiece != NULL) {
        mNextPiece->mPrevPiece = mPrevPiece;
    }
    mNextPiece = NULL;
    mPrevPiece = mNextPiece;
}

void MultiPiece::LinkNextPiece(MultiPiece *nextPiece) {
    mNextPiece = nextPiece;
    nextPiece->mPrevPiece = this;
    if (mPlayerPieces->mLastVisiblePiece == this) {
        mPlayerPieces->mLastVisiblePiece = nextPiece;
    }
    if (mPlayerPieces->mLastFlyingPiece == this) {
        mPlayerPieces->mLastFlyingPiece = nextPiece;
    }
    MultiPiece *lastPiece = nextPiece;
    MultiPiece *followingPiece = nextPiece->mNextPiece;
    while (followingPiece != NULL) {
        lastPiece = followingPiece;
        followingPiece = followingPiece->mNextPiece;
    }
    lastPiece->mNextPiece = NULL;
}

void MultiPiece::AdvanceStateAtSlot(s32 slotIndex) {
    switch (mState) {
        case MULTI_PIECE_STATE_TIMER_THEN_MOVE:
            mTimer--;
            if (mTimer != 0) {
                return;
            }
            mPlayerPieces->mPiecesToStartRemaining--;
            StartMoveToSlot(slotIndex);
            break;
        case MULTI_PIECE_STATE_IN_SLOT:
            if (mSlotIndex != slotIndex) {
                StartMoveToSlot(slotIndex);
                return;
            }
            if (IsTouchedWhenReady() == 0) {
                return;
            }
            {
                PlayerPieces *ownerWhenTouched = mPlayerPieces;
                if (ownerWhenTouched->mFirstTouchedPiece == NULL) {
                    ownerWhenTouched->mFirstTouchedPiece = this;
                    mState = MULTI_PIECE_STATE_TOUCHED;
                    StartSound2(NCS_SE_MGM_C_TOUCH);
                } else if (IsAdjacentWithSameKind(ownerWhenTouched->mFirstTouchedPiece) != 0) {
                    mPlayerPieces->mSecondTouchedPiece = this;
                    mPlayerPieces->mPairRemoveTimer = 16;
                    mState = MULTI_PIECE_STATE_TOUCHED;
                    StartSound2(NCS_SE_MGM_C_SOROU);
                } else {
                    StartSound(NCS_SE_SYS_BUZZER);
                    mPlayerPieces->mFirstTouchedPiece->mState = MULTI_PIECE_STATE_IN_SLOT;
                    mPlayerPieces->mFirstTouchedPiece = NULL;
                }
            }
            break;
        case MULTI_PIECE_STATE_TOUCHED:
            if (IsTouchedWhenReady() != 0) {
                mState = MULTI_PIECE_STATE_IN_SLOT;
                PlayerPieces *ownerWhenTouchedAgain = mPlayerPieces;
                if (ownerWhenTouchedAgain->mFirstTouchedPiece != this) {
                    return;
                }
                if (ownerWhenTouchedAgain->mSecondTouchedPiece != NULL) {
                    return;
                }
                StartSound2(NCS_SE_MGM_C_CANCEL);
                mPlayerPieces->mFirstTouchedPiece = NULL;
            } else {
                PlayerPieces *ownerWhenNotTouched = mPlayerPieces;
                if (ownerWhenNotTouched->mSecondTouchedPiece != NULL) {
                    return;
                }
                if (ownerWhenNotTouched->mIsEnded != 0) {
                    mState = MULTI_PIECE_STATE_IN_SLOT;
                }
            }
            break;
        case MULTI_PIECE_STATE_MOVE_FROM_OUTSIDE:
        case MULTI_PIECE_STATE_MOVE_TO_SLOT:
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
            ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
            ApproachTargetValue(&mImageIndexFixed, 0x4000, 0x300);
            if (mPos.ComputeDistanceTo(&mTargetPos.mX) != 0) {
                return;
            }
            if (mImageIndexFixed != 0x4000) {
                return;
            }
            mState = MULTI_PIECE_STATE_IN_SLOT;
            {
                PlayerPieces *ownerWhenArrived = mPlayerPieces;
                if (ownerWhenArrived->mMovingPieceCount > 0) {
                    ownerWhenArrived->mMovingPieceCount--;
                }
            }
            mSpeedPerCall.mX = 0;
            mSpeedPerCall.mY = 0;
            break;
        case MULTI_PIECE_STATE_APPROACH_NEGATIVE_X:
            if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
                ApproachTargetValue(&mPos.mX, -196608, 65536);
            }
            break;
        case MULTI_PIECE_STATE_FLY_TO_RESERVE:
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
            ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
            ApproachTargetValue(&mImageIndexFixed, 0, 0x300);
            if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
                return;
            }
            if (mImageIndexFixed != 0) {
                return;
            }
            mState = MULTI_PIECE_STATE_IN_SLOT;
            mSpeedPerCall.mX = 0;
            mSpeedPerCall.mY = 0;
            RemovePieceFromList();
            mPlayerPieces->AddPieceToReserve(this);
            break;
    }
}

void MultiPiece::DrawIfShown() {
    if (mIsShown == 0) {
        return;
    }
    s32 state = mState;
    if (state == 0) {
        return;
    }
    if (state == 3) {
        if ((gElapsedFrames & 8) != 0) {
            return;
        }
    }
    s32 drawHorizontal = (mPos.mX >> 12) + 16;
    s32 drawVertical = (mPos.mY >> 12) + 24;
    s32 tableIndex = (mKind + 1) * 5;
    tableIndex += mImageIndexFixed >> 12;
    OamSourceEntry *image;
    if (mIsOpponent != 0) {
        image = gMultiPieceImages[gMultiPieceImageIndices[tableIndex] + 19];
    } else {
        image = gMultiPieceImages[gMultiPieceImageIndices[tableIndex]];
    }
    if (state == 6) {
        DrawEntriesOnBoth(image, drawHorizontal, drawVertical, -1, -1);
        return;
    }
    if (mPlayerPieces->mPlayerIndex == gOwnParticipantIndex) {
        DrawEntriesOnLower(image, drawHorizontal, drawVertical, -1, -1);
        return;
    }
    DrawEntriesOnUpper(image, 256 - drawHorizontal, 192 - drawVertical, -1, -1);
}

BOOL PlayerPieces::IsAnyPieceBusy() {
    s32 laidOutCount = (s16) (mActivePieceCountFixed >> 12);
    s32 limit = (s16) mPiecesRemaining;
    s32 result = 1;
    if (limit > 20) {
        limit = 20;
    }
    if (laidOutCount == limit) {
        if (mMovingPieceCount == 0) {
            if (mFirstTouchedPiece == NULL || mSecondTouchedPiece == NULL) {
                result = 0;
            }
        }
    }
    return result;
}

BOOL PlayerPieces::IsEveryPieceReady() {
    s32 laidOutCount = (s16) (mActivePieceCountFixed >> 12);
    s32 limit = (s16) mPiecesRemaining;
    s32 isReady = 0;
    if (limit > 20) {
        limit = 20;
    }
    if (laidOutCount == limit) {
        if (mMovingPieceCount == 0) {
            if (mFirstTouchedPiece == NULL || mSecondTouchedPiece == NULL) {
                isReady = 1;
            }
        }
    }
    return isReady;
}

BOOL PlayerPieces::DoesAnyPiecePairMatch() {
    for (MultiPiece *firstPiece = mFirstPiece; firstPiece != NULL && firstPiece->mSlotIndex < MULTI_PIECE_SLOT_COUNT;
         firstPiece = firstPiece->mNextPiece) {
        for (MultiPiece *secondPiece = firstPiece->mNextPiece;
             secondPiece != NULL && secondPiece->mSlotIndex < MULTI_PIECE_SLOT_COUNT;
             secondPiece = secondPiece->mNextPiece) {
            if (firstPiece->IsAdjacentWithSameKind(secondPiece) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void PlayerPieces::InitPiecesWithKindsOf(MultiPiece *sourcePieces, MultiPiece *pieces) {
    mIsEnded = 0;
    gMultiPiecesPerKind = 6;
    gMultiKindCount = 5;
    mPiecesToStartRemaining = 30;
    mPiecesRemaining = mPiecesToStartRemaining;
    for (s16 i = 0; i < 8; i++) {
        if (i < gMultiKindCount) {
            mKindCountsRemaining[i] = gMultiPiecesPerKind;
        } else {
            mKindCountsRemaining[i] = 0;
        }
    }
    for (s16 i = 0; i < 80; i++) {
        pieces[i].mPlayerPieces = this;
        pieces[i].InitWithSlotIndex(i);
    }
    mFirstTouchedPiece = NULL;
    mSecondTouchedPiece = NULL;
    mPairRemoveTimer = 0;
    mMovingPieceCount = 0;
    mActivePieceCountFixed = 0;
    mFirstPiece = pieces;
    mLastVisiblePiece = pieces;
    for (s16 i = 0; i < 20; i++) {
        u8 kind = sourcePieces[i].mKind;
        pieces[i].mKind = kind;
        mKindCountsRemaining[kind]--;
    }
    for (s16 i = 0; i < 19; i++) {
        pieces[i].LinkNextPiece(&pieces[i + 1]);
    }
    if (mPiecesRemaining > 20) {
        mFirstReservePiece = &pieces[20];
    } else {
        mFirstReservePiece = NULL;
    }
    mFirstFlyingPiece = NULL;
    for (s16 i = 20; i < mPiecesRemaining - 1; i++) {
        pieces[i].LinkNextPiece(&pieces[i + 1]);
    }
}

void PlayerPieces::InitPiecesUntilPairExists(MultiPiece *pieces) {
    mIsEnded = 0;
    gMultiPiecesPerKind = 6;
    gMultiKindCount = 5;
    mPiecesToStartRemaining = 30;
    mPiecesRemaining = mPiecesToStartRemaining;
    s16 firstReserveSlot = 20;
    do {
        for (s16 i = 0; i < 8; i++) {
            if (i < gMultiKindCount) {
                mKindCountsRemaining[i] = gMultiPiecesPerKind;
            } else {
                mKindCountsRemaining[i] = 0;
            }
        }
        for (s16 i = 0; i < 80; i++) {
            pieces[i].mPlayerPieces = this;
            pieces[i].InitWithSlotIndex(i);
        }
        mFirstTouchedPiece = NULL;
        mSecondTouchedPiece = NULL;
        mPairRemoveTimer = 0;
        mMovingPieceCount = 0;
        mActivePieceCountFixed = 0;
        mFirstPiece = pieces;
        mLastVisiblePiece = pieces;
        for (s16 i = 0; i < 20; i++) {
            pieces[i].mKind = ComputeWeightedKindAndLowerCount();
        }
        for (s16 i = 0; i < 19; i++) {
            pieces[i].LinkNextPiece(&pieces[i + 1]);
        }
        if (mPiecesRemaining > 20) {
            mFirstReservePiece = &pieces[20];
        } else {
            mFirstReservePiece = NULL;
        }
        mFirstFlyingPiece = NULL;
        for (s16 i = firstReserveSlot; i < mPiecesRemaining - 1; i++) {
            pieces[i].LinkNextPiece(&pieces[i + 1]);
        }
    } while (DoesAnyPiecePairMatch() == 0);
}

u8 PlayerPieces::ComputeWeightedKindAndLowerCount() {
    u8 kind = 0;
    s32 countTotal = 0;
    for (s32 i = 0; i < 8; i++) {
        countTotal += mKindCountsRemaining[i];
    }
    s32 randomValue = (AdvanceRandomAndSetCaller() & 0x7fffffff) >> 19;
    s32 remainingRange = countTotal * randomValue >> 12;
    for (s32 i = 0; i < 8; i++) {
        remainingRange -= mKindCountsRemaining[i];
        if (remainingRange < 0) {
            kind = i;
            mKindCountsRemaining[i]--;
            break;
        }
    }
    return kind;
}

void PlayerPieces::AddFlyingPiece(MultiPiece *piece) {
    piece->mPlayerPieces = this;
    if (mFirstFlyingPiece == NULL) {
        mFirstFlyingPiece = piece;
        mLastFlyingPiece = piece;
        return;
    }
    mLastFlyingPiece->LinkNextPiece(piece);
}

void PlayerPieces::AddPieceToReserve(MultiPiece *piece) {
    mKindCountsRemaining[piece->mKind]++;
    mPiecesRemaining++;
    mPiecesToStartRemaining++;
    piece->InitWithSlotIndex(21);
    piece->mPlayerPieces = this;
    if (mFirstReservePiece == NULL) {
        mFirstReservePiece = piece;
        return;
    }
    MultiPiece *lastReservePiece = mFirstReservePiece;
    while (lastReservePiece->mNextPiece != NULL) {
        lastReservePiece = lastReservePiece->mNextPiece;
    }
    lastReservePiece->LinkNextPiece(piece);
}

void PlayerPieces::AddReservePiecesToBoard() {
    MultiPiece *reservePiece;
    reservePiece = mFirstReservePiece;
    if (reservePiece == NULL) {
        return;
    }
    MultiPiece *lastPiece = mLastVisiblePiece;
    s32 lastSlotIndex;
    if (lastPiece == NULL) {
        reservePiece = mFirstReservePiece;
        lastSlotIndex = 0;
        reservePiece->RemovePieceFromList();
        mFirstPiece = reservePiece;
        mLastVisiblePiece = mFirstPiece;
        lastPiece = mLastVisiblePiece;
        reservePiece->mKind = ComputeWeightedKindAndLowerCount();
    } else {
        lastSlotIndex = lastPiece->mSlotIndex;
    }
    s32 piecesToAdd = 20 - (lastSlotIndex + 1);
    s32 hasAddedPiece = 0;
    if (piecesToAdd != 0) {
        s32 addedValue = 1;
        MultiPiece *addedPiece;
        do {
            addedPiece = mFirstReservePiece;
            if (addedPiece == NULL) {
                break;
            }
            hasAddedPiece = addedValue;
            addedPiece->RemovePieceFromList();
            addedPiece->mKind = ComputeWeightedKindAndLowerCount();
            lastPiece->LinkNextPiece(addedPiece);
            lastPiece = addedPiece;
            piecesToAdd--;
        } while (piecesToAdd != 0);
    }
    if (hasAddedPiece == 0) {
        return;
    }
    StartSound(NCS_SE_MGM_C_KUBARU);
}

void PlayerPieces::AdvancePieces() {
    MultiPiece *piece = mFirstPiece;
    if (mFirstTouchedPiece != NULL && mSecondTouchedPiece != NULL) {
        mPairRemoveTimer--;
        if (mPairRemoveTimer == 0) {
            if (mFirstTouchedPiece->mSlotIndex > mSecondTouchedPiece->mSlotIndex) {
                mActivePieceCountFixed = mSecondTouchedPiece->mSlotIndex << 12;
            } else {
                mActivePieceCountFixed = mFirstTouchedPiece->mSlotIndex << 12;
            }
            mFirstTouchedPiece->RemovePieceFromList();
            mFirstTouchedPiece->StartFlyToReserve(mOtherPlayerPieces, 24);
            mSecondTouchedPiece->RemovePieceFromList();
            mSecondTouchedPiece->StartFlyToReserve(mOtherPlayerPieces, 24);
            mSecondTouchedPiece = NULL;
            mFirstTouchedPiece = mSecondTouchedPiece;
            ApproachTargetValue(&mPiecesRemaining, 0, 2);
        }
        for (s16 i = 0; i < (mActivePieceCountFixed >> 12); i++, piece = piece->mNextPiece) {
            if (piece == NULL) {
                break;
            }
            if (piece->mState == MULTI_PIECE_STATE_MOVE_FROM_OUTSIDE) {
                piece->AdvanceStateAtSlot(i);
            }
        }
    } else {
        s32 pieceLimit = (s16) mPiecesRemaining;
        if (pieceLimit > 20) {
            pieceLimit = 20;
        }
        ApproachTargetValue(&mActivePieceCountFixed, pieceLimit << 12, mActivePieceCountPerCall);
        for (s16 i = 0; i < (mActivePieceCountFixed >> 12); i++, piece = piece->mNextPiece) {
            if (piece == NULL) {
                break;
            }
            piece->AdvanceStateAtSlot(i);
        }
    }
    piece = mFirstFlyingPiece;
    s16 flyingSlotIndex = 21;
    for (; piece != NULL; piece = piece->mNextPiece) {
        piece->AdvanceStateAtSlot(flyingSlotIndex);
    }
}

void PlayerPieces::DrawVisiblePieces() {
    MultiPiece *piece = mLastVisiblePiece;
    for (s32 i = 0; i < 20; i++, piece = piece->mPrevPiece) {
        if (piece == NULL) {
            break;
        }
        if (piece->mSpeedPerCall.mY > 0) {
            piece->DrawIfShown();
        }
    }
    piece = mLastVisiblePiece;
    for (s32 i = 0; i < 20; i++, piece = piece->mPrevPiece) {
        if (piece == NULL) {
            break;
        }
        if (piece->mSpeedPerCall.mY == 0) {
            piece->DrawIfShown();
        }
    }
}

void PlayerPieces::DrawFlyingPieces() {
    MultiPiece *piece = mLastFlyingPiece;
    while (piece != NULL) {
        piece->DrawIfShown();
        piece = piece->mPrevPiece;
    }
}

BOOL PlayerPieces::RemoveLastVisiblePieceUnlessEmpty() {
    MultiPiece *lastPiece = mLastVisiblePiece;
    if (lastPiece == NULL) {
        return TRUE;
    }
    lastPiece->RemovePieceFromList();
    ApproachTargetValue(&mPiecesRemaining, 0, 1);
    lastPiece->StartFlyToReserve(this, 16);
    StartSound(NCS_SE_MGM_C_KUBARU);
    return FALSE;
}

MultiPiece::~MultiPiece() {}
