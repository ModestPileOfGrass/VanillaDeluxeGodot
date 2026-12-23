#pragma once

#include "types.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"

struct KindTableRecord;

class MultiTokenScene : public LiveScene {
public:
    MultiTokenScene() {}
    virtual ~MultiTokenScene() {}
    virtual s32 TryInitOnCreate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void StampLinePoint(s32 column, s32 row, s32 color, s32 size);
    virtual void ResetForStartCode(s32 startCode);
    virtual void func_v32();
    virtual s32 func_v33();
    void SetupLayout();
    void DrawLanesAndTokens();
    void AdvanceBridgeDrawing();
    void AdvanceToken(s32 tokenIndex);
    void ShuffleCorrectLanesOfEnd(s32 endIndex, s32 laneIndex);
    s32 ComputeLaneFromX(s32 column);
    void SetupCorrectLanes(s32 correctCount);
    void CancelStroke();
    void RefreshSpeedUpFromTouch();
    BOOL DoesLineTouchInk(PlaneVector *firstPoint, PlaneVector *secondPoint);
    BOOL TryStepToken(s32 tokenIndex, s32 direction);
    void RestoreMainBg0Chars();
    void RestoreSubBg0Chars();
    void RestoreBg0CharsOfCurrentPlayer();
    void SaveMainBg0Chars();
    void SaveSubBg0Chars();
    void SaveBg0CharsOfCurrentPlayer();
    void ShuffleLanesAndResetTokens();

    /* c0 */ PlaneVector mTokens[4];
    /* f0 */ u8 mTokenInkIds[4];
    /* f4 */ s32 mTokenDirections[4];
    /* 104 */ s32 mTokenLanes[4];
    /* 114 */ s32 mTokenStartTimers[4];
    /* 124 */ u8 mIsTokenMovingUp[4];
    /* 128 */ s32 mTokenCount;
    /* 12c */ s32 mState;
    /* 130 */ u8 mIsFailureAtViewTop;
    /* 131 */ u8 mFailed;
    /* 132 */ u8 pad_132[0x2];
    /* 134 */ PlaneVector mBridgeFirstPoints[4];
    /* 164 */ PlaneVector mBridgeSecondPoints[4];
    /* 194 */ PlaneVector mStrokeStarts[4];
    /* 1c4 */ PlaneVector mLastTouchPoints[4];
    /* 1f4 */ PlaneVector mLastProbePoint;
    /* 200 */ s32 mBottomY;
    /* 204 */ s32 mTopY;
    /* 208 */ u8 mHasBridgeFirstByPlayer[4];
    /* 20c */ u8 mHasBridgeSecondByPlayer[4];
    /* 210 */ u8 mIsWritingInk;
    /* 211 */ u8 mIsDrawingLayout;
    /* 212 */ u8 mIsProbingLine;
    /* 213 */ u8 mProbeTouchedInk;
    /* 214 */ u8 mInkId;
    /* 215 */ u8 pad_215[0x3];
    /* 218 */ u8 *mStrokeMap;
    /* 21c */ u8 *mInkMap;
    /* 220 */ s32 mCorrectLanesByEnd[4][2];
    /* 240 */ PlaneVector mFigurePositions[4][2];
    /* 2a0 */ s32 mCurrentPlayer;
    /* 2a4 */ s32 mTokenSpeedPerCall[4];
    /* 2b4 */ s32 mTokenSpeedRemainders[4];
    /* 2c4 */ s32 mUnk_2c4;
    /* 2c8 */ s32 mWrongFigureShownFrames[4][2];
    /* 2e8 */ s32 mWrongFigureFrameIndex[4][2];
    /* 308 */ u8 mLaneMissed[4][2];
    /* 310 */ s32 mCorrectFigureShownFrames;
    /* 314 */ s32 mCorrectFigureFrameIndex;
    /* 318 */ s16 mUnk_318;
    /* 31a */ u8 pad_31a[0x2];
    /* 31c */ s32 mEndTimer;
    /* 320 */ s32 mStartTimer;
    /* 324 */ u8 mIsTouchStillByPlayer[4];
    /* 328 */ s32 mPlayingSoundId;
    /* 32c */ s32 mUnk_32c;
    /* 330 */ s32 mUnk_330;
    /* 334 */ s32 mSpeedUpHoldFramesByPlayer[4];
    /* 344 */ u8 mIsTokenSpeedUp[4];
    /* 348 */ u8 mIsTouchInSpeedZoneByPlayer[4];
    /* 34c */ u8 mIsMirroredByPlayer[4];
    /* 350 */ s32 mUnk_350;
    /* 354 */ s32 mLineColor;
    /* 358 */ s32 mUnk_358;
    /* 35c */ u8 pad_35c[0x10];
    /* 36c */ PenMarkers mPenMarkers;
};

class Process;

class MultiTokenScene;

Process *CreateMultiTokenScene();

Process *CreateMultiTokenSceneKind362();

extern s32 gMultiTokenSceneArchiveSlots[];
extern s32 gMultiTokenSceneArchiveSlotList[];
extern KindTableRecord gKindRecord363;
extern KindTableRecord gKindRecord362;

typedef struct MultiWrongFigureFrameOrder {
    /* 00 */ s32 mImageIndices[13];
} MultiWrongFigureFrameOrder;

extern const MultiWrongFigureFrameOrder gMultiWrongFigureFrameOrder;
