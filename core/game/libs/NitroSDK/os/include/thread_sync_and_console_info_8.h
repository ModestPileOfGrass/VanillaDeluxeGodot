#pragma once

#include "types.h"

typedef struct OSMutex OSMutex;

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitMutex(OSMutex *mutex);

#ifdef __cplusplus
}
#endif
