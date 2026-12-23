#pragma once

#include "types.h"

typedef struct OSThread OSThread;
typedef struct OSThreadQueue OSThreadQueue;

#ifdef __cplusplus
extern "C" {
#endif

void OS_WakeupThread(OSThreadQueue *queue);
OSThread *OSi_RemoveLinkFromQueue(OSThreadQueue *queue);
void OSi_RescheduleThread(void);
OSThread *OS_SelectThread(void);
void ClearFirstWord(OSThreadQueue *a);

#ifdef __cplusplus
}
#endif
