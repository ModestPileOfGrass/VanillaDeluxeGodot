#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02092bb0 {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04[1];
} Unk02092bb0;

void NNS_G3dGeBufferOP_N(u32 command, const void *parameters, u32 parameterCount);

#ifdef __cplusplus
}
#endif
