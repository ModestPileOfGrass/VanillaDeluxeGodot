#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "ov060/cloud_surface_drawer.h"

struct ProcessKindRecord;

extern ProcessKindRecord gCloudPlatformRecord;
extern const s32 gTinyCollisionTargets[2];
extern const s32 gTinyControlTargets[2];
extern const s32 gDefaultControlTargets[2];
extern const s32 gDefaultCollisionTargets[4];
extern const s32 gGiantCollisionTargets[5];
extern const s32 gGiantControlTargets[5];

struct SlotOnSurfaceFlags {
    /* 00 */ u8 mFlagBySlot[2];
};

// CloudPlatform: kumo is Japanese for a cloud, from the name of its texture file.
class CloudPlatform : public ReactiveObject {
public:
    virtual ~CloudPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    void UpdateSegmentPointsFromOwner();
    void UpdateSegmentEndPoints();
    void UpdateControlPointHeights();
    void UpdateCollisionPointHeights();
    void UpdateSinkTargets();
    void InitSegments();
    void InitPoints();

    /* 3f4 */ CloudSurfaceDrawer mDrawer;
    /* 41c */ TwoPointLine mSegments[0x23];
    /* 136c */ PlaneVector mCollisionPoints[0x24];
    /* 151c */ PlaneVector mControlPoints[0x24];
    /* 16cc */ PlaneVector mCurvePoints[0x89];
    /* 1d38 */ s32 mCollisionTargets[0x24];
    /* 1dc8 */ s32 mControlTargets[0x24];
    /* 1e58 */ SlotOnSurfaceFlags mSlotOnSurface;
    /* 1e5a */ u8 pad_1e5a[2];
    /* 1e5c */ s32 mTargetByteCount;
    /* 1e60 */ PlaneVector *mCollisionPointsEnd;
    /* 1e64 */ PlaneVector *mControlPointsEnd;
    /* 1e68 */ TwoPointLine *mSegmentsEnd;
    /* 1e6c */ u8 mLastSegmentIndex;
    /* 1e6d */ u8 pad_1e6d[3];
};
