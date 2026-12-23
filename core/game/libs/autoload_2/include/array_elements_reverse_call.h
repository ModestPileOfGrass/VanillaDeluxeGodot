#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void CallOnArrayElementsReverse(void *a, u32 b, u32 c, void (*d)(void *));

#ifdef __cplusplus
}
#endif
