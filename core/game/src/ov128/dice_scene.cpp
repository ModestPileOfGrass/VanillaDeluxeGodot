#include "ov128/dice_scene.h"
#include "types.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"
#include "ov127/confirm_button_entries.h"
#include "ov127/dice_scene_upper_row_entries.h"
#include "ov127/dice_value_image_list5.h"
#include "ov127/dice_value_image_list4.h"
#include "ov127/dice_value_image_list3.h"
#include "ov127/dice_value_image_list2.h"
#include "ov127/dice_value_image_list1.h"
#include "ov127/dice_value_image_list0.h"
#include "main/common.h"
#include "main/course_table.h"
#include "ov128/common.h"
#include "ov130/mgvs_sound_ids.h"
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
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "timing.h"

#define DICE_SCENE_WAIT_FOR_CONFIRM_DELAY_FRAMES 16
#define DICE_SCENE_REVEAL_DELAY_FRAMES 20
#define DICE_SCENE_NO_WIN_DELAY_FRAMES 90

s32 gRerollsRemaining = 1;
s32 gDiceSceneArchiveSlots[3] = {13, 18, 47};
KindTableRecord gDiceSceneRecord = {{CreateDiceScene, 349, 349}, 2, 6, gDiceSceneArchiveSlots};
u16 gDieImageIndices[36] = {0, 0, 0, 0, 0, 0,  1, 2, 4, 3, 0,  1,  2, 6, 5, 0,  1,  2,
                            8, 7, 0, 1, 2, 10, 9, 0, 1, 2, 12, 11, 0, 1, 2, 14, 13, 0};
s32 gValueWeights[6] = {5, 5, 5, 5, 5, 5};
s32 gSlotCountMultiplierByRepeatKind[7] = {0, 2, 3, 4, 6, 8, 16};
s32 gConfirmEvent;
s32 gUnreadClearedWithConfirmLatch;
s32 gConfirmLatch;
OamSourceEntry *gDieImages[15] = {
    gImageEntryLists.mFirstFrameEntries, gImageEntryLists.mSecondFrameEntries, gImageEntryLists.mThirdFrameEntries,
    gImageEntryLists.mImageEntryLists[2],   gImageEntryLists.mImageEntryLists[3],    gImageEntryLists.mImageEntryLists[10],
    gImageEntryLists.mImageEntryLists[11],  gImageEntryLists.mImageEntryLists[8],    gImageEntryLists.mImageEntryLists[9],
    gImageEntryLists.mImageEntryLists[4],   gImageEntryLists.mImageEntryLists[5],    gImageEntryLists.mImageEntryLists[6],
    gImageEntryLists.mImageEntryLists[7],   gImageEntryLists.mImageEntryLists[0],    gImageEntryLists.mImageEntryLists[1]};
OamSourceEntry **gValueImageLists[6] = {gValueImageList0, gValueImageList1, gValueImageList2,
                                        gValueImageList3, gValueImageList4, gValueImageList5};

static inline void ClearHalfwordsAtOffset(u16 fillValue, u8 *baseAddress, u32 byteOffset, u32 clearSize) {
    MIi_CpuClear16(fillValue, baseAddress + byteOffset, clearSize);
}

static inline s32 GetUsedSlotCount(void) {
    return gUsedSlotCount;
}

Process *CreateDiceScene(void) {
    return new DiceScene();
}

s32 DiceScene::TryInitOnCreate() {
    SetScreenGap(32);
    LoadSubBg3();
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    void *mainObjGraphics = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_UP_NCG_BIN);
    void *mainObjPalette = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_UP_NCL_BIN);
    void *subObjGraphics = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_CARD_NCG_BIN);
    void *subObjPalette = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_NCL_BIN);
    UncompressToHalfwords(mainObjGraphics, OBJ_VRAM_PTR);
    ClearHalfwordsAtOffset(0, OBJ_VRAM_U8, 0x3000, 0x1000);
    GX_LoadOBJPltt(mainObjPalette, 0, 32);
    UncompressToHalfwords(subObjGraphics, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(subObjPalette, 0, 256);
    FreeBlockIfNotNull(mainObjGraphics);
    FreeBlockIfNotNull(mainObjPalette);
    FreeBlockIfNotNull(subObjGraphics);
    FreeBlockIfNotNull(subObjPalette);
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 0, 1, 16, 8);
    reg_G2S_DB_BLDCNT = 0;
    OamSourceEntry *entryRecord = gUpperEntryRecordsPointer;
    s32 endMarker;
    do {
        entryRecord->mUnk_00 = (entryRecord->mUnk_00 & ~0xc00) | 0x400;
        entryRecord->mTileBits &= ~TILE_BITS_PALETTE_MASK;
        endMarker = entryRecord->mUnk_06;
        entryRecord++;
    } while (endMarker != 0xffff);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return 0;
    }
    s32 columnX = 44;
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        PlaneVector homePos(columnX << 12, 0x80000);
        mTouchDice[dieIndex].InitWithHomePos(&homePos);
        homePos.mY = 0x10000;
        mNoTouchDice[dieIndex].InitWithHomePos(&homePos);
        columnX += 40;
    }
    mState = 0;
    mTimer = 0;
    mTargetAmount = GetTableFirstOrDefaultIfLive();
    mShownAmount = mTargetAmount;
    s32 liveTallyCount = GetTableSecondIfLive();
    if (gLiveObject != NULL) {
        gLiveObject->mTallyCount = liveTallyCount;
    }
    mShownHighestTallyCount = 0;
    SetKindPositions();
    ResetForStartCode(-1);
    return 1;
}

void DiceScene::ResetForStartCode(s32 startCode) {
    mDiceStartCount = 0;
    mTouchDiceTopValues[0] = 6;
    mTouchDiceTopValues[1] = 6;
    mNoTouchDiceTopValues[0] = 6;
    mNoTouchDiceTopValues[1] = 6;
    mDealer.StartShuffleThenDeal(4, 5, &mDiceStartCount);
    mDealer.mUnk_2ea = 1;
    mDealer.mMode = DEALER_MODE_DEAL_END_SECOND;
    SetAllValueWeights(5);
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        mTouchDice[dieIndex].ResetKeepingHomePos();
        mNoTouchDice[dieIndex].ResetKeepingHomePos();
    }
    ResetSlots();
    gSignedNumberEnabled = 1;
    gConfirmEvent = 0;
    gConfirmLatch = 0;
    gUnreadClearedWithConfirmLatch = 0;
    mUnk_33de = 0;
    gRerollsRemaining = 1;
    mState = DICE_SCENE_STATE_ENABLE_ENTRY;
}

BOOL DiceScene::TryAllowSceneFinish(s32 callerState) {
    switch (mState) {
        case DICE_SCENE_STATE_REMOVE_COMPARE_BUTTONS: {
            s32 repeatComparison = mTouchDice->CompareByRepeats(mNoTouchDice);
            if (repeatComparison == -1) {
                RemoveButtonsOfKind(11);
            } else if (repeatComparison == 1) {
                RemoveButtonsOfKind(9);
            }
            mTimer = 0;
            mState++;
            break;
        }
        case DICE_SCENE_STATE_START_AMOUNT_CHANGE:
            if (mDealer.IsReady() != 0) {
                s32 repeatComparison = mTouchDice->CompareByRepeats(mNoTouchDice);
                if (repeatComparison == -1) {
                    StartRemoveAllFromBack();
                    mTimer = 0;
                } else if (repeatComparison == 1) {
                    s32 slotMultiplier = gSlotCountMultiplierByRepeatKind[mTouchDice->ComputeRepeatKindAndTopValues(0)];
                    StartAddGridToAmount(slotMultiplier * gUsedSlotCount);
                    mTimer = 0;
                } else {
                    StartAddAllToAmount();
                    mTimer = FRAMES_PER_SECOND / 2;
                }
                mState++;
            }
            break;
        case DICE_SCENE_STATE_REMOVE_BUTTON_ON_TIMER:
            if (gStatus == 1) {
                s32 repeatComparison = mTouchDice->CompareByRepeats(mNoTouchDice);
                mTouchDice->ComputeRepeatKindAndTopValues(NULL);
                if (repeatComparison == -1) {
                    mState++;
                    break;
                }
                return TRUE;
            } else if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
                RemoveButtonsOfKind(47);
            }
            break;
        case DICE_SCENE_STATE_MOVE_DICE_OFF_LEFT: {
            s32 targetAmount = gLiveObject != NULL ? gLiveObject->mTargetAmount : 0;
            if (targetAmount != 0) {
                return TRUE;
            }
            s32 dieIndex;
            for (dieIndex = 0; dieIndex < 5; dieIndex++) {
                mTouchDice[dieIndex].StartMoveOffLeft();
                mNoTouchDice[dieIndex].StartMoveOffLeft();
            }
            mTimer = FRAMES_PER_SECOND;
            mState++;
            break;
        }
        case DICE_SCENE_STATE_TIMER_THEN_FINISH:
            if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
                return TRUE;
            }
            break;
    }
    return FALSE;
}

void DiceScene::NotifyDealCycleReached() {
    s32 tallyCount = mTallyCount;
    s32 pacedCount;
    if (tallyCount < 5) {
        pacedCount = 1;
    } else if (tallyCount < 10) {
        pacedCount = 2;
    } else if (tallyCount < 15) {
        pacedCount = 3;
    } else {
        pacedCount = 4;
    }
    StartAddSlotsPaced(pacedCount);
}

void DiceScene::AdvanceStateAndDice() {
    switch (mState) {
        case DICE_SCENE_STATE_ENABLE_ENTRY:
            if (mBlinkCycles == 0) {
                mIsEntryEnabled = 1;
                mBlinkCycles = 1;
                mEntryBlinkFrames = 0;
            }
            if (mDealer.IsDealing() != 0) {
                mState++;
            }
            break;

        case DICE_SCENE_STATE_DEAL_UNTIL_READY:
            if (mDealer.IsReady() != 0) {
                mTimer = DICE_SCENE_WAIT_FOR_CONFIRM_DELAY_FRAMES;
                mState++;
                break;
            }
            {
                s32 diceStartCount = mDiceStartCount;
                if (diceStartCount > 0) {
                    s32 dieIndex = diceStartCount - 1;
                    if (diceStartCount != 0) {
                        if (mTouchDice[dieIndex].mState == DIE_STATE_HIDDEN_UNTIL_STARTED) {
                            mTouchDice[dieIndex].mState = DIE_STATE_TIMER_THEN_APPROACH_HOME;
                            mNoTouchDice[dieIndex].mState = DIE_STATE_TIMER_THEN_APPROACH_HOME;
                        }
                    }
                }
            }
            break;

        case DICE_SCENE_STATE_TIMER_THEN_WAIT_CONFIRM:
            mTimer--;
            if (mTimer == 0) {
                mState++;
            }
            break;

        case DICE_SCENE_STATE_WAIT_FOR_CONFIRM: {
            u8 touchIndex = gTouchRecordIndex;
            s32 hasDownChange = 0;
            if (gTouchRecords[touchIndex].mDown != 0) {
                hasDownChange = gTouchRecords[touchIndex].mDownChanged != 0;
            }
            if (hasDownChange == 0) {
                break;
            }
            if (mTouchDice->DoesEveryDieShowFinalImage() == 0) {
                break;
            }
            if (gConfirmLatch != 0) {
                break;
            }
            u8 touchPosIndex = gTouchRecordIndex;
            s32 touchX = gTouchRecords[touchPosIndex].mX;
            s32 touchY = gTouchRecords[touchPosIndex].mY;
            if (mTouchDice->DoesEveryDieHaveState(DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED) != 0) {
                s32 centerDistance = touchX - 128;
                if (centerDistance < 0) {
                    centerDistance = -centerDistance;
                }
                if (centerDistance >= 72) {
                    break;
                }
                centerDistance = touchY - 88;
                if (centerDistance < 0) {
                    centerDistance = -centerDistance;
                }
                if (centerDistance >= 20) {
                    break;
                }
                gConfirmEvent = 1;
                gConfirmLatch = 1;
                mState++;
                gAddDisabled = 1;
                StartSound2(NCS_SE_MGM_C_CHANGE);
                s32 targetAmount = (gLiveObject != NULL) ? (gLiveObject->mTargetAmount) : (0);
                s32 tallyCount = (gLiveObject != NULL) ? (gLiveObject->mTallyCount) : (0);
                SetTableFirstTwoIfLive(targetAmount, tallyCount);
            } else {
                s32 centerDistance = touchX - 128;
                if (centerDistance < 0) {
                    centerDistance = -centerDistance;
                }
                if (centerDistance >= 72) {
                    break;
                }
                centerDistance = touchY - 88;
                if (centerDistance < 0) {
                    centerDistance = -centerDistance;
                }
                if (centerDistance >= 20) {
                    break;
                }
                gConfirmEvent = 1;
                gConfirmLatch = 1;
                mState++;
                gAddDisabled = 1;
                StartSound2(NCS_SE_MGM_C_CHANGE);
                s32 targetAmount = (gLiveObject != NULL) ? (gLiveObject->mTargetAmount) : (0);
                s32 tallyCount = (gLiveObject != NULL) ? (gLiveObject->mTallyCount) : (0);
                SetTableFirstTwoIfLive(targetAmount, tallyCount);
                s32 raisedDiceCount = 0;
                for (s32 j = 0; j < 5; j++) {
                    if (mTouchDice[j].mState == DIE_STATE_RAISED_UNTIL_CONFIRMED) {
                        raisedDiceCount++;
                    }
                }

                if (raisedDiceCount < 2) {
                    StartSound2(NCS_SE_MGM_C_TURN_ONLY);
                } else {
                    StartSound2(NCS_SE_MGM_C_TURN_ALL1);
                }
            }
            break;
        }

        case DICE_SCENE_STATE_REPLACE_UNTIL_READY:
            if (gConfirmLatch != 0) {
                if (mTouchDice->DoesEveryDieHaveState(DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED) != 0) {
                    if (mDealer.IsReady() != 0) {
                        mState++;
                        break;
                    }
                }
            }
            if (mDealer.IsReady() != 0) {
                s32 replacedCount = mTouchDice->CountWithState(DIE_STATE_REPLACED_OFFSCREEN);
                if (replacedCount == 0) {
                    break;
                }
                mDiceStartCount = 0;
                mDealer.mUnk_2ea = 0;
                mDealer.StartDeal(replacedCount, &mDiceStartCount);
            } else {
                s32 replacedIndex = mTouchDice->GetFirstIndexByState(DIE_STATE_REPLACED_OFFSCREEN);
                if (replacedIndex > -1) {
                    if (mDiceStartCount != 0) {
                        mTouchDice[replacedIndex].mState = DIE_STATE_MOVE_TO_HOME;
                        mDiceStartCount--;
                    }
                }
            }
            break;

        case DICE_SCENE_STATE_START_REROLL_SINGLES:
            mNoTouchDice->StartRerollSingleValues();
            mState++;
            break;

        case DICE_SCENE_STATE_REROLL_UNTIL_READY:
            if (mNoTouchDice->DoesEveryDieHaveState(1) != 0 && mDealer.IsReady() != 0) {
                if (--gRerollsRemaining == 0) {
                    mState++;
                    break;
                }
                mState = DICE_SCENE_STATE_WAIT_FOR_CONFIRM;
                gConfirmEvent = 0;
                gConfirmLatch = 0;
                gUnreadClearedWithConfirmLatch = 0;
                break;
            }
            if (mDealer.IsReady() != 0) {
                s32 replacedCount = mNoTouchDice->CountWithState(DIE_STATE_REPLACED_OFFSCREEN);
                if (replacedCount == 0) {
                    break;
                }
                mDiceStartCount = 0;
                mDealer.mUnk_2ea = 0;
                mDealer.StartDeal(replacedCount, &mDiceStartCount);
            } else {
                s32 replacedIndex = mNoTouchDice->GetFirstIndexByState(DIE_STATE_REPLACED_OFFSCREEN);
                if (replacedIndex > -1) {
                    if (mDiceStartCount != 0) {
                        mNoTouchDice[replacedIndex].mState = DIE_STATE_MOVE_TO_HOME;
                        mDiceStartCount--;
                    }
                }
            }
            break;

        case DICE_SCENE_STATE_SETTLE_NO_TOUCH_DICE: {
            mIsEntryEnabled = 0;
            for (s32 dieIndex = 0; dieIndex < 5; dieIndex++) {
                mNoTouchDice[dieIndex].mState = DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED;
            }

            mState++;
            break;
        }

        case DICE_SCENE_STATE_SORT_BY_REPEATS: {
            BOOL touchOrderChanged = SortByRepeatsAndSetTargets(mTouchDice);
            BOOL noTouchOrderChanged = SortByRepeatsAndSetTargets(mNoTouchDice);
            if (touchOrderChanged != 0 || noTouchOrderChanged != 0) {
                StartSound2(NCS_SE_MGM_C_SORT);
            }
            mState++;
            break;
        }

        case DICE_SCENE_STATE_WAIT_FOR_TARGET_COLUMNS:
            if (mTouchDice->DoesEveryDieHaveState(DIE_STATE_AT_TARGET_COLUMN) != 0) {
                if (mNoTouchDice->DoesEveryDieHaveState(DIE_STATE_AT_TARGET_COLUMN) != 0) {
                    mTimer = DICE_SCENE_REVEAL_DELAY_FRAMES;
                    mState++;
                }
            }
            break;

        case DICE_SCENE_STATE_REVEAL_AND_MOVE_ROW_Y:
            mTimer--;
            if (mTimer == 0) {
                for (s32 dieIndex = 0; dieIndex < 5; dieIndex++) {
                    mTouchDice[dieIndex].mIsRevealed = 1;
                    mNoTouchDice[dieIndex].mIsRevealed = 1;
                }

                mTouchDice->StartMoveAllToRowY();
                mNoTouchDice->StartMoveAllToRowY();
                StartSound2(NCS_SE_MGM_C_TURN_POKER);
                mTimer = FRAMES_PER_SECOND;
                mState++;
            }
            break;

        case DICE_SCENE_STATE_TIMER_THEN_COMPARE: {
            mTimer--;
            if (mTimer != 0) {
                break;
            }
            s32 noTouchRepeatKind = mNoTouchDice->ComputeRepeatKindAndTopValues(mNoTouchDiceTopValues);
            s32 touchRepeatKind = mTouchDice->ComputeRepeatKindAndTopValues(mTouchDiceTopValues);
            if (gConfirmLatch != 0 && gConfirmLatch != 0) {
                OpenButton(noTouchRepeatKind + 39, 128, 72, 0, -1, 1);
                OpenButton(touchRepeatKind + 39, 128, 120, 0, -1, 2);
                if (noTouchRepeatKind != touchRepeatKind) {
                    mNoTouchDiceTopValues[0] = 6;
                    mNoTouchDiceTopValues[1] = 6;
                    mTouchDiceTopValues[0] = 6;
                    mTouchDiceTopValues[1] = 6;
                } else if (mNoTouchDiceTopValues[0] != mTouchDiceTopValues[0]) {
                    mNoTouchDiceTopValues[1] = 6;
                    mTouchDiceTopValues[1] = 6;
                }
            }
            s32 repeatComparison = mTouchDice->CompareByRepeats(mNoTouchDice);
            if (repeatComparison == -1) {
                s32 targetAmount = (gLiveObject != NULL) ? (gLiveObject->mTargetAmount) : (0);
                s32 tallyCount = (gLiveObject != NULL) ? (gLiveObject->mTallyCount) : (0);
                SetTableFirstTwoIfLive(targetAmount, tallyCount - 1);
                mTimer = DICE_SCENE_NO_WIN_DELAY_FRAMES;
            } else if (repeatComparison == 1) {
                s32 targetAmount = (gLiveObject != NULL) ? (gLiveObject->mTargetAmount) : (0);
                s32 newTargetAmount =
                    gSlotCountMultiplierByRepeatKind[touchRepeatKind] * GetUsedSlotCount() + targetAmount;
                SetTableFirstTwoIfLive(newTargetAmount, ((gLiveObject != NULL) ? (gLiveObject->mTallyCount) : (0)) + 1);
                mTimer = FRAMES_PER_SECOND / 2;
            } else {
                s32 targetAmount = (gLiveObject != NULL) ? (gLiveObject->mTargetAmount) : (0);
                s32 newTargetAmount = targetAmount + gUsedSlotCount;
                s32 tallyCount = (gLiveObject != NULL) ? (gLiveObject->mTallyCount) : (0);
                SetTableFirstTwoIfLive(newTargetAmount, tallyCount + 1);
                mTimer = DICE_SCENE_NO_WIN_DELAY_FRAMES;
            }
            mState++;
            break;
        }

        case DICE_SCENE_STATE_TIMER_THEN_START_RESULT:
            mTimer--;
            if (mTimer != 0) {
                break;
            }
            {
                s32 repeatComparison = mTouchDice->CompareByRepeats(mNoTouchDice);
                if (repeatComparison == -1) {
                    mDealer.StartFail();
                    if (gLiveObject != NULL) {
                        if (gLiveObject->mTallyCount > 0) {
                            gLiveObject->mTallyCount--;
                        }
                    }
                    StartStateAndClearRevealIfLive(5);
                } else if (repeatComparison == 1) {
                    mDealer.StartWin();
                    ValueTableScene *liveObject = gLiveObject;
                    if (liveObject != NULL) {
                        if (liveObject->mTallyCount < VALUE_TABLE_SCENE_TALLY_COUNT_MAX) {
                            liveObject->mTallyCount++;
                        }
                        if (liveObject->mTallyCount > liveObject->mHighestTallyCount) {
                            liveObject->mHighestTallyCount = liveObject->mTallyCount;
                        }
                    }
                    SetLatestValueAndBeatBestIfLive(mTallyCount);
                    StartStateAndClearRevealIfLive(4);
                } else {
                    StartStateAndClearRevealIfLive(7);
                    StartSound2(NCS_SE_MGM_L_DRAW);
                    StartSound2(NCS_SE_MGM_CASINO_DRAW);
                }
            }
            mIsEntryEnabled = 0;
            mTimer = 0;
            mState++;
            break;
    }

    for (s32 dieIndex = 0; dieIndex < 5; dieIndex++) {
        mTouchDice[dieIndex].AdvanceState();
        mNoTouchDice[dieIndex].AdvanceState();
    }

    gConfirmEvent = 0;
}

s32 DiceScene::AdvanceOnExecute() {
    mAlternatingFrames++;
    mDealer.AdvanceHandlerLightsAndPathModel();
    AdvanceStateAndDice();
    AdvanceSlotsAndHandlerFunc();
    return 1;
}

s32 DiceScene::DrawObject() {
    mCamera.ResetView();
    if (mState > DICE_SCENE_STATE_TIMER_THEN_WAIT_CONFIRM && mState < DICE_SCENE_STATE_MOVE_DICE_OFF_LEFT) {
        s32 skippedEntryIndex = -1;
        if (mState > DICE_SCENE_STATE_REMOVE_COMPARE_BUTTONS && (mAlternatingFrames & 8) != 0) {
            if (mTouchDice->CompareByRepeats(mNoTouchDice) == 1) {
                skippedEntryIndex = 6 - mTouchDice->ComputeRepeatKindAndTopValues(0);
            }
        }
        s32 entryIndex;
        for (entryIndex = 0; entryIndex < 6; entryIndex++) {
            if (entryIndex != skippedEntryIndex) {
                DrawEntriesOnUpper(gDiceSceneUpperRowEntries[entryIndex], 40, entryIndex * 16 + 12, -1, -1);
            }
        }
        DrawEntriesOnUpper(gUpperEntryRecordsPointer, 40, 56, -1, -1);
    }
    DrawShownAmount(12, 12, 0);
    DrawTally(224, 20, 1);
    if (mShownHighestTallyCount < mTallyCount) {
        mShownHighestTallyCount = mTallyCount;
    }
    SetLatestValueAndBeatBestIfLive(mShownHighestTallyCount);
    DrawSlotsAndSignedNumber();
    DrawValueColumnAndConfirmButton();
    s32 touchDieIndex;
    for (touchDieIndex = 4; touchDieIndex >= 0; touchDieIndex--) {
        s32 touchDieValue = mTouchDice[touchDieIndex].mValue;
        if (!((mTouchDiceTopValues[0] == touchDieValue || mTouchDiceTopValues[1] == touchDieValue) &&
              (mAlternatingFrames & 8) == 0)) {
            mTouchDice[touchDieIndex].DrawDieImage();
        }
    }
    s32 noTouchDieIndex;
    for (noTouchDieIndex = 4; noTouchDieIndex >= 0; noTouchDieIndex--) {
        s32 noTouchDieValue = mNoTouchDice[noTouchDieIndex].mValue;
        if (!((mNoTouchDiceTopValues[0] == noTouchDieValue || mNoTouchDiceTopValues[1] == noTouchDieValue) &&
              (mAlternatingFrames & 8) == 0)) {
            mNoTouchDice[noTouchDieIndex].DrawDieImage();
        }
    }
    mDealer.DrawModelsWithLights();
    return 1;
}

s32 DiceScene::Release() {
    gConfirmEvent = 0;
    gConfirmLatch = 0;
    gUnreadClearedWithConfirmLatch = 0;
    return 1;
}

void SetAllValueWeights(s32 weight) {
    s32 valueIndex;
    for (valueIndex = 0; valueIndex < 6; valueIndex++) {
        gValueWeights[valueIndex] = weight;
    }
}

u8 ComputeWeightedPickAndLowerWeight(void) {
    u8 pickedValue = 0;
    s32 totalWeight = 0;
    s32 sumIndex;
    for (sumIndex = 0; sumIndex < 6; sumIndex++) {
        totalWeight += gValueWeights[sumIndex];
    }
    s32 pickRemaining = (totalWeight * (s32) ((AdvanceRandomAndSetCaller() & 0x7fffffff) >> 19)) >> 12;
    s32 pickIndex;
    for (pickIndex = 0; pickIndex < 6; pickIndex++) {
        pickRemaining -= gValueWeights[pickIndex];
        if (pickRemaining < 0) {
            gValueWeights[pickIndex] = gValueWeights[pickIndex] - 1;
            pickedValue = pickIndex;
            break;
        }
    }
    return pickedValue;
}

s32 Die::GetFirstIndexByState(s32 state) {
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        if (state == this[dieIndex].mState) {
            return dieIndex;
        }
    }
    return -1;
}

s32 Die::CountWithState(s32 state) {
    s32 matchCount = 0;
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        if (state == this[dieIndex].mState) {
            matchCount++;
        }
    }
    return matchCount;
}

BOOL Die::DoesEveryDieHaveState(s32 state) {
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        if (state != this[dieIndex].mState) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL Die::DoesEveryDieShowFinalImage() {
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        if (this[dieIndex].mImageIndexFixed < 0x4000) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 Die::CompareByRepeats(Die *otherDice) {
    s16 thisCounts[6] = {0, 0, 0, 0, 0, 0};
    s16 otherCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 thisTopCount = 0;
    s32 thisSecondCount = 0;
    s16 thisTopValue = 6;
    s16 thisSecondValue = 6;
    s32 otherTopCount = 0;
    s32 otherSecondCount = 0;
    s16 otherTopValue = 6;
    s16 otherSecondValue = 6;
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        thisCounts[this[dieIndex].mValue]++;
        otherCounts[otherDice[dieIndex].mValue]++;
    }
    s32 valueIndex;
    for (valueIndex = 0; valueIndex < 6; valueIndex++) {
        s32 thisCount = thisCounts[valueIndex];
        if (thisTopCount <= thisCount) {
            thisSecondCount = thisTopCount;
            thisSecondValue = thisTopValue;
            thisTopCount = thisCount;
            thisTopValue = valueIndex;
        } else if (thisSecondCount <= thisCount) {
            thisSecondCount = thisCount;
            thisSecondValue = valueIndex;
        }
        s32 otherCount = otherCounts[valueIndex];
        if (otherTopCount <= otherCount) {
            otherSecondCount = otherTopCount;
            otherSecondValue = otherTopValue;
            otherTopCount = otherCount;
            otherTopValue = valueIndex;
        } else if (otherSecondCount <= otherCount) {
            otherSecondCount = otherCount;
            otherSecondValue = valueIndex;
        }
    }
    if (thisTopCount == thisSecondCount && thisTopValue < thisSecondValue) {
        s16 swapValue = thisTopValue;
        thisTopValue = thisSecondValue;
        thisSecondValue = swapValue;
    }
    if (otherTopCount == otherSecondCount && otherTopValue < otherSecondValue) {
        s16 swapValue = otherTopValue;
        otherTopValue = otherSecondValue;
        otherSecondValue = swapValue;
    }
    if (thisTopCount > otherTopCount) {
        return 1;
    }
    if (thisTopCount < otherTopCount) {
        return -1;
    }
    if (thisSecondCount > otherSecondCount) {
        return 1;
    }
    if (thisSecondCount < otherSecondCount) {
        return -1;
    }
    if (thisTopCount == 1 && otherTopCount == 1) {
        return 0;
    }
    if (thisTopValue > otherTopValue) {
        return 1;
    }
    if (thisTopValue < otherTopValue) {
        return -1;
    }
    if (thisSecondCount == 1 && otherSecondCount == 1) {
        return 0;
    }
    if (thisSecondValue > otherSecondValue) {
        return 1;
    }
    return -(thisSecondValue < otherSecondValue);
}

s32 Die::ComputeRepeatKindAndTopValues(s16 *topValues) {
    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 repeatKind = DICE_REPEAT_KIND_NONE;
    s32 topCount = 0;
    s32 secondCount = 0;
    s16 topValue = 6;
    s16 secondValue = 6;
    s32 i;
    for (i = 0; i < 5; i++) {
        valueCounts[this[i].mValue]++;
    }
    s32 valueIndex;
    for (valueIndex = 0; valueIndex < 6; valueIndex++) {
        s32 count = valueCounts[valueIndex];
        if (topCount <= count) {
            secondCount = topCount;
            secondValue = topValue;
            topCount = count;
            topValue = valueIndex;
        } else if (secondCount <= count) {
            secondCount = count;
            secondValue = valueIndex;
        }
    }
    if (topCount == secondCount && topValue < secondValue) {
        s16 swapValue = topValue;
        topValue = secondValue;
        secondValue = swapValue;
    }
    switch (topCount) {
        case 2:
            if (secondCount == 2) {
                repeatKind = DICE_REPEAT_KIND_TWO_PAIRS;
            } else {
                repeatKind = DICE_REPEAT_KIND_ONE_PAIR;
            }
            break;
        case 3:
            if (secondCount == 2) {
                repeatKind = DICE_REPEAT_KIND_THREE_AND_PAIR;
            } else {
                repeatKind = DICE_REPEAT_KIND_THREE_EQUAL;
            }
            break;
        case 4:
            repeatKind = DICE_REPEAT_KIND_FOUR_EQUAL;
            break;
        case 5:
            repeatKind = DICE_REPEAT_KIND_FIVE_EQUAL;
            break;
    }
    if (topValues != NULL) {
        if (topCount > 1) {
            topValues[0] = topValue;
        }
        if (secondCount > 1) {
            topValues[1] = secondValue;
        }
    }
    return repeatKind;
}

void Die::StartRerollSingleValues() {
    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        valueCounts[this[dieIndex].mValue]++;
    }
    s32 checkIndex;
    for (checkIndex = 0; checkIndex < 5; checkIndex++) {
        if (valueCounts[this[checkIndex].mValue] == 1) {
            this[checkIndex].mState = DIE_STATE_OFFSCREEN_AND_REPLACE;
        }
    }
}

BOOL SortByRepeatsAndSetTargets(Die *dice) {
    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 topCount = 0;
    s32 secondCount = 0;
    s32 topValue = 6;
    s32 secondValue = 6;
    s16 dieIndex;
    Die *leftDie;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        valueCounts[dice[dieIndex].mValue]++;
    }

    s16 valueIndex;
    for (valueIndex = 0; valueIndex < 6; valueIndex++) {
        s32 count = valueCounts[valueIndex];
        if (topCount <= count) {
            secondCount = topCount;
            secondValue = topValue;
            topCount = count;
            topValue = valueIndex;
        } else if (secondCount <= count) {
            secondCount = count;
            secondValue = valueIndex;
        }
    }

    if (topCount == secondCount && topCount > 1 && secondCount > 1) {
        s32 j;
        for (j = 0; j < 5; j++) {
            if (topValue == dice[j].mValue) {
                break;
            }
            if (secondValue == dice[j].mValue) {
                s32 swapValue = secondValue;
                secondValue = topValue;
                topValue = swapValue;
                break;
            }
        }
    }
    s32 order[5] = {0, 1, 2, 3, 4};
    s32 sortLimit;
    for (sortLimit = 4; sortLimit > 0; sortLimit--) {
        s32 sortIndex;
        for (sortIndex = 0; sortIndex < sortLimit; sortIndex++) {
            s32 leftIndex = order[sortIndex];
            s32 rightIndex = order[sortIndex + 1];
            s32 leftKey;
            s32 rightKey;
            u32 rightValue;
            leftDie = &dice[leftIndex];
            rightValue = dice[rightIndex].mValue;
            if (leftDie->mValue == topValue && topCount > 1) {
                leftKey = -2;
            } else {
                leftDie = &dice[leftIndex];
                if (leftDie->mValue == secondValue && secondCount > 1) {
                    leftKey = -1;
                } else {
                    leftKey = 0;
                }
            }
            if (rightValue == topValue && topCount > 1) {
                rightKey = -2;
            } else if (rightValue == secondValue && secondCount > 1) {
                rightKey = -1;
            } else {
                rightKey = 0;
            }
            if (leftKey > rightKey) {
                order[sortIndex] = rightIndex;
                order[sortIndex + 1] = leftIndex;
            }
        }
    }

    s32 markIndex;
    for (markIndex = 0; markIndex < 5; markIndex++) {
        if (topValue == dice[markIndex].mValue && topCount > 1 ||
            secondValue == dice[markIndex].mValue && secondCount > 1) {
            dice[markIndex].mIsRepeated = 1;
        } else {
            dice[markIndex].mIsRepeated = 0;
        }
    }

    s32 columnIndex;
    for (columnIndex = 0; columnIndex < 5; columnIndex++) {
        dice[order[columnIndex]].StartMoveToColumn(columnIndex);
    }

    s32 checkIndex;
    for (checkIndex = 0; checkIndex < 5; checkIndex++) {
        if (checkIndex != order[checkIndex]) {
            return TRUE;
        }
    }

    return FALSE;
}

void Die::StartMoveAllToRowY() {
    s32 dieIndex;
    for (dieIndex = 0; dieIndex < 5; dieIndex++) {
        this[dieIndex].mState = DIE_STATE_MOVE_TO_ROW_Y;
    }
}

void Die::InitWithHomePos(PlaneVector *homePos) {
    mPos.mX = homePos->mX;
    mPos.mY = homePos->mY;
    PlaneVector *pos = &mPos;
    mHomePos.mX = pos->mX;
    mHomePos.mY = pos->mY;
    mPos.mY = GetOffscreenPosY();
    mPos.mX = 0x80000;
    {
        PlaneVector homeDelta = ComputePairDifference(&mHomePos, &mPos.mX);
        mSpeedPerCall = homeDelta.ComputeMultiplied(256);
    }
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mImageIndexFixed = 0;
    mIsRevealed = 0;
    mValue = ComputeWeightedPickAndLowerWeight();
}

void Die::ResetKeepingHomePos() {
    mPos.mX = mHomePos.mX;
    mPos.mY = mHomePos.mY;
    mPos.mY = GetOffscreenPosY();
    mPos.mX = 0x80000;
    {
        PlaneVector homeDelta = ComputePairDifference(&mHomePos, &mPos.mX);
        mSpeedPerCall = homeDelta.ComputeMultiplied(256);
    }
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mState = DIE_STATE_HIDDEN_UNTIL_STARTED;
    mImageIndexFixed = 0;
    mIsRevealed = 0;
    mTimer = 0;
    mIsRepeated = 0;
    mValue = ComputeWeightedPickAndLowerWeight();
}

void Die::AdvanceState() {
    if (mState == DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    if (mState == DIE_STATE_TIMER_THEN_APPROACH_HOME) {
        if (mTimer != 0) {
            ApproachTargetValueHalfword(&mTimer, 0, 1);
            return;
        }
        BOOL reachedY = ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
        BOOL reachedX = ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX);
        if (reachedX != 0 && reachedY != 0) {
            StartSound2(NCS_SE_MGM_C_TURN_ONLY);
            mState = DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED;
            mIsRevealed = 1;
        }
    }
    if (mIsRevealed != 0) {
        ApproachTargetValue(&mImageIndexFixed, 0x4000, 0x200);
    } else {
        ApproachTargetValue(&mImageIndexFixed, 0, 0x200);
    }
    u8 currentState = mState;
    if (currentState == DIE_STATE_RAISED_UNTIL_CONFIRMED) {
        ApproachTargetValue(&mPos.mY, mHomePos.mY - 0x10000, 0x2000);
    } else if (currentState == DIE_STATE_MOVE_TO_HOME) {
        BOOL reachedY = ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
        BOOL reachedX = ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX);
        if (reachedX != 0 && reachedY != 0) {
            StartSound2(NCS_SE_MGM_C_TURN_ONLY);
            mState = DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED;
            mIsRevealed = 1;
        }
    } else if (currentState == DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED) {
        ApproachTargetValue(&mPos.mY, mHomePos.mY, 0x4000);
    } else if (currentState == DIE_STATE_OFFSCREEN_AND_REPLACE && mImageIndexFixed == 0) {
        if (ApproachTargetValue(&mPos.mY, GetOffscreenPosY(), 0x8000) != 0) {
            mPos.mX = 0x80000;
            mState = DIE_STATE_REPLACED_OFFSCREEN;
            mValue = ComputeWeightedPickAndLowerWeight();
        }
    } else if (currentState == DIE_STATE_MOVE_TO_TARGET_COLUMN) {
        if (ApproachTargetValue(&mPos.mX, mTargetPos.mX, 0x6000) != 0) {
            mState = DIE_STATE_AT_TARGET_COLUMN;
        }
    } else if (currentState == DIE_STATE_MOVE_TO_ROW_Y) {
        ApproachTargetValue(&mPos.mY, 0x80000, 0x6000);
    } else if (currentState == DIE_STATE_TIMER_THEN_MOVE_TARGET_X) {
        if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
        }
    }
    if (gConfirmEvent != 0) {
        if (mState == DIE_STATE_RAISED_UNTIL_CONFIRMED) {
            mState = DIE_STATE_OFFSCREEN_AND_REPLACE;
            mIsRevealed = 0;
        }
        return;
    }
    if (gConfirmLatch != 0) {
        return;
    }
    u8 touchRecordIndex = gTouchRecordIndex;
    s32 hasDownChange = 0;
    if (gTouchRecords[touchRecordIndex].mDown != 0) {
        hasDownChange = gTouchRecords[touchRecordIndex].mDownChanged != 0;
    }
    if (hasDownChange == 0) {
        return;
    }
    u8 stateAtTap = mState;
    if ((u8) (stateAtTap + 254) > 1) {
        return;
    }
    if (mImageIndexFixed != 0x4000) {
        return;
    }
    s32 offsetX = gTouchRecords[touchRecordIndex].mX - (mPos.mX >> 12);
    s32 offsetY = gTouchRecords[touchRecordIndex].mY - (mPos.mY >> 12);
    if (offsetX <= 7 || offsetX >= 41 || offsetY <= -1 || offsetY >= 49) {
        return;
    }
    if (stateAtTap == DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED) {
        StartSound(NCS_SE_MGM_C_UP);
        mState = DIE_STATE_RAISED_UNTIL_CONFIRMED;
    } else {
        StartSound(NCS_SE_MGM_C_DOWN);
        mState = DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED;
    }
}

void Die::DrawDieImage() {
    if (mState == DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    DrawEntriesOnLower(gDieImages[gDieImageIndices[(mValue + 1) * 5 + (mImageIndexFixed >> 12)]], (mPos.mX >> 12) + 24,
                       (mPos.mY >> 12) + 24, -1, -1);
}

s32 Die::GetOffscreenPosY() {
    return -0x60000;
}

void DiceScene::DrawValueColumnAndConfirmButton() {
    if (mState > DICE_SCENE_STATE_TIMER_THEN_WAIT_CONFIRM && mState < DICE_SCENE_STATE_MOVE_DICE_OFF_LEFT) {
        s32 drawY = 176;
        s32 valueIndex;
        for (valueIndex = 0; valueIndex < 6; valueIndex++) {
            s32 listIndex = 0;
            if ((valueIndex == mNoTouchDiceTopValues[0] && valueIndex == mTouchDiceTopValues[0]) ||
                (valueIndex == mNoTouchDiceTopValues[1] && valueIndex == mTouchDiceTopValues[1])) {
                if ((mAlternatingFrames & 16) != 0) {
                    listIndex = 1;
                } else {
                    listIndex = 2;
                }
            } else if (valueIndex == mNoTouchDiceTopValues[0] || valueIndex == mNoTouchDiceTopValues[1]) {
                if ((mAlternatingFrames & 16) != 0) {
                    listIndex = 2;
                }
            } else if (valueIndex == mTouchDiceTopValues[0] || valueIndex == mTouchDiceTopValues[1]) {
                if ((mAlternatingFrames & 16) != 0) {
                    listIndex = 1;
                }
            }
            DrawEntriesOnLower(gValueImageLists[valueIndex][listIndex], 20, drawY, -1, -1);
            drawY -= 16;
        }
    }
    if (mState != DICE_SCENE_STATE_WAIT_FOR_CONFIRM) {
        return;
    }
    if (mTouchDice->DoesEveryDieShowFinalImage() == 0) {
        return;
    }
    if (mTouchDice->DoesEveryDieHaveState(DIE_STATE_SETTLE_AT_HOME_UNTIL_TAPPED) == 0) {
        DrawEntriesOnLower(gConfirmButtonEntries.mNotAllDiceHomeEntries, 128, 88, -1, -1);
    } else {
        DrawEntriesOnLower(gConfirmButtonEntries.mAllDiceHomeEntries, 128, 88, -1, -1);
    }
}

void Die::StartMoveToColumn(s32 columnIndex) {
    mTargetPos.mX = (columnIndex * 40 + 44) << 12;
    mTargetPos.mY = 0x80000;
    mState = DIE_STATE_MOVE_TO_TARGET_COLUMN;
}

void Die::StartMoveOffLeft() {
    mTargetPos.mX = -0x28000;
    mTargetPos.mY = mPos.mY;
    mTimer = (0x80000 - mPos.mX) / 0x10000;
    mSpeedPerCall.mX = 0x10000;
    mSpeedPerCall.mY = 0;
    mState = DIE_STATE_TIMER_THEN_MOVE_TARGET_X;
}

s32 NoTouchDie::GetOffscreenPosY() {
    return -0x60000;
}

void NoTouchDie::AdvanceState() {
    if (mState == DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    if (mIsRevealed != 0) {
        ApproachTargetValue(&mImageIndexFixed, 0x4000, 0x200);
    } else {
        ApproachTargetValue(&mImageIndexFixed, 0, 0x200);
    }
    u8 currentState = mState;
    if (currentState == DIE_STATE_MOVE_TO_HOME) {
        BOOL reachedY = ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
        BOOL reachedX = ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX);
        if (reachedY == 0) {
            return;
        }
        if (reachedX != 0) {
            mState = DIE_STATE_TIMER_THEN_APPROACH_HOME;
        }
    } else if (currentState == DIE_STATE_OFFSCREEN_AND_REPLACE && mImageIndexFixed == 0) {
        if (ApproachTargetValue(&mPos.mY, GetOffscreenPosY(), 0x8000) == 0) {
            return;
        }
        mPos.mX = 0x80000;
        mState = DIE_STATE_REPLACED_OFFSCREEN;
        mValue = ComputeWeightedPickAndLowerWeight();
    } else if (currentState == DIE_STATE_MOVE_TO_TARGET_COLUMN) {
        if (ApproachTargetValue(&mPos.mX, mTargetPos.mX, 0x6000) != 0) {
            mState = DIE_STATE_AT_TARGET_COLUMN;
        }
    } else if (currentState == DIE_STATE_MOVE_TO_ROW_Y) {
        ApproachTargetValue(&mPos.mY, 0x10000, 0x6000);
    } else if (currentState == DIE_STATE_TIMER_THEN_APPROACH_HOME) {
        if (mTimer != 0) {
            ApproachTargetValueHalfword(&mTimer, 0, 1);
        } else {
            ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
            ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX);
        }
    } else if (currentState == DIE_STATE_TIMER_THEN_MOVE_TARGET_X) {
        if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
        }
    }
}

void NoTouchDie::DrawDieImage() {
    if (mState == DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    DrawEntriesOnLower(gDieImages[gDieImageIndices[(mValue + 1) * 5 + (mImageIndexFixed >> 12)]], (mPos.mX >> 12) + 24,
                       (mPos.mY >> 12) + 24, -1, -1);
}
