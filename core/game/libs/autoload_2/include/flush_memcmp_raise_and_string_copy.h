#pragma once

#include "types.h"

typedef struct FILE FILE;

#ifdef __cplusplus
extern "C" {
#endif

void ConvertNewlinesNop(u8 *buffer, u32 *length);
s32 fflush(FILE *stream);
s32 memcmp(const u8 *left, const u8 *right, u32 count);
s32 raise(s32 signalNumber);
u8 *strcpy(u8 *dst, const u8 *src);
s32 strlen(const u8 *string);

#ifdef __cplusplus
}
#endif
