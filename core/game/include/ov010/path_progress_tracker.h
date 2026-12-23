#pragma once

#include "types.h"
#include "main/plane_vector.h"

struct PathEntry;

struct PathPoint;

class PlaneVector;
class Vector;

struct Path;

class ReactiveObject;
class ColliderObject;

class PathProgressTracker {
public:
    void RefreshSegment();
    s32 ComputeProgress(u8 rectId);
    void RefreshProgressFromPosition();
    void ClearProgressMarker();
    void RefreshProgressMarker(s32 recompute);
    void AddProgressMarker(s32 recompute);
    void RefreshSlotProgress();
    void InitForOwner(ColliderObject *owner);

    /* 00 */ ColliderObject *mOwner;
    /* 04 */ Path *mPath;
    /* 08 */ s32 mPathStartOffset;
    /* 0c */ s32 mSegmentStartOffset;
    /* 10 */ s32 mSegmentLength;
    /* 14 */ s32 mProgress;
    /* 18 */ s16 mSegmentAngle;
    /* 1a */ u8 mRectId;
    /* 1b */ u8 mSegmentIndex;
    /* 1c */ u8 mPointCount;
};

extern PathEntry gPathEntries[];

Path *FindProgressPathById(u32 pathId);

class PathFollower {
public:
    PathFollower();
    ~PathFollower();
    virtual void UpdateSpeedAndVelocity(s32 *argument);
    BOOL AdvanceAlongPath(s32 *argument);
    void RefreshTarget();
    void AdvanceTargetIndex();
    BOOL TryStartOnPath(u8 pathId, Vector *position, Vector *velocity, s32 *speed, u32 startIndex, u8 reversed);

    /* 04 */ PathPoint *mPoints;
    /* 08 */ PlaneVector mTargetPos;
    /* 14 */ Vector *mPos;
    /* 18 */ Vector *mVelocity;
    /* 1c */ s32 *mSpeed;
    /* 20 */ u16 mPointCount;
    /* 22 */ s16 mReachedIndex;
    /* 24 */ s16 mTargetIndex;
    /* 26 */ u16 mDelayTimer;
    /* 28 */ u16 mTargetAngle;
    /* 2a */ u16 mFlags;
    /* 2c */ u16 mPointBits;
    /* 2e */ u8 mReversed;
    /* 2f */ u8 mAngleTimer;
};

extern s32 gPathTotalLength;
