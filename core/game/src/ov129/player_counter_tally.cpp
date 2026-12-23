#include "ov129/player_counter_tally.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/vector_arithmetic.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/minigames_text_screen.h"
#include "ov127/scene.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "ov129/common.h"
#include "fixed_vector_math_3.h"
#include "timing.h"
#include "ov127/can_give_up_entries.h"

s32 gHighestTally;
TimedLivePool *gLivePool;
s32 gConfirmedCount;
s32 gTallyTotal;
s32 gIsWinnerByPlayer[4];
PlayerCounter *gPlayerCounters[4];

void PlayerCounter::DrawMarkerAmountAndTally() {
    PlaneVector amountPos = GetAmountPos();
    s32 amountDrawX = amountPos.mX >> 12;
    s32 amountDrawY = amountPos.mY >> 12;
    PlaneVector tallyPos = GetTallyPos();
    s32 tallyDrawX = tallyPos.mX >> 12;
    s32 tallyDrawY = tallyPos.mY >> 12;
    PlaneVector markerPos = GetMarkerPos();
    s32 markerDrawX = markerPos.mX >> 12;
    s32 markerDrawY = markerPos.mY >> 12;
    if (mIsMarkerHidden == 0 || (gElapsedFrames & 16)) {
        DrawEntryByIndex(mPlayerIndex, markerDrawX, markerDrawY, mLayer, -1);
    }
    if (mIsTouchEnabled != 0 && mHasGivenUp == 0 && mPlayerIndex == gOwnParticipantIndex) {
        if (gConfirmedCount < gPresentParticipantCount && gHighestTally < mTally + mAmount &&
            mRaiseCount < mRaiseLimit) {
            PlaneVector touchPos = GetTouchPos();
            s32 touchDrawY;
            s32 touchDrawX;
            touchDrawX = touchPos.mX >> 12;
            touchDrawY = touchPos.mY >> 12;
            if (gElapsedFrames & 16) {
                DrawEntriesOnLower(gEntryListTriple.mFirstEntries, touchDrawX, touchDrawY, -1, -1);
            } else {
                DrawEntriesOnLower(gEntryListTriple.mSecondEntries, touchDrawX, touchDrawY, -1, -1);
            }
            DrawEntriesOnLower(gEntryListTriple.mThirdEntries, touchDrawX, touchDrawY, -1, -1);
        }
        OamSourceEntry *entry;
        if (gRegionCode == REGION_CODE_J) {
            entry = gRegionJAndGiveUpEntryTable[2];
        } else if (mCanGiveUp == 0) {
            entry = gCanGiveUpEntryTable[1];
        } else {
            entry = gCanGiveUpEntryTable[0];
        }
        DrawEntriesOnLower(entry, 128, (mOffsetY >> 12) + 56, -1, -1);
        if (mCanGiveUp != 0) {
            DrawEntriesOnLower(gRegionJAndGiveUpEntryTable[1], 128, (mOffsetY >> 12) + 93, -1, -1);
        }
    }
    if (mIsTallyShown != 0) {
        DrawMultiEntryList2(tallyDrawX, tallyDrawY, mLayer, -1);
        if (mTally < 100) {
            DrawNumberByDivision(tallyDrawX + 18, tallyDrawY, mTally, mLayer, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X, 0);
        } else {
            DrawSixDigitNumber(tallyDrawX + 12, tallyDrawY, mTally, mLayer, -1, 2, 50);
        }
    }
    if (mIsAmountHidden == 0 || (gElapsedFrames & 16)) {
        DrawMultiEntryList2(amountDrawX, amountDrawY, mLayer, -1);
        if (mAmount >= 100) {
            DrawSixDigitNumber(amountDrawX + 12, amountDrawY, mAmount, mLayer, -1, 2, 50);
        } else if (mAmount >= 0) {
            DrawNumberByDivision(amountDrawX + 18, amountDrawY, mAmount, mLayer, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X,
                                 0);
        } else {
            DrawEntryOnScreenWithNullMatrix(gMultiEntryLists[16], amountDrawX + 14, amountDrawY, mLayer, -1);
            DrawNumberByDivision(amountDrawX + 26, amountDrawY, -mAmount, mLayer, -1, NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X,
                                 0);
        }
    }
}

s32 PlayerCounter::GetAmount() {
    return mAmount;
}

s32 PlayerCounter::GetTally() {
    return mTally;
}

void PlayerCounter::AddToAmount(s32 step) {
    ApproachTargetValue(&mAmount, 9999, step);
}

void PlayerCounter::RemoveFromAmount(s32 step) {
    ApproachTargetValue(&mAmount, -9999, step);
}

void PlayerCounter::AddToTally(s32 step) {
    ApproachTargetValue(&mTally, 9999, step);
    ApproachTargetValue(&gTallyTotal, 9999, step);
    if (mTally > gHighestTally) {
        gHighestTally = mTally;
    }
}

void PlayerCounter::RemoveFromTally(s32 step) {
    ApproachTargetValue(&mTally, 0, step);
    ApproachTargetValue(&gTallyTotal, 0, step);
}

void PlayerCounter::StartTokensFromAmountToTallyOrSound(s32 amountToMove) {
    if (mAmount == 0) {
        StartSound(NCS_SE_SYS_BUZZER);
        return;
    }
    if (amountToMove > mAmount) {
        amountToMove = mAmount;
    }
    {
        PlaneVector amountPos = GetAmountPos();
        StartTokensToTallyWithSound(amountPos, mPlayerIndex, amountToMove, mLayer);
    }
    mAmount = mAmount - amountToMove;
}

void PlayerCounter::StartTokensFromAmountToTally(s32 amountToMove) {
    if (amountToMove > mAmount) {
        amountToMove = mAmount;
    }
    {
        PlaneVector amountPos = GetAmountPos();
        StartTokensToTallyWithSound(amountPos, mPlayerIndex, amountToMove, mLayer);
    }
    mAmount = mAmount - amountToMove;
}

void PlayerCounter::GiveUpWithTally(s32 targetTally) {
    if (mTally < targetTally) {
        s32 missingTally = targetTally - mTally;
        mTally = mTally + missingTally;
        gTallyTotal = gTallyTotal + missingTally;
        mAmount = mAmount - missingTally;
    }
    if (mTally > gHighestTally) {
        gHighestTally = mTally;
    }
    mHasGivenUp = 1;
    StartSound2(NCS_SE_MGM_COIN_HYUN);
}

PlaneVector PlayerCounter::GetAmountPos() {
    PlaneVector amountPos;
    amountPos.mX = mAmountPos.mX;
    amountPos.mY = mAmountPos.mY;
    return amountPos;
}

PlaneVector PlayerCounter::GetTouchPos() {
    PlaneVector touchPos;
    touchPos.mX = mTouchPos.mX;
    touchPos.mY = mTouchPos.mY;
    touchPos.mY += mOffsetY;
    return touchPos;
}

PlaneVector PlayerCounter::GetTallyPos() {
    PlaneVector tallyPos;
    tallyPos.mX = mTallyPos.mX;
    tallyPos.mY = mTallyPos.mY;
    return tallyPos;
}

PlaneVector PlayerCounter::GetMarkerPos() {
    PlaneVector markerPos;
    markerPos.mX = mMarkerPos.mX;
    markerPos.mY = mMarkerPos.mY;
    return markerPos;
}

PlaneVector ComputeAmountPosOfPlayer(s32 playerIndex) {
    PlaneVector amountPos = gPlayerCounters[playerIndex]->GetAmountPos();
    if (gPlayerCounters[playerIndex]->mLayer == 1) {
        amountPos.mY -= (GetScreenGap() << 12) + 0xc0000;
    }
    return amountPos;
}

PlaneVector ComputeTallyPosOfPlayer(s32 playerIndex) {
    PlaneVector tallyPos = gPlayerCounters[playerIndex]->GetTallyPos();
    if (gPlayerCounters[playerIndex]->mLayer == 1) {
        tallyPos.mY -= (GetScreenGap() << 12) + 0xc0000;
    }
    return tallyPos;
}

void LiveToken::StartFromRecord(LiveItemStartRecord *record) {
    PlaneVector pos = record->mStartPos;
    StartFromFields(&pos, record->mPlayerIndex, record->mAmount);
}

void LiveToken::StartFromFields(PlaneVector *startPos, s16 playerIndex, s16 remainingSigned) {
    mStartPos.mX = startPos->mX;
    mStartPos.mY = startPos->mY;
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mPlayerIndex = playerIndex;
    mRemainingSigned = remainingSigned;
    mIsActive = 1;
    mTimer = 32;
    PlaneVector toTarget;
    if (remainingSigned >= 0) {
        PlaneVector tallyPos = ComputeTallyPosOfPlayer(mPlayerIndex);
        PlaneVector tallyToTarget = ComputePairDifference(&tallyPos, &mPos.mX);
        toTarget = tallyToTarget;
    } else {
        PlaneVector amountPos = ComputeAmountPosOfPlayer(mPlayerIndex);
        PlaneVector amountToTarget = ComputePairDifference(&amountPos, &mPos.mX);
        toTarget = amountToTarget;
    }
    {
        PlaneVector direction = toTarget.ComputeDivided(0x20000);
        mUnk_2c = direction;
    }
    mSpeedPerCall = FX_Div(toTarget.ComputeLength(), 0x20000);
}

void LiveToken::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) != 0) {
        if (mRemainingSigned > 0) {
            gPlayerCounters[mPlayerIndex]->AddToTally(1);
        } else {
            gPlayerCounters[mPlayerIndex]->AddToAmount(1);
        }
        RemoveFromOwnerList();
        mIsActive = 0;
    }
    if (mRemainingSigned > 1 && mTimer == 28) {
        {
            PlaneVector startPos;
            startPos.mX = mStartPos.mX;
            startPos.mY = mStartPos.mY;
            gLivePool->StartToken(&startPos, mPlayerIndex, mRemainingSigned - 1);
        }
        gLivePool->mTimer = 33;
        StartSound2(NCS_SE_MGM_COIN_BET);
    }
    if (mRemainingSigned >= 0) {
        PlaneVector tallyPos = ComputeTallyPosOfPlayer(mPlayerIndex);
        ApproachTargetPairByDistance(&mPos, &tallyPos, mSpeedPerCall);
    } else {
        PlaneVector amountPos = ComputeAmountPosOfPlayer(mPlayerIndex);
        ApproachTargetPairByDistance(&mPos, &amountPos, mSpeedPerCall);
    }
}

void LiveToken::DrawLiveItem() {
    PlaneVector pos = mPos;
    DrawMultiEntryList2(pos.mX >> 12, pos.mY >> 12, -1, -1);
}

TimedLivePool::TimedLivePool() {
    mTimer = 0;
    gLivePool = this;
}

TimedLivePool::~TimedLivePool() {
    gLivePool = NULL;
}

void LivePool::StartToken(PlaneVector *pos, s16 playerIndex, s16 remainingSigned) {
    LiveItemStartRecord record;
    record.mStartPos.mX = pos->mX;
    record.mStartPos.mY = pos->mY;
    record.mPlayerIndex = playerIndex;
    record.mAmount = remainingSigned;
    StartFirstFreeSlot(&record);
}

void StartTokensToTallyWithSound(PlaneVector &pos, s16 playerIndex, s16 count, s32 layer) {
    if (layer == 1) {
        pos.mY = pos.mY - ((GetScreenGap() + 192) << 12);
    }
    {
        PlaneVector tokenPos;
        tokenPos.mX = pos.mX;
        tokenPos.mY = pos.mY;
        gLivePool->StartToken(&tokenPos, playerIndex, count);
    }
    gLivePool->mTimer = count + 32;
    StartSound2(NCS_SE_MGM_COIN_BET);
}

void StartTokenToAmount(PlaneVector &pos, s16 playerIndex, s32 count, s32 layer) {
    if (layer == 1) {
        pos.mY = pos.mY - ((GetScreenGap() + 192) << 12);
    }
    {
        PlaneVector tokenPos;
        tokenPos.mX = pos.mX;
        tokenPos.mY = pos.mY;
        gLivePool->StartToken(&tokenPos, playerIndex, -count);
    }
    gLivePool->mTimer = 33;
}

void TimedLivePool::AdvanceLiveListAndTimer() {
    UpdateLiveItems();
    ApproachTargetValue(&mTimer, 0, 1);
}
