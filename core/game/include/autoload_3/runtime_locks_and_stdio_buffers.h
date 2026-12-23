#pragma once

#include "types.h"
#include "thread_scheduler_2.h"

extern s32 gLockOwnerThreadIds[9];

extern s32 gLockHoldCounts[9];

extern OSMutex gLockMutexes[9];

extern u8 gStdioFile2Buffer[256];
extern u8 gStdioFile1Buffer[256];
extern u8 gStdioFile0Buffer[256];
