#pragma once

#include "types.h"

typedef struct FILE FILE;

#ifdef __cplusplus
extern "C" {
#endif

void ExitTail(s32 status);
void exit(s32 status);
void abort(void);
s32 FflushAll(void);
s32 Abs(s32 a);
s32 FileFlushBuffer(FILE *stream, u32 *writtenOut);

#ifdef __cplusplus
}
#endif
