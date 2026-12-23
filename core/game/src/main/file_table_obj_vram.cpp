#include "ov011/file_table_slot_entry_tables.h"
#include "ov011/common.h"
#include "main/view_bounds_checks.h"
#include "main/second_startup_screen.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/sub_oam_entries.h"
#include "main/main_oam_entries.h"

void CopyBoundsRect(BoundsRect *source, BoundsRect *destination) {
    destination->mOffsetX = source->mOffsetX;
    destination->mOffsetY = source->mOffsetY;
    destination->mHalfWidth = source->mHalfWidth;
    destination->mHalfHeight = source->mHalfHeight;
}

void ClearFileTableLoadedFlags(void) {
    s32 i;

    for (i = 0; i < 28; i++) {
        gFileTableSlots[i].mLoaded = 0;
    }
}

void LoadFileTableToObjVramOnce(s32 index) {
    if (gFileTableSlots[index].mLoaded == 0) {
        LoadFileTableToObjVram(gFileTableSlots[index].mTable);
        gFileTableSlots[index].mLoaded = 1;
    }
}

void LoadFileTableToObjVram(FileTableEntry *table) {
    u32 offset;
    u32 loadedSize;

    offset = gObjVramLoadOffset;
    while (table->mFileId != FILE_TABLE_ENTRY_END_FILE_ID) {
        if (offset < 0x20000) {
            loadedSize = LoadCompressedFileInto(table->mFileId, (void *) (offset + HW_ADDR(0x6400000)));
            RefreshTileIndicesForOffset(table, offset >> 7);
        }
        table++;
        offset += loadedSize;
    }
    gObjVramLoadOffset = offset;
}

void RefreshTileIndicesForOffset(FileTableEntry *record, s32 newOffset) {
    OamSourceEntry **tables;
    u32 tableCount;
    OamSourceEntry *entry;
    u32 i;
    s32 oldOffset;
    tableCount = record->mTableCount;
    tables = record->mTables;
    oldOffset = record->mTileOffset;
    for (i = 0; i < tableCount; i++, tables++) {
        entry = *tables;
        while (1) {
            entry->mT = entry->mT + (newOffset - oldOffset);
            if (entry->mUnk_06 & 0x8000) {
                break;
            }
            entry++;
        }
    }

    record->mTileOffset = newOffset;
}

void LoadFileTableByIndex(s32 index) {
    LoadFileTableEntries(gFileTableSlots[index].mTable);
}

void LoadFileTableEntries(FileTableEntry *table) {
    while (table->mFileId != FILE_TABLE_ENTRY_END_FILE_ID) {
        AcquireHeapFileInActiveSlots(table->mFileId, 1);
        table++;
    }
}

void WriteDecimalDigitTiles(OamSourceEntry *entries, OamSourceEntry **digitEntries, s32 value, s32 digitCount,
                            u32 flags) {
    s32 i;
    s32 divisor;
    s32 suppressZero;
    s32 maxValue;
    s32 digit;
    u16 entryWord;

    divisor = 1;
    maxValue = 9;
    suppressZero = 0;
    if (flags & 2) {
        suppressZero = 1;
    }
    for (i = 1; i < digitCount; i++) {
        divisor *= 10;
        maxValue = maxValue * 10 + 9;
    }
    if (value > maxValue) {
        value = maxValue;
    }
    i = digitCount - 1;
    if (i < 0) {
        return;
    }
    do {
        digit = value / divisor;
        if (digit != 0) {
            suppressZero = 0;
        }
        if (i == 0) {
            suppressZero = 0;
        }
        if (suppressZero != 0) {
            entries[i].mUnk_06 &= 0xff00;
            entries[i].mUnk_06 |= 1;
            if (flags & 1) {
                entries[i + digitCount].mUnk_06 &= 0xff00;
                entries[i + digitCount].mUnk_06 |= 1;
            }
        } else {
            entryWord = entries[i].mTileBits & ~TILE_BITS_INDEX_MASK;
            entryWord |= digitEntries[digit]->mTileBits & TILE_BITS_INDEX_MASK;
            entries[i].mUnk_06 &= 0xff00;
            entries[i].mTileBits = entryWord;
            if (flags & 1) {
                entries[i + digitCount].mUnk_06 &= 0xff00;
                entries[i + digitCount].mTileBits = entryWord;
            }
        }
        value -= digit * divisor;
        divisor /= 10;
        i--;
    } while (i >= 0);
}

void EntryTableAnimation::SetupEntryTable(EntryTable *tables, s32 choice, u8 flags, s32 rate, u16 startIndex) {
    EntryTable *selectedEntryTable;

    selectedEntryTable = tables + choice;
    mTable = tables[choice].mTable;
    if (rate < 0) {
        flags |= 4;
        rate = -rate;
    }
    mFlags = flags;
    mEntryRemainingPerCall = rate;
    mTableChoice = choice;
    mTableCount = selectedEntryTable->mTableCount;
    if (startIndex >= mTableCount) {
        startIndex = mTableCount - 1;
    }
    mTableIndex = startIndex;
    mEntryRemaining = mTable->mFrameCount << 12;
}

s32 EntryTableAnimation::AdvanceEntryTable() {
    s32 reachedEnd;

    reachedEnd = 0;
    mEntryRemaining -= mEntryRemainingPerCall;
    if (mEntryRemaining <= 0) {
        if (mFlags & 4) {
            mTableIndex--;
            if (mTableIndex == 0xffff) {
                if (mFlags & 2) {
                    mTableIndex = 0;
                    reachedEnd = 1;
                } else {
                    mTableIndex = mTableCount - 1;
                }
            }
        } else {
            mTableIndex++;
            if (mTableIndex >= mTableCount) {
                if (mFlags & 2) {
                    mTableIndex = mTableCount - 1;
                    reachedEnd = 1;
                } else {
                    mTableIndex = 0;
                }
            }
        }
        mEntryRemaining = mTable[mTableIndex].mFrameCount << 12;
    }
    return reachedEnd;
}

void EntryTableAnimation::AddCurrentRowMainOamEntries(s32 anchorColumn, s32 anchorRow, u8 flags, u8 addend,
                                                      u8 listRecordIndex, PlaneVector *scale, u16 angle,
                                                      RotationCenter *rotationCenter, u8 optionBits) {
    AddMainOamEntriesScrolled(mTable[mTableIndex].mEntries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                              scale, angle, rotationCenter, optionBits);
}

void EntryTableAnimation::AddCurrentRowSubOamEntries(s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                                                     u8 listRecordIndex, PlaneVector *scale, u16 angle,
                                                     RotationCenter *rotationCenter, u8 stopBits) {
    AddSubOamEntriesWithScale(mTable[mTableIndex].mEntries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                              scale, angle, rotationCenter, stopBits);
}
