#pragma once

#include "types.h"

class Process;

class MultiPieceZoneScene;

Process *CreateMultiPieceZoneScene(void);

struct KindTableRecord;
extern const u16 gSideZeroBottomTiles[];
extern const u16 gSideOneTopTiles[];
extern const u16 gSideOneBottomTiles[];
extern const u16 gSideZeroTopTiles[];
extern s32 gMultiPieceZoneSceneArchiveSlots[];
extern KindTableRecord gMultiPieceZoneSceneRecord;
extern u8 gPieceZoneImageFrameCounts[];
extern u8 gPieceMovingImageFrameCounts[];
extern u8 gPieceExpiringImageFrameCounts[];
extern u8 gPieceRemovalImageFrameCounts[];
extern u8 gSideZeroZoneImageIndices[];
extern u8 gSideOneZoneImageIndices[];
extern u8 gSideZeroMovingImageIndices[];
extern u8 gSideOneMovingImageIndices[];
extern u8 gSideOneExpiringImageIndices[];
extern u8 gSideZeroExpiringImageIndices[];
extern u8 gSideOneRemovalImageIndices[];
extern u8 gSideZeroRemovalImageIndices[];
