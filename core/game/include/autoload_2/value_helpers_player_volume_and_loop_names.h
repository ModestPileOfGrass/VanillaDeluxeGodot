#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

BOOL IsValueInRange(s32 value, s32 low, s32 high);
s32 ComputeAbsoluteValue(s32 value);
s32 ClampValueBetween(s32 value, s32 low, s32 high);
s32 WrapValueOnceIntoRange(s32 value, s32 endA, s32 endB);
void SetAndMovePlayerVolume(s32 volume, s32 steps);

#ifdef __cplusplus
}
#endif

extern const char *const gLoopProcNames[6];
extern char gLoopProcNameDraw[];
extern char gLoopProcNameDelete[];
extern char gLoopProcNameCreate[];
extern char gLoopProcNameExecute[];
extern char gLoopProcNameConnect[];
extern char gLoopProcNameNull[];
