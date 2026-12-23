#pragma once

#include "types.h"

struct CourseEntry;

struct BackgroundEntry;

struct Rect;

struct RectRecord;

class Vector;

struct ZoneRect {
    /* 00 */ u16 mLeft;
    /* 02 */ u16 mTop;
    /* 04 */ u16 mWidth;
    /* 06 */ u16 mHeight;
    /* 08 */ u8 mId;
    /* 09 */ u8 pad_09[3];
};

extern u8 gCurrentSubgroup;


extern u8 gUnreadEntranceSlotMask;

extern u8 gSlotEntrySetupPending[];

extern u8 gUnreadSlotEntry[];

extern "C" {}

struct Path;

Path *FindPathById(u8 pathId);

void RequestFadeOutAndEnableSubScreen(s32 objectId, u32 objectArgument);

u8 SetStuckWatchMode(u32 index);

BOOL IsFlatItemTableEntrySet(u32 index);

u32 GetStuckWatchModeOfFlatItem(u32 index);

u32 TryLoadIndexedFile(u32 index, void *destination);

BOOL IsRectOverlappingRect(Rect *firstRect, Rect *secondRect);

BOOL IsPointInExpandedRectRecord(Vector *position, RectRecord *rect);

ZoneRect *FindZoneRectById(u32 zoneRectId, s32 *out);

u8 GetFirstOverlappingRectId(Rect *rect);

u32 GetRectHeight(u32 rectId);

u32 GetRectWidth(u32 rectId);

u32 GetRectPathId(u32 rectId);

u8 GetRectLightTableIndex(u32 rectId);

u32 GetRectBg3BackgroundId(u32 rectId);

u32 GetRectBg2BackgroundId(u32 rectId);

u32 GetRectBg1BackgroundId(u32 rectId);

u32 GetRectFollowRecordId(u32 rectId);

BackgroundEntry *GetBg3EntryOrFirst(u32 backgroundId);

BackgroundEntry *GetBg2EntryOrFirst(u32 backgroundId);

extern const u8 gFlatItemFlagTable[188];

extern const u8 gStuckWatchModeByFlatItem[188];

extern s32 gEntranceTypeOffsets[22][4];
