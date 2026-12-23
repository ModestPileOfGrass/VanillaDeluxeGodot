#pragma once

#include "types.h"

struct MtxFx43;
class ScreenTransition;

class WindowSwitch;

extern WindowSwitch *gActiveWindowSwitch;
extern ScreenTransition *gScreenTransition;
extern s32 gToonTableRotationCounter;
extern void (*gFrameHook)(void);
extern MtxFx43 gViewMatrix;
extern MtxFx43 gViewMatrixInverse;
extern u16 gToonTable[32];
