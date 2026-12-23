#include "vram_alloc_joint_srt.h"
#include "autoload_3/model_render_state.h"
#include "geometry_buffer_op_write.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "autoload_3/model_render_scale_cache_and_state_records.h"
#include "render_object_resources_5.h"

void (*gTexMatrixFillTableNoReset[8])(s32 *a, NNSG3dMatAnmResult *b) = {FillTexMtxNoResetScaleRotateTranslate, FillTexMtxNoResetRotateTranslate, FillTexMtxNoResetScaleTranslate, FillTexMtxNoResetTranslate,
                                                           FillTexMtxNoResetScaleRotate, FillTexMtxNoResetRotate, FillTexMtxNoResetScale, FillTexMtxNoResetIdentity};
void (*gTexMatrixFillTableAfterReset[8])(s32 *a, NNSG3dMatAnmResult *b) = {FillTexMtxAfterResetScaleRotateTranslate, FillTexMtxAfterResetRotateTranslate, FillTexMtxAfterResetScaleTranslate, FillTexMtxAfterResetTranslate,
                                                           FillTexMtxAfterResetScaleRotate, FillTexMtxAfterResetRotate, FillTexMtxAfterResetScale, FillTexMtxAfterResetIdentity};
static inline s32 func_0205d048_inline(s32 a, s32 b) {
    return (s64) a * b >> 12;
}
void FillTexMtxAfterResetScaleRotateTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w = b->mOrigWidth << 12;
    s32 h = b->mOrigHeight << 12;
    s32 c;
    s32 s;
    s32 cs;
    s32 ct;
    s32 r;
    s64 u;
    s64 v;
    s32 sx;
    s32 sy;
    FX_DivAsync(h, w);
    c = b->mSinCosR[1];
    s = b->mSinCosR[0];
    sx = b->mScaleST[0];
    sy = b->mScaleST[1];
    a[0] = func_0205d048_inline(sx, c);
    r = func_0205d048_inline(sx, s);
    ct = func_0205d048_inline(sy, c);
    a[5] = ct;
    a[1] = func_0205d048_inline(sy, s) * FX_GetDivResult() >> 12;
    FX_DivAsync(w, h);
    u = ((s64) b->mTransST[0] * b->mSinCosR[0] - (s64) b->mTransST[1] * b->mSinCosR[1]) >> 12;
    v = ((s64) b->mTransST[0] * b->mSinCosR[1] + (s64) b->mTransST[1] * b->mSinCosR[0]) >> 12;
    sy = ct + (s32) (u * b->mScaleST[1] >> 12);
    sx = r - (s32) (v * b->mScaleST[0] >> 12);
    a[12] = b->mOrigWidth * sx << 4;
    a[13] = -b->mOrigHeight * (sy - 0x1000) << 4;
    a[4] = -r * FX_GetDivResult() >> 12;
}

void FillTexMtxAfterResetRotateTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 c;
    s32 s;
    s32 x;
    s32 y;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    a[0] = b->mSinCosR[1];
    a[5] = b->mSinCosR[1];
    a[1] = (b->mSinCosR[0] * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    s = b->mSinCosR[0];
    c = b->mSinCosR[1];
    x = s - (s32) (((s64) b->mTransST[0] * c + (s64) b->mTransST[1] * s) >> 12);
    y = ((s64) b->mTransST[0] * s - (s64) b->mTransST[1] * c) >> 12;
    a[12] = (b->mOrigWidth * x) << 4;
    a[13] = (-b->mOrigHeight * (b->mSinCosR[1] + y - 0x1000)) << 4;
    a[4] = (-b->mSinCosR[0] * FX_GetDivResult()) >> 12;
}

void FillTexMtxAfterResetScaleTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 x;
    s32 y;

    a[0] = b->mScaleST[0];
    a[5] = b->mScaleST[1];
    a[1] = 0;
    x = ((s64) b->mTransST[0] * b->mScaleST[0]) >> 12;
    y = ((s64) -b->mTransST[1] * b->mScaleST[1]) >> 12;
    a[12] = (b->mOrigWidth * -x) << 4;
    a[13] = (-b->mOrigHeight * (b->mScaleST[1] + y - 0x1000)) << 4;
    a[4] = 0;
}

void FillTexMtxAfterResetTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 x;
    s32 y;

    a[0] = 0x1000;
    a[5] = 0x1000;
    a[1] = 0;
    x = -b->mTransST[0];
    y = -b->mTransST[1];
    a[12] = (b->mOrigWidth * x) << 4;
    a[13] = (-b->mOrigHeight * y) << 4;
    a[4] = 0;
}

void FillTexMtxAfterResetScaleRotate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 c;
    s32 s;
    s32 q;
    s32 r;
    s32 d;
    s32 e;
    s16 f;
    FX_DivAsync(h = b->mOrigHeight << 12, w = b->mOrigWidth << 12);
    f = b->mSinCosR[0];
    d = b->mScaleST[1];
    c = b->mSinCosR[1];
    e = b->mScaleST[0];
    r = (s64) e * (s = f) >> 12;
    q = d * (s64) c >> 12;
    a[0] = (s64) e * c >> 12;
    a[5] = q;
    a[1] = (s32) (d * (s64) s >> 12) * FX_GetDivResult() >> 12;
    FX_DivAsync(w, h);
    a[12] = b->mOrigWidth * r << 4;
    a[13] = -b->mOrigHeight * (q - 0x1000) << 4;
    a[4] = -r * FX_GetDivResult() >> 12;
}

void FillTexMtxAfterResetRotate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    a[0] = b->mSinCosR[1];
    a[5] = b->mSinCosR[1];
    a[1] = (b->mSinCosR[0] * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    a[12] = (b->mOrigWidth * b->mSinCosR[0]) << 4;
    a[13] = (-b->mOrigHeight * (b->mSinCosR[1] - 0x1000)) << 4;
    a[4] = (-b->mSinCosR[0] * FX_GetDivResult()) >> 12;
}

void FillTexMtxAfterResetScale(s32 *a, NNSG3dMatAnmResult *b) {
    a[0] = b->mScaleST[0];
    a[5] = b->mScaleST[1];
    a[1] = 0;
    a[12] = 0;
    a[13] = (-b->mOrigHeight * (b->mScaleST[1] - 0x1000)) << 4;
    a[4] = 0;
}

void FillTexMtxAfterResetIdentity(s32 *a, NNSG3dMatAnmResult *b) {
    a[0] = 0x1000;
    a[1] = 0;
    a[4] = 0;
    a[5] = 0x1000;
    a[12] = 0;
    a[13] = 0;
}

void NNSi_G3dSendTexSRTXsi(NNSG3dMatAnmResult *a) {
    s32 v[19];
    if (a->mFlag & 8) {
        v[0] = 0x101610;
    } else {
        v[0] = 0x101810;
    }
    v[1] = 3;
    v[18] = 2;
    v[17] = 0x1000;
    v[16] = 0;
    v[13] = 0;
    v[12] = 0;
    v[11] = 0;
    v[10] = 0;
    v[9] = 0;
    v[8] = 0;
    v[5] = 0;
    v[4] = 0;
    if (a->mFlag & 1) {
        a->mScaleST[1] = 0x1000;
        a->mScaleST[0] = a->mScaleST[1];
    }
    if (a->mFlag & 2) {
        a->mSinCosR[1] = 0x1000;
        a->mSinCosR[0] = 0;
    }
    if (a->mFlag & 4) {
        a->mTransST[1] = 0;
        a->mTransST[0] = a->mTransST[1];
    }
    gTexMatrixFillTableAfterReset[a->mFlag & 7](&v[2], a);
    if (a->mMagW != 0x1000) {
        v[2] = (s64) a->mMagW * v[2] >> 12;
        v[3] = (s64) a->mMagW * v[3] >> 12;
        v[14] = (s64) a->mMagW * v[14] >> 12;
    }
    if (a->mMagH != 0x1000) {
        v[6] = (s64) a->mMagH * v[6] >> 12;
        v[7] = (s64) a->mMagH * v[7] >> 12;
        v[15] = (s64) a->mMagH * v[15] >> 12;
    }
    NNS_G3dGeBufferOP_N(v[0], (u32 *) v + 1, 18);
}

void FillTexMtxNoResetScaleRotateTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 c;
    s32 s;
    s32 p;
    s32 q;
    s32 r;
    s32 t;
    s32 x;
    s32 y;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    c = b->mSinCosR[1];
    s = b->mSinCosR[0];
    p = ((s64) b->mScaleST[0] * c) >> 12;
    q = ((s64) b->mScaleST[0] * s) >> 12;
    r = ((s64) b->mScaleST[1] * c) >> 12;
    t = ((s64) b->mScaleST[1] * s) >> 12;
    a[0] = p;
    a[5] = r;
    a[1] = (t * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    x = -b->mOrigWidth * 2048 - b->mTransST[0] * b->mOrigWidth;
    y = b->mTransST[1] * b->mOrigHeight + -b->mOrigHeight * 2048;
    a[12] = (s32) (((s64) p * x - (s64) q * y) >> 8) + (b->mOrigWidth << 15);
    a[13] = (s32) (((s64) t * x + (s64) r * y) >> 8) + (b->mOrigHeight << 15);
    a[4] = (-q * FX_GetDivResult()) >> 12;
}

void FillTexMtxNoResetRotateTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 x;
    s32 y;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    a[0] = b->mSinCosR[1];
    a[5] = b->mSinCosR[1];
    a[1] = (b->mSinCosR[0] * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    x = -b->mOrigWidth * 2048 - b->mTransST[0] * b->mOrigWidth;
    y = b->mTransST[1] * b->mOrigHeight + -b->mOrigHeight * 2048;
    a[12] = (s32) (((s64) b->mSinCosR[1] * x - (s64) b->mSinCosR[0] * y) >> 8) + (b->mOrigWidth << 15);
    a[13] = (s32) (((s64) b->mSinCosR[0] * x + (s64) b->mSinCosR[1] * y) >> 8) + (b->mOrigHeight << 15);
    a[4] = (-b->mSinCosR[0] * FX_GetDivResult()) >> 12;
}

void FillTexMtxNoResetScaleTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 y;
    a[0] = b->mScaleST[0];
    a[5] = b->mScaleST[1];
    a[1] = 0;
    h = b->mOrigHeight;
    y = b->mTransST[1] * h + -h * 2048;
    w = b->mOrigWidth;
    a[12] = (s32) ((s64) b->mScaleST[0] * (-w * 2048 - b->mTransST[0] * w) >> 8) + (w << 15);
    a[13] = (s32) ((s64) b->mScaleST[1] * y >> 8) + (b->mOrigHeight << 15);
    a[4] = 0;
}

void FillTexMtxNoResetTranslate(s32 *a, NNSG3dMatAnmResult *b) {
    a[0] = 0x1000;
    a[5] = 0x1000;
    a[1] = 0;
    a[12] = (-b->mTransST[0] * b->mOrigWidth) << 4;
    a[13] = (b->mTransST[1] * b->mOrigHeight) << 4;
    a[4] = 0;
}

void FillTexMtxNoResetScaleRotate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 c;
    s32 s;
    s32 p;
    s32 q;
    s32 r;
    s32 t;
    s32 x;
    s32 y;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    c = b->mSinCosR[1];
    s = b->mSinCosR[0];
    p = ((s64) b->mScaleST[0] * c) >> 12;
    q = ((s64) b->mScaleST[0] * s) >> 12;
    r = ((s64) b->mScaleST[1] * c) >> 12;
    t = ((s64) b->mScaleST[1] * s) >> 12;
    a[0] = p;
    a[5] = r;
    a[1] = (t * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    x = -b->mOrigWidth << 11;
    y = -b->mOrigHeight << 11;
    a[12] = (s32) (((s64) p * x - (s64) q * y) >> 8) + (b->mOrigWidth << 15);
    a[13] = (s32) (((s64) t * x + (s64) r * y) >> 8) + (b->mOrigHeight << 15);
    a[4] = (-q * FX_GetDivResult()) >> 12;
}

void FillTexMtxNoResetRotate(s32 *a, NNSG3dMatAnmResult *b) {
    s32 w;
    s32 h;
    s32 x;
    s32 y;

    w = b->mOrigWidth << 12;
    h = b->mOrigHeight << 12;
    FX_DivAsync(h, w);
    a[0] = b->mSinCosR[1];
    a[5] = b->mSinCosR[1];
    a[1] = (b->mSinCosR[0] * FX_GetDivResult()) >> 12;
    FX_DivAsync(w, h);
    x = -b->mOrigWidth << 11;
    y = -b->mOrigHeight << 11;
    a[12] = (s32) (((s64) b->mSinCosR[1] * x - (s64) b->mSinCosR[0] * y) >> 8) + (b->mOrigWidth << 15);
    a[13] = (s32) (((s64) b->mSinCosR[0] * x + (s64) b->mSinCosR[1] * y) >> 8) + (b->mOrigHeight << 15);
    a[4] = (-b->mSinCosR[0] * FX_GetDivResult()) >> 12;
}

void FillTexMtxNoResetScale(s32 *a, NNSG3dMatAnmResult *b) {
    a[0] = b->mScaleST[0];
    a[5] = b->mScaleST[1];
    a[1] = 0;
    a[12] = ((0x1000 - b->mScaleST[0]) * b->mOrigWidth) << 3;
    a[13] = ((0x1000 - b->mScaleST[1]) * b->mOrigHeight) << 3;
    a[4] = 0;
}

void FillTexMtxNoResetIdentity(s32 *a, NNSG3dMatAnmResult *b) {
    a[0] = 0x1000;
    a[1] = 0;
    a[4] = 0;
    a[5] = 0x1000;
    a[12] = 0;
    a[13] = 0;
}

void NNSi_G3dSendTexSRT3dsMax(NNSG3dMatAnmResult *a) {
    s32 v[19];
    s32 z;

    z = 0;
    if (a->mFlag & 8) {
        v[0] = 0x101610;
    } else {
        v[0] = 0x101810;
    }
    v[1] = 3;
    v[18] = 2;
    v[16] = z;
    v[13] = z;
    v[12] = z;
    v[11] = z;
    v[10] = z;
    v[9] = z;
    v[8] = z;
    v[5] = z;
    v[4] = z;
    v[17] = 0x1000;
    gTexMatrixFillTableNoReset[a->mFlag & 7](&v[2], a);
    if (a->mMagW != 0x1000) {
        v[2] = ((s64) a->mMagW * v[2]) >> 12;
        v[3] = ((s64) a->mMagW * v[3]) >> 12;
        v[14] = ((s64) a->mMagW * v[14]) >> 12;
    }
    if (a->mMagH != 0x1000) {
        v[6] = ((s64) a->mMagH * v[6]) >> 12;
        v[7] = ((s64) a->mMagH * v[7]) >> 12;
        v[15] = ((s64) a->mMagH * v[15]) >> 12;
    }
    NNS_G3dGeBufferOP_N(v[0], (u32 *) v + 1, 18);
}

void NNSi_G3dSendJointSRTSi3d(NNSG3dJntAnmResult *a) {
    s32 t[3];
    u32 k;
    u32 f;

    k = 0;
    f = a->mFlag & 0x18;
    if (f == 0) {
        NNS_G3dGeBufferOP_N(27, &a->mScaleEx1, 3);
    }
    if (!(a->mFlag & 4)) {
        if (f != 0) {
            k = 1;
        } else {
            t[0] = ((s64) a->mTrans.x * a->mScaleEx0.x) >> 12;
            t[1] = ((s64) a->mTrans.y * a->mScaleEx0.y) >> 12;
            t[2] = ((s64) a->mTrans.z * a->mScaleEx0.z) >> 12;
            NNS_G3dGeBufferOP_N(28, t, 3);
        }
    }
    if (!(a->mFlag & 2)) {
        if (k) {
            NNS_G3dGeBufferOP_N(25, &a->mRot, 12);
        } else {
            NNS_G3dGeBufferOP_N(26, &a->mRot, 9);
        }
    } else if (k) {
        NNS_G3dGeBufferOP_N(28, &a->mTrans, 3);
    }
    if (f == 0) {
        NNS_G3dGeBufferOP_N(27, &a->mScaleEx0, 3);
    }
    if (!(a->mFlag & 1)) {
        NNS_G3dGeBufferOP_N(27, &a->mScale, 3);
    }
}

void NNSi_G3dGetJointScaleSi3d(NNSG3dJntAnmResult *a, void *b, u8 *c, u32 d) {
    s32 *p;
    u32 n;
    u32 m;
    NNSG3dRS *rs;
    p = b;
    n = c[1];
    m = c[2];
    if (d & 4) {
        a->mFlag |= 1;
        rs = NNS_G3dRS;
        if (rs->mIsScaleCacheOne[m >> 5] & 1 << (m & 31)) {
            rs->mIsScaleCacheOne[n >> 5] |= 1 << (n & 31);
            a->mFlag |= 0x18;
            return;
        }
        MIi_CpuCopy32(NNS_G3dRSOnGlb.mScaleCache[m], NNS_G3dRSOnGlb.mScaleCache[n], 24);
        MIi_CpuCopy32(NNS_G3dRSOnGlb.mScaleCache[m], &a->mScaleEx0, 24);
        return;
    }
    a->mScale.x = p[0];
    a->mScale.y = p[1];
    a->mScale.z = p[2];
    rs = NNS_G3dRS;
    if (rs->mIsScaleCacheOne[m >> 5] & 1 << (m & 31)) {
        MIi_CpuCopy32(p, NNS_G3dRSOnGlb.mScaleCache[n], 24);
        rs = NNS_G3dRS;
        rs->mIsScaleCacheOne[n >> 5] &= ~(1 << (n & 31));
        a->mFlag |= 0x18;
        return;
    }
    rs->mIsScaleCacheOne[n >> 5] &= ~(1 << (n & 31));
    NNS_G3dRSOnGlb.mScaleCache[n][0] = (s64) p[0] * NNS_G3dRSOnGlb.mScaleCache[m][0] >> 12;
    NNS_G3dRSOnGlb.mScaleCache[n][1] = (s64) p[1] * NNS_G3dRSOnGlb.mScaleCache[m][1] >> 12;
    NNS_G3dRSOnGlb.mScaleCache[n][2] = (s64) p[2] * NNS_G3dRSOnGlb.mScaleCache[m][2] >> 12;
    NNS_G3dRSOnGlb.mScaleCache[n][3] = (s64) p[3] * NNS_G3dRSOnGlb.mScaleCache[m][3] >> 12;
    NNS_G3dRSOnGlb.mScaleCache[n][4] = (s64) p[4] * NNS_G3dRSOnGlb.mScaleCache[m][4] >> 12;
    NNS_G3dRSOnGlb.mScaleCache[n][5] = (s64) p[5] * NNS_G3dRSOnGlb.mScaleCache[m][5] >> 12;
    MIi_CpuCopy32(NNS_G3dRSOnGlb.mScaleCache[m], &a->mScaleEx0, 24);
}

void NNSi_G3dSendTexSRTSi3d(NNSG3dMatAnmResult *a) {
    s32 v[15];
    u32 b;
    s32 c;
    s32 *d;
    u32 e;
    u32 f;
    if ((f = a->mFlag) & 8) {
        v[0] = 0x101710;
    } else {
        v[0] = 0x101910;
    }
    v[1] = 3;
    v[13] = 0;
    v[14] = 2;
    v[10] = 0;
    v[9] = 0;
    v[8] = 0;
    v[7] = 0;
    v[5] = 0;
    v[4] = 0;
    v[3] = 0;
    e = a->mFlag;
    if (e & 4) {
        v[11] = 0;
        v[12] = 0;
        if (a->mFlag & 1) {
            v[2] = 0x1000;
            v[6] = 0x1000;
        } else {
            d = a->mScaleST;
            v[2] = d[0];
            v[6] = a->mScaleST[1];
        }
    } else if (e & 1) {
        v[11] = -(a->mTransST[0] << 4) * a->mOrigWidth;
        v[12] = -(a->mTransST[1] << 4) * a->mOrigHeight;
        v[2] = 0x1000;
        v[6] = 0x1000;
    } else {
        v[11] = -((s32) ((s64) a->mScaleST[0] * a->mTransST[0] >> 8)) * a->mOrigWidth;
        v[12] = -((s32) ((s64) a->mScaleST[1] * a->mTransST[1] >> 8)) * a->mOrigHeight;
        v[2] = a->mScaleST[0];
        c = *((volatile s32 *) (&a->mScaleST[1]));
        v[6] = c;
    }
    if (a->mMagW != 0x1000) {
        v[2] = (s64) a->mMagW * v[2] >> 12;
        v[11] = (s64) a->mMagW * v[11] >> 12;
    }
    if (a->mMagH != 0x1000) {
        v[6] = (s64) a->mMagH * v[6] >> 12;
        v[12] = (s64) a->mMagH * v[12] >> 12;
    }
    b = v[0];
    NNS_G3dGeBufferOP_N(b, (u32 *) v + 1, 14);
}

void NNSi_G3dSendJointSRTBasic(NNSG3dJntAnmResult *result) {
    u32 f;

    f = result->mFlag;
    if (!(f & 4)) {
        if (!(f & 2)) {
            NNS_G3dGeBufferOP_N(25, &result->mRot, 12);
        } else {
            NNS_G3dGeBufferOP_N(28, &result->mTrans, 3);
        }
    } else if (!(f & 2)) {
        NNS_G3dGeBufferOP_N(26, &result->mRot, 9);
    }
    if (!(result->mFlag & 1)) {
        NNS_G3dGeBufferOP_N(27, &result->mScale, 3);
    }
}

void NNSi_G3dGetJointScaleBasic(NNSG3dJntAnmResult *pResult, const s32 *scale, const u8 *cmd, u32 srtflag) {
    if (srtflag & 4) {
        pResult->mFlag |= JOINT_RESULT_BIT_NO_SCALE;
    } else {
        pResult->mScale.x = scale[0];
        pResult->mScale.y = scale[1];
        pResult->mScale.z = scale[2];
    }
    pResult->mFlag |= JOINT_RESULT_BIT_NO_SCALE_BOTH_EX;
}
