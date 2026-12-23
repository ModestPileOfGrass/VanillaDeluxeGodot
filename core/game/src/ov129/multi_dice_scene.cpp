#include "ov129/multi_dice_scene.h"
#include "main/course_table.h"
#include "main/common.h"
#include "ov129/multi_player_card_scene.h"
#include "ov129/suit_order_by_suit.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/player_counter_tally.h"
#include "ov129/multi_scene_state_machine.h"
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
#include "ov129/player_cycle.h"
#include "ov129/paddle_ball_scene.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "registers.h"
#include "autoload_2/sine_table.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"
#include "ov127/confirm_button_entries.h"
#include "ov127/dice_value_image_list5.h"
#include "ov127/dice_value_image_list4.h"
#include "ov127/dice_value_image_list3.h"
#include "ov127/dice_value_image_list2.h"
#include "ov127/dice_value_image_list1.h"
#include "ov127/dice_value_image_list0.h"

static inline u8 *GetSubObjVramU8() {
    return SUB_OBJ_VRAM_U8;
}

s32 gMultiDiceSceneArchiveSlots[4] = {0x12, 0xe, 0xd, 0x2f};
LiveToken::LiveToken() {}

MultiDie::MultiDie() {}

Process *CreateMultiDiceScene(void) {
    return new MultiDiceScene();
}

s32 MultiDiceScene::TryInitOnCreate() {
    SetScreenGap(16);
    LoadMainBg3();
    void *bgCharsFile = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_BG_CARD_ROLE_NCG_BIN);
    void *bgPaletteFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_ROLE_NCL_BIN);
    void *bgScreenFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_ROLE_NSC_BIN);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x410;
    UncompressToHalfwords(bgCharsFile, G2_GetBG2CharPtr());
    GX_LoadBGPltt(bgPaletteFile, 448, 64);
    GX_LoadBG2Scr(bgScreenFile, 0, 2048);
    FreeBlockIfNotNull(bgCharsFile);
    FreeBlockIfNotNull(bgPaletteFile);
    FreeBlockIfNotNull(bgScreenFile);
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 4, 24, 14, 4);
    LoadSubBg3();
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    void *objCharsFile = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_CARD_NCG_BIN);
    void *objPaletteFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_CARD_NCL_BIN);
    UncompressToHalfwords(objCharsFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteFile, 0, 256);
    UncompressToHalfwords(objCharsFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteFile, 0, 256);
    FreeBlockIfNotNull(objCharsFile);
    FreeBlockIfNotNull(objPaletteFile);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return FALSE;
    }
    mTokenPool.InitSlots(mTokenSlots, 64, 32);
    s32 i = 0;
    MultiDie *diceOfPlayer = mDice;
    for (; i < 4; i++) {
        mPlayerDice[i].InitDiceAtColumns(diceOfPlayer, i);
        mPlayerCounters[i].InitForPlayerWithAmount(30, (u8) i);
        mPlayerCounters[i].mIsTallyShown = 0;
        diceOfPlayer += 5;
    }
    mTimer = 0;
    mUnk_1f36 = 0;
    gSlideSpeedPerCall = 8;
    gThirdKindX = 128;
    gThirdKindY = 160;
    SetKindLayer(0);
    mRoundIndex = 0;
    mShownRoundIndex = 0;
    mIsRoundNumberShown = 1;
    s32 roundCount = 3;
    switch (gSelectedLevel) {
        case 1:
            roundCount = 5;
            break;
        case 2:
            roundCount = 7;
            break;
    }
    mRoundCount = roundCount;
    ResetForStartCode(-1);
    return TRUE;
}

void MultiDiceScene::ResetForStartCode(s32 startCode) {
    if (startCode == 0) {
        mShownRoundIndex++;
    }
    ResetMultiValueWeights(5);
    gTallyTotal = 0;
    gHighestTally = 0;
    gConfirmedCount = 0;
    mTokenPool.ClearSlots();
    YByPlayerCountTable startPosYTable = gGroupStartPosYByPlayerCount;
    YByPlayerCountTable spacingYTable = gGroupSpacingYByPlayerCount;
    s32 countIndex = gPresentParticipantCount - 2;
    PlaneVector groupPos = PlaneVector(0, startPosYTable.mYByPlayerCount[countIndex]);
    s32 spacingY = spacingYTable.mYByPlayerCount[countIndex];
    for (s32 i = 0; i < 4; i++) {
        PlayerDice *playerDice = &mPlayerDice[i];
        TokenPayoutCounter *counter = &mPlayerCounters[i];
        playerDice->ResetFlagsAndDice();
        counter->ResetCounterState();
        if (i == gOwnParticipantIndex) {
            mPlayerDice[i].mPos.mX = 0;
            mPlayerDice[i].mPos.mY = 0;
            mPlayerDice[i].mTargetPos.mX = 0;
            mPlayerDice[i].mTargetPos.mY = 0;
        } else {
            mPlayerDice[i].mPos.mX = groupPos.mX;
            mPlayerDice[i].mPos.mY = groupPos.mY;
            mPlayerDice[i].mTargetPos.mX = groupPos.mX;
            mPlayerDice[i].mTargetPos.mY = groupPos.mY;
            mPlayerDice[i].mLayer = 1;
            mPlayerCounters[i].mLayer = 1;
            groupPos.mY += spacingY;
        }
        mPlayerCounters[i].mAnchorPos = &playerDice->mPos;
        PlaneVector tallyScreenPos(counter->GetTallyPos());
        PlaneVector amountScreenPos(counter->GetAmountPos());
        if (i != gOwnParticipantIndex) {
            tallyScreenPos.mY -= (GetScreenGap() + 192) << 12;
            amountScreenPos.mY -= (GetScreenGap() + 192) << 12;
        }
    }
    gPlayerOrderIndex = 0;
    gUnreadClearedAtStartCodeReset = 0;
    LoadChangeIconsToSubObjVram();
    for (s32 j = 0; j < 4; j++) {
        PlaneVector zeroForShown(0, 0);
        PlaneVector zeroForPayout(0, 0);
        mIsPayoutShownByPlayer[j] = zeroForShown.mX;
        mPayoutAmountByPlayer[j] = zeroForPayout.mX;
    }
    if (startCode == 0) {
        StartDiceArrival();
    } else {
        StartFirstPlayerCycle();
    }
}

BOOL MultiDiceScene::DoesAnotherRoundRemain() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerCounters[i].GetAmount() <= 0) {
                return FALSE;
            }
        }
    }
    return mRoundIndex < mRoundCount ? TRUE : FALSE;
}

BOOL MultiDiceScene::TryAllowSceneFinish(s32 requestCode) {
    if (IsValueBetweenInclusive(requestCode, 13, 16) != 0 || requestCode == 12) {
        return TRUE;
    }
    if (mHandlerFunc == &MultiDiceScene::NopHandler) {
        if (DoesAnotherRoundRemain() != 0) {
            RemoveButtonsOfKind(47);
            return TRUE;
        }
        StartCountersToFinalPositions();
    }
    return FALSE;
}

const IsTopByPlayer gInitialTopAmountFlags = {1, 1, 1, 1};
void MultiDiceScene::NotifyDealCycleReached() {}

s32 MultiDiceScene::AdvanceOnExecute() {
    mAdvanceFrames++;
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    mDealer.AdvanceHandlerLightsAndPathModel();
    mTokenPool.AdvanceLiveListAndTimer();
    (this->*mHandlerFunc)();
    for (s32 i = 0; i < 4; i++) {
        mPlayerDice[i].AdvanceDiceAndPos();
        mPlayerCounters[i].AdvanceTouchInput();
    }
    return 1;
}

BOOL MultiDiceScene::IsConfirmHandlerAndGroupsAtTargets() {
    if (mHandlerFunc != &MultiDiceScene::AdvanceConfirmTouchByPlayerOrder) {
        return FALSE;
    }
    s32 i = 0;
    PlayerDice *currentGroup = mPlayerDice;
    for (; i < 4; i++) {
        if (currentGroup->mPos.IsNotEqualTo(&currentGroup->mTargetPos.mX) != 0) {
            return FALSE;
        }
        currentGroup++;
    }
    return TRUE;
}

void LoadChangeIconsToSubObjVram(void) {
    u8 *iconDest = GetSubObjVramU8() + 0x3000;
    for (s32 i = 0; i < 4; i++) {
        void *iconFile = LoadFileToHeapAndStoreCache(gChangeIconFileIds[i]);
        UncompressToHalfwords(iconFile, iconDest);
        iconDest += 1024;
        FreeBlockIfNotNull(iconFile);
    }
}

void LoadKonomamaIconsToSubObjVram(void) {
    u8 *iconDest = GetSubObjVramU8() + 0x3000;
    for (s32 i = 0; i < 4; i++) {
        void *iconFile = LoadFileToHeapAndStoreCache(gKonomamaIconFileIds[i]);
        UncompressToHalfwords(iconFile, iconDest);
        iconDest += 1024;
        FreeBlockIfNotNull(iconFile);
    }
}

void MultiDiceScene::StartFirstPlayerCycle() {
    gMainDispcntFlags &= ~4;
    if ((gMainDispcntFlags & 8) != 0) {
        gMainDispcntFlags &= ~8;
        gMainDispcntFlags |= 1;
    }
    mUnk_1f10 = 0;
    mBlinkingValueMask = 0;
    mTimer = 1;
    mHandlerFunc = &MultiDiceScene::AdvanceFirstPlayerCycle;
}

void MultiDiceScene::AdvanceFirstPlayerCycle() {
    if (mTimer == 1) {
        mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
        mTimer = 0;
        return;
    }
    BOOL isCycleDone = mPlayerCycle.mTimer < 0 ? TRUE : FALSE;
    if (isCycleDone != 0) {
        StartDiceArrival();
    }
}

void MultiDiceScene::StartDiceArrival() {
    gMainDispcntFlags &= ~4;
    if ((gMainDispcntFlags & 8) != 0) {
        gMainDispcntFlags &= ~8;
        gMainDispcntFlags |= 1;
    }
    mDiceStartCount = 0;
    mDealer.StartShuffleThenDeal(4, 5, &mDiceStartCount);
    mDealer.mUnk_2ea = 1;
    mDealer.mMode = DEALER_MODE_DEAL_END_SECOND;
    mTimer = 120;
    mUnk_1f10 = 0;
    mBlinkingValueMask = 0;
    mHandlerFunc = &MultiDiceScene::AdvanceDiceArrival;
}

s32 gPlayerOrderIndex;
s32 gUnreadClearedAtStartCodeReset;
u16 gMultiDieImageIndices[36] = {0, 0, 0, 0, 0, 0,   1, 2, 4, 3, 0,   1,   2, 6, 5, 0,   1,   2,
                                 8, 7, 0, 1, 2, 0xa, 9, 0, 1, 2, 0xc, 0xb, 0, 1, 2, 0xe, 0xd, 0};
void MultiDiceScene::AdvanceDiceArrival() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        if (mTimer == 1) {
            RemoveButtonsOfKind(mRoundIndex + 32);
        } else if (mTimer == 119) {
            OpenButton(mRoundIndex + 32, 128, 96, 0, -1, 4);
        }
    }
    if (mDealer.IsReady() != 0) {
        mTimer = 16;
        StartPlayerBanner();
        return;
    }
    if (mDiceStartCount <= 0) {
        return;
    }
    if ((gMainDispcntFlags & 8) == 0) {
        gMainDispcntFlags |= 8;
        gMainDispcntFlags &= ~1;
    }
    for (s32 i = 0; i < 4; i++) {
        mPlayerDice[i].StartDieByCount(mDiceStartCount);
    }
}

void MultiDiceScene::StartPlayerBanner() {
    RemoveButtonsOfKind(47);
    s32 orderIndex = gPlayerOrderIndex;
    u8 currentPlayer = (mFirstPlayer + (orderIndex & 255)) & 3;
    if (orderIndex < 4 && (gParticipantFlags[currentPlayer] & 2) != 0) {
        if (currentPlayer == gOwnParticipantIndex) {
            gMainDispcntFlags |= 4;
            mUnk_1f10 = 1;
        } else {
            mUnk_1f10 = 0;
            gMainDispcntFlags &= ~4;
        }
        OpenButton(currentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 96, 0, -1, 4);
    }
    mHandlerFunc = &MultiDiceScene::AdvanceConfirmTouchByPlayerOrder;
}

s32 gMultiReplacedValueCounts[6];
const u32 gChangeIconFileIds[4] = {0xcd0a, 0xcd0b, 0xcd0c, 0xcd0d};
s32 gMultiValueWeights[6] = {5, 5, 5, 5, 5, 5};
void MultiDiceScene::AdvanceConfirmTouchByPlayerOrder() {
    if (IsConfirmHandlerAndGroupsAtTargets() == 0) {
        return;
    }
    s32 orderIndex = gPlayerOrderIndex;
    while (orderIndex < 4) {
        u8 currentPlayer = mFirstPlayer + (orderIndex & 255) & 3;
        if ((gParticipantFlags[currentPlayer] & 2) != 0) {
            if (mPlayerDice[currentPlayer].mIsTouchEnabled == 0) {
                mPlayerDice[currentPlayer].mIsTouchEnabled = 1;
                mPlayerCounters[currentPlayer].mIsMarkerHidden = 1;
            }
            if (mPlayerDice[(s16) currentPlayer].TryConfirmByTouch() == 0) {
                return;
            }
            StartDiceRerolls();
            return;
        }
        orderIndex = gPlayerOrderIndex + 1;
        gPlayerOrderIndex = orderIndex;
        currentPlayer = mFirstPlayer + (orderIndex & 255) & 3;
        if ((gParticipantFlags[currentPlayer] & 2) != 0) {
            StartPlayerBanner();
            return;
        }
    }

    s32 i = 0;
    PlayerDice *currentGroup = mPlayerDice;
    for (; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (((&currentGroup->mTargetPos))->IsNotEqualTo(&currentGroup->mPos.mX) != 0) {
                return;
            }
        }
        currentGroup++;
    }

    LoadKonomamaIconsToSubObjVram();
    gPlayerOrderIndex = -1;
    StartGroupsAtTargetsAfterConfirms();
}

void MultiDiceScene::StartDiceRerolls() {
    mHandlerFunc = &MultiDiceScene::AdvanceDiceRerolls;
}

const YByPlayerCount gPayoutStartPosYByPlayerCount = {0, -0x40, -0x80};
void MultiDiceScene::AdvanceDiceRerolls() {
    u8 currentPlayer;
    s32 i = 0;
    s32 playerSlot;
    PlayerDice *currentGroup = mPlayerDice;
    playerSlot = mFirstPlayer + (gPlayerOrderIndex & 255);
    currentPlayer = playerSlot & 3;
    for (; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && i == (currentPlayer = (u8) currentPlayer)) {
            if (currentGroup->AdvanceDiceRerollsAndIsDone(&mDealer) != 0) {
                mPlayerCounters[i].mIsMarkerHidden = 0;
                gPlayerOrderIndex++;
                StartPlayerBanner();
                return;
            }
        }
        currentGroup++;
    }
}

void MultiDiceScene::StartGroupsAtTargetsAfterConfirms() {
    mUnk_1f10 = 0;
    gMainDispcntFlags &= ~4;
    mHandlerFunc = &MultiDiceScene::AdvanceGroupsAtTargetsAfterConfirms;
}

const YByPlayerCount gPayoutSpacingYByPlayerCount = {0, 0x40, 0x40};
OamSourceEntry **gMultiValueImageLists[6] = {gValueImageList0, gValueImageList1, gValueImageList2,
                                             gValueImageList3, gValueImageList4, gValueImageList5};
const DieOrder gInitialDieOrder = {0, 1, 2, 3, 4};
void MultiDiceScene::AdvanceGroupsAtTargetsAfterConfirms() {
    s32 i = 0;
    PlayerDice *currentGroup = mPlayerDice;
    for (; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (currentGroup->mTargetPos.IsNotEqualTo(&currentGroup->mPos.mX) != 0) {
                return;
            }
        }
        currentGroup++;
    }
    gPlayerOrderIndex = 0;
    CountRoundAndStartGroupsAtTargets();
}

void MultiDiceScene::CountRoundAndStartGroupsAtTargets() {
    mRoundIndex++;
    mHandlerFunc = &MultiDiceScene::AdvanceGroupsAtTargetsBeforeSort;
}

void MultiDiceScene::AdvanceGroupsAtTargetsBeforeSort() {
    s32 i = 0;
    PlayerDice *currentGroup = mPlayerDice;
    for (; i < 4; i++) {
        if (currentGroup->mPos.IsNotEqualTo(&currentGroup->mTargetPos.mX) != 0) {
            return;
        }
        currentGroup++;
    }
    StartSortDiceByRepeats();
}

void MultiDiceScene::StartSortDiceByRepeats() {
    BOOL isOrderChanged = FALSE;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerDice[i].SortDiceByRepeatsAndSetTargets() != 0) {
                isOrderChanged = TRUE;
            }
        }
    }
    if (isOrderChanged != 0) {
        StartSound2(NCS_SE_MGM_C_SORT);
    }
    mHandlerFunc = &MultiDiceScene::AdvanceUntilDiceAtColumns;
}

const YByPlayerCountTable gGroupSpacingYByPlayerCount = {0, 0x40000, 0x40000};
const IsTopByPlayer gInitialWinnerFlags = {1, 1, 1, 1};
void MultiDiceScene::AdvanceUntilDiceAtColumns() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerDice[i].DoesEveryDieHaveState(MULTI_DIE_STATE_AT_TARGET_COLUMN) == 0) {
                return;
            }
        }
    }
    StartRevealOtherPlayersDice();
}

void MultiDiceScene::StartRevealOtherPlayersDice() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && i != gOwnParticipantIndex) {
            mPlayerDice[i].StartRevealAndMoveAllToRowY();
        }
    }
    StartSound2(NCS_SE_MGM_C_TURN_POKER);
    mTimer = 60;
    mHandlerFunc = &MultiDiceScene::AdvanceRevealTimer;
}

const s16 gMultiAmountByRepeatKind[8] = {0, 2, 3, 4, 8, 0xa, 0x10, 0};
void MultiDiceScene::AdvanceRevealTimer() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    StartRepeatKindEntries();
}

void MultiDiceScene::StartRepeatKindEntries() {
    s32 i;
    s32 entryLeft;
    s32 entryTop;
    PlayerDice *currentGroup;
    PlaneVector *groupPosPtr;

    mUnk_1f10 = 1;
    i = 0;
    currentGroup = mPlayerDice;
    for (; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            groupPosPtr = &currentGroup->mPos;
            entryLeft = (groupPosPtr->mX >> 12) + 128;
            entryTop = (groupPosPtr->mY >> 12) + 120;
            if (i != gOwnParticipantIndex) {
                entryTop += 64;
            }
            OpenButton(currentGroup->RefreshRepeatKindAndTopValues() + 39, entryLeft, entryTop, mPlayerDice[i].mLayer,
                       -1, 4);
        }
        currentGroup++;
    }
    mTimer = 120;
    mHandlerFunc = &MultiDiceScene::AdvanceTimerThenStartPayout;
}

s32 gFinalCounterPosXByPlayer[4] = {0x16000, 0x56000, 0x96000, 0xd6000};
const u32 gKonomamaIconFileIds[4] = {0xcd0e, 0xcd0f, 0xcd10, 0xcd11};
const YByPlayerCountTable gGroupStartPosYByPlayerCount = {0, -0x40000, -0x80000};
KindTableRecord gMultiDiceSceneRecord = {{CreateMultiDiceScene, 0x174, 0x174}, 2, 6, gMultiDiceSceneArchiveSlots};
const IsTopByPlayer gInitialRankMessageFlags = {1, 1, 1, 1};
void MultiDiceScene::AdvanceTimerThenStartPayout() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    IsTopByPlayer winnerFlags = gInitialWinnerFlags;
    s32 bestRepeatKind = 0;
    s32 isTie;
    s32 winnerCount;
    s32 beatenCount;
    winnerCount = gPresentParticipantCount;
    beatenCount = 0;
    isTie = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPlayerDice[i].mIsBeaten = bestRepeatKind;
        }
    }

    s32 zeroWhenBeatenByCompare = 0;
    s32 startIndex = 0;
    s32 zeroWhenDiceFlagged = 0;
    s32 oneWhenBeaten = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerDice[i].mUnk_24 != 0) {
                isTie = zeroWhenDiceFlagged;
                winnerFlags.mIsTopByPlayer[i] = zeroWhenDiceFlagged;
                winnerCount--;
                beatenCount++;
            } else {
                for (s32 j = startIndex; j < 4; j++) {
                    if ((gParticipantFlags[j] & 2) != 0 && i != j) {
                        if (mPlayerDice[j].mUnk_24 == 0 && mPlayerDice[j].mIsBeaten == 0) {
                            s32 compareResult = mPlayerDice[i].CompareByRepeats(&mPlayerDice[j]);
                            if (compareResult == -1 || mPlayerDice[i].mRepeatKind == MULTI_DIE_REPEAT_KIND_NONE) {
                                winnerFlags.mIsTopByPlayer[i] = zeroWhenBeatenByCompare;
                                isTie = zeroWhenBeatenByCompare;
                                winnerCount--;
                                if (mPlayerDice[j].mRepeatKind > bestRepeatKind) {
                                    bestRepeatKind = mPlayerDice[j].mRepeatKind;
                                }
                                beatenCount++;
                                mPlayerDice[i].mIsBeaten = oneWhenBeaten;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && winnerFlags.mIsTopByPlayer[i] != 0) {
            mBlinkingValueMask = mPlayerDice[i].ComputeBlinkingValueMask();
            break;
        }
    }

    if (isTie != 0) {
        StartSound2(NCS_SE_MGM_CASINO_DRAW);
    } else if (winnerFlags.mIsTopByPlayer[gOwnParticipantIndex] != 0) {
        StartSound2(NCS_SE_MGM_CASINO_WIN);
        mDealer.StartWin();
    } else {
        StartSound2(NCS_SE_MGM_CASINO_BAD);
        mDealer.StartFail();
    }
    StartLiveSceneState(0);
    s32 amountPerOpponent = gMultiAmountByRepeatKind[bestRepeatKind];
    for (s32 i = 0; i < 4; i++) {
        gIsWinnerByPlayer[i] = winnerFlags.mIsTopByPlayer[i];
        if ((gParticipantFlags[i] & 2) != 0 && isTie == 0 && winnerFlags.mIsTopByPlayer[i] == 0) {
            for (s32 j = 0; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && winnerFlags.mIsTopByPlayer[j] != 0) {
                    mPlayerCounters[i].AddToTally(amountPerOpponent);
                }
            }
        }
    }

    s32 winnerPayout = amountPerOpponent * beatenCount;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (winnerFlags.mIsTopByPlayer[i] != 0) {
                mIsPayoutShownByPlayer[i] = 1;
                mPayoutAmountByPlayer[i] = winnerPayout;
            } else {
                s16 loserPayout = -(amountPerOpponent * winnerCount);
                mIsPayoutShownByPlayer[i] = 1;
                mPayoutAmountByPlayer[i] = loserPayout;
            }
        }
    }

    StartPayoutTimers();
}

void MultiDiceScene::StartPayoutTimers() {
    mTimer = 120;
    mPayoutStartTimer = 30;
    mPayoutTimer = 60;
    mHandlerFunc = &MultiDiceScene::AdvancePayoutAndSendDiceOffLeft;
}

OamSourceEntry *gMultiDieImages[15] = {
    gImageEntryLists.mFirstFrameEntries, gImageEntryLists.mSecondFrameEntries, gImageEntryLists.mThirdFrameEntries,
    gImageEntryLists.mImageEntryLists[2],   gImageEntryLists.mImageEntryLists[3],    gImageEntryLists.mImageEntryLists[10],
    gImageEntryLists.mImageEntryLists[11],  gImageEntryLists.mImageEntryLists[8],    gImageEntryLists.mImageEntryLists[9],
    gImageEntryLists.mImageEntryLists[4],   gImageEntryLists.mImageEntryLists[5],    gImageEntryLists.mImageEntryLists[6],
    gImageEntryLists.mImageEntryLists[7],   gImageEntryLists.mImageEntryLists[0],    gImageEntryLists.mImageEntryLists[1]};
void MultiDiceScene::AdvancePayoutAndSendDiceOffLeft() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
        if (mPlayerCounters->AdvanceTokenPayoutAndIsDone(&mPayoutStartTimer, &mPayoutTimer) != 0) {
            StartNopHandler();
        }
    }
    if (mTimer != 1) {
        return;
    }
    mBlinkingValueMask = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPlayerDice[i].StartDiceMoveOffLeft();
        }
    }
}

void MultiDiceScene::StartNopHandler() {
    mHandlerFunc = &MultiDiceScene::NopHandler;
}

void MultiDiceScene::NopHandler() {}

void MultiDiceScene::StartCountersToFinalPositions() {
    mIsRoundNumberShown = 0;
    RemoveButtonsOfKind(47);
    mBlinkingValueMask = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            PlaneVector finalPos(gFinalCounterPosXByPlayer[i], 32768);
            mPlayerCounters[i].StartOffsetMoveToPos(&finalPos);
        }
    }
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = &MultiDiceScene::AdvanceCountersToFinalPositions;
}

void MultiDiceScene::AdvanceCountersToFinalPositions() {
    if (AdvanceAllCounterOffsets(mPlayerCounters) == 0) {
        return;
    }
    FlagTopAmountAndStartRankTimer();
}

void MultiDiceScene::FlagTopAmountAndStartRankTimer() {
    RemoveButtonsOfKind(47);
    IsTopByPlayer topFlags = gInitialTopAmountFlags;
    u8 displayBits = gMainDispcntFlags;
    if ((displayBits & 8) != 0) {
        gMainDispcntFlags = displayBits & ~8;
        gMainDispcntFlags |= 1;
    }
    s32 startIndex = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            u8 localPlayer = gOwnParticipantIndex;
            if (i != localPlayer) {
                mPlayerCounters[i].GetAmount();
                mPlayerCounters[localPlayer].GetAmount();
            }
        }
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = startIndex; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && i != j) {
                    if (mPlayerCounters[i].GetAmount() < mPlayerCounters[j].GetAmount()) {
                        topFlags.mIsTopByPlayer[i] = 0;
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (topFlags.mIsTopByPlayer[i] != 0) {
                mPlayerCounters[i].mIsAmountHidden = 1;
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        mIsPayoutShownByPlayer[i] = 0;
        mPayoutAmountByPlayer[i] = 0;
    }
    mTimer = 64;
    mHandlerFunc = &MultiDiceScene::AdvanceTimerThenStartRankMessage;
}

void MultiDiceScene::AdvanceTimerThenStartRankMessage() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    IsTopByPlayer topFlags = gInitialRankMessageFlags;
    s32 zeroWhenAmountDiffers = 0;
    s32 startIndex = 0;
    s32 isAllEqual = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            u8 localPlayer = gOwnParticipantIndex;
            if (i != localPlayer) {
                if (mPlayerCounters[localPlayer].GetAmount() != mPlayerCounters[i].GetAmount()) {
                    isAllEqual = zeroWhenAmountDiffers;
                }
            }
        }
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = startIndex; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && i != j) {
                    if (mPlayerCounters[i].GetAmount() < mPlayerCounters[j].GetAmount()) {
                        topFlags.mIsTopByPlayer[i] = 0;
                    }
                }
            }
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (topFlags.mIsTopByPlayer[i] != 0) {
                mPlayerCounters[i].mIsAmountHidden = 1;
            }
        }
    }
    if (isAllEqual != 0) {
        StartLiveSceneState(12);
    } else {
        s32 rankMessage = 13;
        for (s32 i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) != 0 && i != gOwnParticipantIndex) {
                if (mPlayerCounters[gOwnParticipantIndex].GetAmount() < mPlayerCounters[i].GetAmount()) {
                    rankMessage++;
                }
            }
        }
        if (rankMessage == 13) {
            mDealer.StartWin();
        } else {
            mDealer.StartFail();
        }
        StartLiveSceneState(rankMessage);
    }
    StartNopHandler();
}

s32 MultiDiceScene::DrawObject() {
    mPlayerCycle.DrawCurrentPlayer();
    if (mIsRoundNumberShown != 0) {
        DrawNumberPlusOneAndEntry(mShownRoundIndex, 237, 17, -1, -1);
    }
    mCamera.ResetView();
    YByPlayerCount startPosYTable = gPayoutStartPosYByPlayerCount;
    YByPlayerCount spacingYTable = gPayoutSpacingYByPlayerCount;
    s32 spacingY = spacingYTable.mYByPlayerCount[gPresentParticipantCount - 2];
    s32 nextDrawY = startPosYTable.mYByPlayerCount[gPresentParticipantCount - 2];
    s32 localDrawX = 144;
    s32 localDrawY = 96;
    s32 localDrawMode = 0;
    s32 otherDrawX = 232;
    s32 otherDrawMode = 1;
    s32 alignment = NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X;
    s32 glyphBase = 0;
    u8 currentPlayer;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && mIsPayoutShownByPlayer[i] != 0) {
            s32 drawX;
            s32 drawY;
            s32 drawMode;
            s32 payoutAmount = mPayoutAmountByPlayer[i];
            OamSourceEntry *signImage = gMultiEntryLists[10];
            if (payoutAmount < 0) {
                payoutAmount = -payoutAmount;
                signImage = gMultiEntryLists[16];
            }
            if (i == gOwnParticipantIndex) {
                drawX = localDrawX;
                drawY = localDrawY;
                drawMode = localDrawMode;
            } else {
                PlaneVector counterScreenPos = mPlayerCounters[i].GetAmountPos();
                drawY = nextDrawY + 160;
                drawX = otherDrawX;
                drawMode = otherDrawMode;
                nextDrawY += spacingY;
                if (payoutAmount < 10) {
                    if (payoutAmount > -10) {
                        drawX += 16;
                    }
                }
            }
            DrawNumberByDivision(drawX, drawY, payoutAmount, drawMode, -1, alignment, glyphBase);
            DrawEntryOnScreenWithNullMatrix(signImage, drawX - 16, drawY, drawMode, -1);
            DrawMultiEntryList2(drawX - 32, drawY, drawMode, -1);
        }
    }

    DrawValueColumnAndConfirmButton();
    mTokenPool.DrawLiveItems();
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if ((gMainDispcntFlags & 8) != 0 || mPlayerCounters[i].mLayer != 1) {
                mPlayerCounters[i].DrawMarkerAmountAndTally();
            }
        }
    }

    currentPlayer = mFirstPlayer + (gPlayerOrderIndex & 255) & 3;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && (u32) currentPlayer == i) {
            mPlayerDice[i].DrawDice();
            break;
        }
    }

    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && currentPlayer != i) {
            mPlayerDice[i].DrawDice();
        }
    }

    mDealer.DrawModelsWithLights();
    return 1;
}

s32 MultiDiceScene::Release() {
    return 1;
}

void ResetMultiValueWeights(s32 weight) {
    for (s32 i = 0; i < 6; i++) {
        gMultiValueWeights[i] = weight;
        gMultiReplacedValueCounts[i] = 0;
    }
}

u8 ComputeMultiValueAndLowerWeight(void) {
    u8 drawnValue = 0;
    s32 weightSum = 0;
    for (s32 i = 0; i < 6; i++) {
        weightSum += gMultiValueWeights[i];
    }

    if (weightSum == 0) {
        for (s32 i = 0; i < 6; i++) {
            gMultiValueWeights[i] = gMultiReplacedValueCounts[i];
            gMultiReplacedValueCounts[i] = 0;
            weightSum += gMultiValueWeights[i];
        }
    }
    s32 remainingDraw = (s32) ((AdvanceRandomAndSetCaller() & 0x7fffffff) >> 19) * weightSum >> 12;
    for (s32 i = 0; i < 6; i++) {
        remainingDraw -= gMultiValueWeights[i];
        if (remainingDraw < 0) {
            gMultiValueWeights[i]--;
            drawnValue = i;
            break;
        }
    }

    return drawnValue;
}

s32 MultiDie::GetFirstIndexByState(s32 state) {
    for (s32 i = 0; i < 5; i++) {
        if (state == this[i].mState) {
            return i;
        }
    }
    return -1;
}

s32 MultiDie::CountWithState(s32 state) {
    s32 count = 0;
    for (s32 i = 0; i < 5; i++) {
        if (state == this[i].mState) {
            count++;
        }
    }
    return count;
}

s32 MultiDie::DoesEveryDieHaveState(s32 state) {
    for (s32 i = 0; i < 5; i++) {
        if (state != this[i].mState) {
            return 0;
        }
    }
    return 1;
}

BOOL MultiDie::DoesEveryDieShowFinalImage() {
    for (s32 i = 0; i < 5; i++) {
        if (this[i].mImageIndexFixed < 16384) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 MultiDie::CompareByRepeats(MultiDie *otherDice) {
    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    s16 otherValueCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 topCount = 0;
    s32 secondCount = 0;
    s16 topValue = 6;
    s16 secondValue = 6;
    s32 otherTopCount = 0;
    s32 otherSecondCount = 0;
    s16 otherTopValue = 6;
    s16 otherSecondValue = 6;
    s32 i = 0;
    MultiDie *thisDie = this;
    MultiDie *otherDie = otherDice;
    for (; i < 5; i++) {
        valueCounts[thisDie->mValue]++;
        thisDie++;
        otherValueCounts[otherDie->mValue]++;
        otherDie++;
    }
    for (s32 j = 0; j < 6; j++) {
        s32 valueCount = valueCounts[j];
        if (topCount <= valueCount) {
            secondCount = topCount;
            secondValue = topValue;
            topCount = valueCount;
            topValue = j;
        } else if (secondCount <= valueCount) {
            secondCount = valueCount;
            secondValue = j;
        }
        s32 otherValueCount = otherValueCounts[j];
        if (otherTopCount <= otherValueCount) {
            otherSecondCount = otherTopCount;
            otherSecondValue = otherTopValue;
            otherTopCount = otherValueCount;
            otherTopValue = j;
        } else if (otherSecondCount <= otherValueCount) {
            otherSecondCount = otherValueCount;
            otherSecondValue = j;
        }
    }
    if (topCount == secondCount) {
        if (topValue < secondValue) {
            s16 swapValue = topValue;
            topValue = secondValue;
            secondValue = swapValue;
        }
    }
    if (otherTopCount == otherSecondCount) {
        if (otherTopValue < otherSecondValue) {
            s16 otherSwapValue = otherTopValue;
            otherTopValue = otherSecondValue;
            otherSecondValue = otherSwapValue;
        }
    }
    s32 compareResult;
    if (topCount > otherTopCount) {
        compareResult = 1;
    } else if (topCount < otherTopCount) {
        compareResult = -1;
    } else if (secondCount > otherSecondCount) {
        compareResult = 1;
    } else if (secondCount < otherSecondCount) {
        compareResult = -1;
    } else if (topCount == 1 && otherTopCount == 1) {
        compareResult = 0;
    } else if (topValue > otherTopValue) {
        for (s32 i = 0; i < 5; i++) {
            if (topValue == this[i].mValue) {
                this[i].mIsBlinking = 1;
            }
        }
        compareResult = 1;
    } else if (topValue < otherTopValue) {
        for (s32 i = 0; i < 5; i++) {
            if (otherTopValue == otherDice[i].mValue) {
                otherDice[i].mIsBlinking = 1;
            }
        }
        compareResult = -1;
    } else if (secondCount == 1 && otherSecondCount == 1) {
        for (s32 i = 0; i < 5; i++) {
            if (topValue == this[i].mValue) {
                this[i].mIsBlinking = 1;
            }
            if (otherTopValue == otherDice[i].mValue) {
                otherDice[i].mIsBlinking = 1;
            }
        }
        compareResult = 0;
    } else if (secondValue > otherSecondValue) {
        for (s32 i = 0; i < 5; i++) {
            if (topValue == this[i].mValue || secondValue == this[i].mValue) {
                this[i].mIsBlinking = 1;
            }
        }
        compareResult = 1;
    } else if (secondValue < otherSecondValue) {
        for (s32 i = 0; i < 5; i++) {
            if (otherTopValue == otherDice[i].mValue || otherSecondValue == otherDice[i].mValue) {
                otherDice[i].mIsBlinking = 1;
            }
        }
        compareResult = -1;
    } else {
        for (s32 i = 0; i < 5; i++) {
            if (otherTopValue == otherDice[i].mValue || otherSecondValue == otherDice[i].mValue) {
                otherDice[i].mIsBlinking = 1;
            }
            if (topValue == this[i].mValue || secondValue == this[i].mValue) {
                this[i].mIsBlinking = 1;
            }
        }
        compareResult = 0;
    }
    MultiDie *beatenDice = NULL;
    if (compareResult == -1) {
        beatenDice = this;
    } else if (compareResult == 1) {
        beatenDice = otherDice;
    }
    if (beatenDice != NULL) {
        for (s32 i = 0; i < 5; i++) {
            beatenDice[i].mIsBlinking = 0;
        }
    }
    return compareResult;
}

s32 MultiDie::ComputeRepeatKindAndTopValues(s16 *topValues) {
    s32 kind = MULTI_DIE_REPEAT_KIND_NONE;
    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    s32 topCount = 0;
    s32 secondCount = 0;
    s16 topValue = 6;
    s16 secondValue = 6;
    for (s32 i = 0; i < 5; i++) {
        valueCounts[this[i].mValue]++;
    }
    for (s32 j = 0; j < 6; j++) {
        s32 valueCount = valueCounts[j];
        if (topCount <= valueCount) {
            secondCount = topCount;
            secondValue = topValue;
            topCount = valueCount;
            topValue = j;
        } else if (secondCount <= valueCount) {
            secondCount = valueCount;
            secondValue = j;
        }
    }
    if (topCount == secondCount) {
        if (topValue < secondValue) {
            s16 swapValue = topValue;
            topValue = secondValue;
            secondValue = swapValue;
        }
    }
    switch (topCount) {
        case 2:
            if (secondCount == 2) {
                kind = MULTI_DIE_REPEAT_KIND_TWO_PAIRS;
            } else {
                kind = MULTI_DIE_REPEAT_KIND_ONE_PAIR;
            }
            break;
        case 3:
            if (secondCount == 2) {
                kind = MULTI_DIE_REPEAT_KIND_THREE_AND_PAIR;
            } else {
                kind = MULTI_DIE_REPEAT_KIND_THREE_EQUAL;
            }
            break;
        case 4:
            kind = MULTI_DIE_REPEAT_KIND_FOUR_EQUAL;
            break;
        case 5:
            kind = MULTI_DIE_REPEAT_KIND_FIVE_EQUAL;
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
    return kind;
}

s32 MultiDie::SortByRepeatsAndSetTargets() {
    s32 topCount;
    s32 secondCount;
    s32 k;
    s32 valueCount;
    s32 topValue;
    s32 dieValue;
    s32 swapValue;
    s32 leftIndex;
    s32 leftValue;
    s32 rightValue;
    s32 leftRank;
    s32 rightRank;
    s32 secondValue;
    s16 j;
    s32 sortEnd;

    s16 valueCounts[6] = {0, 0, 0, 0, 0, 0};
    topCount = 0;
    topValue = 6;
    secondCount = 0;
    secondValue = 6;
    for (s16 i = 0; i < 5; i++) {
        valueCounts[this[i].mValue]++;
    }
    for (j = 0; j < 6; j++) {
        valueCount = valueCounts[j];
        if (topCount <= valueCount) {
            secondCount = topCount;
            secondValue = topValue;
            topCount = valueCount;
            topValue = j;
        } else if (secondCount <= valueCount) {
            secondCount = valueCount;
            secondValue = j;
        }
    }
    if (topCount == secondCount && topCount > 1 && secondCount > 1) {
        for (s32 i = 0; i < 5; i++) {
            dieValue = this[i].mValue;
            if (topValue == dieValue) {
                break;
            }
            if (secondValue == dieValue) {
                swapValue = secondValue;
                secondValue = topValue;
                topValue = swapValue;
                break;
            }
        }
    }
    DieOrder order = gInitialDieOrder;
    for (sortEnd = 4; sortEnd > 0; sortEnd--) {
        for (k = 0; k < sortEnd; k++) {
            leftIndex = order.mIndices[k];
            leftValue = this[leftIndex].mValue;
            rightValue = this[order.mIndices[k + 1]].mValue;
            if (leftValue == topValue && topCount > 1) {
                leftRank = -2;
            } else if (leftValue == secondValue && secondCount > 1) {
                leftRank = -1;
            } else {
                leftRank = 0;
            }
            if (rightValue == topValue && topCount > 1) {
                rightRank = -2;
            } else if (rightValue == secondValue && secondCount > 1) {
                rightRank = -1;
            } else {
                rightRank = 0;
            }
            if (leftRank > rightRank) {
                order.mIndices[k] = order.mIndices[k + 1];
                order.mIndices[k + 1] = leftIndex;
            }
        }
    }
    for (s32 i = 0; i < 5; i++) {
        if ((topValue == this[i].mValue && topCount > 1) || (secondValue == this[i].mValue && secondCount > 1)) {
            this[i].mIsRepeated = 1;
        } else {
            this[i].mIsRepeated = 0;
        }
    }
    for (s32 i = 0; i < 5; i++) {
        this[order.mIndices[i]].StartMoveToColumn(i);
    }
    for (s32 i = 0; i < 5; i++) {
        if (i != order.mIndices[i]) {
            return 1;
        }
    }
    return 0;
}

void MultiDie::StartMoveAllToRowY() {
    for (s32 i = 0; i < 5; i++) {
        this[i].mState = MULTI_DIE_STATE_MOVE_TO_ROW_Y;
    }
}

void MultiDie::InitWithHomePosAndOwner(PlaneVector *homePos, PlayerDice *owner) {
    mOwner = owner;
    mPos.mX = homePos->mX;
    PlaneVector *posPtr = &mPos;
    mPos.mY = homePos->mY;
    mHomePos.mX = posPtr->mX;
    mHomePos.mY = posPtr->mY;
    mPos.mY = GetOffscreenPosY();
    mPos.mX = 524288;
    mSpeedPerCall = (ComputePairDifference(&mHomePos, &mPos.mX)).ComputeMultiplied(256);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mImageIndexFixed = 0;
    mIsRevealed = 0;
    mValue = ComputeMultiValueAndLowerWeight();
}

void MultiDie::ResetKeepingHomePos() {
    mPos.mX = mHomePos.mX;
    mPos.mY = mHomePos.mY;
    mPos.mY = GetOffscreenPosY();
    mPos.mX = 524288;
    mSpeedPerCall = (ComputePairDifference(&mHomePos, &mPos.mX)).ComputeMultiplied(256);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mState = MULTI_DIE_STATE_HIDDEN_UNTIL_STARTED;
    mImageIndexFixed = 0;
    mIsRevealed = 0;
    mTimer = 0;
    mIsRepeated = 0;
    mValue = ComputeMultiValueAndLowerWeight();
    mIsBlinking = 0;
}

void MultiDie::AdvanceState() {
    if (mState == MULTI_DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    if (mState == MULTI_DIE_STATE_TIMER_THEN_MOVE_TO_HOME) {
        if (mTimer != 0) {
            ApproachTargetValueHalfword(&mTimer, 0, 1);
            return;
        }
        BOOL isRowReached = ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
        if (ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX) != 0 && isRowReached != 0) {
            if (mOwner->mPlayerIndex == gOwnParticipantIndex) {
                StartSound2(NCS_SE_MGM_C_TURN_ONLY);
            }
            mState = MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED;
            mIsRevealed = 1;
        }
    }
    if (mIsRevealed != 0) {
        ApproachTargetValue(&mImageIndexFixed, 16384, 512);
    } else {
        ApproachTargetValue(&mImageIndexFixed, 0, 512);
    }
    if (mState == MULTI_DIE_STATE_RAISED_UNTIL_CONFIRMED) {
        ApproachTargetValue(&mPos.mY, mHomePos.mY - 65536, 8192);
    } else if (mState == MULTI_DIE_STATE_RETURN_HOME_THEN_SETTLE) {
        BOOL isRowReachedAgain = ApproachTargetValue(&mPos.mY, mHomePos.mY, mSpeedPerCall.mY);
        if (ApproachTargetValue(&mPos.mX, mHomePos.mX, mSpeedPerCall.mX) != 0 && isRowReachedAgain != 0) {
            StartSound2(NCS_SE_MGM_C_TURN_ONLY);
            mState = MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED;
            mIsRevealed = 1;
        }
    } else if (mState == MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED) {
        ApproachTargetValue(&mPos.mY, mHomePos.mY, 16384);
    } else if (mState == MULTI_DIE_STATE_OFFSCREEN_AND_REPLACE && mImageIndexFixed == 0) {
        if (ApproachTargetValue(&mPos.mY, GetOffscreenPosY(), 32768) != 0) {
            mPos.mX = 524288;
            mState = MULTI_DIE_STATE_REPLACED_OFFSCREEN;
            gMultiReplacedValueCounts[mValue]++;
            mValue = ComputeMultiValueAndLowerWeight();
        }
    } else if (mState == MULTI_DIE_STATE_MOVE_TO_TARGET_COLUMN) {
        if (ApproachTargetValue(&mPos.mX, mTargetPos.mX, 24576) != 0) {
            mState = MULTI_DIE_STATE_AT_TARGET_COLUMN;
        }
    } else if (mState == MULTI_DIE_STATE_MOVE_TO_ROW_Y) {
        ApproachTargetValue(&mPos.mY, 524288, 24576);
    } else if (mState == MULTI_DIE_STATE_TIMER_THEN_MOVE_TARGET_X) {
        if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
            ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX);
        }
    }
    PlayerDice *owner = mOwner;
    if (owner->mIsConfirmed != 0) {
        if (mState == MULTI_DIE_STATE_RAISED_UNTIL_CONFIRMED) {
            mState = MULTI_DIE_STATE_OFFSCREEN_AND_REPLACE;
            mIsRevealed = 0;
        }
        return;
    }
    if (owner->mIsConfirmedByTouch != 0) {
        return;
    }
    if (owner->mIsTouchEnabled == 0) {
        return;
    }
    BOOL isPenPressed = FALSE;
    if (gTouchRecords[owner->mPlayerIndex].mDown != 0) {
        if (gTouchRecords[owner->mPlayerIndex].mDownChanged != 0) {
            isPenPressed = 1;
        }
    }
    if (isPenPressed == 0) {
        return;
    }
    u8 oldState = mState;
    if ((u8) (oldState + 254) > 1) {
        return;
    }
    if (mImageIndexFixed != 16384) {
        return;
    }
    s32 penLeft = gTouchRecords[mOwner->mPlayerIndex].mX - (mPos.mX >> 12);
    s32 penTop = gTouchRecords[mOwner->mPlayerIndex].mY - (mPos.mY >> 12);
    if (penLeft > 7 && penLeft < 41 && penTop > -1 && penTop < 49) {
        if (oldState == MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED) {
            StartSound(NCS_SE_MGM_C_UP);
            mState = MULTI_DIE_STATE_RAISED_UNTIL_CONFIRMED;
        } else {
            StartSound(NCS_SE_MGM_C_DOWN);
            mState = MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED;
        }
    }
}

void MultiDie::DrawDieImage(PlaneVector groupPos) {
    if (mState == MULTI_DIE_STATE_HIDDEN_UNTIL_STARTED) {
        return;
    }
    if (mIsBlinking != 0) {
        if ((gElapsedFrames & 8) != 0) {
            return;
        }
    }
    PlaneVector screenPos;
    if (mOwner->mPlayerIndex == gOwnParticipantIndex) {
        screenPos = mPos.ComputeSum(&groupPos.mX);
    } else {
        screenPos.mX = (s32) (((s64) (mPos.mX - 180224) * 3277 + 2048) >> 12) + 180224;
        screenPos.mY = mPos.mY;
        screenPos.mX += groupPos.mX;
        screenPos.mY += groupPos.mY;
    }
    s32 imageIndex = (mValue + 1) * 5;
    s32 drawX = (screenPos.mX >> 12) + 24;
    s32 drawY = (screenPos.mY >> 12) + 24;
    if (mOwner->mPlayerIndex == gOwnParticipantIndex || mOwner->mIsImageProgressShown != 0) {
        imageIndex += mImageIndexFixed >> 12;
    }
    if (mOwner->mLayer == 0) {
        DrawEntriesOnLower(gMultiDieImages[gMultiDieImageIndices[imageIndex]], drawX, drawY, -1, 1);
    } else {
        DrawEntriesOnUpper(gMultiDieImages[gMultiDieImageIndices[imageIndex]], drawX, drawY, -1, 1);
    }
}

s32 MultiDie::GetOffscreenPosY() {
    return -393216;
}

void MultiDiceScene::DrawValueColumn() {
    s32 columnTop = 176;
    for (s32 i = 0; i < 6; i++) {
        BOOL isBlinkValue = (mBlinkingValueMask & 1 << i) != 0;
        s32 variant = 0;
        if (isBlinkValue == 0) {
        } else {
            if ((gElapsedFrames & 8) != 0) {
                variant = 1;
            }
        }
        DrawEntriesOnLower(gMultiValueImageLists[i][variant], 20, columnTop, -1, -1);
        columnTop -= 16;
    }
}

void MultiDiceScene::DrawValueColumnAndConfirmButton() {
    DrawValueColumn();
    u8 currentPlayer = (mFirstPlayer + (gPlayerOrderIndex & 255)) & 3;
    if (currentPlayer != gOwnParticipantIndex) {
        return;
    }
    if (mPlayerDice[gOwnParticipantIndex].DoesEveryDieShowFinalImageAtZeroX() == 0) {
        return;
    }
    if (mPlayerDice[gOwnParticipantIndex].mIsConfirmedByTouch != 0) {
        return;
    }
    if (IsConfirmHandlerAndGroupsAtTargets() == 0) {
        return;
    }
    if (mPlayerDice[gOwnParticipantIndex].DoesEveryDieHaveState(MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED) == 0) {
        DrawEntriesOnLower(gConfirmButtonEntries.mNotAllDiceHomeEntries, 128, 48, -1, -1);
    } else {
        DrawEntriesOnLower(gConfirmButtonEntries.mAllDiceHomeEntries, 128, 48, -1, -1);
    }
}

void MultiDie::StartMoveToColumn(s32 column) {
    mTargetPos.mX = (column * 40 + 44) << 12;
    mTargetPos.mY = 524288;
    mState = MULTI_DIE_STATE_MOVE_TO_TARGET_COLUMN;
}

void MultiDie::StartMoveOffLeft() {
    mTargetPos.mX = -327680;
    mTargetPos.mY = mPos.mY;
    mTimer = (524288 - mPos.mX) / 65536;
    mSpeedPerCall.mX = 65536;
    mSpeedPerCall.mY = 0;
    mState = MULTI_DIE_STATE_TIMER_THEN_MOVE_TARGET_X;
}

PlayerDice::PlayerDice() : mDice(0), mPos(0, 0), mTargetPos(0, 0) {}

PlayerDice::~PlayerDice() {}

void PlayerDice::InitDiceAtColumns(MultiDie *dice, u8 playerIndex) {
    mDice = dice;
    mPlayerIndex = playerIndex;
    s32 columnPos = 44;
    for (s32 i = 0; i < 5; columnPos += 40, i++) {
        PlaneVector startPos(columnPos << 12, 524288);
        mDice[i].InitWithHomePosAndOwner(&startPos, this);
        startPos.mY = 65536;
    }
}

void PlayerDice::ResetFlagsAndDice() {
    mIsConfirmed = 0;
    mIsConfirmedByTouch = 0;
    mIsTouchEnabled = 0;
    mIsImageProgressShown = 0;
    mLayer = 0;
    mUnk_24 = 0;
    for (s32 i = 0; i < 5; i++) {
        mDice[i].ResetKeepingHomePos();
    }
}

BOOL PlayerDice::AdvanceDiceAndPos() {
    for (s32 i = 0; i < 5; i++) {
        mDice[i].AdvanceState();
    }
    return ApproachTargetPairByDistance(&mPos, &mTargetPos, 32768);
}

void PlayerDice::DrawDice() {
    for (s32 i = 4; i >= 0; i--) {
        mDice[i].DrawDieImage(mPos);
    }
}

void PlayerDice::StartDiceMoveOffLeft() {
    for (s32 i = 4; i >= 0; i--) {
        mDice[i].StartMoveOffLeft();
    }
}

s32 PlayerDice::DoesEveryDieHaveState(s32 state) {
    return mDice->DoesEveryDieHaveState(state);
}

BOOL PlayerDice::DoesEveryDieShowFinalImageAtZeroX() {
    if (mDice->DoesEveryDieShowFinalImage() != 0) {
        if (mPos.mX == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void PlayerDice::StartDieByCount(s32 count) {
    s32 dieIndex = count - 1;
    if (count == 0) {
        return;
    }
    MultiDie *die = &mDice[dieIndex];
    if (die->mState == MULTI_DIE_STATE_HIDDEN_UNTIL_STARTED) {
        die->mState = MULTI_DIE_STATE_TIMER_THEN_MOVE_TO_HOME;
    }
}

BOOL PlayerDice::TryConfirmByTouch() {
    if (mIsConfirmedByTouch == 0 && DoesEveryDieShowFinalImageAtZeroX() != 0) {
        u8 playerIndex = mPlayerIndex;
        BOOL isPressed = FALSE;
        if (gTouchRecords[playerIndex].mDown != 0 && gTouchRecords[playerIndex].mDownChanged != 0) {
            isPressed = TRUE;
        }
        if (isPressed != 0) {
            s32 penLeft = gTouchRecords[playerIndex].mX;
            s32 penTop = gTouchRecords[playerIndex].mY;
            if (DoesEveryDieHaveState(MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED) != 0) {
                s32 distLeft = penLeft - 128;
                if (distLeft < 0) {
                    distLeft = -distLeft;
                }
                if (distLeft < 72) {
                    s32 distTop = penTop - 48;
                    if (distTop < 0) {
                        distTop = -distTop;
                    }
                    if (distTop < 20) {
                        mIsConfirmed = 1;
                        mIsConfirmedByTouch = 1;
                        StartSound2(NCS_SE_MGM_C_CHANGE);
                        return TRUE;
                    }
                }
            } else {
                s32 distLeftRaised = penLeft - 128;
                if (distLeftRaised < 0) {
                    distLeftRaised = -distLeftRaised;
                }
                if (distLeftRaised < 72) {
                    s32 distTopRaised = penTop - 48;
                    if (distTopRaised < 0) {
                        distTopRaised = -distTopRaised;
                    }
                    if (distTopRaised < 20) {
                        mIsConfirmed = 1;
                        mIsConfirmedByTouch = 1;
                        StartSound2(NCS_SE_MGM_C_CHANGE);
                        s32 raisedCount = 0;
                        for (s32 i = 0; i < 5; i++) {
                            if (mDice[i].mState == MULTI_DIE_STATE_RAISED_UNTIL_CONFIRMED) {
                                raisedCount++;
                            }
                        }
                        if (mPlayerIndex == gOwnParticipantIndex) {
                            if (raisedCount < 2) {
                                StartSound2(NCS_SE_MGM_C_TURN_ONLY);
                            } else {
                                StartSound2(NCS_SE_MGM_C_TURN_ALL1);
                            }
                        }
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

BOOL PlayerDice::AdvanceDiceRerollsAndIsDone(Dealer *rerollSource) {
    if (mIsConfirmedByTouch != 0) {
        if (DoesEveryDieHaveState(MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED) != 0) {
            if (DoesEveryDieShowFinalImageAtZeroX() != 0) {
                return TRUE;
            }
        }
    }
    if (rerollSource->IsReady() != 0) {
        s32 rerolledCount = mDice->CountWithState(MULTI_DIE_STATE_REPLACED_OFFSCREEN);
        if (rerolledCount != 0) {
            mDiceRerollsRemaining = 0;
            rerollSource->mUnk_2ea = 0;
            rerollSource->StartDeal(rerolledCount, &mDiceRerollsRemaining);
        }
    } else {
        s32 rerolledIndex = mDice->GetFirstIndexByState(MULTI_DIE_STATE_REPLACED_OFFSCREEN);
        if (rerolledIndex > -1) {
            if (mDiceRerollsRemaining != 0) {
                mDice[rerolledIndex].mState = MULTI_DIE_STATE_RETURN_HOME_THEN_SETTLE;
                mDiceRerollsRemaining--;
            }
        }
    }
    return FALSE;
}

s32 PlayerDice::SortDiceByRepeatsAndSetTargets() {
    return mDice->SortByRepeatsAndSetTargets();
}

void PlayerDice::StartRevealAndMoveAllToRowY() {
    if (mIsImageProgressShown == 0) {
        mIsImageProgressShown = 1;
    }
    for (s32 i = 0; i < 5; i++) {
        mDice[i].mIsRevealed = 1;
        mDice[i].mImageIndexFixed = 0;
    }
    mDice->StartMoveAllToRowY();
}

u8 PlayerDice::RefreshRepeatKindAndTopValues() {
    mRepeatKind = mDice->ComputeRepeatKindAndTopValues(&mTopValue);
    return mRepeatKind;
}

s32 PlayerDice::CompareByRepeats(PlayerDice *otherDice) {
    return mDice->CompareByRepeats(otherDice->mDice);
}

s32 PlayerDice::ComputeBlinkingValueMask() {
    s32 valueMask = 0;
    s32 i = 0;
    MultiDie *currentDie = mDice;
    for (; i < 5; i++) {
        if (currentDie->mIsBlinking != 0) {
            valueMask |= 1 << mDice[i].mValue;
        }
        currentDie++;
    }
    return valueMask;
}

TokenPayoutCounter::TokenPayoutCounter() : mOffsetPos(0, 0) {}

void TokenPayoutCounter::InitForPlayerWithAmount(s32 amount, s32 playerIndex) {
    PlayerCounter::InitForPlayerWithAmount(amount, playerIndex);
    mAmountPos.mX = 32768;
    mAmountPos.mY = 655360;
    mTouchPos.mX = 524288;
    mTouchPos.mY = 81920;
    if (playerIndex == gOwnParticipantIndex) {
        mTallyPos.mX = 851968;
        mTallyPos.mY = 65536;
        mMarkerPos.mX = 65536;
        mMarkerPos.mY = 65536;
        mAmountPos.mX = 32768;
        mAmountPos.mY = 163840;
    } else {
        mTallyPos.mX = 851968;
        mTallyPos.mY = 524288;
        mMarkerPos.mX = 65536;
        mMarkerPos.mY = 557056;
        mAmountPos.mX = 32768;
        mAmountPos.mY = 655360;
    }
    mTouchPos.mX = 524288;
    mTouchPos.mY = 81920;
}

PlaneVector TokenPayoutCounter::GetAmountPos() {
    PlaneVector anchoredAmountPos = mAmountPos.ComputeSum(&mAnchorPos->mX);
    PlaneVector amountPos = anchoredAmountPos.ComputeSum(&mOffsetPos.mX);
    return amountPos;
}

PlaneVector TokenPayoutCounter::GetTouchPos() {
    return PlayerCounter::GetTouchPos();
}

PlaneVector TokenPayoutCounter::GetTallyPos() {
    return mTallyPos.ComputeSum(&mAnchorPos->mX);
}

PlaneVector TokenPayoutCounter::GetMarkerPos() {
    PlaneVector anchoredMarkerPos = mMarkerPos.ComputeSum(&mAnchorPos->mX);
    PlaneVector markerPos = anchoredMarkerPos.ComputeSum(&mOffsetPos.mX);
    return markerPos;
}

BOOL TokenPayoutCounter::AdvanceTokenPayoutAndIsDone(s16 *payoutStartTimer, s16 *payoutTimer) {
    if (ApproachTargetValueHalfword(payoutTimer, 0, 1) == 0) {
        return FALSE;
    }
    BOOL hasWinner = FALSE;
    PlaneVector winnerOffsetPos(458752, 0);
    BOOL isAllArrived = TRUE;
    if (gTallyTotal <= 0) {
        BOOL isPoolTimerZero = gLivePool->mTimer == 0 ? TRUE : FALSE;
        if (isPoolTimerZero != 0) {
            winnerOffsetPos.mX = 0;
            winnerOffsetPos.mY = 0;
        }
    }
    s32 i = 0;
    TokenPayoutCounter *counter = this;
    for (; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && gIsWinnerByPlayer[i] != 0) {
            if (ApproachTargetPairByDistance(&counter->mOffsetPos, &winnerOffsetPos, 16384) == 0) {
                isAllArrived = FALSE;
            }
            hasWinner = TRUE;
        }
        counter++;
    }
    if (hasWinner == 0) {
        return TRUE;
    }
    if (isAllArrived == 0) {
        return FALSE;
    }
    if (ApproachTargetValueHalfword(payoutStartTimer, 0, 1) == 0) {
        return FALSE;
    }
    if (gTallyTotal <= 0) {
        BOOL isPoolTimerZeroAgain = gLivePool->mTimer == 0 ? TRUE : FALSE;
        if (isPoolTimerZeroAgain != 0) {
            return TRUE;
        }
    }
    if ((gElapsedFrames & 3) == 0) {
        s32 hasMoved = 0;
        for (s32 j = 0; j < 4; j++) {
            if ((gParticipantFlags[j] & 2) != 0 && gIsWinnerByPlayer[j] != 0) {
                s32 k = 0;
                TokenPayoutCounter *loserCounter = this;
                for (; k < 4; k++) {
                    if ((gParticipantFlags[k] & 2) != 0 && loserCounter->GetTally() != 0 && gIsWinnerByPlayer[k] == 0) {
                        loserCounter->RemoveFromTally(1);
                        loserCounter->RemoveFromAmount(1);
                        PlaneVector tokenPos = loserCounter->GetAmountPos();
                        StartTokenToAmount(tokenPos, j, 1, loserCounter->mLayer);
                        hasMoved = 1;
                    }
                    loserCounter++;
                }
            }
        }
        if (hasMoved != 0) {
            StartSound2(NCS_SE_MGM_COIN_GET);
            if (gTallyTotal == 0) {
                *payoutTimer = 92;
            }
        }
    }
    return FALSE;
}

void TokenPayoutCounter::StartOffsetMoveToPos(PlaneVector *point) {
    mTargetOffsetPos = ComputePairDifference(&ComputePairDifference(point, &mAnchorPos->mX), &mMarkerPos.mX);
    if (mLayer == 1) {
        mOffsetPos.mY -= (GetScreenGap() + 192) << 12;
        mLayer = -1;
    }
    mSpeedPerCall = (ComputePairDifference(&mOffsetPos, &mTargetOffsetPos.mX)).ComputeLength();
    mSpeedPerCall = mSpeedPerCall / 32;
}

BOOL AdvanceAllCounterOffsets(TokenPayoutCounter *counters) {
    BOOL areAllArrived = TRUE;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (ApproachTargetPairByDistance(&counters->mOffsetPos, &counters->mTargetOffsetPos,
                                             counters->mSpeedPerCall) == 0) {
                areAllArrived = FALSE;
            }
        }
        counters++;
    }
    return areAllArrived;
}

TokenPayoutCounter::~TokenPayoutCounter() {}

MultiDie::~MultiDie() {}

LiveToken::~LiveToken() {}

