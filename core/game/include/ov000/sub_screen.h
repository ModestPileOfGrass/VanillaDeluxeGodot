#pragma once
#include "types.h"
#include "ov000/common.h"

struct OamSourceEntry;
class PlaneVector;

struct SubScreenPanel;

typedef void (SubScreen::*SubScreenFn)(s32);

extern const s32 gRememberedMarkerLinearCoefficients[4];
extern const u16 gSubBg1CycleTiles[4];
extern const u8 gSubBg1PaletteOffsets[28];
extern const u32 gSubScreenPanelBg3FileIds[5];
extern OamSourceEntry *gSlotCharacterMarkerEntries[];
extern OamSourceEntry *gBoxContentEntries[12];
extern u32 gBoxContentEntryIndices[12];
extern OamSourceEntry *gBoxFrameEntries[];
extern u32 gBoxFrameEntryIndices[];
extern s32 gProgressMarkerValues[];
extern u8 gIsChorotankIntroActive;
extern PlaneVector gBoxScales[2];
extern u8 gWinsBySlot[2];

void UploadSubObjPalettes(void *panel);

s32 ComputeSavedProgressX(void);

extern u32 gTenPaletteSize;
extern u32 gSubObjGraphicsSize;
extern u32 gMenuOptionGraphicsSize;
extern u32 gMenuOptionPaletteSize;
extern u32 *gSubObjGraphicsData;
extern u32 *gMenuOptionPaletteData;
extern u32 *gSubObjPaletteData;
extern u32 gSubObjPaletteSize;
extern u32 *gTenPaletteData;
extern u32 *gMenuOptionGraphicsData;
extern s32 gSubScreenStateBySlot[];
