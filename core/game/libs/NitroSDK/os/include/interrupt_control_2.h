#pragma once

#include "types.h"
#include "interrupt_control.h"

#ifdef __cplusplus
extern "C" {
#endif

OSIrqMask OS_ResetRequestIrqMask(OSIrqMask intr);

#ifdef __cplusplus
}
#endif
