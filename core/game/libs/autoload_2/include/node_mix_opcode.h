#pragma once

#include "types.h"
#include "render_object_resources_5.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02058bb4M {
    /* 00 */ s32 mUnk_00[12];
    /* 30 */ s32 mUnk_30[9];
} Unk02058bb4M;

typedef struct Unk02058bb4N {
    /* 00 */ s32 mUnk_00[16];
    /* 40 */ s32 mUnk_40[9];
} Unk02058bb4N;

void NNSi_G3dFuncSbc_NODEMIX(NNSG3dRS *state);

#ifdef __cplusplus
}
#endif
