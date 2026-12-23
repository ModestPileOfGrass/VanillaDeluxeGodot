#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov010/rotated_strip.h"
#include "main/model_render.h"

struct ProcessKindRecord;

extern ProcessKindRecord gSinkingSurfaceRecord;
extern const s32 gDrawTargetsPowerTiny[2];
extern const s32 gDrawTargetsPower0[2];
extern const s32 gDrawTargetsPowerOther[2];
extern const s32 gSurfaceTargetsPowerTiny[2];
extern const s32 gSurfaceTargetsPower0[3];
extern const s32 gSurfaceTargetsPowerOther[5];
extern const s32 gSurfaceTargetsPowerGiant[7];
extern const s32 gDrawTargetsPowerGiant[7];

class SinkingSurface : public ReactiveObject {
public:
    SinkingSurface() {}
    virtual ~SinkingSurface() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateSegmentPointsFromOwner();
    void UpdateSegments();
    void UpdateDrawHeights();
    void UpdateSurfaceHeights();
    void ClampTargetsToSlope();
    void UpdateTargetsFromRiders();
    void ClearSlopedFlags();
    void InitSegments();
    void InitPoints();

    /* 3f4 */ TextureHolder mDrawer;
    /* 3fc */ TextureParams mUnk_3fc;
    /* 404 */ TextureParams mUnk_404;
    /* 40c */ TextureParams mUnk_40c;
    /* 414 */ TwoPointLine mSegments[33];
    /* 1284 */ PlaneVector mSurfacePoints[34];
    /* 141c */ PlaneVector mDrawPoints[34];
    /* 15b4 */ PlaneVector mCurvePoints[129];
    /* 1bc0 */ s32 mSurfaceTargets[34];
    /* 1c48 */ s32 mDrawTargets[34];
    /* 1cd0 */ u8 mSlotOnSurface[2];
    /* 1cd2 */ u8 pad_1cd2[2];
    /* 1cd4 */ s32 mTargetByteCount;
    /* 1cd8 */ PlaneVector *mSurfacePointsEnd;
    /* 1cdc */ PlaneVector *mDrawPointsEnd;
    /* 1ce0 */ TwoPointLine *mSegmentsEnd;
    /* 1ce4 */ u8 mLastSegmentIndex;
    /* 1ce5 */ u8 pad_1ce5[3];
};
