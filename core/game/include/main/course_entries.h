#pragma once

#include "types.h"

struct CourseEntry;

extern u8 gEntryId;

extern u8 gIsSlotPathReversed[];

extern u8 gSlotPathIds[];

extern s32 gFlatItemIndex;

extern u8 gSlotFlags[4];

u32 StopSeqAndRequestEntryFadeOut(void);

void SetCurrentSlotValuesAndFlatItem(u8 storedValue);

void SetFlatItemIndexAndEntryId(u8 entryId, s32 itemHandle);

void SetFlatItemIndexAndEntryIdFromEntry(CourseEntry *entry);

u32 ResolveEntryAtPositionForSlot(s32 positionX, s32 positionY, s32 slot);

u32 SetFlatItemIndexAndEntryIdFromId(u32 entryId);
