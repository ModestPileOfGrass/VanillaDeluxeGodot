#pragma once

#include "types.h"
#include "ov129/common.h"

struct KindTableRecord;

class Process;

class MultiRisingTargetScene;

class PlayerPieces {
public:
    BOOL RemoveLastVisiblePieceUnlessEmpty();
    void DrawFlyingPieces();
    void DrawVisiblePieces();
    void AdvancePieces();
    void AddReservePiecesToBoard();
    void AddPieceToReserve(MultiPiece *piece);
    void AddFlyingPiece(MultiPiece *piece);
    u8 ComputeWeightedKindAndLowerCount();
    void InitPiecesUntilPairExists(MultiPiece *pieces);
    void InitPiecesWithKindsOf(MultiPiece *sourcePieces, MultiPiece *pieces);
    BOOL DoesAnyPiecePairMatch();
    BOOL IsEveryPieceReady();
    BOOL IsAnyPieceBusy();

    /* 00 */ PlayerPieces *mOtherPlayerPieces;
    /* 04 */ s32 mKindCountsRemaining[8];
    /* 24 */ MultiPiece *mFirstPiece;
    /* 28 */ MultiPiece *mLastVisiblePiece;
    /* 2c */ MultiPiece *mFirstReservePiece;
    /* 30 */ MultiPiece *mFirstFlyingPiece;
    /* 34 */ MultiPiece *mLastFlyingPiece;
    /* 38 */ MultiPiece *mFirstTouchedPiece;
    /* 3c */ MultiPiece *mSecondTouchedPiece;
    /* 40 */ s32 mPlayerIndex;
    /* 44 */ s32 mIsRefillDone;
    /* 48 */ s32 mHasMatchingPair;
    /* 4c */ u8 pad_4c[0x4];
    /* 50 */ s32 mIsEnded;
    /* 54 */ s32 mMovingPieceCount;
    /* 58 */ s32 mPiecesRemaining;
    /* 5c */ s32 mPiecesToStartRemaining;
    /* 60 */ s32 mActivePieceCountFixed;
    /* 64 */ s32 mActivePieceCountPerCall;
    /* 68 */ s16 mPairRemoveTimer;
    /* 6a */ u8 pad_6a[0x2];
};

class MultiPieceScene;

typedef void (MultiPieceScene::*MultiPieceSceneFn)();

class MultiPieceScene : public MultiSingleCameraScene {
public:
    MultiPieceScene() {}
    virtual ~MultiPieceScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    void DrawEntriesAndPiecesToStart();
    void DrawCountPanels();
    void NopHandler();
    void EnterNopState();
    void AdvanceTimerThenShowResult();
    void EnterResultState();
    void AdvanceClearingPieces();
    void EnterClearingState();
    void EnterClearingWhenNoneFlyingOrBusy();
    void EndRound();
    void AdvanceSecondsAndPieces();
    void EnterRoundState();
    void AdvanceDealThenCountdown();
    void ResetTimersAndEnterDealState();

    /* 97c */ MultiPieceSceneFn mHandlerFunc;
    /* 984 */ Dealer mDealer;
    /* cf4 */ MultiPiece mPiecesOfFirstPlayer[80];
    /* 20f4 */ MultiPiece mPiecesOfSecondPlayer[80];
    /* 34f4 */ PlayerPieces mPlayerPieces[2];
    /* 35cc */ PlaneVector mCountPos;
    /* 35d8 */ s32 mSecondsRemaining;
    /* 35dc */ s32 mCountdownSecondsRemaining;
    /* 35e0 */ s32 mSecondsUntilRefill;
    /* 35e4 */ s32 mSecondTimer;
    /* 35e8 */ u8 pad_35e8[0x2];
    /* 35ea */ s16 mTimer;
    /* 35ec */ u8 pad_35ec[0x2];
    /* 35ee */ s16 mDealProgress;
};

Process *CreateMultiPieceScene(void);

extern s32 gMultiPieceSceneArchiveSlotList[];
extern KindTableRecord gKindRecord383;

#define MULTI_PIECE_SLOT_COUNT 20

#define MULTI_PIECE_STATE_TIMER_THEN_MOVE 0

#define MULTI_PIECE_STATE_MOVE_FROM_OUTSIDE 1

#define MULTI_PIECE_STATE_IN_SLOT 2

#define MULTI_PIECE_STATE_TOUCHED 3

#define MULTI_PIECE_STATE_MOVE_TO_SLOT 4

#define MULTI_PIECE_STATE_APPROACH_NEGATIVE_X 5

#define MULTI_PIECE_STATE_FLY_TO_RESERVE 6

extern s32 gMultiPiecesPerKind;
extern s32 gMultiKindCount;
extern u16 gMultiPieceImageIndices[];
