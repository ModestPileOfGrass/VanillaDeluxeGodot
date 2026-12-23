#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void *__cxa_vec_new(u32 a, u32 b, u32 c, void (*d)(u8 *), void (*e)(u8 *));

#ifdef __cplusplus
}
#endif
