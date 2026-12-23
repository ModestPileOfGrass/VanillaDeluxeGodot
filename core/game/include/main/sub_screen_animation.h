#pragma once

#include "types.h"

struct EntryTable;
struct EntryTableRow;

extern EntryTable gAnimationTables[2];

extern EntryTableRow gSecondMarkerFrames[2];

extern EntryTableRow gTargetFrames[8];

struct OamSourceEntry;

struct RotationCenter;

extern OamSourceEntry gFirstMarkerEntry;

extern OamSourceEntry gSecondMarkerFirstEntry;

extern OamSourceEntry gTargetEntry;

extern OamSourceEntry gSecondMarkerSecondEntry;

extern OamSourceEntry gTargetAlternateEntries[2];

struct Unk02055978;

class PlaneVector;

class Vector;

struct CopyableS16Point {
    /* 0 */ s16 x;
    /* 2 */ s16 y;

    CopyableS16Point() {}
    CopyableS16Point(const CopyableS16Point &a) {
        x = a.x;
        y = a.y;
    }
    ~CopyableS16Point() {}
};

#define LAYOUT_ENTRY_X_MODE_NO_SHIFT 0

#define LAYOUT_ENTRY_X_MODE_SHIFT_BY_HALF_SIZE 1

#define LAYOUT_ENTRY_X_MODE_SHIFT_BY_SIZE 2

#define LAYOUT_ENTRY_Y_MODE_NO_SHIFT 0

#define LAYOUT_ENTRY_Y_MODE_SHIFT_BY_HALF_SIZE 1

#define LAYOUT_ENTRY_Y_MODE_SHIFT_BY_SIZE 2

struct LayoutEntry {
    /* 0 */ s16 mX : 12;
    /* 0 */ u16 mXMode : 2;
    /* 2 */ s16 mY : 12;
    /* 2 */ u16 mYMode : 2;
    /* 4 */ u32 mBncdEntryIndex;
};

struct LayoutFile {
    /* 0 */ u8 pad_0[8];
    /* 8 */ LayoutEntry mEntries[1];
};

struct LayoutOamRecord {
    /* 0 */ u32 mPositionAndFlags;
    /* 4 */ u32 mTileBitsAndUpperHalf;
    /* 8 */ u16 mTileIndex;
};

extern OamSourceEntry *gSubScreenEntryLists[7];

void SetSecondLayoutSet(Unk02055978 *layoutBncdFile, LayoutFile *layoutFile, void *rectTable);

void GetFirstLayoutEntryPos(CopyableS16Point *out, s32 idx);

void AddMainOamEntriesAtEntryPos(s32 idx, OamSourceEntry *sourceEntries, s32 flags, u8 addend, u8 listRecordIndex,
                                 PlaneVector *scale, u16 angle, RotationCenter *rotationCenter, u8 optionBits, s32 dx,
                                 s32 dy);

void AddSubOamEntriesAtEntryPos(s32 idx, OamSourceEntry *sourceEntries, s32 flags, u8 addend, u8 listRecordIndex,
                                PlaneVector *scale, u16 angle, RotationCenter *rotationCenter, u8 stopBits, s32 dx,
                                s32 dy);

void AddOamEntriesForLayoutEntry(LayoutEntry *layoutEntry, LayoutEntry *alternateEntry, s32 useSubScreen,
                                 PlaneVector *scale, u16 angle, s32 dx, s32 dy, u8 addend, s32 flags);

struct LayoutFile;
struct RectTable;
extern u8 gSubBgPaletteFirstBytes[4];
extern struct RectTable *gRectTables[2];
extern LayoutFile *gLayoutFiles[2];
extern struct Unk02055978 *gLayoutBncdFiles[2];
