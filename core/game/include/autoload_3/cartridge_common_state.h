#pragma once

#include "types.h"

typedef struct CARDiCommon CARDiCommon;

extern u32 CARDi_EnableFlag;
extern u8 gTaskThreadStack[0x400];
extern u8 gRequestBlock[];
extern CARDiCommon gAccessState;
