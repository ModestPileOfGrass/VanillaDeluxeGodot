#pragma once

#include "types.h"

struct CourseTableRecord;
struct FollowRecord;
struct BackgroundEntry;
struct CourseEntry;
struct ObjectEntry;
struct RectRecord;
struct ZoneRect;
struct Path;
struct PathPoint;

union CourseTablePointer {
    CourseTableRecord *mRecord;
    FollowRecord *mFollowRecords;
    BackgroundEntry *mBackgroundEntries;
    CourseEntry *mCourseEntries;
    ObjectEntry *mObjectEntries;
    RectRecord *mRectRecords;
    ZoneRect *mZoneRects;
    Path *mPaths;
    PathPoint *mPathPoints;
    u8 *mBytes;
};

extern u8 gItemSeqIds[4];
extern u32 gTableRecordCounts[14];
extern CourseTablePointer gCourseTables[14];
extern ObjectEntry *gRectFirstEntry[32];
extern u32 gTableSizes[14];
extern u32 gRectEntryCount[32];
extern u32 gRectFirstEntryIndex[32];
