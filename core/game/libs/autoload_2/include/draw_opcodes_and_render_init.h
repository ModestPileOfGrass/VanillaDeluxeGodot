#pragma once

#include "types.h"
#include "render_object_resources_5.h"

typedef struct NNSG3dResMat NNSG3dResMat;

#ifdef __cplusplus
extern "C" {
#endif

void NNSi_G3dFuncSbc_PRJMAP(NNSG3dRS *state);
void NNSi_G3dFuncSbc_ENVMAP(NNSG3dRS *state);
void NNSi_G3dFuncSbc_CALLDL(NNSG3dRS *state);

#ifdef __cplusplus
}
#endif
