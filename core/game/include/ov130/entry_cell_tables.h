#pragma once

#include "types.h"

struct PlainEntryCell;

u8 GetRecordTableIndex(s32 recordIndex);

s32 GetStartPressedBit(s32 entryIndex);

void PackRecordDefaultValues(void);

extern PlainEntryCell gPlainEntryCells[];
extern s32 gPickedRecordIndex;

typedef struct EntryCellRecord {
    /* 00 */ u16 mObjectId;
    /* 02 */ s16 mFirstTextIndex;
    /* 04 */ s16 mSecondTextIndex;
    /* 06 */ s16 mTableIndex;
    /* 08 */ u8 mLevelImageGroupPlusOne;
    /* 09 */ u8 pad_09;
} EntryCellRecord;

extern EntryCellRecord gEntryCellRecords[];
