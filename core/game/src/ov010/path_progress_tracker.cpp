#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/main_oam_entries.h"
#include "main/rect_records.h"
#include "types.h"
#include "ov010/slot_zoom.h"
#include "ov000/reactive_object.h"
#include "main/smoothed_value.h"
#include "ov010/path_progress_tracker.h"
#include "main/frame_counter.h"
#include "ov010/slot_shakes.h"
#include "main/course_table.h"
#include "main/common.h"
#include "ov010/common.h"
#include "main/display_and_geometry_init.h"
#include "main/view_bounds_checks.h"
#include "ov000/sub_screen.h"
#include "fixed_vector_math_3.h"
#include "timing.h"

PathFollower::PathFollower() {}

PathFollower::~PathFollower() {}

Path *FindPathById(u8 pathId) {
    Path *path = gCourseTables[10].mPaths;
    u32 count = gTableRecordCounts[10];
    u32 i;
    for (i = 0; i < count; i++, path++) {
        if (path->mId == pathId) {
            return path;
        }
    }
    return NULL;
}

Path *FindProgressPathById(u32 pathId) {
    Path *path = gCourseTables[9].mPaths;
    u32 count = gTableRecordCounts[9];
    u32 i;
    for (i = 0; i < count; i++, path++) {
        if (path->mId == pathId) {
            return path;
        }
    }
    return NULL;
}

s32 Path::ComputeLength() {
    PlaneVector segmentVector;
    PlaneVector startPoint;
    s32 totalLength = 0;
    if (this != NULL && mPointCount > 1) {
        s32 i;
        s32 pointCount = mPointCount;
        PathPoint *point = gCourseTables[11].mPathPoints + mFirstPointIndex;
        for (i = 1; i < pointCount; i++) {
            startPoint.mX = point->mX;
            startPoint.mY = point->mY;
            point++;
            segmentVector.mX = (point->mX - startPoint.mX) << 12;
            segmentVector.mY = (point->mY - startPoint.mY) << 12;
            totalLength += segmentVector.ComputeLength();
        }
    }
    return totalLength;
}

s32 Path::ComputeLengthToPoint(s32 pointIndex) {
    PlaneVector segmentVector;
    PlaneVector startPoint;
    s32 totalLength = 0;
    if (this != NULL && mPointCount > 1) {
        s32 i;
        PathPoint *point = gCourseTables[11].mPathPoints + mFirstPointIndex;
        for (i = 1; i <= pointIndex; i++) {
            startPoint.mX = point->mX;
            startPoint.mY = point->mY;
            point++;
            segmentVector.mX = (point->mX - startPoint.mX) << 12;
            segmentVector.mY = (point->mY - startPoint.mY) << 12;
            totalLength += segmentVector.ComputeLength();
        }
    }
    return totalLength;
}

s32 Path::ComputeSegmentLength(s32 pointIndex) {
    PlaneVector segmentVector;
    PlaneVector startPoint;
    s32 length = 0;
    if (this != NULL && mPointCount > 1) {
        PathPoint *points = gCourseTables[11].mPathPoints + mFirstPointIndex;
        PathPoint *point = points + pointIndex;
        startPoint.mX = points[pointIndex].mX;
        startPoint.mY = point->mY;
        segmentVector.mX = (point[1].mX - startPoint.mX) << 12;
        segmentVector.mY = (point[1].mY - startPoint.mY) << 12;
        length += segmentVector.ComputeLength();
    }
    return length;
}

s32 Path::GetNearestPointIndex(Vector *position) {
    PlaneVector offset;
    PlaneVector localPosition;
    s32 nearestLength = 0x7fffffff;
    s32 i;
    s32 nearestIndex = -1;
    s32 pointCount;
    u16 firstIndex;
    PathPoint *point;
    if (this != NULL) {
        pointCount = mPointCount;
        if (pointCount != 0) {
            firstIndex = mFirstPointIndex;
            point = gCourseTables[11].mPathPoints + firstIndex;
            localPosition.mX = position->x & gWrapMask;
            localPosition.mY = -position->y;
            for (i = 0; i < pointCount; i++, point++) {
                offset.mX = (point->mX << 12) - localPosition.mX;
                offset.mY = (point->mY << 12) - localPosition.mY;
                s32 length = offset.ComputeLength();
                if (length < nearestLength) {
                    nearestIndex = i;
                    nearestLength = length;
                }
            }
        }
    }
    return nearestIndex;
}

BOOL PathFollower::TryStartOnPath(u8 pathId, Vector *position, Vector *velocity, s32 *speed, u32 startIndex,
                                  u8 reversed) {
    mPointCount = 0;
    mPoints = NULL;
    Path *path = FindPathById(pathId);
    if (path == NULL) {
        return FALSE;
    }
    u16 pointCount = path->mPointCount;
    PathPoint *points = gCourseTables[11].mPathPoints + path->mFirstPointIndex;
    mPointCount = pointCount;
    mPos = position;
    if (pointCount <= startIndex) {
        startIndex = 0;
    }
    mPos->x = points[startIndex].mX << 12;
    mPos->y = -(points[startIndex].mY << 12);
    mVelocity = velocity;
    mSpeed = speed;
    mPoints = points;
    mReachedIndex = startIndex;
    mTargetIndex = startIndex;
    mDelayTimer = points->mDelay;
    mReversed = reversed;
    mFlags = path->mBits;
    mPointBits = mPoints[startIndex].mBits;
    AdvanceTargetIndex();
    RefreshTarget();
    UpdateSpeedAndVelocity(NULL);
    return TRUE;
}

void PathFollower::AdvanceTargetIndex() {
    if (mReversed != 0) {
        mTargetIndex--;
        if (mTargetIndex >= 0) {
            return;
        }
        if (mFlags & 2) {
            mTargetIndex = mPointCount - 1;
        } else {
            mTargetIndex = 1;
        }
    } else {
        mTargetIndex++;
        if (mTargetIndex < mPointCount) {
            return;
        }
        if (mFlags & 2) {
            mTargetIndex = 0;
        } else {
            mTargetIndex = mPointCount - 2;
        }
    }
}

void PathFollower::RefreshTarget() {
    if (mPoints == NULL) {
        return;
    }
    mTargetPos.mX = mPoints[mTargetIndex].mX << 12;
    mTargetPos.mY = -(mPoints[mTargetIndex].mY << 12);
    mTargetAngle = ComputeAngleFromComponents(mTargetPos.mY - mPos->y, mTargetPos.mX - mPos->x);
    mAngleTimer = 8;
}

void PathFollower::UpdateSpeedAndVelocity(s32 *argument) {
    if (mPoints == NULL) {
        return;
    }
    PathPoint *point = &mPoints[mReachedIndex];
    s32 speedPerCall = point->mSpeedPerCall;
    s32 newSpeed = point->mTargetSpeed;
    if (speedPerCall == 0) {
        *mSpeed = newSpeed;
    } else if (*mSpeed < newSpeed) {
        s32 candidate = *mSpeed + speedPerCall;
        if (candidate <= newSpeed) {
            newSpeed = candidate;
        }
        *mSpeed = newSpeed;
    } else {
        s32 candidate = *mSpeed - speedPerCall;
        if (candidate >= newSpeed) {
            newSpeed = candidate;
        }
        *mSpeed = newSpeed;
    }
    if (mAngleTimer != 0) {
        mAngleTimer--;
    } else {
        mAngleTimer = 8;
        mTargetAngle = ComputeAngleFromComponents(mTargetPos.mY - mPos->y, mTargetPos.mX - mPos->x);
    }
    mVelocity->x = (s32) (((s64) *mSpeed * FX_CosIdx(mTargetAngle) + 0x800) >> 12);
    mVelocity->y = (s32) (((s64) *mSpeed * FX_SinIdx(mTargetAngle) + 0x800) >> 12);
    mVelocity->z = 0;
}

BOOL PathFollower::AdvanceAlongPath(s32 *argument) {
    BOOL reached = FALSE;
    mPointBits = 0;
    if (mPoints != NULL) {
        if (!(mFlags & PATH_FOLLOWER_FLAG_STOPPED)) {
            mFlags &= ~PATH_FOLLOWER_FLAG_DELAYING;
            if (mDelayTimer != 0) {
                mDelayTimer--;
                mFlags |= PATH_FOLLOWER_FLAG_DELAYING;
            } else {
                *mPos += *mVelocity;
                s32 differenceX = mTargetPos.mX - mPos->x;
                s32 differenceY = mTargetPos.mY - mPos->y;
                s64 distanceSquared = (s64) differenceX * differenceX;
                distanceSquared += (s64) differenceY * differenceY;
                if (distanceSquared < (s64) *mSpeed * *mSpeed) {
                    mPointBits = mPoints[mTargetIndex].mBits;
                    if (mPointBits & 1) {
                        mFlags |= PATH_FOLLOWER_FLAG_DELAYING | PATH_FOLLOWER_FLAG_STOPPED;
                    } else {
                        mDelayTimer = mPoints[mTargetIndex].mDelay;
                        mReachedIndex = mTargetIndex;
                        AdvanceTargetIndex();
                        RefreshTarget();
                    }
                    reached = 1;
                }
                UpdateSpeedAndVelocity(argument);
            }
        }
    }
    return reached;
}

void ResetPathProgress(void) {
    s32 i;
    gPathTotalLength = 0;
    gSlotProgress[0] = -1;
    gSlotProgress[1] = -1;
    for (i = 0; i < 16; i++) {
        gPathEntries[i].mLength = 0;
        gPathEntries[i].mStartOffset = 0;
    }
    for (i = 0; i < 19; i++) {
        gProgressMarkerValues[i] = 0;
    }
    gProgressMarkerCount = 0;
    gProgressMarkerValue = 0;
    gProgressMarkerPresent = 0;
}

void RefreshPathLengths(void) {
    u8 pathId;
    Path *path = gCourseTables[9].mPaths;
    u32 i;
    for (i = 0; i < gTableRecordCounts[9]; i++, path++) {
        pathId = path->mId;
        if (pathId != 0 && pathId <= 16) {
            gPathEntries[(u8) (pathId - 1)].mLength = path->ComputeLength();
        }
    }
}

void RefreshPathOffsetsAndTotal(void) {
    s32 runningOffset = 0;
    s32 i;
    for (i = 0; i < 16; i++) {
        gPathEntries[i].mStartOffset = runningOffset;
        runningOffset += gPathEntries[i].mLength;
    }
    gPathTotalLength = runningOffset;
}

void PathProgressTracker::InitForOwner(ColliderObject *owner) {
    mOwner = owner;
    mRectId = 0xff;
    mProgress = 0;
    if (mOwner->mOwnerSlot < 0) {
        return;
    }
    RefreshSlotProgress();
}

void PathProgressTracker::RefreshSlotProgress() {
    mProgress = ComputeProgress(mOwner->mContainingRectId);
    gSlotProgress[mOwner->mOwnerSlot] = mProgress;
}

void PathProgressTracker::AddProgressMarker(s32 recompute) {
    if (recompute != 0) {
        mProgress = ComputeProgress(GetContainingRectId(&mOwner->mPos));
    }
    s32 count = gProgressMarkerCount;
    if (count < 19) {
        gProgressMarkerValues[count] = mProgress;
        gProgressMarkerCount = count + 1;
    }
}

void PathProgressTracker::RefreshProgressMarker(s32 recompute) {
    if (recompute != 0) {
        mProgress = ComputeProgress(GetContainingRectId(&mOwner->mPos));
    }
    gProgressMarkerValue = mProgress;
    gProgressMarkerPresent = 1;
}

void PathProgressTracker::ClearProgressMarker() {
    gProgressMarkerValue = 0;
    gProgressMarkerPresent = 0;
}

void PathProgressTracker::RefreshProgressFromPosition() {
    mProgress = ComputeProgress(GetContainingRectId(&mOwner->mPos));
    gRememberedProgress = mProgress;
}

static inline s16 ReadPointY(PathPoint *pathPoint) {
    return *((volatile s16 *) (&pathPoint->mY));
}

s32 PathProgressTracker::ComputeProgress(u8 rectId) {
    s32 maskedX;
    s16 pointX;
    if (gPathTotalLength == 0) {
        return 0;
    }
    PlaneVector localOffset;
    s32 progress = -1;
    PathPoint *points;
    PathPoint *point;
    if (mRectId != rectId && rectId != 255) {
        mRectId = rectId;
        u32 pathId = GetRectPathId(rectId);
        if (pathId == 0) {
            mPath = NULL;
        } else {
            mPath = FindProgressPathById(pathId);
        }
        if (mPath != NULL) {
            mPathStartOffset = gPathEntries[pathId - 1].mStartOffset;
            mSegmentIndex = mPath->GetNearestPointIndex(&mOwner->mPos);
            mPointCount = mPath->mPointCount;
            if (mPointCount != 0) {
                progress = FX_Div(mPathStartOffset + mPath->ComputeLengthToPoint(mSegmentIndex), gPathTotalLength);
            }
            if (mPointCount < 2) {
                mPath = NULL;
            } else {
                if (mSegmentIndex >= mPointCount - 1) {
                    mSegmentIndex--;
                }
                RefreshSegment();
            }
        }
    }
    if (mPath != NULL) {
        s32 stepAllowed = 1;
        while (1) {
            points = gCourseTables[11].mPathPoints + mPath->mFirstPointIndex;
            point = points + mSegmentIndex;
            maskedX = mOwner->mPos.x & gWrapMask;
            maskedX = (u32) maskedX;
            pointX = *((volatile s16 *) (&points[mSegmentIndex].mX));
            localOffset.mX = maskedX - (pointX << 12);
            localOffset.mY = mOwner->mPos.y + (ReadPointY(point) << 12);
            localOffset = ComputeRotatedPair(localOffset.mX, localOffset.mY, mSegmentAngle);
            if (localOffset.mX < 0) {
                localOffset.mX = 0;
                if (mSegmentIndex != 0 && stepAllowed != 0) {
                    mSegmentIndex--;
                    RefreshSegment();
                    stepAllowed = 0;
                    continue;
                }
            } else if (localOffset.mX > mSegmentLength) {
                localOffset.mX = mSegmentLength;
                if (mSegmentIndex < mPointCount - 2 && stepAllowed != 0) {
                    mSegmentIndex++;
                    RefreshSegment();
                    stepAllowed = 0;
                    continue;
                }
            }
            break;
        }

        progress = FX_Div(mSegmentStartOffset + localOffset.mX, gPathTotalLength);
    }
    return progress;
}

void PathProgressTracker::RefreshSegment() {
    mSegmentStartOffset = mPathStartOffset + mPath->ComputeLengthToPoint(mSegmentIndex);
    mSegmentLength = mPath->ComputeSegmentLength(mSegmentIndex);
    PathPoint *points = gCourseTables[11].mPathPoints + mPath->mFirstPointIndex;
    PathPoint *point = points + mSegmentIndex;
    mSegmentAngle =
        -ComputeAngleFromComponents((-(point[1].mY - point->mY)) << 12, (point[1].mX - points[mSegmentIndex].mX) << 12);
}

u8 gProgressMarkerPresent;
s32 gProgressMarkerValue;
s32 gPathTotalLength;
s32 gProgressMarkerCount;
s32 gSlotProgress[2];
s32 gProgressMarkerValues[19];
PathEntry gPathEntries[16];
