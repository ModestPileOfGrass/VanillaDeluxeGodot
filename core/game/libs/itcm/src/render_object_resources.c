#include "render_object_resources.h"
#include "texture_matrix_calc_variants.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "linked_list_ops.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "model_draw_state.h"

void G3dDrawInternal_Loop_(NNSG3dRS *renderState) {
    u8 b;

    do {
        renderState->mFlag &= ~0x40;
        b = *renderState->mC;
        NNS_G3dFuncSbcTable[b & 0x1f](renderState, b & 0xe0);
    } while ((renderState->mFlag & 0x20) == 0);
}

void G3dDrawInternal_(NNSG3dRS *renderState, NNSG3dRenderObj *renderObj) {
    MIi_CpuClearFast(0, renderState, 0x188);
    renderState->mIsScaleCacheOne[0] = 1;
    renderState->mFlag = 1;
    if (renderObj->mPtrUserSbc != 0) {
        renderState->mC = renderObj->mPtrUserSbc;
    } else {
        renderState->mC = PTR_AT(u8, renderObj->mResMdl, renderObj->mResMdl->mOfsSbc);
    }
    renderState->mRenderObj = renderObj;
    renderState->mResNodeInfo = &renderObj->mResMdl->mNodeInfo;
    renderState->mResMat = PTR_AT(NNSG3dResMat, renderObj->mResMdl, renderObj->mResMdl->mOfsMat);
    renderState->mResShp = PTR_AT(u8, renderObj->mResMdl, renderObj->mResMdl->mOfsShp);
    renderState->mFuncJntScale = NNS_G3dGetJointScale_FuncArray[renderObj->mResMdl->mInfo.mScalingRule];
    renderState->mFuncJntMtx = NNS_G3dSendJointSRT_FuncArray[renderObj->mResMdl->mInfo.mScalingRule];
    renderState->mFuncTexMtx = NNS_G3dSendTexSRT_FuncArray[renderObj->mResMdl->mInfo.mTexMtxMode];
    renderState->mPosScale = renderObj->mResMdl->mInfo.mPosScale;
    renderState->mInvPosScale = renderObj->mResMdl->mInfo.mInvPosScale;
    if (renderObj->mCbFunc != 0 && renderObj->mCbCmd < 32) {
        renderState->mCbVecFunc[renderObj->mCbCmd] = renderObj->mCbFunc;
        renderState->mCbVecTiming[renderObj->mCbCmd] = renderObj->mCbTiming;
    }
    if (renderObj->mFlag & 1) {
        renderState->mFlag |= 0x80;
    }
    if (renderObj->mFlag & 2) {
        renderState->mFlag |= 0x100;
    }
    if (renderObj->mFlag & 4) {
        renderState->mFlag |= 0x200;
    }
    if (renderObj->mFlag & 8) {
        renderState->mFlag |= 0x400;
    }
    if (renderObj->mCbInitFunc != 0) {
        renderObj->mCbInitFunc(renderState);
    }
    G3dDrawInternal_Loop_(renderState);
    renderObj->mFlag &= ~1;
}

void updateHintVec_(u32 *pVec, NNSG3dAnmObj *pAnmObj) {
    s32 c;
    s32 d;

    if (pAnmObj == 0) {
        return;
    }
    do {
        for (c = 0; c < pAnmObj->mNumMapData; c++) {
            if (pAnmObj->mMapData[c] & 0x100) {
                d = c >> 5;
                pVec[d] |= 1 << (c & 31);
            }
        }
        pAnmObj = pAnmObj->mNext;
    } while (pAnmObj != 0);
}
