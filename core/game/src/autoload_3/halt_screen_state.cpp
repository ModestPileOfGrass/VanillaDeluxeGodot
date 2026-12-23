#include "autoload_3/halt_screen_state.h"

u8 gHaltScreenState;
u32 *gRegisterSnapshot;
u32 gHaltScreenPcValue;
u32 gHaltScreenStackPointer;
u16 *gHaltScreenMainMap;
u16 *gHaltScreenSubMap;
u32 gHaltScreenString;
u32 gHaltScreenPrevInputBits;
char *gHaltScreenMessage;
u32 gHaltScreenNumber;
