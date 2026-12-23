#pragma once

#include "types.h"

typedef struct OSThread OSThread;
typedef struct OSThreadQueue OSThreadQueue;

#ifdef __cplusplus
extern "C" {
#endif

OSThread *OSi_RemoveSpecifiedLinkFromQueue(OSThreadQueue *queue, OSThread *thread);
void OSi_InsertLinkToQueue(OSThreadQueue *queue, OSThread *thread);
u32 OSi_GetUnusedThreadId(void);
void ThreadInitContext(OSThread *a, void (*b)(u32), u8 *c);

#ifdef __cplusplus
}
#endif
