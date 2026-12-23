#pragma once

#include "types.h"

struct OamSourceEntry;
struct OamRecord;

void DrawEachEntryOnLowerWithMatrix(OamSourceEntry *entries, s32 column, s32 row, s32 *matrix);
s32 CopyEntriesWithTileOffset(OamSourceEntry *sourceEntries, OamSourceEntry *destEntries, s32 tileOffset);
void DrawEntriesOnLower(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority);
void DrawMatrixEntryOnLower(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix);
void DrawMatrixEntryOnLowerAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);
void DrawEntriesOnUpper(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority);
OamRecord *DrawScaledEntryOnUpper(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 scale,
                                  u16 angle);
void DrawMatrixEntryOnUpper(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix);
void DrawMatrixEntryOnUpperAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);
void DrawEntriesOnBoth(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority);
OamRecord *DrawScaledEntryByRow(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 scale,
                                u16 angle);
void DrawMatrixEntryOnBoth(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix);
void DrawMatrixEntryOnBothPaletteOnly(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 *matrix);
void DrawMatrixEntryOnBothAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);
void ClearBgScrolls(void);
void DisableAllVramBanks(void);
void DrawTouchButtons(void);
void AdvanceTouchButtons(void);
void ClearTileSlotInUse(s32 screen, s16 slot);
void SetTileSlotInUse(s32 screen, s32 slot);
BOOL IsTileSlotInUse(s32 screen, s32 slot);
