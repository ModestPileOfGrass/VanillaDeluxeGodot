#include "ov129/multi_player_card_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov129/multi_dice_scene.h"
#include "ov129/suit_order_by_suit.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/player_counter_tally.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/acted_player_count.h"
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
#include "registers.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "timing.h"

const IsTopByPlayerFlags gRankTimerTopFlagsInitial = {1, 1, 1, 1};
s32 gMultiPlayerCardSceneArchiveSlots[5] = {0x12, 0xe, 0xd, 0x21, 0x2f};
const IsTopByPlayerFlags gWinnerFlagsInitial = {1, 1, 1, 1};
s32 gPlayerOrderOffset;

static inline u8 ComputeRankStrength(u8 rankIndex) {
    if (rankIndex == 0) {
        return 12;
    }
    return rankIndex - 1;
}

const YByPlayerCountTable gOtherStartPosYByPlayerCount = {-0x1000, -0x48000, -0x70000};

const IsTopByPlayerFlags gRankMessageTopFlagsInitial = {1, 1, 1, 1};

PlayerCard::PlayerCard() {}

Process *CreateMultiPlayerCardScene(void) {
    return new MultiPlayerCardScene();
}

s32 MultiPlayerCardScene::TryInitOnCreate() {
    SetScreenGap(16);
    LoadMainBg3();
    void *bgCharFile = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_BG_CARD_ROLE_NCG_BIN);
    void *bgPaletteFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_ROLE_NCL_BIN);
    void *bgScreenFile = LoadFileToHeapAndStoreCache(FILE_CARD_US_D_2D_MG_BG_CARD_NOW_BETGOLD_NSC_BIN);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x410;
    UncompressToHalfwords(bgCharFile, G2_GetBG2CharPtr());
    GX_LoadBGPltt(bgPaletteFile, 448, 64);
    GX_LoadBG2Scr(bgScreenFile, 0, 2048);
    FreeBlockIfNotNull(bgCharFile);
    FreeBlockIfNotNull(bgPaletteFile);
    FreeBlockIfNotNull(bgScreenFile);
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 4, 24, 14, 7);
    LoadSubBg3();
    gMainDispcntFlags = 17;
    gSubDispcntFlags = 24;
    void *objCharFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_US_D_2D_MGVS_TORANPU_NCG_BIN);
    void *objPaletteFile = LoadFileToHeapAndStoreCache(FILE_TRANPU_D_2D_MGVS_TORANPU_NCL_BIN);
    UncompressToHalfwords(objCharFile, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteFile, 0, 256);
    UncompressToHalfwords(objCharFile, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteFile, 0, 256);
    FreeBlockIfNotNull(objCharFile);
    FreeBlockIfNotNull(objPaletteFile);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mCamera.ResetView();
    if (mDealer.LoadModelsAndStart() == 0) {
        return FALSE;
    }
    mTokenPool.InitSlots(mTokenSlots, 64, 32);
    for (s32 i = 0; i < 4; i++) {
        mPlayerCounters[i].InitForPlayerWithAmount(30, (u8) i);
    }
    mTimer = 0;
    mUnk_1a2e = 0;
    gSlideSpeedPerCall = 8;
    gThirdKindX = 128;
    gThirdKindY = 160;
    SetKindLayer(0);
    mRoundIndex = 0;
    mShownRoundIndex = 0;
    mIsRoundNumberShown = 1;
    for (s32 j = 0; j < 4; j++) {
        if ((gParticipantFlags[j] & 2) != 0) {
            PlaneVector startPos = PlaneVector(0x80000, 0x80000);
            mPlayerCards[j].InitWithHomePosAndPlayerIndex(&startPos, j);
            startPos.mY = 0x10000;
        }
    }
    s32 roundLimit = 3;
    switch (gSelectedLevel) {
        case 1:
            roundLimit = 5;
            break;
        case 2:
            roundLimit = 7;
            break;
    }
    mRoundCount = roundLimit;
    ResetForStartCode(-1);
    return TRUE;
}

void MultiPlayerCardScene::ResetForStartCode(s32 startCode) {
    if (startCode == 0) {
        mShownRoundIndex++;
    }
    ResetDeckMasks(5);
    gTallyTotal = 0;
    gHighestTally = 0;
    gConfirmedCount = 0;
    mTokenPool.ClearSlots();
    YByPlayerCountTable startPosYByCount = gOtherStartPosYByPlayerCount;
    YByPlayerCountTable spacingYByCount = gOtherSpacingYByPlayerCount;
    s32 countIndex = gPresentParticipantCount - 2;
    PlaneVector otherPos = PlaneVector(0, startPosYByCount.mYByPlayerCount[countIndex]);
    s32 playerSpacing = spacingYByCount.mYByPlayerCount[countIndex];
    for (s32 i = 0; i < 4; i++) {
        mPlayerCounters[i].ResetCounterState();
        if (i == gOwnParticipantIndex) {
            mPlayerCounters[i].mLayer = 0;
            mPlayerCounters[i].mOffsetPos.mX = 0;
            mPlayerCounters[i].mOffsetPos.mY = 0;
            mPlayerCards[i].mOffsetPos.mX = 0;
            mPlayerCards[i].mOffsetPos.mY = 0x8000;
        } else {
            mPlayerCounters[i].mLayer = 1;
            mPlayerCounters[i].mOffsetPos.mX = otherPos.mX;
            mPlayerCounters[i].mOffsetPos.mY = otherPos.mY;
            mPlayerCards[i].mOffsetPos.mX = otherPos.mX;
            mPlayerCards[i].mOffsetPos.mY = otherPos.mY;
            otherPos.mY += playerSpacing;
        }
        PlaneVector tallyScreenPos = mPlayerCounters[i].GetTallyPos();
        PlaneVector amountScreenPos = mPlayerCounters[i].GetAmountPos();
        if (i != gOwnParticipantIndex) {
            tallyScreenPos.mY -= (GetScreenGap() + 192) << 12;
            amountScreenPos.mY -= (GetScreenGap() + 192) << 12;
        }
    }
    for (s32 j = 0; j < 4; j++) {
        if ((gParticipantFlags[j] & 2) != 0) {
            mPlayerCards[j].ResetWithNewDeckIndex();
        }
    }
    {
        PlaneVector zeroOffsetPos(0, 0);
        PlaneVector zeroPair(0, 0);
        mOwnOffsetPos.mX = zeroOffsetPos.mX;
        mOwnOffsetPos.mY = zeroOffsetPos.mY;
        gPlayerOrderOffset = zeroPair.mY;
        gActedPlayerCount = zeroPair.mX;
    }
    mIsPayoutShown = 0;
    if (startCode == 0) {
        StartArrival();
    } else {
        StartFirstPlayerCycle();
    }
}

BOOL MultiPlayerCardScene::DoesAnotherRoundRemain() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerCounters[i].GetAmount() == 0) {
                return FALSE;
            }
        }
    }
    return mRoundIndex < mRoundCount ? TRUE : FALSE;
}

BOOL MultiPlayerCardScene::TryAllowSceneFinish(s32 requestCode) {
    if (IsValueBetweenInclusive(requestCode, 13, 16) != 0 || requestCode == 12) {
        return TRUE;
    }
    if (mHandlerFunc == &MultiPlayerCardScene::NopHandler) {
        if (DoesAnotherRoundRemain() != 0) {
            return TRUE;
        }
        StartCountersToFinalPositions();
    }
    return FALSE;
}

void MultiPlayerCardScene::NotifyDealCycleReached() {}

u64 gDeckRefillMask;

s32 MultiPlayerCardScene::AdvanceOnExecute() {
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    mAdvanceFrames++;
    mDealer.AdvanceHandlerLightsAndPathModel();
    mTokenPool.AdvanceLiveListAndTimer();
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPlayerCards[i].AdvanceByState();
        }
    }
    (this->*mHandlerFunc)();
    for (s32 j = 0; j < 4; j++) {
        mPlayerCounters[j].AdvanceTouchInput();
    }
    return 1;
}

s32 gCounterPosXByPlayer[4] = {0x18000, 0x58000, 0x98000, 0xd8000};

void MultiPlayerCardScene::StartFirstPlayerCycle() {
    gMainDispcntFlags &= ~4;
    if ((gMainDispcntFlags & 8) != 0) {
        gMainDispcntFlags &= ~8;
        gMainDispcntFlags |= 1;
    }
    mTimer = 1;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceFirstPlayerCycle;
}

void MultiPlayerCardScene::AdvanceFirstPlayerCycle() {
    if (mTimer == 1) {
        mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
        mTimer = 0;
        return;
    }
    if ((mPlayerCycle.mTimer < 0 ? TRUE : FALSE) == 0) {
        return;
    }
    StartArrival();
}

OamSourceEntry **gCardImageEntryListsPointer = gCardImageEntryLists;

void MultiPlayerCardScene::StartArrival() {
    mCardStartsRemaining = 0;
    mDealer.StartShuffleThenDeal(4, 1, &mCardStartsRemaining);
    mDealer.mUnk_2ea = 1;
    mDealer.mMode = DEALER_MODE_DEAL_END_SECOND;
    mTimer = 2 * FRAMES_PER_SECOND;
    if ((gMainDispcntFlags & 8) != 0) {
        gMainDispcntFlags &= ~12;
        gMainDispcntFlags |= 1;
    }
    mHandlerFunc = &MultiPlayerCardScene::AdvanceArrivalAndStartTokens;
}

void MultiPlayerCardScene::AdvanceArrivalAndStartTokens() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        if (mTimer == 1) {
            RemoveButtonsOfKind(47);
        } else if (mTimer == 119) {
            OpenButton(mRoundIndex + 32, 128, 96, 0, -1, 4);
        }
    }
    if (mDealer.IsReady() != 0) {
        for (s32 i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) != 0) {
                mPlayerCounters[i].StartTokensFromAmountToTally(1);
            }
        }
        gPlayerOrderOffset = -1;
        gCurrentBannerId = 47;
        AdvancePlayerOrderAndIsDone();
        return;
    }
    if (mCardStartsRemaining <= 0) {
        return;
    }
    if ((gMainDispcntFlags & 8) == 0) {
        gMainDispcntFlags |= 12;
        gMainDispcntFlags &= ~1;
    }
    for (s32 j = 0; j < 4; j++) {
        if ((gParticipantFlags[j] & 2) != 0) {
            mPlayerCards[j].mState = PLAYER_CARD_STATE_MOVE_TO_TARGET;
        }
    }
    mCardStartsRemaining--;
}

const YByPlayerCountTable gOtherSpacingYByPlayerCount = {0, 0x38000, 0x38000};

BOOL MultiPlayerCardScene::AdvancePlayerOrderAndIsDone() {
    if (DoesAnyPlayerRemainToAct() != 0) {
        s32 orderOffset = gPlayerOrderOffset + 1;
        gPlayerOrderOffset = orderOffset;
        u8 playerInOrder = mFirstPlayer + (u8) orderOffset & 3;
        if (orderOffset < 4 && (gParticipantFlags[playerInOrder] & 2) != 0) {
            RemoveButtonsOfKind(gCurrentBannerId);
            gActedPlayerCount++;
            OpenButton(playerInOrder + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 119, 0, -1, 4);
            gCurrentBannerId = playerInOrder + 28u;
            mTimer = 20;
            if (mHandlerFunc == &MultiPlayerCardScene::AdvanceArrivalAndStartTokens) {
                mPlayerCounters[playerInOrder].mRaiseLimit = 4;
            } else {
                mPlayerCounters[playerInOrder].mRaiseLimit = 5;
            }
        }
        mHandlerFunc = &MultiPlayerCardScene::AdvanceConfirmByPlayerOrder;
        return FALSE;
    }
    gPlayerOrderOffset = 0;
    RemoveButtonsOfKind(gCurrentBannerId);
    StartOwnOffsetMove();
    return TRUE;
}

void MultiPlayerCardScene::AdvanceConfirmByPlayerOrder() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    while (gPlayerOrderOffset < 4) {
        u8 playerInOrder = (mFirstPlayer + (u8) gPlayerOrderOffset) & 3;
        if ((gParticipantFlags[playerInOrder] & 2) != 0) {
            s32 playerSlot = playerInOrder;
            if (mPlayerCounters[playerSlot].mIsTouchEnabled == 0) {
                if (mPlayerCounters[playerSlot].GetAmount() == 0 && (gLivePool->mTimer == 0 ? TRUE : FALSE) != 0) {
                    mPlayerCounters[playerSlot].mIsConfirmed = 0;
                    mPlayerCounters[playerSlot].mIsMarkerHidden = 0;
                    AdvancePlayerOrderAndIsDone();
                    return;
                }
                mPlayerCounters[playerSlot].mIsMarkerHidden = 1;
                mPlayerCounters[playerSlot].mIsTouchEnabled = 1;
                mPlayerCounters[playerSlot].mRaiseCount = 0;
                mPlayerCounters[playerSlot].mGiveUpTimer = 0;
                mPlayerCounters[playerSlot].mOffsetY = -0xc0000;
                s32 topTally = gHighestTally;
                if (mPlayerCounters[playerSlot].GetTally() < topTally) {
                    mPlayerCounters[playerSlot].mCanGiveUp = 1;
                } else {
                    mPlayerCounters[playerSlot].mCanGiveUp = 0;
                }
            }
            if (mPlayerCounters[playerSlot].mIsConfirmed == 0) {
                return;
            }
            mPlayerCounters[playerSlot].mIsTouchEnabled = 0;
            if ((gLivePool->mTimer == 0 ? TRUE : FALSE) == 0) {
                return;
            }
            mPlayerCounters[playerSlot].mIsConfirmed = 0;
            mPlayerCounters[playerSlot].mIsMarkerHidden = 0;
            if (AdvancePlayerOrderAndIsDone() == 0) {
                return;
            }
            if (mPlayerCounters[playerSlot].mHasGivenUp != 0) {
                return;
            }
            StartSound2(NCS_SE_MGM_C_CHANGE);
            return;
        } else {
            AdvancePlayerOrderAndIsDone();
        }
    }
    if (DoesAnyPlayerRemainToAct() != 0) {
        gPlayerOrderOffset = -1;
        AdvancePlayerOrderAndIsDone();
    } else {
        gPlayerOrderOffset = 0;
        StartOwnOffsetMove();
    }
}

void MultiPlayerCardScene::StartOwnOffsetMove() {
    mHandlerFunc = &MultiPlayerCardScene::AdvanceOwnOffsetMove;
}

void MultiPlayerCardScene::AdvanceOwnOffsetMove() {
    if (ApproachTargetValue(&mOwnOffsetPos.mY, -0x70000, 0x6000) == 0) {
        return;
    }
    CountRoundAndStartReveal();
}

void MultiPlayerCardScene::CountRoundAndStartReveal() {
    mRoundIndex++;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceStartOwnReveal;
}

void MultiPlayerCardScene::AdvanceStartOwnReveal() {
    StartOwnReveal();
}

void MultiPlayerCardScene::StartOwnReveal() {
    mTimer = FRAMES_PER_SECOND;
    mPlayerCards[gOwnParticipantIndex].mIsFaceUp = 1;
    PlayerCard *ownCard = &mPlayerCards[gOwnParticipantIndex];
    ownCard->mImageIndexFixed = 0;
    ownCard->mIsRevealed = 1;
    StartSound2(NCS_SE_MGM_C_TURN_POKER);
    mPlayerCards[gOwnParticipantIndex].mState = PLAYER_CARD_STATE_MOVE_TO_FIXED_Y;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceTimerThenStartWinnerTimer;
}

void MultiPlayerCardScene::AdvanceTimerThenStartWinnerTimer() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    StartWinnerTimer();
}

void MultiPlayerCardScene::StartWinnerTimer() {
    mTimer = 2 * FRAMES_PER_SECOND;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceTimerThenFlagWinners;
}

void MultiPlayerCardScene::AdvanceTimerThenFlagWinners() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    IsTopByPlayerFlags winnerFlags = gWinnerFlagsInitial;
    for (s32 i = 0; i < 4; i++) {
        if (mPlayerCounters[i].mHasGivenUp != 0) {
            winnerFlags.mIsTopByPlayer[i] = 0;
        } else {
            for (s32 j = 0; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && i != j && mPlayerCounters[j].mHasGivenUp == 0) {
                    if (ComputeRankStrength(mPlayerCards[i].mRankIndex) <
                        ComputeRankStrength(mPlayerCards[j].mRankIndex)) {
                        winnerFlags.mIsTopByPlayer[i] = 0;
                        break;
                    }
                    if (ComputeRankStrength(mPlayerCards[i].mRankIndex) ==
                            ComputeRankStrength(mPlayerCards[j].mRankIndex) &&
                        mPlayerCards[i].mSuitOrder < mPlayerCards[j].mSuitOrder) {
                        winnerFlags.mIsTopByPlayer[i] = 0;
                        break;
                    }
                }
            }
        }
    }
    for (s32 k = 0; k < 4; k++) {
        if ((gParticipantFlags[k] & 2) != 0) {
            if (winnerFlags.mIsTopByPlayer[k] != 0) {
                mPlayerCards[k].mIsBlinking = 1;
            }
        }
    }
    s32 payoutAmount;
    if (winnerFlags.mIsTopByPlayer[gOwnParticipantIndex] != 0) {
        s32 potAmount = gTallyTotal;
        payoutAmount = potAmount - mPlayerCounters[gOwnParticipantIndex].GetTally();
        mDealer.StartWin();
        StartSound2(NCS_SE_MGM_CASINO_WIN);
    } else {
        payoutAmount = -mPlayerCounters[gOwnParticipantIndex].GetTally();
        mDealer.StartFail();
        StartSound2(NCS_SE_MGM_CASINO_BAD);
    }
    mIsPayoutShown = 1;
    mPayoutAmount = payoutAmount;
    StartLiveSceneState(0);
    for (s32 playerIndex = 0; playerIndex < 4; playerIndex++) {
        gIsWinnerByPlayer[playerIndex] = winnerFlags.mIsTopByPlayer[playerIndex];
    }
    StartPayoutTimers();
}

void MultiPlayerCardScene::StartPayoutTimers() {
    mTimer = 2 * FRAMES_PER_SECOND;
    mPayoutTimer = FRAMES_PER_SECOND;
    mUnk_1a1e = 0;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceTimerAndTallyPayout;
}

void MultiPlayerCardScene::AdvanceTimerAndTallyPayout() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    if (AdvanceTallyPayoutAndIsDone(mPlayerCounters, &mPayoutTimer, &mUnk_1a1e) == 0) {
        return;
    }
    StartNopHandler();
}

void MultiPlayerCardScene::StartNopHandler() {
    mHandlerFunc = &MultiPlayerCardScene::NopHandler;
}

void MultiPlayerCardScene::NopHandler() {}

void MultiPlayerCardScene::StartCountersToFinalPositions() {
    mIsRoundNumberShown = 0;
    RemoveButtonsOfKind(47);
    mIsPayoutShown = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            {
                PlaneVector homePos(gCounterPosXByPlayer[i], 0x8000);
                mPlayerCounters[i].StartOffsetMoveToPos(&homePos);
            }
            mPlayerCounters[i].mIsTallyShown = 0;
            mPlayerCards[i].StartMoveOffLeft();
        }
    }
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = &MultiPlayerCardScene::AdvanceCountersToFinalPositions;
}

void MultiPlayerCardScene::AdvanceCountersToFinalPositions() {
    if (AdvanceAllOffsetsToTargets(mPlayerCounters) == 0) {
        return;
    }
    FlagTopAmountAndStartRankTimer();
}

void MultiPlayerCardScene::FlagTopAmountAndStartRankTimer() {
    RemoveButtonsOfKind(47);
    IsTopByPlayerFlags topFlags = gRankTimerTopFlagsInitial;
    if ((gMainDispcntFlags & 8) != 0) {
        gMainDispcntFlags &= ~12;
        gMainDispcntFlags |= 1;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            u8 localPlayer = gOwnParticipantIndex;
            if (i != localPlayer) {
                mPlayerCounters[i].GetAmount();
                mPlayerCounters[localPlayer].GetAmount();
            }
        }
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = 0; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && i != j) {
                    s32 firstAmount = mPlayerCounters[i].GetAmount();
                    s32 secondAmount = mPlayerCounters[j].GetAmount();
                    if (firstAmount < secondAmount) {
                        topFlags.mIsTopByPlayer[i] = 0;
                    }
                }
            }
        }
    }
    for (s32 k = 0; k < 4; k++) {
        if ((gParticipantFlags[k] & 2) != 0) {
            if (topFlags.mIsTopByPlayer[k] != 0) {
                mPlayerCounters[k].mIsAmountHidden = 1;
            }
        }
    }
    mTimer = FRAMES_PER_SECOND;
    mIsPayoutShown = 0;
    mHandlerFunc = &MultiPlayerCardScene::AdvanceTimerThenStartRankMessage;
}

void MultiPlayerCardScene::AdvanceTimerThenStartRankMessage() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    IsTopByPlayerFlags topFlags = gRankMessageTopFlagsInitial;
    s32 isAllEqual = 1;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (i != gOwnParticipantIndex) {
                s32 localAmount = mPlayerCounters[gOwnParticipantIndex].GetAmount();
                s32 otherAmount = mPlayerCounters[i].GetAmount();
                if (localAmount != otherAmount) {
                    isAllEqual = 0;
                }
            }
        }
        if ((gParticipantFlags[i] & 2) != 0) {
            for (s32 j = 0; j < 4; j++) {
                if ((gParticipantFlags[j] & 2) != 0 && i != j) {
                    s32 firstAmount = mPlayerCounters[i].GetAmount();
                    s32 secondAmount = mPlayerCounters[j].GetAmount();
                    if (firstAmount < secondAmount) {
                        topFlags.mIsTopByPlayer[i] = 0;
                    }
                }
            }
        }
    }
    for (s32 k = 0; k < 4; k++) {
        if ((gParticipantFlags[k] & 2) != 0) {
            if (topFlags.mIsTopByPlayer[k] != 0) {
                mPlayerCounters[k].mIsAmountHidden = 1;
            }
        }
    }
    if (isAllEqual != 0) {
        StartLiveSceneState(12);
    } else {
        s32 rankMessage = 13;
        for (s32 participantIndex = 0; participantIndex < 4; participantIndex++) {
            if ((gParticipantFlags[participantIndex] & 2) != 0 && participantIndex != gOwnParticipantIndex) {
                s32 ownAmount = mPlayerCounters[gOwnParticipantIndex].GetAmount();
                s32 rivalAmount = mPlayerCounters[participantIndex].GetAmount();
                if (ownAmount < rivalAmount) {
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

BOOL MultiPlayerCardScene::DoesAnyPlayerRemainToAct() {
    if (gActedPlayerCount < gPresentParticipantCount) {
        return TRUE;
    }
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mPlayerCounters[i].mHasGivenUp == 0) {
                s32 topTally = gHighestTally;
                s32 playerTally = mPlayerCounters[i].GetTally();
                if (playerTally != topTally) {
                    if (mPlayerCounters[i].GetAmount() != 0) {
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

KindTableRecord gMultiPlayerCardSceneRecord = {
    {CreateMultiPlayerCardScene, 0x17b, 0x17b}, 2, 6, gMultiPlayerCardSceneArchiveSlots};

s32 gCurrentBannerId = 0x2f;

s32 MultiPlayerCardScene::DrawObject() {
    mPlayerCycle.DrawCurrentPlayer();
    if (mIsRoundNumberShown != 0) {
        DrawNumberPlusOneAndEntry(mShownRoundIndex, 237, 39, -1, -1);
    }
    mCamera.ResetView();
    if ((gMainDispcntFlags & 4) != 0) {
        DrawNumberByDivision(192, 184, gHighestTally, 1, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, 0);
        DrawMultiEntryList2(176, 184, 1, -1);
    }
    if (mIsPayoutShown != 0) {
        OamSourceEntry *payoutImage = gMultiEntryLists[10];
        s32 shownAmount = mPayoutAmount;
        if (shownAmount < 0) {
            payoutImage = gMultiEntryLists[16];
            shownAmount = -shownAmount;
        }
        DrawNumberByDivision(144, 96, shownAmount, 0, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, 0);
        DrawMatrixEntryOnLowerAsIs(payoutImage, 128, 96, NULL);
        DrawMultiEntryList2(112, 96, 0, -1);
    }
    DrawOtherPlayerEntry();
    mTokenPool.DrawLiveItems();
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if ((gMainDispcntFlags & 8) != 0 || mPlayerCounters[i].mLayer != 1) {
                mPlayerCounters[i].DrawMarkerAmountAndTally();
            }
        }
    }
    s32 j;
    PlayerCard *currentCard = mPlayerCards;
    for (j = 0; j < 4; j++) {
        if ((gParticipantFlags[j] & 2) != 0) {
            if (j == gOwnParticipantIndex) {
                currentCard->DrawAtOffset(&mOwnOffsetPos);
            } else {
                currentCard->DrawAtOffset(&currentCard->mOffsetPos);
            }
        }
        currentCard++;
    }
    mDealer.DrawModelsWithLights();
    return 1;
}

s32 MultiPlayerCardScene::Release() {
    return 1;
}

void ResetDeckMasks(s32 unusedValue) {
    for (s32 i = 0; i < 52; i++) {
        gDeckAvailableMask |= (u64) 1 << i;
        gDeckRefillMask &= ~((u64) 1 << i);
    }
}

u8 TakeDeckIndex(void) {
    u8 takenIndex = 0;
    s32 availableCount = 0;
    for (s32 i = 0; i < 52; i++) {
        if ((gDeckAvailableMask & (u64) 1 << i) != 0) {
            availableCount++;
        }
    }

    if (availableCount == 0) {
        gDeckAvailableMask = gDeckRefillMask;
        gDeckRefillMask = 0;
        for (s32 j = 0; j < 52; j++) {
            if ((gDeckAvailableMask & (u64) 1 << j) != 0) {
                availableCount++;
            }
        }
    }
    s32 randomValue = (AdvanceRandomAndSetCaller() & 0x7fffffff) >> 19;
    s32 skipCount = availableCount * randomValue >> 12;
    for (s32 k = 0; k < 52; k++) {
        u64 availableMask = gDeckAvailableMask;
        if ((availableMask & (u64) 1 << k) != 0) {
            skipCount--;
        }
        if (skipCount < 0) {
            gDeckAvailableMask = availableMask & ~((u64) 1 << k);
            takenIndex = k;
            break;
        }
    }

    return takenIndex;
}

void PlayerCard::InitWithHomePosAndPlayerIndex(PlaneVector *homePos, s32 playerIndex) {
    mPos.mX = homePos->mX;
    mPos.mY = homePos->mY;
    PlaneVector *posPtr = &mPos;
    mTargetPos.mX = posPtr->mX;
    mTargetPos.mY = posPtr->mY;
    mPos.mY = GetOffscreenTopPosY();
    mPlayerIndex = playerIndex;
    mPos.mX = 524288;
    mSpeedPerCall = (ComputePairDifference(&mTargetPos, &mPos.mX)).ComputeMultiplied(256);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mImageIndexFixed = 0;
    mIsFaceUp = 0;
    mDeckIndex = TakeDeckIndex();
    mRankIndex = mDeckIndex % 13;
    mSuitOrder = gSuitOrderBySuit[mDeckIndex / 13];
}

void PlayerCard::ResetWithNewDeckIndex() {
    mPos.mX = mTargetPos.mX;
    mPos.mY = mTargetPos.mY;
    mPos.mY = GetOffscreenTopPosY();
    mPos.mX = 524288;
    mSpeedPerCall = (ComputePairDifference(&mTargetPos, &mPos.mX)).ComputeMultiplied(256);
    if (mSpeedPerCall.mX < 0) {
        mSpeedPerCall.mX = -mSpeedPerCall.mX;
    }
    mIsBlinking = 0;
    mState = PLAYER_CARD_STATE_HIDDEN;
    mImageIndexFixed = 0;
    mIsFaceUp = 0;
    mIsRevealed = 0;
    mTimer = 0;
    mUnk_51 = 0;
    mDeckIndex = TakeDeckIndex();
    mRankIndex = mDeckIndex % 13;
    mSuitOrder = gSuitOrderBySuit[mDeckIndex / 13];
}

void PlayerCard::AdvanceByState() {
    if (mState == PLAYER_CARD_STATE_HIDDEN) {
        return;
    }
    if (mState == PLAYER_CARD_STATE_MOVE_TO_TARGET) {
        if (mTimer != 0) {
            ApproachTargetValueHalfword(&mTimer, 0, 1);
            return;
        }
        BOOL isTopReached = ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
        if (ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX) != 0 && isTopReached != 0) {
            if (mPlayerIndex != gOwnParticipantIndex) {
                StartSound2(NCS_SE_MGM_C_TURN_ONLY);
            }
            mState = PLAYER_CARD_STATE_HOLD_AT_TARGET;
            mIsFaceUp = 1;
        }
    }
    if (mIsFaceUp != 0) {
        ApproachTargetValue(&mImageIndexFixed, 16384, 512);
    } else {
        ApproachTargetValue(&mImageIndexFixed, 0, 512);
    }
    if (mState == PLAYER_CARD_STATE_RAISED) {
        ApproachTargetValue(&mPos.mY, mTargetPos.mY - 65536, 8192);
        return;
    }
    if (mState == PLAYER_CARD_STATE_RETURN_TO_TARGET) {
        BOOL isTopReachedAgain = ApproachTargetValue(&mPos.mY, mTargetPos.mY, mSpeedPerCall.mY);
        if (ApproachTargetValue(&mPos.mX, mTargetPos.mX, mSpeedPerCall.mX) == 0) {
            return;
        }
        if (isTopReachedAgain == 0) {
            return;
        }
        StartSound2(NCS_SE_MGM_C_TURN_ONLY);
        mState = PLAYER_CARD_STATE_HOLD_AT_TARGET;
        mIsFaceUp = 1;
        return;
    }
    if (mState == PLAYER_CARD_STATE_HOLD_AT_TARGET) {
        ApproachTargetValue(&mPos.mY, mTargetPos.mY, 16384);
        return;
    }
    if (mState == PLAYER_CARD_STATE_MOVE_TO_FIXED_Y) {
        ApproachTargetValue(&mPos.mY, 524288, 24576);
        return;
    }
    if (mState != PLAYER_CARD_STATE_MOVE_OFF_LEFT) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        return;
    }
    ApproachTargetValue(&mPos.mX, mOffLeftPos.mX, mSpeedPerCall.mX);
}

void PlayerCard::DrawAtOffset(PlaneVector *offsetPos) {
    if (mState == PLAYER_CARD_STATE_HIDDEN) {
        return;
    }
    if (mIsBlinking != 0 && (gElapsedFrames & 8) != 0) {
        return;
    }
    PlaneVector drawPos = mPos.ComputeSum(&offsetPos->mX);
    s32 drawLeft = drawPos.mX >> 12;
    s32 drawTop = (drawPos.mY >> 12) + 24;
    s32 imageSlot = 0;
    if (mPlayerIndex != gOwnParticipantIndex || mIsRevealed != 0) {
        imageSlot = mImageIndexFixed >> 12;
    }
    if (imageSlot > 2) {
        u8 deckIndex = mDeckIndex;
        if (imageSlot == 3) {
            imageSlot = 4;
        } else {
            imageSlot = 3;
        }
        imageSlot += deckIndex << 1;
    }
    if (mPlayerIndex == gOwnParticipantIndex) {
        DrawEntriesOnLower(gCardImageEntryListsPointer[imageSlot], drawLeft, drawTop, -1, -1);
    } else {
        DrawEntriesOnUpper(gCardImageEntryListsPointer[imageSlot], drawLeft, drawTop, -1, -1);
    }
}

s32 PlayerCard::GetOffscreenTopPosY() {
    return -393216;
}

void MultiPlayerCardScene::DrawOtherPlayerEntry() {
    u8 localPlayer = gOwnParticipantIndex;
    if (mPlayerCounters[localPlayer].mIsTouchEnabled == 0) {
        return;
    }
    u8 playerInOrder = (mFirstPlayer + (u8) gPlayerOrderOffset) & 3;
    if (playerInOrder == localPlayer) {
        return;
    }
    if ((gParticipantFlags[playerInOrder] & 2) == 0) {
        return;
    }
    DrawEntryByIndex(playerInOrder, 120, 80, 0, -1);
    if ((gElapsedFrames & 16) != 0) {
        DrawEntriesOnLower(gEntryListTriple.mFirstEntries, 156, 80, -1, -1);
    } else {
        DrawEntriesOnLower(gEntryListTriple.mSecondEntries, 156, 80, -1, -1);
    }
}

void PlayerCard::StartMoveOffLeft() {
    mOffLeftPos.mX = -163840;
    mOffLeftPos.mY = mPos.mY;
    mTimer = (524288 - mPos.mX) / 65536;
    mSpeedPerCall.mX = 65536;
    mSpeedPerCall.mY = 0;
    mState = PLAYER_CARD_STATE_MOVE_OFF_LEFT;
}

TallyPayoutCounter::TallyPayoutCounter() {}

void TallyPayoutCounter::InitForPlayerWithAmount(s32 amount, s32 playerIndex) {
    PlayerCounter::InitForPlayerWithAmount(amount, playerIndex);
    mAmountPos.mX = 32768;
    mAmountPos.mY = 655360;
    mTouchPos.mX = 524288;
    mTouchPos.mY = 73728;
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
    mTouchPos.mY = 73728;
}

PlaneVector TallyPayoutCounter::GetAmountPos() {
    return mAmountPos.ComputeSum(&mOffsetPos.mX);
}

PlaneVector TallyPayoutCounter::GetTouchPos() {
    PlaneVector touchScreenPos;
    touchScreenPos.mX = mTouchPos.mX;
    touchScreenPos.mY = mTouchPos.mY;
    touchScreenPos.mY += mOffsetY;
    return touchScreenPos;
}

PlaneVector TallyPayoutCounter::GetTallyPos() {
    return mTallyPos.ComputeSum(&mOffsetPos.mX);
}

PlaneVector TallyPayoutCounter::GetMarkerPos() {
    return mMarkerPos.ComputeSum(&mOffsetPos.mX);
}

void TallyPayoutCounter::GiveUpWithTally(s32 targetTally) {
    PlayerCounter::GiveUpWithTally(targetTally);
}

BOOL AdvanceTallyPayoutAndIsDone(TallyPayoutCounter *counters, s16 *payoutTimer, s16 *unusedHalfPtr) {
    BOOL hasWinner = FALSE;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && gIsWinnerByPlayer[i] != 0) {
            hasWinner = TRUE;
        }
    }
    if (hasWinner == 0) {
        return TRUE;
    }
    if ((GetParticipantRandomSeed(gOwnParticipantIndex) & 3) == 0) {
        s32 hasMoved = 0;
        for (s32 j = 0; j < 4; j++) {
            TallyPayoutCounter *tallyCounter = NULL;
            s32 k = 0;
            TallyPayoutCounter *currentCounter = counters;
            for (; k < 4; k++) {
                if ((gParticipantFlags[k] & 2) != 0 && currentCounter->GetTally() != 0) {
                    tallyCounter = &counters[k];
                    break;
                }
                currentCounter++;
            }
            if (tallyCounter == NULL) {
                break;
            }
            if ((gParticipantFlags[j] & 2) != 0 && gIsWinnerByPlayer[j] != 0) {
                tallyCounter->RemoveFromTally(1);
                PlaneVector tallyPos = tallyCounter->GetTallyPos();
                StartTokenToAmount(tallyPos, j, 1, tallyCounter->mLayer);
                hasMoved = 1;
            }
        }
        if (hasMoved != 0) {
            StartSound2(NCS_SE_MGM_COIN_GET);
        }
    }
    if (gTallyTotal <= 0) {
        BOOL isPoolTimerZero = gLivePool->mTimer == 0 ? TRUE : FALSE;
        if (isPoolTimerZero != 0) {
            if (ApproachTargetValueHalfword(payoutTimer, 0, 1) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void TallyPayoutCounter::StartOffsetMoveToPos(PlaneVector *targetPos) {
    if (mLayer == 1) {
        mOffsetPos.mY -= (GetScreenGap() + 192) << 12;
        mLayer = -1;
    }
    mTargetOffsetPos = ComputePairDifference(targetPos, &mMarkerPos.mX);
    mSpeedPerCall = (ComputePairDifference(&mOffsetPos, &mTargetOffsetPos.mX)).ComputeLength();
    mSpeedPerCall = mSpeedPerCall / 32;
}

BOOL AdvanceAllOffsetsToTargets(TallyPayoutCounter *counters) {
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

u64 gDeckAvailableMask;

TallyPayoutCounter::~TallyPayoutCounter() {}

PlayerCard::~PlayerCard() {}
