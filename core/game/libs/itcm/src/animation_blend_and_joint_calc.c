#include "autoload_3/model_render_state.h"
#include "animation_blend_and_joint_calc.h"
#include "matrix_3x3_basic_3.h"
#include "fixed_vector_math_4.h"
#include "model_draw_state.h"
#include "animation_object_calc.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "linked_list_ops.h"
#include "fixed_vector_math_3.h"


static inline void func_01ffb2f4_inline(MtxFx33 *a) {
    s32 b;
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    s32 g;

    b = a->mElements[5];
    g = a->mElements[0];
    f = a->mElements[3];
    c = a->mElements[1];
    d = a->mElements[4];
    e = a->mElements[2];
    a->mElements[6] = (c * b - e * d) >> 12;
    a->mElements[7] = (e * f - g * b) >> 12;
    a->mElements[8] = (g * d - c * f) >> 12;
}

void getRotData_(MtxFx33 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    MtxFx33 x;
    MtxFx33 y;
    const s16 *k;
    const s16 *l;
    u32 e;
    u32 f;
    u32 g;
    u32 i;
    const u16 *m;
    u32 h;
    u32 j;

    f = frame >> 12;
    k = PTR_AT(const s16, jntAnm, jntAnm->mOfsRot3);
    l = PTR_AT(const s16, jntAnm, jntAnm->mOfsRot5);
    e = desc[0];
    m = PTR_AT(const u16, jntAnm, desc[1]);
    if (e & 0xc0000000) {
        g = (e & 0x1fff0000) >> 16;
        if (e & 0x40000000) {
            if (f & 1) {
                if (f > g) {
                    f = (g >> 1) + 1;
                    goto single;
                }
                h = f >> 1;
                goto pair;
            }
            f >>= 1;
            goto single;
        }
        if (f & 3) {
            if (f > g) {
                f = (f & 3) + (g >> 2);
                goto single;
            }
            if (f & 1) {
                j = 0;
                if (f & 2) {
                    i = f >> 2;
                    f = i + 1;
                } else {
                    i = f >> 2;
                    f = i++;
                }
                j |= getRotDataByIdx_(out, k, l, m[f]);
                j |= getRotDataByIdx_(&x, k, l, m[i]);
                out->mElements[0] = out->mElements[0] * 3 + x.mElements[0];
                out->mElements[1] = out->mElements[1] * 3 + x.mElements[1];
                out->mElements[2] = out->mElements[2] * 3 + x.mElements[2];
                out->mElements[3] = out->mElements[3] * 3 + x.mElements[3];
                out->mElements[4] = out->mElements[4] * 3 + x.mElements[4];
                out->mElements[5] = out->mElements[5] * 3 + x.mElements[5];
                VEC_Normalize(&out->mRows[0], &out->mRows[0]);
                VEC_Normalize(&out->mRows[1], &out->mRows[1]);
                if (j == 0) {
                    out->mElements[6] = out->mElements[6] * 3 + x.mElements[6];
                    out->mElements[7] = out->mElements[7] * 3 + x.mElements[7];
                    out->mElements[8] = out->mElements[8] * 3 + x.mElements[8];
                    VEC_Normalize(&out->mRows[2], &out->mRows[2]);
                    return;
                }
                func_01ffb2f4_inline(out);
                return;
            }
            h = f >> 2;
            goto pair;
        }
        f >>= 2;
    }
    goto single;
pair:
    j = 0;
    j |= getRotDataByIdx_(out, k, l, m[h]);
    j |= getRotDataByIdx_(&y, k, l, *(m + h + 1));
    out->mElements[0] += y.mElements[0];
    out->mElements[1] += y.mElements[1];
    out->mElements[2] += y.mElements[2];
    out->mElements[3] += y.mElements[3];
    out->mElements[4] += y.mElements[4];
    out->mElements[5] += y.mElements[5];
    VEC_Normalize(&out->mRows[0], &out->mRows[0]);
    VEC_Normalize(&out->mRows[1], &out->mRows[1]);
    if (j == 0) {
        out->mElements[6] += y.mElements[6];
        out->mElements[7] += y.mElements[7];
        out->mElements[8] += y.mElements[8];
        VEC_Normalize(&out->mRows[2], &out->mRows[2]);
        return;
    }
    func_01ffb2f4_inline(out);
    return;
single:
    if (!getRotDataByIdx_(out, k, l, m[f])) {
        return;
    }
    func_01ffb2f4_inline(out);
}

static inline const s16 *func_01ffb15c_inline(const s16 *b, u32 d) {
    return b + d;
}

BOOL getRotDataByIdx_(MtxFx33 *out, const s16 *rot3, const s16 *rot5, u32 info) {
    const s16 *p;
    s32 e;
    s32 f;
    s32 g;
    s32 h;
    s16 t;
    s32 i;
    if (info & 0x8000) {
        out->mElements[0] =
            (out->mElements[1] =
                 (out->mElements[2] =
                      (out->mElements[3] =
                           (out->mElements[4] =
                                (out->mElements[5] =
                                     (out->mElements[6] = (out->mElements[7] = (out->mElements[8] = 0))))))));
        info &= 0x7fff;
        info *= 3;
        i = rot3[info];
        p = func_01ffb15c_inline(rot3, info);
        f = p[1];
        g = p[2];
        h = i & 15;
        out->mElements[h] = (i & 0x10) ? (-0x1000) : (0x1000);
        out->mElements[gRotPivotIndices[h][0]] = f;
        out->mElements[gRotPivotIndices[h][1]] = g;
        if (p[0] & 0x20) {
            g = -g;
        }
        out->mElements[gRotPivotIndices[h][2]] = g;
        if (p[0] & 0x40) {
            f = -f;
        }
        out->mElements[gRotPivotIndices[h][3]] = f;
        return 0;
    }
    info &= 0x7fff;
    info *= 5;
    p = rot5 + info;
    e = p[4];
    out->mElements[4] = e >> 3;
    t = e & 7;
    f = rot5[info];
    out->mElements[0] = f >> 3;
    t = f & 7 | t << 3;
    g = p[1];
    out->mElements[1] = g >> 3;
    t = g & 7 | t << 3;
    h = p[2];
    out->mElements[2] = h >> 3;
    t = h & 7 | t << 3;
    e = p[3];
    out->mElements[3] = e >> 3;
    t = e & 7 | t << 3;
    out->mElements[5] = t << 19 >> 19;
    return 1;
}

BOOL getJntSRTAnmResult_(const NNSG3dResJntAnm *jntAnm, u32 node, s32 frame, NNSG3dJntAnmResult *out) {
    s32 g[6];
    u32 e[6];
    u32 t;
    u32 f;
    const u32 *p;
    const u32 *q;
    NNSG3dRS *r;
    q = PTR_AT(const u32, jntAnm, jntAnm->mUnk_14[node]);
    f = q[0];
    if (f & 1) {
        out->mFlag = 7;
    } else {
        p = q + 1;
        if (frame & 0xfff && jntAnm->mFlag & 1) {
            t = 1;
        } else {
            t = 0;
        }
        out->mFlag = 0;
        if (!(f & 6)) {
            if (!(f & 8)) {
                if (t) {
                    getTransDataEx_(&out->mTrans.x, frame, p, jntAnm);
                } else {
                    getTransData_(&out->mTrans.x, frame, p, jntAnm);
                }
                p += 2;
            } else {
                out->mTrans.x = *(p++);
            }
            if (!(f & 0x10)) {
                if (t) {
                    getTransDataEx_(&out->mTrans.y, frame, p, jntAnm);
                } else {
                    getTransData_(&out->mTrans.y, frame, p, jntAnm);
                }
                p += 2;
            } else {
                out->mTrans.y = *(p++);
            }
            if (!(f & 0x20)) {
                if (t) {
                    getTransDataEx_(&out->mTrans.z, frame, p, jntAnm);
                } else {
                    getTransData_(&out->mTrans.z, frame, p, jntAnm);
                }
                p += 2;
            } else {
                out->mTrans.z = *(p++);
            }
        } else if (f & 2) {
            out->mFlag |= 4;
        } else {
            getMdlTrans_(out);
        }
        if (!(f & 0xc0)) {
            if (!(f & 0x100)) {
                if (t) {
                    getRotDataEx_(&out->mRot, frame, p, jntAnm);
                } else {
                    getRotData_(&out->mRot, frame, p, jntAnm);
                }
                p += 2;
            } else {
                if (getRotDataByIdx_(&out->mRot, PTR_AT(const s16, jntAnm, jntAnm->mOfsRot3),
                                     PTR_AT(const s16, jntAnm, jntAnm->mOfsRot5), *p)) {
                    s32 w5 = out->mRot.mElements[5];
                    s32 w0 = out->mRot.mElements[0];
                    s32 w3 = out->mRot.mElements[3];
                    s32 w2 = out->mRot.mElements[2];
                    s32 w1 = out->mRot.mElements[1];
                    s32 w4 = out->mRot.mElements[4];
                    out->mRot.mElements[6] = w1 * w5 - w2 * w4 >> 12;
                    out->mRot.mElements[7] = w2 * w3 - w0 * w5 >> 12;
                    out->mRot.mElements[8] = w0 * w4 - w1 * w3 >> 12;
                }
                p += 1;
            }
        } else if (f & 0x40) {
            out->mFlag |= 2;
        } else {
            getMdlRot_(out);
        }
        if (!(f & 0x600)) {
            if (!(f & 0x800)) {
                if (t) {
                    getScaleDataEx_(&g[0], frame, p, jntAnm);
                } else {
                    getScaleData_(&g[0], frame, p, jntAnm);
                }
                e[0] = g[0];
                e[3] = g[1];
            } else {
                e[0] = p[0];
                e[3] = p[1];
            }
            if (!(f & 0x1000)) {
                if (t) {
                    getScaleDataEx_(&g[2], frame, p + 2, jntAnm);
                } else {
                    getScaleData_(&g[2], frame, p + 2, jntAnm);
                }
                e[1] = g[2];
                e[4] = g[3];
            } else {
                e[1] = p[2];
                e[4] = p[3];
            }
            if (!(f & 0x2000)) {
                if (t) {
                    getScaleDataEx_(&g[4], frame, p + 4, jntAnm);
                } else {
                    getScaleData_(&g[4], frame, p + 4, jntAnm);
                }
                e[2] = g[4];
                e[5] = g[5];
            } else {
                e[2] = p[4];
                e[5] = p[5];
            }
        } else if (f & 0x200) {
            out->mFlag |= 1;
        } else {
            getMdlScale_(out);
            return;
        }
    }
    (r = NNS_G3dRS)->mFuncJntScale(out, e, r->mC, (out->mFlag & 1) ? (4) : (0));
}

BOOL NNSi_G3dAnmCalcNsBca(NNSG3dJntAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx) {
    const NNSG3dResJntAnm *d;
    s32 e;
    s32 f;

    d = pAnmObj->mResAnm;
    e = pAnmObj->mFrame;
    f = d->mNumFrame << 12;
    if (e >= f) {
        e = f - 1;
    } else if (e < 0) {
        e = 0;
    }
    return getJntSRTAnmResult_(d, dataIdx, e, pResult);
}

BOOL NNSi_G3dAnmBlendJnt(NNSG3dJntAnmResult *result, NNSG3dAnmObj *anmObj, u32 nodeId) {
    NNSG3dJntAnmResult l;
    NNSG3dAnmObj *n;
    NNSG3dAnmObj *x;
    s32 s;
    u32 k;
    u32 m;
    s32 w;

    if (anmObj->mNext == NULL) {
        m = anmObj->mMapData[nodeId];
        if ((m & 0x300) != 0x100) {
            return 0;
        }
        anmObj->mFuncAnm(result, anmObj, m & 0xff);
        return 1;
    }
    s = 0;
    k = 0;
    n = anmObj;
    do {
        if ((n->mMapData[nodeId] & 0x300) == 0x100) {
            x = n;
            s += n->mRatio;
            k++;
        }
        n = n->mNext;
    } while (n != NULL);
    if (s == 0) {
        return 0;
    }
    if (k == 1) {
        x->mFuncAnm(result, x, x->mMapData[nodeId] & 0xff);
        return 1;
    }
    MIi_CpuClearFast(0, result, 0x58);
    result->mFlag = -1;
    do {
        m = anmObj->mMapData[nodeId];
        if ((m & 0x300) == 0x100 && anmObj->mRatio > 0) {
            anmObj->mFuncAnm(&l, anmObj, m & 0xff);
            if (s == 0x1000) {
                w = anmObj->mRatio;
            } else {
                w = FX_Div(anmObj->mRatio, s);
            }
            blendScaleVec_(&result->mScale, &l.mScale, w, l.mFlag & 1);
            blendScaleVec_(&result->mScaleEx0, &l.mScaleEx0, w, l.mFlag & 8);
            blendScaleVec_(&result->mScaleEx1, &l.mScaleEx1, w, l.mFlag & 0x10);
            if (!(l.mFlag & 4)) {
                result->mTrans.x += MUL_Q12_TRUNC(w, l.mTrans.x);
                result->mTrans.y += MUL_Q12_TRUNC(w, l.mTrans.y);
                result->mTrans.z += MUL_Q12_TRUNC(w, l.mTrans.z);
            }
            if (!(l.mFlag & 2)) {
                result->mRot.mElements[0] += (w * l.mRot.mElements[0]) >> 12;
                result->mRot.mElements[1] += (w * l.mRot.mElements[1]) >> 12;
                result->mRot.mElements[2] += (w * l.mRot.mElements[2]) >> 12;
                result->mRot.mElements[3] += (w * l.mRot.mElements[3]) >> 12;
                result->mRot.mElements[4] += (w * l.mRot.mElements[4]) >> 12;
                result->mRot.mElements[5] += (w * l.mRot.mElements[5]) >> 12;
            } else {
                result->mRot.mElements[0] += w;
                result->mRot.mElements[4] += w;
            }
            result->mFlag &= l.mFlag;
        }
        anmObj = anmObj->mNext;
    } while (anmObj != NULL);
    VEC_CrossProduct(&result->mRot.mRows[0], &result->mRot.mRows[1], &result->mRot.mRows[2]);
    VEC_Normalize(&result->mRot.mRows[0], &result->mRot.mRows[0]);
    VEC_Normalize(&result->mRot.mRows[2], &result->mRot.mRows[2]);
    VEC_CrossProduct(&result->mRot.mRows[2], &result->mRot.mRows[0], &result->mRot.mRows[1]);
    return 1;
}
