#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov054/rope.h"
#include "main/second_startup_screen.h"
#include "main/smoothed_value.h"

#pragma once


































class Process;

struct ProcessKindRecord;

BOOL LoadRopeEndNsbmdAndRopeNsbtx(void);

struct SaggingRopeParams {
    u32 pad_00 : 24;
    u32 mEndHeightUnits : 4;
    u32 mHalfLengthUnits : 4;
};

Process *CreateSaggingRope(void);

extern ProcessKindRecord gSaggingRopeRecord;

class SaggingRope : public ReactiveObject {
public:
    SaggingRope() {}
    virtual ~SaggingRope() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    PlaneVector ComputeInnerPointOffset(s32 pointIndex);

    /* 3f4 */ ThreePartLine mCurve;
    /* 494 */ Rope mRopeNsbtx;
    /* 5cc */ SmoothedValue mFirstSlotSag;
    /* 5ec */ SmoothedValue mSecondSlotSag;
    /* 60c */ ModelRender mRopeEndNsbmd;
    /* 69c */ AngleLine mEndBounds[2];
    /* 77c */ PlaneVector mCurvePoints[4];
    /* 7ac */ s32 mHalfLength;
    /* 7b0 */ u8 mPrevContactSlots;
    /* 7b1 */ u8 pad_7b1[3];
};
