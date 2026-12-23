#pragma once

#include "types.h"
#include "main/plane_vector.h"

#define MAX_CARD_RANK 13

class Card {
public:
    Card() {}
    virtual PlaneVector GetDrawPos();
    virtual void ResetAfterSetup();
    virtual void AdvanceAfterMove();
    virtual void NopBeforeDraw();
    virtual void NopAfterDraw();
    void SetVisibleForAllPlayers();
    void ClearVisibleForAllPlayers();
    void SetFaceUpForAllPlayers();
    void SetFaceUpForOwner();
    void ClearFaceUpForAllPlayers();
    BOOL IsOwnerTouchOverCard();
    void DrawIfVisible();
    void AdvanceOpenProgressAndMove();
    void StartMoveToPosInFrames(PlaneVector *targetPos, s32 frameCount);
    void SetupSuitRankAtPos(PlaneVector *pos, u8 suit, u8 rank, u8 faceUp);

    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mTargetPos;
    /* 1c */ PlaneVector mSpeedPerCall;
    /* 28 */ u8 mSuit;
    /* 29 */ u8 mRank;
    /* 2a */ u8 mFaceUpByPlayer[4];
    /* 2e */ u8 pad_2e[0x2];
    /* 30 */ s32 mOpenProgressByPlayer[4];
    /* 40 */ s32 mFramesRemaining;
    /* 44 */ s32 mOwnerPlayer;
    /* 48 */ u8 mVisibleByPlayer[4];
    /* 4c */ s32 mOpenSpeedPerCall;
    /* 50 */ s32 mDrawPriority;
};
