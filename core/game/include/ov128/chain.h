#pragma once

#include "types.h"

struct KindTableRecord;

extern KindTableRecord gChainSceneRecord;

extern s32 gChainSceneArchiveSlots[2];

class Process;

class DropBinScene;

void DrawRiseMarker(void);

void UpdateRiseMarker(s32 *secondsRemaining);

void StartRiseMarker(s32 markerX, s32 markerY);

void ClearRiseMarker(void);

void DrawDropMarkers(void);

void UpdateDropMarkers(void);

void AddDropMarker(s32 markerX, s32 markerY);

void ClearInactiveDropMarkers(void);

u32 RefreshAppearance(s32 index, s32 mask);

void RefreshSharedAppearanceIndices(s32 sharedCount);

s32 ComputeRandomMoveKind(void);

Process *CreateChainScene(void);
