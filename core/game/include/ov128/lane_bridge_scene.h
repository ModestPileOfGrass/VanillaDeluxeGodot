#pragma once

#include "types.h"
#include "ov128/common.h"

struct KindTableRecord;

extern KindTableRecord gLaneBridgeSceneRecord;

class LaneBridgeParticle {
public:
    LaneBridgeParticle();
    ~LaneBridgeParticle();

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mVelocity;
    /* 18 */ s32 mAgeFrames;
    /* 1c */ u8 mIsActive;
    /* 1d */ u8 pad_1d[0x3];
};

#define LANE_BRIDGE_SCENE_CURRENT_VALUE_MAX 9999

#define LANE_BRIDGE_STATE_SETUP_THEN_PLAY 0

#define LANE_BRIDGE_STATE_PLAY 1

#define LANE_BRIDGE_STATE_END_TIMER 2

#define LANE_BRIDGE_STATE_RESULT_TIMER 3

#define LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y 0

#define LANE_BRIDGE_DIRECTION_MINUS_Y 1

#define LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y 2

#define LANE_BRIDGE_DIRECTION_MINUS_X 3

#define LANE_BRIDGE_DIRECTION_PLUS_X 4

#define LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y 5

#define LANE_BRIDGE_DIRECTION_PLUS_Y 6

#define LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y 7

class LaneBridgeScene : public ValueTableScene {
public:
    LaneBridgeScene() {}
    virtual ~LaneBridgeScene() {}
    virtual s32 TryInitOnCreate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void StampLinePoint(s32 column, s32 row, s32 color, s32 size);
    virtual void ResetForStartCode(s32 startCode);
    virtual void SetupAfterCreateGate();
    virtual BOOL func_v37();
    void SetupLayout();
    void SetupCorrectLanes(s32 correctCount);
    void CancelStroke();
    void RefreshSpeedUpFromTouch();
    void AdvanceBridgeDrawing();
    void AdvanceTokens();
    BOOL DoesLineTouchInk(PlaneVector *firstPoint, PlaneVector *secondPoint);
    BOOL TryStepToken(s32 tokenIndex, s32 direction);
    void RestoreBg0Chars();
    void SaveBg0Chars();
    void ShuffleLanesAndResetTokens();
    void DrawLanesAndTokens();

    /* 2520 */ PlaneVector mTokens[4];
    /* 2550 */ u8 mTokenInkIds[4];
    /* 2554 */ s32 mTokenDirections[4];
    /* 2564 */ s32 mTokenLanes[4];
    /* 2574 */ u8 pad_2574[0x10];
    /* 2584 */ u8 mTokenArrived[4];
    /* 2588 */ s32 mTokenStartTimers[4];
    /* 2598 */ s32 mTokenCount;
    /* 259c */ s32 mArrivedCount;
    /* 25a0 */ s32 mState;
    /* 25a4 */ u8 mAllSolved;
    /* 25a5 */ u8 mFailed;
    /* 25a6 */ u8 pad_25a6[0x2];
    /* 25a8 */ PlaneVector mBridgeFirstPoint;
    /* 25b4 */ PlaneVector mBridgeSecondPoint;
    /* 25c0 */ PlaneVector mStrokeStart;
    /* 25cc */ PlaneVector mLastTouchPoint;
    /* 25d8 */ PlaneVector mLastProbePoint;
    /* 25e4 */ s32 mBottomY;
    /* 25e8 */ u8 mHasBridgeFirst;
    /* 25e9 */ u8 mHasBridgeSecond;
    /* 25ea */ u8 mIsWritingInk;
    /* 25eb */ u8 mIsDrawingLayout;
    /* 25ec */ u8 mIsProbingLine;
    /* 25ed */ u8 mProbeTouchedInk;
    /* 25ee */ u8 mInkId;
    /* 25ef */ u8 pad_25ef[0x1];
    /* 25f0 */ u8 (*mStrokeMap)[344];
    /* 25f4 */ u8 (*mInkMap)[344];
    /* 25f8 */ s32 mCorrectLanes[4];
    /* 2608 */ PlaneVector mFigurePositions[4];
    /* 2638 */ PlaneVector mFigureVelocities[4];
    /* 2668 */ s32 mUnk_2668;
    /* 266c */ LaneBridgeParticle mParticles[128];
    /* 366c */ s32 mSpeedPerFrame;
    /* 3670 */ s32 mSpeedRemainder;
    /* 3674 */ s32 mUnk_3674;
    /* 3678 */ s32 mSolvedCount;
    /* 367c */ s32 mWrongFigureShownFrames[4];
    /* 368c */ s32 mWrongFigureFrameIndex[4];
    /* 369c */ u8 mLaneMissed[4];
    /* 36a0 */ s32 mCorrectFigureShownFrames[4];
    /* 36b0 */ s32 mCorrectFigureFrameIndex[4];
    /* 36c0 */ u16 mUnk_36c0;
    /* 36c2 */ u8 pad_36c2[0x2];
    /* 36c4 */ s32 mEndTimer;
    /* 36c8 */ s32 mStartTimer;
    /* 36cc */ u8 mIsTouchStill;
    /* 36cd */ u8 pad_36cd[0x3];
    /* 36d0 */ s32 mPlayingSoundId;
    /* 36d4 */ s32 mResultTimer;
    /* 36d8 */ s32 mLayoutIndex;
    /* 36dc */ s32 mSpeedUpHoldFrames;
    /* 36e0 */ u8 mIsSpeedUp;
    /* 36e1 */ u8 mUnk_36e1;
    /* 36e2 */ u8 mIsTouchInSpeedZone;
    /* 36e3 */ u8 pad_36e3[0x1];
    /* 36e4 */ s32 mPlayEndCountdown;
    /* 36e8 */ s32 mLineColor;
    /* 36ec */ s32 mCurrentValue;
    /* 36f0 */ u8 pad_36f0[0x10];
};

class Process;

class LaneBridgeScene;

Process *CreateLaneBridgeScene(void);
