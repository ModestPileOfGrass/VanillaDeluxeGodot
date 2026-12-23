#pragma once

#include "types.h"

typedef struct MtxFx43 MtxFx43;
typedef struct MtxFx44 MtxFx44;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Copy43To44_(const MtxFx43 *src, MtxFx44 *dst);
void MTX_Identity43_(MtxFx43 *dst);

#ifdef __cplusplus
}
#endif
