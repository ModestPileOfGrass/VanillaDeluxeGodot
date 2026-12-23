#pragma once

#include "types.h"

struct MtxFx43;

extern s32 gCurrentFlatItemIndex;

extern s32 gIrqsPerFrame;

extern u32 gButtonLayouts[2];

extern s32 gWrapLevel;

extern s32 gWrapLimit;

extern s32 gCurrentViewLeft;

extern s32 gCurrentSlot;

extern s32 gUnreadPressToggle;

extern s32 gLinkSessionKind;


extern u8 gCurrentSubgroup;

extern u8 gKeySetting;

extern u32 gSwapBuffersBit0;

extern u32 gSwapBuffersBit1;

extern u32 gWrapMask;

extern s32 gWrapMaskAtLevel2;

extern s32 gEntryMenuCycleValue;

extern void (*gFrameHook)(void);

extern u16 gCurrentKind;

class TileMapView;

extern TileMapView *gTileMapView;

extern const u16 gDefaultToonTable[32];

extern u32 gDispcntLayerBits;

extern u32 gCourseSetupFlags;

extern s32 gWorldMapCreationValue;

extern u32 gSceneStateFlags;

extern "C" {
void NopBeforeSetWrapPositionFunc(void);
void BuildAndUploadOam(void);
void ResetOamBuffers(void);
void DC_StoreAll(void);
void DC_FlushAll(void);

void ResetRevealPathAndFlagWord(void);
void WriteActiveWindowSwitchRegisters(void);
void UpdateScreenTransition(void);
void RunFrameHookIfSet(void);
void AdvanceToonTable(void);
void ResetToonTable(void);
void WriteMatrixAndInverse(const MtxFx43 *matrix);
void ResetGeometryEngineIfPowered(void);
void InitOrthoView(void);
void WriteBgScrollRegisters(void);
void NopAfterGeometryReset(void);
void ResetBgScroll(void);
}

void ResetSlotsAndRememberedState(void);

void InitGlobalDefaults(void);

void WriteBgScrollThenBuildAndUploadOam(void);

void ResetOamBuffersWrapper(void);

BOOL ResetGeometryAndUpdateTransition(void);

void InitDisplay(void);

void ResetFlagsSlotsAndRandom(void);

extern s32 gNodeKind;

void WriteBgScrollThenBuildAndUploadOam(void);

void ResetOamBuffersWrapper(void);

extern s32 gCurrentSlot;

class RandomState;

struct SavedGameState;

extern RandomState gCountedRandomState;

extern u32 gUnusedWord;

extern u8 gRevealSetIndices[4];

extern u32 gRandomSeed;

extern u32 gRememberedProgress;

extern u32 gUnreadClearedByGlobalDefaultsFourth;

extern s32 gTimeRemainingRoundedUp;

extern s32 gUnreadSetByTwoPlayerIntro;

extern s32 gCurrentSlot;

extern u8 gUnreadBytes[8];

extern SavedGameState gSavedGameState;

class RandomState {
public:
    RandomState();
    ~RandomState();

    u32 mStateWord;
};
