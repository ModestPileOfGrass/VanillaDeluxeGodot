#include "autoload_3/transition_view_and_toon_state.h"
#include "main/screen_transition.h"

WindowSwitch *gActiveWindowSwitch;
ScreenTransition *gScreenTransition;
s32 gToonTableRotationCounter;
void (*gFrameHook)(void);
MtxFx43 gViewMatrix;
MtxFx43 gViewMatrixInverse;
u16 gToonTable[32];
