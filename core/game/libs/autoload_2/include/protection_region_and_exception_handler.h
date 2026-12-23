#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 OS_GetDTCMAddress(void);
void OS_SetProtectionRegion1(u32 a);
void OS_SetProtectionRegion2(u32 a);
void OSi_ExceptionHandler(void);
void OS_EnableProtectionUnit(void);
void OS_DisableProtectionUnit(void);

#ifdef __cplusplus
}
#endif
