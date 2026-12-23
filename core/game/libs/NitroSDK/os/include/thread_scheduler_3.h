#pragma once

#include "types.h"

typedef struct OSMutex OSMutex;
typedef struct OSMutexQueue OSMutexQueue;

#ifdef __cplusplus
extern "C" {
#endif

OSMutex *OSi_RemoveMutexLinkFromQueue(OSMutexQueue *queue);

#ifdef __cplusplus
}
#endif
