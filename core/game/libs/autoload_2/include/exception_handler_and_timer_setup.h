#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SetUserExceptionHandlerAndArg(u32 a, u32 b);
void OS_InitException(void);
void OSi_SetTimerReserved(u32 timerNum);

#ifdef __cplusplus
}
#endif
