#include "render_object_init_function.h"

void NNS_G3dRenderObjSetInitFunc(NNSG3dRenderObj *a, NNSG3dSbcCallBackFunc b) {
    a->mCbInitFunc = b;
}
