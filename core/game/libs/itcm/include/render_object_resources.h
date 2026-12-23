#pragma once

#include "types.h"
#include "render_object_resources_5.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void (*NNS_G3dSendJointSRT_FuncArray[])(NNSG3dJntAnmResult *);
extern NNSG3dGetJointScale NNS_G3dGetJointScale_FuncArray[];
extern void (*NNS_G3dSendTexSRT_FuncArray[])(NNSG3dMatAnmResult *);
extern void (*NNS_G3dFuncSbcTable[])(NNSG3dRS *, u32);

void updateHintVec_(u32 *pVec, NNSG3dAnmObj *pAnmObj);
void G3dDrawInternal_(NNSG3dRS *renderState, NNSG3dRenderObj *renderObj);
void G3dDrawInternal_Loop_(NNSG3dRS *renderState);
void NNS_G3dDraw(NNSG3dRenderObj *renderObj);

#ifdef __cplusplus
}
#endif
