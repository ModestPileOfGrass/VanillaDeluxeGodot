#pragma once

#include "types.h"
#include "render_object_resources_5.h"
#include "model_material_set.h"

#ifdef __cplusplus
extern "C" {
#endif

void NNSi_G3dFuncSbc_NODEDESC(NNSG3dRS *renderState, u32 option);
void NNSi_G3dFuncSbc_NODE(NNSG3dRS *a);
void NNSi_G3dFuncSbc_MTX(NNSG3dRS *a);
void NNSi_G3dFuncSbc_MAT_InternalDefault(NNSG3dRS *renderState, u32 option, NNSG3dResMatData *matData,
                                         u32 materialIndex);
void NNSi_G3dFuncSbc_MAT(NNSG3dRS *renderState, void *option);
void NNS_G3dGeWaitSendDL(void);
void NNS_G3dGeSendDL(u32 *commands, u32 commandLength);
void NNS_G3dGeFlushBuffer(void);

#ifdef __cplusplus
}
#endif
