#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"
#include "ov129/live_pool.h"
#include "card_removal_handling.h"

class Process;

class MultiJumpScene;

class MultiFindCounterAddToken : public PosIndexLiveItem {
public:
    MultiFindCounterAddToken();
    ~MultiFindCounterAddToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

class MultiFindCounterRemoveToken : public PosIndexLiveItem {
public:
    MultiFindCounterRemoveToken();
    ~MultiFindCounterRemoveToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

#define MULTI_FIND_CURTAIN_STATE_START_SLIDE 0

#define MULTI_FIND_CURTAIN_STATE_MOVE_STEP 1

#define MULTI_FIND_CURTAIN_STATE_TO_CENTER_TIMED 2

class MultiFindScene;

typedef void (MultiFindScene::*MultiFindSceneIndexFn)(s32);

struct MultiFindLockout {
    /* 00 */ s32 mTimer;
    /* 04 */ s32 mTouchPosX;
    /* 08 */ s32 mTouchPosY;
};

struct MultiFindPenaltyPopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u16 mTimer;
    /* 0e */ u8 pad_0e[0x2];
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsVisible;
    /* 12 */ u8 mStep;
    /* 13 */ u8 pad_13[0x1];
};

struct MultiFindCurtain {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mPlayingSoundId;
    /* 10 */ u16 mTimer;
    /* 12 */ u16 mMoveFrames;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsVisible;
    /* 16 */ u8 mState;
    /* 17 */ u8 mMoveStep;
};

struct MultiFindCorrectPopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u8 pad_0c[0x3];
    /* 0f */ u8 mCounter;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mStep;
    /* 12 */ u8 mSecondsToGive;
    /* 13 */ u8 mIsVisible;
};

struct MultiFindCircleWindow {
    /* 00 */ s32 mRadius;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u8 mIsActive;
    /* 09 */ u8 mState;
    /* 0a */ u8 pad_0a[0xa];
};

typedef void (MultiFindScene::*MultiFindSceneVoidNoArgFn)();

class MultiFindScene : public LiveScene {
public:
    MultiFindScene() {}
    virtual ~MultiFindScene() {}
    virtual s32 TryInitOnCreate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void NopBeforeDraw();
    void AdvanceTouchLockouts();
    void StartTouchLockout(s32 touchHorizontal, s32 touchVertical, s32 playerIndex);
    void ClearTouchLockouts();
    void RefreshCircleWindowEdges(s32 windowIndex);
    void DisableCircleWindow(s32 windowIndex);
    void GrowCircleWindow(s32 windowIndex);
    void ResetCircleWindowStartValue(s32 windowIndex);
    void AdvanceCircleWindow();
    void StartAndEnableCircleWindow();
    void AdvanceCorrectPopup();
    void DrawCurtains();
    void AdvanceCurtainToCenterTimed(s32 curtainIndex);
    void AdvanceCurtainBackToCenter(s32 curtainIndex);
    void AdvanceCurtainToEdge(s32 curtainIndex);
    void AdvanceCurtainMoveStep(s32 curtainIndex);
    void StartCurtainSlide(s32 curtainIndex);
    BOOL AdvanceCurtains();
    void StartCurtains();
    void DrawSecondsRemaining();
    void AdvanceSecondsRemaining();
    void DrawPieces();
    void AdvancePenaltyPopups();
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
    void AdvanceStartTimerThenStartCurtains();
    static MultiFindSceneVoidNoArgFn AdvanceResultStateFunc();
    static MultiFindSceneIndexFn HandlerFor(s32 use);

    /* c0 */ EntriesAndCounters mEntriesAndCounters;
    /* 1bc */ MultiFindPenaltyPopup mPenaltyPopups[16];
    /* 2fc */ MultiFindCurtain mCurtains[2];
    /* 32c */ MultiFindCorrectPopup mCorrectPopup;
    /* 340 */ s32 mCircleCenterX;
    /* 344 */ s32 mCircleCenterY;
    union {
        /* 348 */ MultiFindCircleWindow mCircleWindow[1];
        struct {
            /* 348 */ u8 pad_348[0xc];
            /* 354 */ MultiFindLockout mLockouts[4];
        };
    };
    /* 384 */ MultiFindCounterAddToken mCounterAddTokens[4];
    /* 444 */ MultiFindCounterRemoveToken mCounterRemoveTokens[4];
    /* 504 */ LivePool mCounterAddTokenPool;
    /* 610 */ LivePool mCounterRemoveTokenPool;
    /* 71c */ s32 mPosX[120];
    /* 8fc */ s32 mPosY[120];
    /* adc */ s32 mVelocityX[120];
    /* cbc */ s32 mVelocityY[120];
    /* e9c */ u8 pad_e9c[0x10];
    /* eac */ s32 mState;
    /* eb0 */ u16 mAngleOrStep[120];
    /* fa0 */ u16 mBlinkTimer[120];
    /* 1090 */ u16 mKindAngles[4];
    /* 1098 */ u16 mIsTargetKindShown;
    /* 109a */ u16 mTargetX;
    /* 109c */ u16 mTargetY;
    /* 109e */ u16 mResultTimer;
    /* 10a0 */ u16 mSecondsRemaining;
    /* 10a2 */ u16 mPatternIndex;
    /* 10a4 */ u16 mPrevPatternIndex;
    /* 10a6 */ u16 mStartTimer;
    /* 10a8 */ u8 mIsCellTaken[13][9];
    /* 111d */ u8 mColumnDirections[8];
    /* 1125 */ u8 mRowDirections[6];
    /* 112b */ u8 mSecondFrames;
    /* 112c */ u8 pad_112c[0x1];
    /* 112d */ u8 mPieceState[120];
    /* 11a5 */ u8 mIsStarted[120];
    /* 121d */ u8 mIsActive[120];
    /* 1295 */ u8 mKind[120];
    /* 130d */ u8 mIsVisible[120];
    /* 1385 */ u8 mIsLayoutReady;
    /* 1386 */ u8 mTargetNumberOrPlacedCount;
    /* 1387 */ u8 mUnk_1387;
    /* 1388 */ u8 mIsCorrect;
    /* 1389 */ u8 mTargetKind;
    /* 138a */ u8 mResultFrames;
};

extern u8 *gMultiLayoutStylesByLevel[];

struct OamRecord;

s32 StartOrRenewEntryId(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount);

extern const s32 gMultiCurtainStartXs[];

extern const s32 gMultiRandomAngleSpeeds[];

extern const s32 gMultiSideVelocityLimits[];

extern const s32 gMultiSideStartVelocitiesY[];

extern const s32 gMultiSideVelocityChanges[];

extern const s32 gMultiReflectSpeeds[];

extern MultiFindSceneIndexFn gMultiCurtainMoveStepAdvanceFuncs[];

extern MultiFindSceneIndexFn gMultiFindCurtainStateAdvanceFuncs[];

extern MultiFindSceneIndexFn gMultiFindWindowStateAdvanceFuncs[];

void WriteMultiCircleWindowNextLine(void);

void WriteMultiCircleWindowFirstLine(void);

extern const s32 gMultiHorizontalSpeeds[];

extern const s32 gMultiVerticalSpeeds[];

extern const s32 gMultiKindAngleSpeeds[];

extern const s32 gMultiFixedAngleSpeeds[];

extern const u16 gMultiCorrectSoundIdsByTier[];

extern u8 *gMultiPatternPieceStatesByLevel[];

extern MultiFindSceneIndexFn gMultiFindPieceStateAdvanceFuncs[];

extern u16 *gMultiPatternPieceCountsByLevel[];

extern u8 *gMultiTargetFirstFlagsByLevel[];

extern u8 gMultiTargetKindTable[];

extern u16 gMultiTargetKindTileIndices[];

extern MultiFindSceneVoidNoArgFn gMultiFindStateAdvanceFuncs[];

class Process;

class MultiFindScene;

Process *CreateMultiFindScene(void);

struct KindTableRecord;
extern u8 gMultiLayoutStylesLevelZero[];
extern u8 gMultiPatternPieceStatesLevelZero[];
extern s32 gMultiFindSceneArchiveSlotList[];
extern u8 gMultiLayoutStylesLevelOne[];
extern u8 gMultiPatternPieceStatesLevelOne[];
extern u8 gMultiPatternPieceStatesLevelTwo[];
extern KindTableRecord gMultiFindSceneRecord;
extern u8 gMultiTargetFirstFlagsLevelZero[];
extern u8 gMultiTargetFirstFlagsLevelOne[];
extern u8 gMultiTargetFirstFlagsLevelTwo[];
extern u16 gMultiPatternPieceCountsLevelZero[];
extern u16 gMultiPatternPieceCountsLevelOne[];
extern u16 gMultiPatternPieceCountsLevelTwo[];
