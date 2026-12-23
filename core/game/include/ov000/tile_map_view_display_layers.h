#pragma once

#include "types.h"
#include "ov000/tile_map_view_ov000.h"

extern u8 gBg1ScreenPaletteIndices[];

extern u8 gSelectionScreenState;

// Values of gSelectionScreenState named by the function that runs in them.
#define SELECTION_STATE_SCROLL_GROW 1

#define SELECTION_STATE_ROW_OFFSETS_TO_ZERO 3

#define SELECTION_STATE_THIRD_ROW_OFFSET_GROW 5

#define SELECTION_STATE_THIRD_ROW_OFFSET_SHRINK 6

#define SELECTION_STATE_TIMER_THEN_ZERO_PROGRESS 7

#define SELECTION_STATE_ROW_OFFSETS_GROW_WRITE 8

s32 GetRectPaletteIndex(u32 rectId);

void Upload1PGameInSubObjGraphics(void);

class TileMapView;

// TileMapViewProcess: the object of kind 0x12f; it adds the create, release, draw and execute steps to TileMapView.
class TileMapViewProcess : public TileMapView {
public:
    TileMapViewProcess() {}
    virtual ~TileMapViewProcess() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
};

class Vector;

struct ProcessKindRecord;

extern ProcessKindRecord gTileMapViewProcessRecord;

class Process;

extern u32 gBg2ScreenFileIds[];

class TileMapView;

extern u32 gBg1ScreenFileIds[];

extern u32 gBg3ScreenFileIds[];

extern u32 gFirstPaletteFileIds[];

extern u32 gCyclePaletteFileIds[];

extern u32 gSecondPaletteFileIds[];

extern u32 gBg2CharFileIds[];

extern u32 gBg1CharFileIds[];

extern u32 gBg3CharFileIds[];

extern u16 gSecondPaletteIndices[];

extern u16 gSecondPaletteSizes[];

extern u32 gSecondPaletteTableFileIds[];

extern u16 gPaletteCycleIndices[];

extern u16 gPaletteCycleSizes[];

extern u32 gPaletteCycleTableFileIds[];

extern u16 gFirstPaletteIndices[];

extern u16 gFirstPaletteSizes[];

extern u32 gFirstPaletteTableFileIds[];

BOOL LoadWYouganNsbmdAndObjVramFiles(void);

void LoadSecondPaletteTable(void *unusedTileMapView, u16 paletteIndex);

void LoadFirstPaletteTable(void *unusedTileMapView, u16 paletteIndex);

Process *CreateTileMapViewProcess(void);

void UploadSubObjGraphicsAndPalette(void);

void UploadMenuOptionSubObjGraphics(void);

void LoadSubObjGraphicsFiles(void);

void LoadMenuOptionFiles(void);

void Load1PGameInFiles(void);

void LoadSubObjAndMenuOptionFiles(void);

void Load1PGameInAndMenuOptionFiles(void);

void Load1PGameInTenPalette(void);

void LoadMenuCommonSubObjGraphics(void);

void LoadSubBg2Graphics(void);
