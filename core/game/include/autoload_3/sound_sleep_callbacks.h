#pragma once

#include "types.h"

typedef struct PMSleepCallbackInfo PMSleepCallbackInfo;

extern s32 sDriverInfoFirstFlag;
extern s32 sNnsSndInitialized;
extern s8 sCurDriverInfo;
extern PMSleepCallbackInfo sPreSleepCallback;
extern PMSleepCallbackInfo sPostSleepCallback;
