#pragma once

#include "types.h"
#include "ov054/curve_band.h"
#include "main/line_rider.h"
#include "ov000/reactive_object.h"

class PlaneVector;

struct ProcessKindRecord;

class Process;

BOOL LoadPendulumChainRopeNsbtx();

Process *CreatePendulumChain();

extern ProcessKindRecord gPendulumChainRecord;

class Vector;

class PendulumChain;

struct PendulumChainCreationBits {
    /* 00 */ u32 mExtraLengthCount : 4;
    /* 04 */ u32 mStartAmplitude : 4;
    /* 08 */ u32 mPhaseOffset : 4;
    /* 0c */ u32 pad_0c : 12;
    /* 18 */ u32 mRiderDriven : 4;
    /* 1c */ u32 pad_1c : 4;
};

union PendulumChainCreationView {
    u32 mWord;
    PendulumChainCreationBits mFields;
};

class PendulumChain : public ReactiveObject {
public:
    virtual ~PendulumChain() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ResetPointsAndLengths();
    virtual void SetPointOffset(PlaneVector *planeVector, s32 pointIndex);
    virtual void SetSegmentLength(s32 length, s32 segmentIndex);
    virtual void DrawThroughPoints(Vector *pos, s32 pointCount);
    void UpdateSegmentLengths(s32 deepestRider);
    void UpdateAmplitude(s32 direction);
    void RefreshAngle();
    s32 AdvanceRiderDriven();
    void RefreshAmplitudeFromRider();
    s32 AdvanceFixedAmplitude();

    /* 3f4 */ ExtendedCurveBand mRopeDrawer;
    /* 6b4 */ SegmentedLine mSegmentChain;
    /* 720 */ s32 mTotalLength;
    /* 724 */ s32 mFirstLength;
    /* 728 */ s32 mSecondLength;
    /* 72c */ s32 mThirdLength;
    /* 730 */ s32 mUnk_730;
    /* 734 */ s16 mPhasePerCall;
    /* 736 */ s16 mAmplitude;
    /* 738 */ s16 mPushGain;
    /* 73a */ s16 mOpposedPushGain;
    /* 73c */ s16 mDecayGain;
    /* 73e */ s16 mPhase;
    /* 740 */ s16 mAngleHistory[32];
    /* 780 */ u8 mRiderCount;
    /* 781 */ u8 mHistoryIndex;
    /* 782 */ u8 mPastPositivePeak;
    /* 783 */ u8 mRiderDriven;
};
