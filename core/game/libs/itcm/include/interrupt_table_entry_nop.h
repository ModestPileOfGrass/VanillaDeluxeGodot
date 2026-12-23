#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void NopInterruptTableEntry(void);
void OS_LoadContext(u8 *a);
int OS_SaveContext(u8 *a);

#ifdef __cplusplus
}
#endif
