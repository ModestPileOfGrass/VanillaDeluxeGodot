#pragma once

#include "types.h"

struct KindTableRecord;

extern KindTableRecord gDropBinSceneRecord;

extern s32 gDropBinSceneArchiveSlots[2];

class Process;

void AddOneToTargetAmountIfLive(void);

Process *CreateDropBinScene(void);
