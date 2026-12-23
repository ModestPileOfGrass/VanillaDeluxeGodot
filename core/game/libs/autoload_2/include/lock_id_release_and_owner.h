#pragma once

#include "types.h"

typedef struct OSLockWord OSLockWord;

#ifdef __cplusplus
extern "C" {
#endif

void OS_ReleaseLockID(u16 lockID);
u16 OS_ReadOwnerOfLockWord(OSLockWord *lockp);

#ifdef __cplusplus
}
#endif
