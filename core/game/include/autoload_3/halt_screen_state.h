#pragma once

#include "types.h"

#define HALT_SCREEN_STATE_UNTIL_SECOND_COMBO 2
#define HALT_SCREEN_STATE_UNTIL_SECOND_RELEASE 3
#define HALT_SCREEN_STATE_UNTIL_THIRD_COMBO 4
#define HALT_SCREEN_STATE_START_SCREEN 5
#define HALT_SCREEN_STATE_SHOW_INFO 6

extern u8 gHaltScreenState;
extern u32 *gRegisterSnapshot;
extern u32 gHaltScreenPcValue;
extern u32 gHaltScreenStackPointer;
extern u16 *gHaltScreenMainMap;
extern u16 *gHaltScreenSubMap;
extern u32 gHaltScreenString;
extern u32 gHaltScreenPrevInputBits;
extern char *gHaltScreenMessage;
extern u32 gHaltScreenNumber;
