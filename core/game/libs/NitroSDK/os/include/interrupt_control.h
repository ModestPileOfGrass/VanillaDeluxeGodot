#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef u32 OSIrqMask;

OSIrqMask OS_DisableIrqMask(OSIrqMask intr);
OSIrqMask OS_EnableIrqMask(OSIrqMask intr);

#ifdef __cplusplus
}
#endif
