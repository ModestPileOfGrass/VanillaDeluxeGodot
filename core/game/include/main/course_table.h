#pragma once

#include "types.h"
#include "autoload_2/process_create_delete.h"

struct BackgroundEntry;

struct FollowRecord {
    /* 00 */ s32 mTopFollowTarget;
    /* 04 */ s32 mBottomFollowTarget;
    /* 08 */ s32 mTopAlternateFollowTarget;
    /* 0c */ s32 mBottomAlternateFollowTarget;
    /* 10 */ u16 mFollowRecordId;
    /* 12 */ u16 mMinVerticalTargetOffset;
    /* 14 */ u8 pad_14[4];
// Value of FollowRecord.mMinVerticalTargetOffset that leaves mMinVerticalTarget unwritten.
#define FOLLOW_RECORD_MIN_VERTICAL_OFFSET_NONE 15
};

struct CourseByteRequirement {
    /* 00 */ u8 mCourseByteIndex;
    /* 01 */ u8 mRequiredCourseByte;
};

struct KindTableRecord {
    /* 00 */ ProcessKind mKind;
    union {
        /* 08 */ s32 mMusicKind;
        void (*mLoadFunc)(void);
    };
    /* 0c */ s32 mMusicId;
    /* 10 */ s32 *mArchiveSlotList;
};

BOOL ReleaseCourseTableFile(s32 tableIndex);

s32 GetSubgroupCount(s32 group);

s32 GetGroupTagFirstChar(s32 stringIndex);

s32 GetFirstSubgroupFlatIndex(s32 group);

s32 GetItemCount(s32 group, s32 subgroup);

u32 ComputeFlatItemIndex(u32 group, u32 subgroup, u32 item);

u8 GetCourseTable0Byte(s32 byteSelector);

BOOL SplitFlatItemIndex(s32 flatIndex, s32 *group, s32 *subgroup, s32 *item);

void RunObjectKindLoadFuncs(void);

FollowRecord *FindFollowRecordOrFirst(u32 lookupKey);

BackgroundEntry *GetBg1EntryOrFirst(u32 backgroundId);

struct Path;

extern u32 gIndexedFileIds[];

class Vector;

#define OBJECT_ENTRY_KIND_INDEX_LIST_END 0xffff

#define OBJECT_ENTRY_KIND_INDEX_COIN 0xd2

struct ObjectEntry {
    /* 00 */ u16 mKindIndex;
    /* 02 */ u16 mTileX;
    /* 04 */ u16 mTileY;
    /* 06 */ u16 mCreationFlagHandles;
    /* 08 */ u32 mCreationParam;
};

struct Path {
    s32 GetNearestPointIndex(Vector *position);
    s32 ComputeSegmentLength(s32 pointIndex);
    s32 ComputeLengthToPoint(s32 pointIndex);
    s32 ComputeLength();
    /* 00 */ u8 mId;
    /* 01 */ u8 pad_01;
    /* 02 */ u16 mFirstPointIndex;
    /* 04 */ u16 mPointCount;
    /* 06 */ u16 mBits;
};

struct CoinPosition {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mSortKey;
};

#define OBJECT_KIND_INDEX_FIRST_WITH_ROW_DATA 10

// Bits of ObjectKindRow::mExtraFlags.
#define ROW_EXTRA_FLAG_SKIP_IN_LINK_SESSION 1

#define ROW_EXTRA_FLAG_SKIP_OUTSIDE_LINK_SESSION 2

#define ROW_EXTRA_FLAG_COUNTS_AS_HIT 4

#define ROW_EXTRA_FLAG_SKIP_RECT_LOOKUP 8

struct ObjectKindRow {
    /* 00 */ s16 mPosOffsetX;
    /* 02 */ s16 mPosOffsetY;
    /* 04 */ u16 mEndBoundsSizeX;
    /* 06 */ u16 mEndBoundsSizeY;
    /* 08 */ s16 mRectOffsetX;
    /* 0a */ s16 mRectOffsetY;
    /* 0c */ s16 mBoundsOffsetX;
    /* 0e */ s16 mBoundsOffsetY;
    /* 10 */ u16 mFlags;
    /* 12 */ u16 mExtraFlags;
};

extern u16 gCourseTablesRoamingValues[];

extern CoinPosition gCoinPositions[];

extern ObjectKindRow gKindIndexRows[326];

void LoadAndSetupCourseTables(s32 flatIndex, s32 doEntryAndPathWork);
