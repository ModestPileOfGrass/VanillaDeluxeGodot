#pragma once

#include "types.h"

void DrawRibbons(void);

void AdvanceRibbons(void);

void ClearRibbonStatusesExceptLast(s32 roundIndex);

void UploadRibbonTexture(void);

void SetupFixedRibbon(void);

class RibbonCharacter;

extern RibbonCharacter *gRibbonTargets[5];

extern u8 gRibbonTextureImage[];

extern u16 gRibbonTexPlttColors[];

struct TouchPoint;

class Ribbon;

extern Ribbon gRibbons[4];

Ribbon *TryAllocRibbonFromPoints(TouchPoint *firstPoint, TouchPoint *secondPoint);
