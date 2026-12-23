#include "render_object_resources_3.h"
#include "vram_load_3d_graphics.h"

void NNS_G3dTexLoad(NNSG3dResTex *pTex, BOOL execBeginEnd) {
    u32 c;
    u32 d;
    u32 e;
    u32 f;
    void *g;

    if (execBeginEnd) {
        GX_BeginLoadTex();
    }
    c = pTex->mTexInfo.mSizeTex << 3;
    if (c != 0) {
        GX_LoadTex((u8 *) pTex + pTex->mTexInfo.mOfsTex, (pTex->mTexInfo.mVramKey & 0xffff) << 3, c);
        pTex->mTexInfo.mFlag |= 1;
    }
    d = pTex->mTex4x4Info.mSizeTex << 3;
    if (d != 0) {
        e = pTex->mTex4x4Info.mVramKey & 0xffff;
        f = e << 3;
        g = (u8 *) pTex + pTex->mTex4x4Info.mOfsTexPlttIdx;
        GX_LoadTex((u8 *) pTex + pTex->mTex4x4Info.mOfsTex, f, d);
        GX_LoadTex(g, ((0x1ffff & (e << 3)) >> 1) + 0x20000 + ((f & 0x40000) >> 2), d >> 1);
        pTex->mTex4x4Info.mFlag |= 1;
    }
    if (execBeginEnd) {
        GX_EndLoadTex();
    }
}
