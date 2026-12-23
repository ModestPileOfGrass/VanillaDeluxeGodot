#include "main/view_bounds_checks.h"
#include "main/file_slot.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "types.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/smoothed_value.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "main/sound_requests.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/frame_counter.h"

const u8 gFlatItemFlagTable[188] = {  // PORT: C++ linkage, as in the header
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

BackgroundEntry *GetBg2EntryOrFirst(u32 backgroundId) {
    BackgroundEntry *entry;
    u32 i;
    u32 entryCount;
    s32 entryBackgroundId;
    BackgroundEntry *firstEntry = gCourseTables[3].mBackgroundEntries;
    entry = firstEntry;
    entryCount = gTableRecordCounts[3];
    for (i = 0; i < entryCount; i++, entry++) {
        entryBackgroundId = entry->mBackgroundId;
        if (entryBackgroundId == backgroundId) {
            return entry;
        }
    }

    return firstEntry;
}

BackgroundEntry *GetBg3EntryOrFirst(u32 backgroundId) {
    u32 loopLimit;
    BackgroundEntry *entry;
    u32 i;
    u32 entryCount;
    BackgroundEntry *firstEntry = gCourseTables[4].mBackgroundEntries;
    entry = firstEntry;
    entryCount = gTableRecordCounts[4];
    for (i = 0; i < (loopLimit = entryCount); i++, entry++) {
        if (entry->mBackgroundId == backgroundId) {
            return entry;
        }
    }

    return firstEntry;
}

RectRecord *FindRectById(u32 rectId, s32 *out) {
    RectRecord *rect = gCourseTables[7].mRectRecords;
    u32 i = 0;
    u32 count = gTableRecordCounts[7];
    for (; i < count; i++, rect++) {
        if (rect->mId == rectId) {
            if (out != NULL) {
                out[0] = rect->mLeft << 12;
                out[1] = -rect->mTop << 12;
                out[2] = rect->mWidth << 12;
                out[3] = rect->mHeight << 12;
            }
            return rect;
        }
    }

    return NULL;
}

u32 GetRectFollowRecordId(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mFollowRecordId : 0;
}

u32 GetRectBg1BackgroundId(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mBg1BackgroundId : 0;
}

u32 GetRectBg2BackgroundId(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mBg2BackgroundId : 0;
}

u32 GetRectBg3BackgroundId(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mBg3BackgroundId : 0;
}

u8 GetRectLightTableIndex(u32 rectId) {
    return FindRectById(rectId, NULL)->mLightTableIndex;
}

u32 GetRectPathId(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mPathId : 0;
}

u32 GetRectWidth(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mWidth : 0;
}

u32 GetRectHeight(u32 rectId) {
    RectRecord *rect = FindRectById(rectId, NULL);
    return rect ? rect->mHeight : 0;
}

u8 GetContainingRectId(Vector *position) {
    RectRecord *rect = gCourseTables[7].mRectRecords;
    u32 i;
    for (i = 0; i < gTableRecordCounts[7]; i++, rect++) {
        if (IsPointInExpandedRectRecord(position, rect)) {
            return rect->mId;
        }
    }

    return 0xff;
}

u8 GetFirstOverlappingRectId(Rect *rect) {
    RectRecord *rectRecord = gCourseTables[7].mRectRecords;
    u32 i;
    for (i = 0; i < gTableRecordCounts[7]; i++, rectRecord++) {
        if (IsRectOverlappingRect(rect, rectRecord)) {
            return rectRecord->mId;
        }
    }

    return 0;
}

ZoneRect *FindZoneRectById(u32 zoneRectId, s32 *out) {
    ZoneRect *zoneRect = gCourseTables[8].mZoneRects;
    u32 i;
    for (i = 0; i < gTableRecordCounts[8]; i++, zoneRect++) {
        if (zoneRect->mId == zoneRectId) {
            if (out != NULL) {
                out[0] = zoneRect->mLeft << 12;
                out[1] = -zoneRect->mTop << 12;
                out[2] = zoneRect->mWidth << 12;
                out[3] = zoneRect->mHeight << 12;
            }
            return zoneRect;
        }
    }

    return NULL;
}

BOOL IsPointInExpandedRectRecord(Vector *position, RectRecord *rect) {
    s32 x = position->x & gWrapMask;
    s32 y = -position->y;
    s32 rectLeft = rect->mLeft << 12;
    s32 rectTop;

    if (x < rectLeft - 0x80000) {
        return FALSE;
    }
    rectTop = rect->mTop << 12;
    if (y < rectTop - 0x80000) {
        return FALSE;
    }
    if (x >= rectLeft + 0x80000 + (rect->mWidth << 12)) {
        return FALSE;
    }
    return y < rectTop + 0x80000 + (rect->mHeight << 12);
}

BOOL IsRectOverlappingRect(Rect *firstRect, Rect *secondRect) {
    OverlapPoint firstCenter;
    OverlapPoint secondCenter;
    OverlapPoint combinedHalfSize;
    OverlapPoint centerDistance;
    firstCenter.x = firstRect->mLeft + ((u32) firstRect->mWidth >> 1);
    firstCenter.y = firstRect->mTop + ((u32) firstRect->mHeight >> 1);
    secondCenter.x = secondRect->mLeft + ((u32) secondRect->mWidth >> 1);
    secondCenter.y = secondRect->mTop + ((u32) secondRect->mHeight >> 1);
    centerDistance.x = firstCenter.x - secondCenter.x;
    if (centerDistance.x < 0) {
        centerDistance.x = -centerDistance.x;
    }
    centerDistance.y = firstCenter.y - secondCenter.y;
    if (centerDistance.y < 0) {
        centerDistance.y = -centerDistance.y;
    }
    combinedHalfSize.x = (firstRect->mWidth + secondRect->mWidth) / 2;
    combinedHalfSize.y = (firstRect->mHeight + secondRect->mHeight) / 2;
    if (centerDistance.x - combinedHalfSize.x < 0 && centerDistance.y - combinedHalfSize.y < 0) {
        return TRUE;
    }
    return FALSE;
}

u32 TryLoadIndexedFile(u32 index, void *destination) {
    if (index < 0xb9) {
        s32 fileId = gIndexedFileIds[index];

        if (fileId != FILE_TABLE_ENTRY_END_FILE_ID) {
            ReadFileToBuffer(fileId, destination);
            return 1;
        }
    }
    return 0;
}

u32 GetStuckWatchModeOfFlatItem(u32 index) {
    return index < 0xb9 ? gStuckWatchModeByFlatItem[index] : 0;
}

BOOL IsFlatItemTableEntrySet(u32 index) {
    if (index < 0xb9) {
        return gFlatItemFlagTable[index] != 0;
    }
    return FALSE;
}

u8 SetStuckWatchMode(u32 index) {
    u8 watchMode = GetStuckWatchModeOfFlatItem(index);

    if (gStuckWatchEnabled != 0) {
        if (watchMode == 0 ||
            (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][(u8) gSaveCache.mCourseIndex] &
                  0x80) == 0) {
            watchMode |= 0x80;
        }
    } else {
        watchMode = 0;
    }
    gStuckWatchMode = watchMode;
    return watchMode;
}
