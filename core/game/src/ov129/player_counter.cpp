#include "ov129/player_counter_tally.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/connection_callback_queue.h"
#include "ov127/scene.h"
#include "ov129/common.h"
#include "timing.h"

void PlayerCounter::InitForPlayerWithAmount(s32 amount, s32 playerIndex) {
    gPlayerCounters[playerIndex] = this;
    mPlayerIndex = playerIndex;
    mAmount = amount;
    mTally = 0;
    mIsMarkerHidden = 0;
    mIsAmountHidden = 0;
    mIsTouchEnabled = 0;
    mIsTallyShown = 1;
}

void PlayerCounter::ResetCounterState() {
    mTally = 0;
    mRaiseLimit = 5;
    mHasGivenUp = 0;
    mLayer = 0;
    mIsMarkerHidden = 0;
    mIsAmountHidden = 0;
    mIsTouchEnabled = 0;
    mCanGiveUp = 0;
}

void PlayerCounter::AdvanceTouchInput() {
    if (mIsTouchEnabled == 0) {
        return;
    }
    if (ApproachTargetValue(&mOffsetY, 0, 0x8000) == 0) {
        return;
    }
    if (mHasGivenUp != 0) {
        if (ApproachTargetValue(&mGiveUpTimer, 0, 1) == 0) {
            return;
        }
        gConfirmedCount++;
        mIsConfirmed = 1;
        return;
    }
    u8 playerIndex = mPlayerIndex;
    s32 isPenPressed = 0;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isPenPressed = 1;
        }
    }
    if (isPenPressed == 0) {
        return;
    }
    s32 deltaX = gTouchRecords[playerIndex].mX - (mTouchPos.mX >> 12);
    s32 deltaY = gTouchRecords[playerIndex].mY - (mTouchPos.mY >> 12);
    if (gConfirmedCount < gPresentParticipantCount && gHighestTally < mTally + mAmount && mRaiseCount < mRaiseLimit) {
        if (deltaX < 0) {
            deltaX = -deltaX;
        }
        if (deltaX < 32) {
            if (deltaY < 0) {
                deltaY = -deltaY;
            }
            if (deltaY < 18) {
                gHighestTally++;
                StartSound2(NCS_SE_MGM_COIN_BET);
                mRaiseCount++;
                mCanGiveUp = 0;
                if (GetAmount() != 0) {
                    if (mRaiseCount != mRaiseLimit) {
                        return;
                    }
                }
                gConfirmedCount++;
                StartTokensFromAmountToTallyOrSound(gHighestTally - mTally);
                mIsConfirmed = 1;
                return;
            }
        }
    }
    s32 confirmDeltaY;
    s32 confirmDeltaX = gTouchRecords[playerIndex].mX;
    confirmDeltaX -= 128;
    confirmDeltaY = gTouchRecords[playerIndex].mY - 56;
    if (confirmDeltaX < 0) {
        confirmDeltaX = -confirmDeltaX;
    }
    if (confirmDeltaX < 72) {
        if (confirmDeltaY < 0) {
            confirmDeltaY = -confirmDeltaY;
        }
        if (confirmDeltaY < 16) {
            if (gHighestTally > mTally) {
                s32 isPoolTimerZero = gLivePool->mTimer == 0;
                if (isPoolTimerZero != 0) {
                    StartTokensFromAmountToTallyOrSound(gHighestTally - mTally);
                }
            }
            gConfirmedCount++;
            mIsConfirmed = 1;
            return;
        }
    }
    if (mCanGiveUp == 0) {
        return;
    }
    s32 giveUpDeltaX = gTouchRecords[playerIndex].mX - 128;
    s32 giveUpDeltaY = gTouchRecords[playerIndex].mY - 93;
    if (giveUpDeltaX < 0) {
        giveUpDeltaX = -giveUpDeltaX;
    }
    if (giveUpDeltaX >= 72) {
        return;
    }
    if (giveUpDeltaY < 0) {
        giveUpDeltaY = -giveUpDeltaY;
    }
    if (giveUpDeltaY >= 16) {
        return;
    }
    GiveUpWithTally(1);
    {
        PlaneVector amountPos = GetAmountPos();
        OpenButton(22, 128, amountPos.mY >> 12, mLayer, -1, 14);
    }
    mGiveUpTimer = 90;
}
