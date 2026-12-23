#include "render_object_resources_4.h"

u32 NNS_G3dTexGetRequiredSize(const NNSG3dResTex *pTex) {
    return pTex->mTexInfo.mSizeTex << 3;
}

u32 NNS_G3dTex4x4GetRequiredSize(const NNSG3dResTex *pTex) {
    return pTex->mTex4x4Info.mSizeTex << 3;
}

void NNS_G3dTexSetTexKey(NNSG3dResTex *pTex, NNSG3dTexKey texKey, NNSG3dTexKey tex4x4Key) {
    if (texKey != 0) {
        pTex->mTexInfo.mVramKey = texKey;
    }
    if (tex4x4Key != 0) {
        pTex->mTex4x4Info.mVramKey = tex4x4Key;
    }
}
