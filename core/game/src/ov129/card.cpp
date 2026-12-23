#include "ov129/card.h"
#include "main/connection_callback_queue.h"
#include "ov127/matrix_entry.h"
#include "ov129/common.h"

void Card::SetupSuitRankAtPos(PlaneVector *pos, u8 suit, u8 rank, u8 faceUp) {
    mOwnerPlayer = -1;
    mSuit = suit;
    mRank = rank;
    PlaneVector *currentPos = &mPos;
    mPos.mX = pos->mX;
    mPos.mY = pos->mY;
    mTargetPos.mX = currentPos->mX;
    mTargetPos.mY = currentPos->mY;
    mSpeedPerCall.mX = 0;
    mSpeedPerCall.mY = 0;
    mFramesRemaining = 0;
    mOpenSpeedPerCall = 512;
    mDrawPriority = -1;
    for (s32 i = 0; i < 4; i++) {
        mFaceUpByPlayer[i] = faceUp;
        if (faceUp == 1) {
            mOpenProgressByPlayer[i] = 0x4000;
        } else {
            mOpenProgressByPlayer[i] = 0;
        }
        mVisibleByPlayer[i] = 1;
    }
    ResetAfterSetup();
}

void Card::StartMoveToPosInFrames(PlaneVector *targetPos, s32 frameCount) {
    mTargetPos.mX = targetPos->mX;
    mTargetPos.mY = targetPos->mY;
    mFramesRemaining = frameCount;
    s32 framesRemaining = mFramesRemaining;
    s32 speedPerCallY = (mTargetPos.mY - mPos.mY) / framesRemaining;
    mSpeedPerCall.mX = (mTargetPos.mX - mPos.mX) / framesRemaining;
    mSpeedPerCall.mY = speedPerCallY;
}

void Card::AdvanceOpenProgressAndMove() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mFaceUpByPlayer[i] != 0) {
                ApproachTargetValue(&mOpenProgressByPlayer[i], 0x4000, mOpenSpeedPerCall);
            } else {
                ApproachTargetValue(&mOpenProgressByPlayer[i], 0, mOpenSpeedPerCall);
            }
        }
    }
    if (mFramesRemaining > 0) {
        mFramesRemaining--;
        if (mFramesRemaining == 0) {
            mPos.mX = mTargetPos.mX;
            mPos.mY = mTargetPos.mY;
            mSpeedPerCall.mX = 0;
            mSpeedPerCall.mY = 0;
        } else {
            mPos.mX = mPos.mX + mSpeedPerCall.mX;
            mPos.mY = mPos.mY + mSpeedPerCall.mY;
        }
    }
    AdvanceAfterMove();
}

void Card::DrawIfVisible() {
    NopBeforeDraw();
    if (mVisibleByPlayer[gOwnParticipantIndex] != 0) {
        PlaneVector pos = GetDrawPos();
        s32 drawX = pos.mX >> 12;
        s32 drawY = pos.mY >> 12;
        s32 openProgress = mOpenProgressByPlayer[gOwnParticipantIndex];
        s32 entryIndex;
        if (openProgress < 12288) {
            entryIndex = openProgress >> 12;
        } else if (openProgress < 16384) {
            entryIndex = (mSuit * 13 + (mRank - 1)) * 2 + 4;
        } else {
            entryIndex = (mSuit * 13 + (mRank - 1)) * 2 + 3;
        }
        DrawEntriesOnBoth(gCardImageEntryLists[entryIndex], drawX, drawY, -1, mDrawPriority);
    }
    NopAfterDraw();
}

BOOL Card::IsOwnerTouchOverCard() {
    if (mOwnerPlayer == -1) {
        return FALSE;
    }
    if (mFramesRemaining > 0) {
        return FALSE;
    }
    if (gTouchRecords[mOwnerPlayer].mDown == 0) {
        return FALSE;
    }
    s32 deltaX = gTouchRecords[mOwnerPlayer].mX - (mPos.mX >> 12);
    s32 deltaY = gTouchRecords[mOwnerPlayer].mY - (mPos.mY >> 12);
    if (deltaX >= -16 && deltaX <= 16 && deltaY >= -16 && deltaY <= 16) {
        return TRUE;
    }
    return FALSE;
}

void Card::ClearFaceUpForAllPlayers() {
    for (s32 i = 0; i < 4; i++) {
        mFaceUpByPlayer[i] = 0;
    }
}

void Card::SetFaceUpForOwner() {
    mFaceUpByPlayer[mOwnerPlayer] = 1;
}

void Card::SetFaceUpForAllPlayers() {
    for (s32 i = 0; i < 4; i++) {
        mFaceUpByPlayer[i] = 1;
    }
}

void Card::ClearVisibleForAllPlayers() {
    for (s32 i = 0; i < 4; i++) {
        mVisibleByPlayer[i] = 0;
    }
}

void Card::SetVisibleForAllPlayers() {
    for (s32 i = 0; i < 4; i++) {
        mVisibleByPlayer[i] = 1;
    }
}

void Card::ResetAfterSetup() {}

void Card::AdvanceAfterMove() {}

void Card::NopBeforeDraw() {}

void Card::NopAfterDraw() {}

PlaneVector Card::GetDrawPos() {
    PlaneVector drawPos;
    drawPos.mX = mPos.mX;
    drawPos.mY = mPos.mY;
    return drawPos;
}
