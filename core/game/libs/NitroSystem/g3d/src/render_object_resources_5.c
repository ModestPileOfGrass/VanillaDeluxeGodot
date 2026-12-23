#include "render_object_resources_5.h"

void NNS_G3dRenderObjSetCallBack(NNSG3dRenderObj *pRenderObj, NNSG3dSbcCallBackFunc func, u8 *unused, u8 cmd,
                                 u32 timing) {
    pRenderObj->mCbFunc = func;
    pRenderObj->mCbCmd = cmd;
    pRenderObj->mCbTiming = timing;
}
