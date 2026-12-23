#pragma once

#include "types.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"

class HangingStrip;
class TipCurveStrip;
class BulgeCurveStrip;

typedef void (HangingStrip::*HangingStripDrawFn)();
typedef void (TipCurveStrip::*TipCurveStripFn)();
typedef void (BulgeCurveStrip::*BulgeCurveStripUpdateFn)();

class HangingStrip {
public:
    void StartLengthShrink();
    void Draw();
    void GetPointPastEndAndAngle(s32 *outX, s32 *outY, u16 *outAngle, s32 distance);
    void Update();
    void InitAtPosition(Vector *position, u8 isCappedAtTarget);
    void FlushAndDrawStrip();
    void UpdateStripPointPairs();
    void UpdateOffsetsAndVelocities();
    void UpdateLengthScale();

    /* 000 */ Vector mTranslation;
    /* 010 */ PlaneVector mStripPoints[62];
    /* 2f8 */ s32 mOffsetsX[31];
    /* 374 */ s32 mVelocities[31];
    /* 3f0 */ s32 mCurvatures[31];
    /* 46c */ s32 mSideOffset;
    /* 470 */ HangingStripDrawFn mDrawFunc;
    /* 478 */ s32 mPointSpacing;
    /* 47c */ s32 mLengthScale;
    /* 480 */ s32 mTargetLengthScale;
    /* 484 */ s16 mLengthScaleVelocity;
    /* 486 */ s16 mSpacingFactor;
    /* 488 */ u8 mUnk_488;
    /* 489 */ u8 mIsCappedAtTarget;
    /* 48a */ u8 mState;
};

class TipCurveStrip {
public:
    void StartZigzag();
    Vector GetOffsetPosition();
    void FlushAndDraw();
    void Update();
    void InitAtPosition(Vector *position);
    void AdvanceZigzag();
    void AdvanceWaveDirection();
    void AdvanceLengthToTarget();
    void NopUpdate();
    void DrawTipQuad();
    void DrawCurveStrip();

    /* 000 */ PlaneVector mControlPoints[4];
    /* 030 */ PlaneVector mUnk_30[9];
    /* 09c */ Vector mPosition;
    /* 0ac */ Vector mOffset;
    /* 0bc */ TipCurveStripFn mUpdateFunc;
    /* 0c4 */ TipCurveStripFn mDrawFunc;
    /* 0cc */ s32 mLengthVelocity;
    /* 0d0 */ s32 mLength;
    /* 0d4 */ s32 mTargetLength;
    /* 0d8 */ s32 mAmplitude;
    /* 0dc */ u16 mDirectionAngle;
    /* 0de */ u16 mWaveAngle;
    /* 0e0 */ u16 mZigzagAngle;
    /* 0e2 */ u8 mFinished;
};

class BulgeCurveStrip {
public:
    void DrawCurveStripAt(Vector *position);
    void InitControlPoints(s32 curveLength, s32 endDistance, u16 endAngle, s32 sideCount);
    void RefreshControlPoints();
    void StartRetract();
    void StartDecayedCycle();
    void StartCycle(u8 isWaveAnglePerCallRandom, u8 isDecayedAfterFirstQuarter);
    void GetEndOffset(PlaneVector *endOffset);
    void FlushAndDraw();
    void Update();
    void InitAtPosition(Vector *position, s32 startExtent, s32 maxExtent);
    void AdvanceRetract();
    void AdvanceDecayedCycle();
    void AdvanceWaveCycle();
    void AdvanceFirstQuarter();
    void AdvanceWaveEndAngleOnly();
    void ReduceWaveAmplitude(s32 shift, s32 constantStep);
    void UpdateRiseOffset();
    void RefreshWaveEndAngle();
    void RefreshExtent();
    s32 UpdateExtentAmplitude();

    /* 000 */ PlaneVector mControlPoints[3];
    /* 024 */ PlaneVector mCurvePoints[9];
    /* 090 */ PlaneVector mEndOffset;
    /* 09c */ s32 mCurveLength;
    /* 0a0 */ s32 mEndDistance;
    /* 0a4 */ u16 mEndAngle;
    /* 0a6 */ u8 mSideCount;
    /* 0a8 */ Vector mPosition;
    /* 0b8 */ BulgeCurveStripUpdateFn mUpdateFunc;
    /* 0c0 */ s32 mExtent;
    /* 0c4 */ s32 mMaxExtent;
    /* 0c8 */ s32 mExtentAmplitude;
    /* 0cc */ s32 mExtentAmplitudePerCall;
    /* 0d0 */ s32 mRiseVelocity;
    /* 0d4 */ s32 mRiseOffset;
    /* 0d8 */ s32 mTargetPosY;
    /* 0dc */ u16 mWaveAngle;
    /* 0de */ s16 mWaveAnglePerCall;
    /* 0e0 */ u16 mExtentAngle;
    /* 0e2 */ u16 mPrevExtentAngle;
    /* 0e4 */ u16 mWaveEndAngle;
    /* 0e6 */ u16 mWaveAmplitude;
    /* 0e8 */ u8 mIsWaveAnglePerCallRandom;
    /* 0e9 */ u8 mIsDecayedAfterFirstQuarter;
    /* 0ea */ u8 mFinished;
};

PlaneVector *WriteCurveFromControlPoints(PlaneVector *firstPoint, PlaneVector *controlEnd, PlaneVector *out, s32 count,
                                         s32 step);
