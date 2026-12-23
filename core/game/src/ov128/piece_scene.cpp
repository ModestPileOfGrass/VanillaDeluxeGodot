#include "ov128/piece_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/grid_scene.h"
#include "types.h"
#include "ov128/digit_glyph_entries.h"
#include "ov128/attempts_remaining_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"
#include "ov128/shot_scene_catchers.h"
#include "ov128/common.h"
#include "ov128/shot_scene.h"
#include "autoload_2/sine_table.h"
#include "ov128/thrown_shot_piece_frame_entries.h"
#include "ov128/shot_scene_target_oam_entries.h"
#include "ov128/shot_scene_burst_image_entries.h"
#include "ov128/shot_scene_shot_oam_entries.h"
#include "ov128/shot_scene_catcher_oam_entries.h"
#include "main/common.h"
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
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "ov128/value_table_scene_state_machine.h"
#include "ov128/amount_slot.h"
#include "registers.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "timing.h"

s32 gPiecesRemaining = 0x50;

static inline s32 GetTouchRecordYForThrownShot(s32 k) {
    return gTouchRecords[k].mY;
}

static inline s32 GetTouchRecordYForShot(s32 recordIndex) {
    return gTouchRecords[recordIndex].mY;
}

static inline BOOL IsTouchDownAndChanged(s32 recordIndex) {
    if (gTouchRecords[recordIndex].mDown != 0) {
        if (gTouchRecords[recordIndex].mDownChanged != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsTouchJustPressed(u8 recordIndex) {
    BOOL isPressed = FALSE;
    if (gTouchRecords[recordIndex].mDown != 0) {
        isPressed = gTouchRecords[recordIndex].mDownChanged != 0;
    }
    return isPressed;
}

static inline void RemovePieceFromList(Piece *piece) {
    if (gFirstPiece == piece) {
        gFirstPiece = piece->mNextPiece;
    }
    if (gLastVisiblePiece == piece) {
        gLastVisiblePiece = piece->mPrevPiece;
    }
    if (piece->mPrevPiece != NULL) {
        piece->mPrevPiece->mNextPiece = piece->mNextPiece;
    }
    if (piece->mNextPiece != NULL) {
        piece->mNextPiece->mPrevPiece = piece->mPrevPiece;
    }
    piece->mNextPiece = NULL;
    piece->mPrevPiece = piece->mNextPiece;
}

Piece::Piece() : mPrevPiece(NULL), mNextPiece(NULL) {}

Process *CreatePieceScene(void) {
    return new PieceScene();
}

s32 gWinAmount = 5;
s32 gKindCount;
u16 gPieceImageIndices[46] = {0,  0, 0, 0, 0, 0,  1,  2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2, 8, 7, 0,  1,  2,
                              10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0, 1, 2, 16, 15, 0, 1, 2, 18, 17, 0};
s32 gKindCountsRemaining[8] = {10, 10, 10, 10, 10, 10, 10, 10};
s32 gPieceSceneArchiveSlots[3] = {13, 18, 47};
s32 gMovingPieceCount;
Piece *gFirstPiece;
s32 gPiecesPerKind;
s16 gPairRemoveTimer;
Piece *gFirstTouchedPiece;
Piece *gSecondTouchedPiece;
Piece *gLastVisiblePiece;
KindTableRecord gPieceSceneRecord = {{CreatePieceScene, 351, 351}, 2, 6, gPieceSceneArchiveSlots};
s32 gPiecesToStartRemaining = 0x50;
s32 gActivePieceCountFixed = 0x14000;
OamSourceEntry *gPieceImages[19] = {
    gImageEntryLists.mFirstFrameEntries, gImageEntryLists.mSecondFrameEntries, gImageEntryLists.mThirdFrameEntries,
    gImageEntryLists.mImageEntryLists[8],   gImageEntryLists.mImageEntryLists[9],    gImageEntryLists.mImageEntryLists[10],
    gImageEntryLists.mImageEntryLists[11],  gImageEntryLists.mImageEntryLists[0],    gImageEntryLists.mImageEntryLists[1],
    gImageEntryLists.mImageEntryLists[2],   gImageEntryLists.mImageEntryLists[3],    gImageEntryLists.mImageEntryLists[6],
    gImageEntryLists.mImageEntryLists[7],   gImageEntryLists.mImageEntryLists[4],    gImageEntryLists.mImageEntryLists[5],
    gImageEntryLists.mImageEntryLists[12],  gImageEntryLists.mImageEntryLists[13],   gImageEntryLists.mImageEntryLists[14],
    gImageEntryLists.mImageEntryLists[15]};
s32 gPairMatchFound = 1;

s32 PieceScene::TryInitOnCreate() {
    void *graphicsFile;
    void *paletteFile;
    s32 tallyCount;
    SetScreenGap(32);
    LoadSubBg3();
    graphicsFile = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_CARD_NCG_BIN);
    paletteFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_NCL_BIN);
    UncompressToHalfwords(graphicsFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(paletteFile, 0, 256);
    FreeBlockIfNotNull(graphicsFile);
    FreeBlockIfNotNull(paletteFile);
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~3;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return 0;
    }
    SetKindPositions();
    mTargetAmount = GetTableFirstOrDefaultIfLive();
    mShownAmount = mTargetAmount;
    tallyCount = GetTableSecondIfLive();
    if (gLiveObject != NULL) {
        gLiveObject->mTallyCount = tallyCount;
    }
    ResetForStartCode(-1);
    mTimer = 0;
    return 1;
}

void PieceScene::ResetForStartCode(s32 startCode) {
    InitPiecesUntilPairExists(mPieces);
    gPairMatchFound = 0;
    mDealSequenceCount = 0;
    mDealer.mUnk_2ea = 1;
    mDealer.StartShuffleThenDeal(4, 4, &mDealSequenceCount);
    mDealer.mMode = DEALER_MODE_READY_WAIT;
    mTimer = 0;
    mState = PIECE_SCENE_STATE_ENABLE_ENTRY;
    ResetSlots();
    gSignedNumberEnabled = 1;
}

BOOL PieceScene::TryAllowSceneFinish(s32 callerState) {
    Piece *piece;
    s32 stepIndex;
    s32 targetAmount;
    s32 stepsBack;
    switch (mState) {
        case PIECE_SCENE_STATE_REMOVE_BUTTONS:
            RemoveButtonsOfKind(47);
            mState++;
            break;
        case PIECE_SCENE_STATE_START_AMOUNT_CHANGE:
            if (mDealer.IsReady() != 0) {
                if (gPiecesRemaining != 0) {
                    StartRemoveFromFront(gPiecesRemaining);
                    mTimer = -1;
                } else {
                    StartAddGridToAmount(gWinAmount);
                }
                mDealSequenceCount = 0;
                mState++;
            }
            break;
        case PIECE_SCENE_STATE_HIDE_PIECES_ON_TIMER:
            if (gFirstPiece != NULL && gFirstPiece->mIsShown != 0) {
                if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
                    mTimer = 16;
                    stepsBack = mDealSequenceCount;
                    piece = gLastVisiblePiece;
                    stepIndex = 0;
                    while (stepIndex < stepsBack) {
                        if (piece == NULL) {
                            break;
                        }
                        stepIndex++;
                        piece = piece->mPrevPiece;
                    }
                    if (piece != NULL) {
                        piece->mIsShown = 0;
                    }
                    mDealSequenceCount++;
                }
            } else if ((u16) gStatus <= 1) {
                mState++;
            }
            break;
        case PIECE_SCENE_STATE_MOVE_PIECES_OFF_LEFT:
            targetAmount = gLiveObject != NULL ? gLiveObject->mTargetAmount : 0;
            if (targetAmount != 0) {
                return TRUE;
            }
            StartAllPiecesMoveOffLeft();
            mTimer = FRAMES_PER_SECOND / 2;
            mState++;
            break;
        case PIECE_SCENE_STATE_TIMER_THEN_FINISH:
            if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
                return TRUE;
            }
            break;
    }
    return FALSE;
}

s32 PieceScene::AdvanceOnExecute() {
    s32 activePieceCount;
    s32 targetActiveCount;
    ValueTableScene *liveObject;
    s32 piecesRemaining;
    s32 targetMinusRemaining;
    s32 targetAmount;
    s32 tallyCount;
    switch (mState) {
        case PIECE_SCENE_STATE_ENABLE_ENTRY:
            mState++;
            if (mBlinkCycles == 0) {
                mIsEntryEnabled = 1;
                mBlinkCycles = 1;
                mEntryBlinkFrames = 0;
            }

        case PIECE_SCENE_STATE_UNTIL_DEAL_NOT_BUSY:
            gActivePieceCountFixed = mDealSequenceCount * 5 << 12;
            if (mDealSequenceCount == 4) {
                if (IsAnyPieceBusy() == 0) {
                    mDealSequenceCount = 0;
                    mState++;
                }
            }
            break;

        case PIECE_SCENE_STATE_MATCH_PAIRS:
            if (IsEveryPieceReady() == 0) {
                if (gPairMatchFound == 1) {
                    gPairMatchFound = 0;
                }
                activePieceCount = gActivePieceCountFixed >> 12;
                if (gPiecesToStartRemaining != 0 && activePieceCount > 10 && activePieceCount <= 18 &&
                    mDealer.IsReady() != 0) {
                    mDealSequenceCount = 0;
                    mDealer.mUnk_2ea = 0;
                    mDealer.StartDealCycles(2, &mDealSequenceCount);
                    if (gPiecesToStartRemaining == 2) {
                        mDealer.mMode = DEALER_MODE_DEAL_END;
                    }
                } else {
                    targetActiveCount = mDealSequenceCount + 18;
                    if (activePieceCount >= targetActiveCount) {
                        BOOL bothTouched;
                        if (gFirstTouchedPiece != NULL && gSecondTouchedPiece != NULL) {
                            bothTouched = TRUE;
                        } else {
                            bothTouched = FALSE;
                        }
                        if (bothTouched == 0) {
                            gActivePieceCountFixed = targetActiveCount << 12;
                        }
                    }
                }
            } else if (gPairMatchFound == 0) {
                if (DoesAnyPiecePairMatch() != 0) {
                    gPairMatchFound = 1;
                } else {
                    if (gPiecesRemaining != 0) {
                        if (mDealer.mMode == DEALER_MODE_READY_WAIT) {
                            mDealer.mMode = DEALER_MODE_DEAL_END;
                        } else if (mDealer.IsReadyInWaitFilePose() != 0) {
                            liveObject = gLiveObject;
                            if (liveObject != NULL) {
                                if (liveObject->mTallyCount > 0) {
                                    liveObject->mTallyCount--;
                                }
                            }
                            mDealer.StartFail();
                            StartStateAndClearRevealIfLive(5);
                            piecesRemaining = gPiecesRemaining;
                            liveObject = gLiveObject;
                            targetMinusRemaining =
                                ((liveObject != NULL) ? (liveObject->mTargetAmount) : (0)) - piecesRemaining;
                            SetTableFirstTwoIfLive(targetMinusRemaining,
                                                   (liveObject != NULL) ? (liveObject->mTallyCount) : (0));
                            mIsEntryEnabled = 0;
                            mState++;
                        }
                    } else {
                        liveObject = gLiveObject;
                        if (liveObject != NULL) {
                            if (liveObject->mTallyCount < VALUE_TABLE_SCENE_TALLY_COUNT_MAX) {
                                liveObject->mTallyCount++;
                            }
                            if (liveObject->mTallyCount > liveObject->mHighestTallyCount) {
                                liveObject->mHighestTallyCount = liveObject->mTallyCount;
                            }
                        }
                        SetLatestValueAndBeatBestIfLive(mTallyCount);
                        mDealer.StartWin();
                        StartStateAndClearRevealIfLive(4);
                        liveObject = gLiveObject;
                        targetAmount = (liveObject != NULL) ? (liveObject->mTargetAmount) : (0);
                        tallyCount = (liveObject != NULL) ? (liveObject->mTallyCount) : (0);
                        SetTableFirstTwoIfLive(gWinAmount + targetAmount, tallyCount);
                        mIsEntryEnabled = 0;
                        mState++;
                    }
                    gPairMatchFound = 0;
                }
            }
            break;
    }

    AdvanceSlotsAndHandlerFunc();
    mDealer.AdvanceHandlerLightsAndPathModel();
    AdvancePiecesAndRemovePair();
    return 1;
}

s32 PieceScene::DrawObject() {
    Piece *firstPassPiece;
    s32 firstPassVisited;
    s32 secondPassVisited;
    Piece *secondPassPiece;
    mCamera.ResetView();
    DrawShownAmount(12, 12, 0);
    DrawSlotsAndSignedNumber();
    DrawTally(224, 20, 1);
    firstPassPiece = gLastVisiblePiece;
    firstPassVisited = 0;
    do {
        if (firstPassPiece == NULL) {
            break;
        }
        if (firstPassPiece->mSpeedPerCall.mY > 0) {
            firstPassPiece->DrawIfShown();
        }
        firstPassVisited++;
        firstPassPiece = firstPassPiece->mPrevPiece;
    } while (firstPassVisited < PIECE_SLOT_COUNT);
    secondPassPiece = gLastVisiblePiece;
    secondPassVisited = 0;
    do {
        if (secondPassPiece == NULL) {
            break;
        }
        if (secondPassPiece->mSpeedPerCall.mY == 0) {
            secondPassPiece->DrawIfShown();
        }
        secondPassVisited++;
        secondPassPiece = secondPassPiece->mPrevPiece;
    } while (secondPassVisited < PIECE_SLOT_COUNT);
    DrawPiecesToStartRemaining();
    mDealer.DrawModelsWithLights();
    return 1;
}

void PieceScene::DrawPiecesToStartRemaining() {
    if (gPiecesToStartRemaining == 0) {
        return;
    }
    DrawNumber(232, 40, gPiecesToStartRemaining, -1, -1, 0, 0);
    DrawEntriesOnLower(gPieceSceneOamEntry, 232, 24, -1, -1);
}

void Piece::InitWithSlotIndex(s32 slotIndex) {
    mSlotIndex = slotIndex;
    if (slotIndex >= PIECE_SLOT_COUNT) {
        mTimer = 1;
    } else {
        mTimer = slotIndex % 5 * 2 + 1;
    }
    mImageIndexFixed = 0;
    if (slotIndex == 19) {
        gLastVisiblePiece = this;
    }
    mIsShown = 1;
    mSpeedPerCall.mX = 0;
    mSpeedPerCall.mY = 0;
    mState = PIECE_STATE_TIMER_THEN_MOVE;
    mNextPiece = NULL;
    mPrevPiece = mNextPiece;
}

void Piece::StartMoveToSlot(s32 slotIndex) {
    if (slotIndex >= PIECE_SLOT_COUNT) {
        return;
    }
    if (mSlotIndex >= PIECE_SLOT_COUNT) {
        mPos.mX = (112 - ((gPiecesToStartRemaining >> 2) << 1)) << 12;
        mPos.mY = -0x30000;
        gLastVisiblePiece = this;
        mState = PIECE_STATE_MOVE_TO_SLOT_FROM_OUTSIDE;
    } else if (mState == PIECE_STATE_TIMER_THEN_MOVE) {
        mPos.mX = (112 - ((gPiecesToStartRemaining >> 2) << 1)) << 12;
        mPos.mY = -0x30000;
        mState = PIECE_STATE_MOVE_TO_SLOT;
        gMovingPieceCount++;
    } else {
        mState = PIECE_STATE_MOVE_TO_SLOT;
        gMovingPieceCount++;
    }
    mTargetPos.mX = ((slotIndex % 5 << 5) + 48) << 12;
    mTargetPos.mY = (slotIndex / 5 * 48) << 12;
    mSlotIndex = slotIndex;
    mSpeedPerCall = ComputePairDifference(&mTargetPos, &mPos.mX);
    mSpeedPerCall.MultiplyInPlace(0x124);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    if (mSpeedPerCall.mY < 0) {
        mSpeedPerCall.mY = -mSpeedPerCall.mY;
    }
}

void Piece::StartMoveOffLeft(s32 slotIndex) {
    mTimer = (4 - slotIndex % 5) << 1;
    mState = PIECE_STATE_MOVE_OFF_LEFT;
}

BOOL Piece::IsAdjacentWithSameKind(Piece *otherPiece) {
    s32 otherSlot;
    s32 slot;
    s32 columnDistance;
    s32 rowDistance;
    if (otherPiece->mKind == mKind) {
        otherSlot = otherPiece->mSlotIndex;
        slot = mSlotIndex;
        columnDistance = slot % 5 - otherSlot % 5;
        rowDistance = slot / 5 - otherSlot / 5;
        if (columnDistance < 0) {
            columnDistance = -columnDistance;
        }
        if (columnDistance < 2) {
            if (rowDistance < 0) {
                rowDistance = -rowDistance;
            }
            if (rowDistance < 2) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL Piece::IsTouchedWhenReady() {
    u8 touchRecordIndex;
    s32 touchOffsetX;
    s32 touchOffsetY;
    if (gPairMatchFound == 0) {
        return FALSE;
    }
    if (IsAnyPieceBusy() == 0) {
        touchRecordIndex = gTouchRecordIndex;
        if (IsTouchJustPressed(touchRecordIndex)) {
            touchOffsetX = gTouchRecords[touchRecordIndex].mX - (mPos.mX >> 12);
            touchOffsetY = gTouchRecords[touchRecordIndex].mY - (mPos.mY >> 12);
            if (touchOffsetX > 7 && touchOffsetX < 40 && touchOffsetY > 0 && touchOffsetY < 49) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void Piece::AdvanceStateAtSlot(s32 slotIndex) {
    switch (mState) {
        case PIECE_STATE_TIMER_THEN_MOVE:
            mTimer--;
            if (mTimer != 0) {
                return;
            }
            gPiecesToStartRemaining--;
            StartMoveToSlot(slotIndex);
            return;
        case PIECE_STATE_IN_SLOT:
            if (mSlotIndex != slotIndex) {
                StartMoveToSlot(slotIndex);
                return;
            }
            if (IsTouchedWhenReady() == 0) {
                return;
            }
            if (gFirstTouchedPiece == NULL) {
                gFirstTouchedPiece = this;
                mState = PIECE_STATE_TOUCHED;
                StartSound2(NCS_SE_MGM_C_TOUCH);
                return;
            }
            if (IsAdjacentWithSameKind(gFirstTouchedPiece) != 0) {
                gSecondTouchedPiece = this;
                gPairRemoveTimer = 32;
                mState = PIECE_STATE_TOUCHED;
                StartSound2(NCS_SE_MGM_C_SOROU);
                if (gAddDisabled == 0) {
                    gAddDisabled = 1;
                }
                return;
            }
            StartSound(NCS_SE_SYS_BUZZER);
            gFirstTouchedPiece->mState = PIECE_STATE_IN_SLOT;
            gFirstTouchedPiece = NULL;
            return;
        case PIECE_STATE_TOUCHED:
            if (IsTouchedWhenReady() == 0) {
                return;
            }
            mState = PIECE_STATE_IN_SLOT;
            if (gFirstTouchedPiece != this) {
                return;
            }
            if (gSecondTouchedPiece != NULL) {
                return;
            }
            StartSound2(NCS_SE_MGM_C_CANCEL);
            gFirstTouchedPiece = NULL;
            return;
        case PIECE_STATE_MOVE_TO_SLOT_FROM_OUTSIDE:
        case PIECE_STATE_MOVE_TO_SLOT:
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
            ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
            ApproachTargetValue(&mImageIndexFixed, 0x4000, 0x300);
            if (mPos.ComputeDistanceTo(&mTargetPos.mX) != 0) {
                return;
            }
            if (mImageIndexFixed != 0x4000) {
                return;
            }
            mState = PIECE_STATE_IN_SLOT;
            ApproachTargetValue(&gMovingPieceCount, 0, 1);
            mSpeedPerCall.mX = 0;
            mSpeedPerCall.mY = 0;
            return;
        case PIECE_STATE_MOVE_OFF_LEFT:
            if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
                return;
            }
            ApproachTargetValue(&mPos.mX, -0x30000, 0x10000);
            return;
    }
}

void Piece::DrawIfShown() {
    if (mIsShown == 0) {
        return;
    }
    if (mState == PIECE_STATE_TIMER_THEN_MOVE) {
        return;
    }
    if (mState == PIECE_STATE_TOUCHED) {
        if ((gElapsedFrames & 8) != 0) {
            return;
        }
        if (gFirstTouchedPiece != NULL && gSecondTouchedPiece != NULL) {
            if (gPairRemoveTimer < 8) {
                return;
            }
        }
    }
    DrawEntriesOnLower(gPieceImages[gPieceImageIndices[(mKind + 1) * 5 + (mImageIndexFixed >> 12)]],
                       (mPos.mX >> 12) + 24, (mPos.mY >> 12) + 24, -1, -1);
}

void InitPiecesUntilPairExists(Piece *pieces) {
    s32 tallyCount;
    s16 kindIndex;
    s16 slotIndex;
    s16 pieceIndex;
    Piece *initPiece;
    Piece *currentPiece;
    Piece *chainPiece;
    Piece *savedNextPiece;
    if (gLiveObject != NULL) {
        tallyCount = gLiveObject->mTallyCount;
    } else {
        tallyCount = 0;
    }
    if (tallyCount < 5) {
        gPiecesPerKind = 6;
        gKindCount = 6;
        gWinAmount = 5;
    } else if (tallyCount < 10) {
        gPiecesPerKind = 8;
        gKindCount = 7;
        gWinAmount = 8;
    } else {
        gPiecesPerKind = 10;
        gKindCount = 8;
        gWinAmount = 10;
    }
    gPiecesToStartRemaining = gKindCount * gPiecesPerKind;
    gPiecesRemaining = gPiecesToStartRemaining;
    do {
        for (kindIndex = 0; kindIndex < 8; kindIndex++) {
            if (kindIndex < gKindCount) {
                gKindCountsRemaining[kindIndex] = gPiecesPerKind;
            } else {
                gKindCountsRemaining[kindIndex] = 0;
            }
        }
        for (slotIndex = 0, initPiece = pieces; slotIndex < 80; slotIndex++) {
            initPiece->InitWithSlotIndex(slotIndex);
            if (slotIndex < gPiecesRemaining) {
                initPiece->mKind = ComputeWeightedKindAndLowerCount();
            }
            initPiece++;
        }
        gFirstTouchedPiece = NULL;
        gSecondTouchedPiece = NULL;
        gPairRemoveTimer = 0;
        gMovingPieceCount = 0;
        gActivePieceCountFixed = 0;
        gFirstPiece = pieces;
        for (pieceIndex = 0; pieceIndex < gPiecesRemaining - 1; pieceIndex++) {
            currentPiece = &pieces[pieceIndex];
            chainPiece = &pieces[pieceIndex + 1];
            savedNextPiece = currentPiece->mNextPiece;
            currentPiece->mNextPiece = chainPiece;
            chainPiece->mPrevPiece = currentPiece;
            while (chainPiece->mNextPiece != NULL) {
                chainPiece = chainPiece->mNextPiece;
            }
            chainPiece->mNextPiece = savedNextPiece;
        }
    } while (DoesAnyPiecePairMatch() == 0);
}

BOOL DoesAnyPiecePairMatch(void) {
    Piece *piece;
    Piece *otherPiece;
    for (piece = gFirstPiece; piece != NULL && piece->mSlotIndex < PIECE_SLOT_COUNT; piece = piece->mNextPiece) {
        for (otherPiece = piece->mNextPiece; otherPiece != NULL && otherPiece->mSlotIndex < PIECE_SLOT_COUNT;
             otherPiece = otherPiece->mNextPiece) {
            if (piece->IsAdjacentWithSameKind(otherPiece)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL IsAnyPieceBusy(void) {
    s32 targetPieceCount;
    s32 activePieceCount = (s16) (gActivePieceCountFixed >> 12);
    BOOL isBusy = TRUE;
    targetPieceCount = (s16) gPiecesRemaining;
    if (targetPieceCount > 20) {
        targetPieceCount = 20;
    }
    if (activePieceCount == targetPieceCount) {
        if (gMovingPieceCount == 0) {
            if (gFirstTouchedPiece == NULL || gSecondTouchedPiece == NULL) {
                isBusy = FALSE;
            }
        }
    }
    return isBusy;
}

BOOL IsEveryPieceReady(void) {
    BOOL isReady = FALSE;
    s32 targetPieceCount;
    s32 activePieceCount = (s16) (gActivePieceCountFixed >> 12);
    targetPieceCount = (s16) gPiecesRemaining;
    if (targetPieceCount > 20) {
        targetPieceCount = 20;
    }
    if (activePieceCount == targetPieceCount) {
        if (gMovingPieceCount == 0) {
            if (gFirstTouchedPiece == NULL || gSecondTouchedPiece == NULL) {
                isReady = TRUE;
            }
        }
    }
    return isReady;
}

u8 ComputeWeightedKindAndLowerCount(void) {
    u8 kind = 0;
    s32 weightedTotal = 0;
    s32 kindIndex;
    for (kindIndex = 0; kindIndex < 8; kindIndex++) {
        weightedTotal += gKindCountsRemaining[kindIndex];
    }
    weightedTotal = weightedTotal * (s32) ((AdvanceRandomAndSetCaller() & 0x7fffffff) >> 19) >> 12;
    for (kindIndex = 0; kindIndex < 8; kindIndex++) {
        weightedTotal -= gKindCountsRemaining[kindIndex];
        if (weightedTotal < 0) {
            kind = kindIndex;
            gKindCountsRemaining[kindIndex]--;
            break;
        }
    }
    return kind;
}

void StartAllPiecesMoveOffLeft(void) {
    Piece *piece = gFirstPiece;
    s16 slotIndex = 0;
    if (gActivePieceCountFixed >> 12 <= 0) {
        return;
    }
    do {
        if (piece == NULL) {
            return;
        }
        piece->StartMoveOffLeft(slotIndex);
        slotIndex++;
        piece = piece->mNextPiece;
    } while (slotIndex < gActivePieceCountFixed >> 12);
}

void AdvancePiecesAndRemovePair(void) {
    Piece *piece = gFirstPiece;
    s16 slotIndex;
    s16 firstSlotIndex;
    s16 pieceCount;
    if (gFirstTouchedPiece != NULL && gSecondTouchedPiece != NULL) {
        if (ApproachTargetValueHalfword(&gPairRemoveTimer, 0, 1) != 0) {
            slotIndex = gSecondTouchedPiece->mSlotIndex;
            firstSlotIndex = gFirstTouchedPiece->mSlotIndex;
            if (firstSlotIndex > slotIndex) {
                gActivePieceCountFixed = slotIndex << 12;
            } else {
                gActivePieceCountFixed = firstSlotIndex << 12;
            }
            RemovePieceFromList(gFirstTouchedPiece);
            RemovePieceFromList(gSecondTouchedPiece);
            gSecondTouchedPiece = NULL;
            gFirstTouchedPiece = NULL;
            ApproachTargetValue(&gPiecesRemaining, 0, 2);
        }
        slotIndex = 0;
        if (gActivePieceCountFixed >> 12 <= 0) {
            return;
        }
        do {
            if (piece == NULL) {
                return;
            }
            if (piece->mState == PIECE_STATE_MOVE_TO_SLOT_FROM_OUTSIDE) {
                piece->AdvanceStateAtSlot(slotIndex);
            }
            slotIndex++;
            piece = piece->mNextPiece;
        } while (slotIndex < gActivePieceCountFixed >> 12);
    } else {
        pieceCount = gPiecesRemaining;
        if (pieceCount > 20) {
            pieceCount = 20;
        }
        ApproachTargetValue(&gActivePieceCountFixed, pieceCount << 12, 2048);
        slotIndex = 0;
        if (gActivePieceCountFixed >> 12 <= 0) {
            return;
        }
        do {
            if (piece == NULL) {
                return;
            }
            piece->AdvanceStateAtSlot(slotIndex);
            slotIndex++;
            piece = piece->mNextPiece;
        } while (slotIndex < gActivePieceCountFixed >> 12);
    }
}

Piece::~Piece() {}

