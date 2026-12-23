#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SNDi_UnlockMutex(void);
void SNDi_LockMutex(void);
void SND_Init(void);

#ifdef __cplusplus
}
#endif
