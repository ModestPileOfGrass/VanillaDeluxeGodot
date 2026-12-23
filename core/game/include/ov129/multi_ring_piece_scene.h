#pragma once

#include "types.h"
#include "ov129/multi_drop_bin_scene.h"
#include "ov127/part_dropper.h"

struct KindTableRecord;

class MultiRingPieceScene;

class Process;

class MultiRingPieceScene : public MultiSingleCameraScene {
public:
    MultiRingPieceScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 restartArg);
    virtual ~MultiRingPieceScene() {}
    BOOL DoesAnotherRoundRemain();
    void NopHandler();
    void StartRankMessage();
    void AdvanceTimerThenNextRoundOrEnd();
    void StartResultTimerAndAdjustCounters();
    void AdvanceDraggingAndTakePieces();
    void StartNextPlayer();
    void AdvanceUntilCycleDone();
    void EnterUntilCycleDone();
    BOOL IsTouchPressedInNextPlayerBox();
    void ReplaceShownKind(s32 kind);
    void AdvanceFallingPieces();
    MultiRingPieceSceneFn HandlerFor(s32 use);  // PORT: by value, was a reference to a temporary

    /* 097c */ RingPiece mPieces[21];
    /* 0d6c */ EntriesAndCounters mEntriesAndCounters;
    /* 0e68 */ FrameSequence mFirstPieceSequence;
    /* 0ea0 */ FrameSequence mSecondPieceSequence;
    /* 0ed8 */ PartDropper mPartDropper;
    /* 23c8 */ u8 pad_23c8[0x4];
    /* 23cc */ PlayerCycle mPlayerCycle;
    /* 23e0 */ PlaneVector mTouchPos;
    /* 23ec */ PlaneVector mPrevTouchPos;
    /* 23f8 */ s32 mDraggedPieceIndex;
    /* 23fc */ u8 mIsTakeCountOdd;
    /* 23fd */ u8 mAreAllPiecesGone;
    /* 23fe */ u8 mIsNextPlayerBoxOn;
    /* 23ff */ u8 mIsResultShown;
    /* 2400 */ u8 mIsCurrentPlayerStarted;
    /* 2401 */ u8 mIsRoundShown;
    /* 2402 */ u8 pad_2402[0x2];
    /* 2404 */ s32 mRoundIndex;
    /* 2408 */ s32 mCenterImageTimer;
    /* 240c */ s32 mShownKind;
    /* 2410 */ s32 mResultTimer;
    /* 2414 */ s32 mPiecesRemaining;
    /* 2418 */ s32 mCenterImageIndex;
    /* 241c */ s32 mPieceSequenceIndex;
    /* 2420 */ s32 mCurrentPlayer;
    /* 2424 */ s32 mPiecesTakenCount;
    /* 2428 */ s32 mNextPlayerTimer;
    /* 242c */ u16 mWaveAngle;
    /* 242e */ s16 mCycleCount;
    /* 2430 */ u8 mResultKind;
    /* 2431 */ u8 pad_2431[0x3];
    /* 2434 */ s32 mUnk_2434[4];
    /* 2444 */ u8 mUnk_2444[4];
    /* 2448 */ MultiRingPieceSceneFn mHandlerFunc;
};

Process *CreateMultiRingPieceScene(void);

extern s32 gMultiRingPieceSceneArchiveSlots[];
extern KindTableRecord gMultiRingPieceSceneRecord;
