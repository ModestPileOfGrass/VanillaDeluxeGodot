#pragma once

#include "types.h"

void InitSubOamGrid(void);
void SetKindLayer(s32 kindLayer);

extern s32 gTimerKindX;
extern s32 gTimerKindY;
extern s32 gFirstKindY;
extern s32 gKindLayer;
extern s32 gSecondKindX;
extern s32 gThirdKindX;
extern s32 gSecondKindY;
extern s32 gFirstKindX;
extern s32 gThirdKindY;
extern s32 gSeqStartedLatch;
extern s32 gUnreadSetWithKindCoordsReset;
