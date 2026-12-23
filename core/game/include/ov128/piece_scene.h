#pragma once

#include "types.h"
#include "ov128/common.h"
#include "card_removal_handling.h"

extern s32 gKindCountsRemaining[];

struct KindTableRecord;

extern KindTableRecord gPieceSceneRecord;

class PieceScene : public CameraScene {
public:
    PieceScene() {}
    virtual ~PieceScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    void DrawPiecesToStartRemaining();

    /* 2ddc */ Dealer mDealer;
    /* 314c */ Piece mPieces[80];
    /* 440c */ s16 mState;
    /* 440e */ s16 mTimer;
    /* 4410 */ u8 pad_4410[0x2];
    /* 4412 */ s16 mDealSequenceCount;
};

void AdvancePiecesAndRemovePair(void);

void StartAllPiecesMoveOffLeft(void);

u8 ComputeWeightedKindAndLowerCount(void);

BOOL IsEveryPieceReady(void);

BOOL IsAnyPieceBusy(void);

BOOL DoesAnyPiecePairMatch(void);

class Process;

void InitPiecesUntilPairExists(Piece *pieces);

Process *CreatePieceScene(void);
