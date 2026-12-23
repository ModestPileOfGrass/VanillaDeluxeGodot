#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gDippingSurfaceRecord;

struct Segment {
    Segment();

    /* 00 */ Bounds mBounds;
    /* 6c */ s16 mRiseSpeed;
    /* 6e */ u8 mTimer;
    /* 6f */ u8 pad_6f;
};

struct Dip;

typedef void (Dip::*DipFn)();

// Dip: one pulled-down point of a DippingSurface; AdvanceEaseToLowestY lowers mPos.mY to mLowestY.
struct Dip {
    Dip();
    BOOL TryGetPos(PlaneVector *outPos);
    void Start(PlaneVector *position, u32 slot, s32 minLowestY);
    void Reset(s32 surfaceY);
    void AdvanceEaseToLowestY();
    void NopAdvance();

    /* 00 */ DipFn mAdvanceFunc;
    /* 08 */ PlaneVector mPos;
    /* 14 */ s32 mLowestY;
    /* 18 */ s32 mSurfaceY;
    /* 1c */ u8 mPlayerSlot;
    /* 1d */ u8 mIsGiant;
    /* 1e */ u8 pad_1e[2];
};

// DippingSurface: the process of kind 0xc7; a diving player's position pulls the tops of the segments below it down,
// and each segment top then rises back to 0.
class DippingSurface : public ReactiveObject {
public:
    DippingSurface() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    void CopyHeightsToControlPoints();
    void LowerSegmentsToDips();
    void AdvanceDips();
    void ResetDips();
    void InitControlPoints();
    void UpdateContactsAndStartDips();
    void UpdateSegmentRise();
    void RemoveSegmentsFromList();
    void UpdateSegmentBounds();
    void InitSegments(s32 bottom);

    /* 3f4 */ u16 mBottomCoord;
    /* 3f6 */ u8 pad_3f6[2];
    /* 3f8 */ Segment mSegments[16];
    /* af8 */ Dip mDips[2];
    /* b38 */ PlaneVector mControlPoints[0x22];
    /* cd0 */ PlaneVector mCurvePoints[0x81];
    /* 12dc */ PlaneVector *mControlPointsEnd;
    /* 12e0 */ Segment *mSegmentsEnd;
    /* 12e4 */ u8 pad_12e4[4];
    /* 12e8 */ s32 mMinLowestY;
    /* 12ec */ u8 mSegmentCount;
    /* 12ed */ u8 pad_12ed[3];
};
