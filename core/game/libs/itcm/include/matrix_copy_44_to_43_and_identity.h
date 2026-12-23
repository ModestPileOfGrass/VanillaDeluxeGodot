#pragma once

#include "types.h"

typedef struct MtxFx43 MtxFx43;
typedef struct MtxFx44 MtxFx44;

#ifdef __cplusplus
extern "C" {
#endif

void MTX_Copy44To43_(const MtxFx44 *src, MtxFx43 *dst);
void MTX_Identity44_(MtxFx44 *dst);

#ifdef __cplusplus
}
#endif
