#pragma once

#include "types.h"
#include "ov128/jump_scene.h"

struct KindTableRecord;

extern KindTableRecord gFindSceneRecord;

extern s32 gFindSceneArchiveSlotList[2];

extern FindSceneIndexFn gFindCurtainMoveStepAdvanceFuncs[];

extern FindSceneIndexFn gFindCurtainStateAdvanceFuncs[];

extern FindSceneIndexFn gFindWindowStateAdvanceFuncs[];

extern FindSceneVoidNoArgFn gFindStateAdvanceFuncs[];

extern FindSceneIndexFn gFindPieceStateAdvanceFuncs[];

class FindScene : public ValueTableScene {
public:
    FindScene() {}
    virtual ~FindScene() {}
    virtual s32 TryInitOnCreate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void RefreshCircleWindowEdges(s32 windowIndex);
    void DisableCircleWindow(s32 windowIndex);
    void GrowCircleWindow(s32 windowIndex);
    void EnableCircleWindow(s32 windowIndex);
    void AdvanceCircleWindow();
    void StartCircleWindow();
    void DrawCorrectPopup();
    void AdvanceCorrectPopup();
    void StartCorrectPopup(s32 pieceIndex);
    void DrawCurtains();
    void AdvanceCurtainToCenterTimed(s32 curtainIndex);
    void AdvanceCurtainToCenter(s32 curtainIndex);
    void AdvanceCurtainBackToCenter(s32 curtainIndex);
    void AdvanceCurtainToEdge(s32 curtainIndex);
    void AdvanceCurtainMoveStep(s32 curtainIndex);
    void StartCurtainSlide(s32 curtainIndex);
    BOOL AdvanceCurtains();
    void StartCurtains();
    void DrawSecondsRemaining();
    void AdvanceSecondsRemaining();
    void DrawPieces();
    void DrawPenaltyPopups();
    void AdvancePenaltyPopups();
    void AddPenaltyPopup(s32 pieceIndex);
    void DrawTargetKind();
    void AdvancePieceBlink(s32 pieceIndex);
    void AdvanceMoveAndReflect(s32 pieceIndex);
    void AdvanceMoveSideToSide(s32 pieceIndex);
    void AdvanceMoveAtRandomAngle(s32 pieceIndex);
    void AdvanceMoveHorizontal(s32 pieceIndex);
    void AdvanceMoveVertical(s32 pieceIndex);
    void AdvanceMoveAtKindAngle(s32 pieceIndex);
    void AdvanceMoveAtFixedAngle(s32 pieceIndex);
    void WrapPiecePosition(s32 pieceIndex);
    void ClearPieceVelocity(s32 pieceIndex);
    void EnterMovementByPattern(s32 pieceIndex);
    void AdvancePieces();
    void StartResult(s32 isCorrect);
    void AdvancePieceTouch();
    void PlacePiecesInFixedLayout();
    void PlaceNextPiece();
    void RefreshTargetKindAndTiles();
    void RefreshPatternIndex();
    void ResetRoundState();
    void AdvanceResultState();
    void AdvanceSecondsPiecesTouchAndPopups();
    void PlacePiecesAndAdvanceCurtains();
    void StartCurtainsAndRefreshTarget();
    static FindSceneIndexFn HandlerFor(s32 use);

    /* 2520 */ FindPenaltyPopup mPenaltyPopups[16];
    /* 2660 */ FindCurtain mCurtains[2];
    /* 2690 */ FindCorrectPopup mCorrectPopup;
    /* 26a4 */ s32 mCircleCenterX;
    /* 26a8 */ s32 mCircleCenterY;
    union {
        /* 26ac */ FindCircleWindow mCircleWindow[1];
        /* 26ac */ FindRound mRound;
    };
};

void WriteCircleWindowNextLine(void);

void WriteCircleWindowFirstLine(void);

extern u8 gTargetFirstFlags[];

extern u8 gLayoutStyles[];

extern u16 gPatternPieceCounts[];

class Process;

class FindScene;

Process *CreateFindScene(void);
