#pragma once

#include "types.h"

extern s32 gAborted;
extern s32 gExitFunctionCount;
extern s32 gExitCallback;
extern void (*gExitFunctions[64])(void);
extern s32 gExitTailCallback;
