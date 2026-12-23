#pragma once

#include "types.h"

typedef struct OSLockWord OSLockWord;

#ifdef __cplusplus
extern "C" {
#endif

s32 MI_SwapWord(u16 a, OSLockWord *b);

#ifdef __cplusplus
}
#endif
