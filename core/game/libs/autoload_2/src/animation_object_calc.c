#include "animation_object_calc.h"
#include "fixed_vector_math_3.h"
#include "cpu_copy_clear_16.h"
#include "animation_lookup.h"
#include "texture_pattern_anim_lookup.h"
#include "linked_list_ops.h"
#include "render_object_animation_objects.h"
#include "autoload_3/model_render_state.h"
#include "render_object_resources_5.h"
#include "model_material_set.h"
#include "zero_36_bytes.h"
#include "animation_blend_and_joint_calc.h"
#include "fixed_vector_math_4.h"

void NNSi_G3dAnmObjInitNsBva(NNSG3dAnmObj *pAnmObj, void *pResAnm, NNSG3dResMdl *pResMdl) {
    u32 i;

    pAnmObj->mFuncAnm = NNS_G3dFuncAnmVisNsBvaDefault;
    pAnmObj->mNumMapData = pResMdl->mInfo.mNumNode;
    pAnmObj->mResAnm = pResAnm;
    for (i = 0; i < pAnmObj->mNumMapData; i++) {
        pAnmObj->mMapData[i] = i | 0x100;
    }
}

void NNSi_G3dAnmCalcNsBva(u32 *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx) {
    Unk0205be40F *f;
    u32 i;

    f = pAnmObj->mResAnm;
    i = (pAnmObj->mFrame >> 12) * f->mUnk_06 + dataIdx;
    *pResult = f->mUnk_0c[i >> 5] & (1 << (i & 31));
}

void NNSi_G3dAnmObjInitNsBtp(NNSG3dAnmObj *pAnmObj, Unk0205bd90B *pResAnm, NNSG3dResMdl *pResMdl) {
    u8 *p;
    u32 i;
    s32 r;

    p = (u8 *) pResMdl + pResMdl->mOfsMat;
    pAnmObj->mFuncAnm = NNS_G3dFuncAnmMatNsBtpDefault;
    pAnmObj->mNumMapData = pResMdl->mInfo.mNumMat;
    pAnmObj->mResAnm = pResAnm;
    MIi_CpuClear16(0, pAnmObj->mMapData, pAnmObj->mNumMapData * 2);
    i = 0;
    while (i < pResAnm->mUnk_0d) {
        u8 *q = &pResAnm->mUnk_0c + pResAnm->mUnk_12;
        r = NNS_G3dGetResDictIdxByName((NNSG3dResDict *) (p + 4), (Unk0205a390K *) (q + *(u16 *) (q + 2) + i * 16));
        if (r >= 0) {
            pAnmObj->mMapData[r] = i | 0x100;
        }
        i++;
    }
}

void SetTexParamaters_(const NNSG3dResTex *pTex, const u32 *pTexName, NNSG3dMatAnmResult *pResult) {
    Unk0205bca8R *p;
    u32 w;
    u32 h;
    u32 r;

    p = NNS_G3dGetResDataByName((NNSG3dResDict *) &pTex->mDict, (Unk0205a390K *) pTexName);
    if ((p->mUnk_00 & 0x1c000000) != 0x14000000) {
        r = pTex->mTexInfo.mVramKey & 0xffff;
    } else {
        r = pTex->mTex4x4Info.mVramKey & 0xffff;
    }
    pResult->mPrmTexImage &= 0xc00f0000;
    pResult->mPrmTexImage |= p->mUnk_00 + r;
    pResult->mOrigWidth = p->mUnk_04 & 0x7ff;
    pResult->mOrigHeight = (p->mUnk_04 & 0x3ff800) >> 11;
    w = p->mUnk_04 & 0x7ff;
    h = (p->mUnk_04 >> 11) & 0x7ff;
    pResult->mMagW = (w == pResult->mOrigWidth) ? 0x1000 : FX_Div(w << 12, pResult->mOrigWidth << 12);
    pResult->mMagH = (h == pResult->mOrigHeight) ? 0x1000 : FX_Div(h << 12, pResult->mOrigHeight << 12);
}

void SetPlttParamaters_(const NNSG3dResTex *pTex, const u32 *pPlttName, NNSG3dMatAnmResult *pResult) {
    Unk0205bc54R *p;
    u16 x;
    u16 y;

    p = NNS_G3dGetResDataByName(PTR_AT(NNSG3dResDict, pTex, pTex->mPlttInfo.mOfsDict), (Unk0205a390K *) pPlttName);
    x = pTex->mPlttInfo.mVramKey;
    y = p->mUnk_00;
    if (!(p->mUnk_02 & 1)) {
        y >>= 1;
        x >>= 1;
    }
    pResult->mPrmTexPltt = y + x;
}

void NNSi_G3dAnmCalcNsBtp(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx) {
    NNSG3dResTexPatAnm *p;
    Unk0205bbd4R *r;
    const u32 *n;

    p = pAnmObj->mResAnm;
    r = (Unk0205bbd4R *) NNSi_G3dGetTexPatAnmFV(p, (u16) dataIdx, (u16) (pAnmObj->mFrame >> 12));
    n = NNSi_G3dGetTexPatAnmTexNameByIdx(p, r->mUnk_02);
    SetTexParamaters_(pAnmObj->mResTex, n, pResult);
    if (r->mUnk_03 == 0xff) {
        return;
    }
    n = NNSi_G3dGetTexPatAnmPlttNameByIdx(p, r->mUnk_03);
    SetPlttParamaters_(pAnmObj->mResTex, n, pResult);
}

s32 GetTexSRTAnmVectorVal_(const NNSG3dResTexSRTAnm *pTexAnm, u32 info, s32 data, u32 frame) {
    const u8 *values;
    u32 lastStep;
    u32 sample;
    s32 first;
    s32 second;

    if (info & 0x20000000) {
        return data;
    }
    values = (const u8 *) pTexAnm;
    values += data;
    if (info & 0xc0000000) {
        lastStep = info & 0xffff;
        if (info & 0x40000000) {
            if (frame & 1) {
                if (frame > lastStep) {
                    frame = (lastStep >> 1) + 1;
                    goto single;
                }
                frame >>= 1;
                goto half;
            }
            frame >>= 1;
            goto single;
        }
        if (frame & 3) {
            if (frame > lastStep) {
                frame = (frame & 3) + (lastStep >> 2);
                goto single;
            }
            if (frame & 1) {
                if (frame & 2) {
                    frame >>= 2;
                    sample = frame + 1;
                } else {
                    sample = frame >> 2;
                    frame = sample + 1;
                }
                if (info & 0x10000000) {
                    first = ((const s16 *) values)[sample];
                    second = ((const s16 *) values)[frame];
                } else {
                    first = ((const s32 *) values)[sample];
                    second = ((const s32 *) values)[frame];
                }
                return (first * 3 + second) >> 2;
            }
            frame >>= 2;
            goto half;
        }
        frame >>= 2;
    }
single:
    if (info & 0x10000000) {
        return ((const s16 *) values)[frame];
    }
    return ((const s32 *) values)[frame];
half:
    if (info & 0x10000000) {
        first = ((const s16 *) values)[frame];
        second = (&((const s16 *) values)[frame])[1];
    } else {
        first = ((const s32 *) values)[frame];
        second = (&((const s32 *) values)[frame])[1];
    }
    return (first + second) >> 1;
}

// Returns sine in the low halfword and cosine in the high halfword.
u32 GetTexSRTAnmSinCosVal_(const NNSG3dResTexSRTAnm *pTexAnm, u32 info, u32 data, u32 frame) {
    const FxPairS16 *values;
    u32 lastStep;
    u32 sample;
    s32 sinValue;
    s32 sSub;
    s32 cosValue;
    s32 cSub;

    if (info & 0x20000000) {
        return data;
    }
    values = PTR_AT(const FxPairS16, pTexAnm, data);
    if (info & 0xc0000000) {
        lastStep = info & 0xffff;
        if (info & 0x40000000) {
            if (frame & 1) {
                if (frame > lastStep) {
                    frame = (lastStep >> 1) + 1;
                    goto single;
                }
                sample = frame >> 1;
                goto half;
            }
            frame >>= 1;
            goto single;
        }
        if (frame & 3) {
            if (frame > lastStep) {
                frame = (frame & 3) + (lastStep >> 2);
                goto single;
            }
            if (frame & 1) {
                if (frame & 2) {
                    lastStep = frame >> 2;
                    sample = lastStep + 1;
                } else {
                    sample = frame >> 2;
                    lastStep = sample + 1;
                }
                sinValue = values[sample].mFirst;
                sSub = values[lastStep].mFirst;
                cosValue = values[sample].mSecond;
                cSub = values[lastStep].mSecond;
                sinValue = sinValue * 3 + sSub;
                cosValue = cosValue * 3 + cSub;
                return (sinValue >> 2 & 0xffff) | (cosValue >> 2 << 16);
            }
            sample = frame >> 2;
            goto half;
        }
        frame >>= 2;
    }
single:
    return ((const u32 *) values)[frame];
half:
    sinValue = values[sample].mFirst;
    sSub = (values + sample)[1].mFirst;
    cosValue = (values + sample)->mSecond;
    cSub = (values + sample)[1].mSecond;
    return (((sinValue + sSub) >> 1) & 0xffff) | ((cosValue + cSub) >> 1 << 16);
}

void GetTexSRTAnm_(const NNSG3dResTexSRTAnm *pTexAnm, u32 idx, u32 frame, NNSG3dMatAnmResult *pResult) {
    const NNSG3dResDict *dict;
    const u8 *table;
    const u32 *e;
    u32 f;
    s32 x;
    s32 y;
    u32 r;

    dict = &pTexAnm->mDict;
    table = (const u8 *) dict + pTexAnm->mDict.mOfsEntry;
    table += 4;
    e = (const u32 *) (table + *(const u16 *) (table - 4) * idx);
    f = pResult->mFlag;
    x = GetTexSRTAnmVectorVal_(pTexAnm, e[6], e[7], frame);
    y = GetTexSRTAnmVectorVal_(pTexAnm, e[8], e[9], frame);
    if (x == 0 && y == 0) {
        f |= 4;
    } else {
        pResult->mTransST[0] = x;
        pResult->mTransST[1] = y;
        f &= ~4;
    }
    r = GetTexSRTAnmSinCosVal_(pTexAnm, e[4], e[5], frame);
    if (r == 0x10000000) {
        f |= 2;
    } else {
        pResult->mSinCosR[0] = r;
        pResult->mSinCosR[1] = r >> 16;
        f &= ~2;
    }
    x = GetTexSRTAnmVectorVal_(pTexAnm, e[0], e[1], frame);
    y = GetTexSRTAnmVectorVal_(pTexAnm, e[2], e[3], frame);
    if (x == 0x1000 && y == 0x1000) {
        f |= 1;
    } else {
        pResult->mScaleST[0] = x;
        pResult->mScaleST[1] = y;
        f &= ~1;
    }
    pResult->mFlag = f;
}

void NNSi_G3dAnmObjInitNsBta(NNSG3dAnmObj *pAnmObj, Unk0205b4acB *pResAnm, NNSG3dResMdl *pResMdl) {
    u8 *p;
    u32 i;
    s32 r;

    p = (u8 *) pResMdl + pResMdl->mOfsMat;
    pAnmObj->mFuncAnm = NNS_G3dFuncAnmMatNsBtaDefault;
    pAnmObj->mNumMapData = pResMdl->mInfo.mNumMat;
    MIi_CpuClear16(0, pAnmObj->mMapData, pAnmObj->mNumMapData * 2);
    i = 0;
    while (i < pResAnm->mUnk_09) {
        u8 *q = &pResAnm->mUnk_08 + pResAnm->mUnk_0e;
        r = NNS_G3dGetResDictIdxByName((NNSG3dResDict *) (p + 4), (Unk0205a390K *) (q + *(u16 *) (q + 2) + i * 16));
        if (r >= 0) {
            pAnmObj->mMapData[r] = i | 0x100;
        }
        i++;
    }
}

void NNSi_G3dAnmCalcNsBta(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx) {
    GetTexSRTAnm_(pAnmObj->mResAnm, (u16) dataIdx, pAnmObj->mFrame >> 12, pResult);
    pResult->mPrmTexImage &= ~0xc0000000;
    pResult->mPrmTexImage |= 0x40000000;
    pResult->mFlag |= 8;
}

u16 GetMatColAnmValue_(const void *pAnm, u32 info, u32 frame) {
    const u8 *p;
    u32 n;
    u32 s;
    u32 x;
    u32 y;
    u32 g;
    u32 h;
    if (info & 0x20000000) {
        return info;
    }
    p = pAnm + (info & 0xffff);
    if (!(info & 0xc0000000)) {
        return ((const u16 *) p)[frame];
    }
    n = (info & 0x1fff0000) >> 16;
    if (info & 0x40000000) {
        if (frame & 1) {
            if (frame > n) {
                return *((const u16 *) (p + (n & ~1) + 2));
            }
            s = frame >> 1;
            goto half;
        }
        return *((const u16 *) (p + (frame & ~1)));
    }
    if (frame & 3) {
        if (frame > n) {
            return (&((const u16 *) p)[n >> 2])[frame & 3];
        }
        if (frame & 1) {
            if (frame & 2) {
                s = frame >> 2;
                frame = s + 1;
            } else {
                frame >>= 2;
                s = frame + 1;
            }
            x = ((const u16 *) p)[frame];
            g = (x & 0x3e0) * 3 + ((y = ((const u16 *) p)[s]) & 0x3e0);
            h = (x & 0x7c1f) * 3;
            h += y & 0x7c1f;
            return 0x7c1f & h >> 2 | g >> 2 & 0x3e0;
        }
        s = frame >> 2;
        goto half;
    }
    return ((const u16 *) p)[frame >> 2];
half:
    x = ((const u16 *) p)[s];

    y = (&((const u16 *) p)[s])[1];
    g = (x & 0x3e0) + (y & 0x3e0) >> 1;
    h = (x & 0x7c1f) + (y & 0x7c1f) >> 1;
    return 0x7c1f & h | g & 0x3e0;
}

u16 GetMatColAnmuAlphaValue_(const NNSG3dResMatCAnm *pAnm, u32 info, u32 frame) {
    const u8 *values;
    u32 sampleNext;
    u32 lastStep;

    if (info & 0x20000000) {
        return info;
    }
    values = (const u8 *) pAnm;
    values += info & 0xffff;
    if (!(info & 0xc0000000)) {
        return values[frame];
    }
    lastStep = (info & 0x1fff0000) >> 16;
    if (info & 0x40000000) {
        if (frame & 1) {
            if (frame > lastStep) {
                return (&values[lastStep >> 1])[1];
            }
            return (values[frame >> 1] + (&values[frame >> 1])[1]) >> 1;
        }
        return values[frame >> 1];
    }
    if (frame & 3) {
        if (frame > lastStep) {
            return (&values[lastStep >> 2])[frame & 3];
        }
        if (frame & 1) {
            if (frame & 2) {
                sampleNext = frame >> 2;
                frame = sampleNext + 1;
            } else {
                frame >>= 2;
                sampleNext = frame + 1;
            }
            lastStep = values[sampleNext];
            frame = values[frame];
            return (frame * 3 + lastStep) >> 2;
        }
        return (values[frame >> 2] + (&values[frame >> 2])[1]) >> 1;
    }
    return values[frame >> 2];
}

void NNSi_G3dAnmObjInitNsBma(NNSG3dAnmObj *pAnmObj, Unk0205b4acB *pResAnm, NNSG3dResMdl *pResMdl) {
    u8 *p;
    u32 i;
    s32 r;

    p = (u8 *) pResMdl + pResMdl->mOfsMat;
    pAnmObj->mFuncAnm = NNS_G3dFuncAnmMatNsBmaDefault;
    pAnmObj->mNumMapData = pResMdl->mInfo.mNumMat;
    MIi_CpuClear16(0, pAnmObj->mMapData, pAnmObj->mNumMapData * 2);
    i = 0;
    while (i < pResAnm->mUnk_09) {
        u8 *q = &pResAnm->mUnk_08 + pResAnm->mUnk_0e;
        r = NNS_G3dGetResDictIdxByName((NNSG3dResDict *) (p + 4), (Unk0205a390K *) (q + *(u16 *) (q + 2) + i * 16));
        if (r >= 0) {
            pAnmObj->mMapData[r] = i | 0x100;
        }
        i++;
    }
}

static inline s32 func_0205b3e0_inline(NNSG3dAnmObj *b) {
    return *((volatile s32 *) (&b->mFrame));
}

void NNSi_G3dAnmCalcNsBma(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx) {
    Unk0205b3e0F *f;
    u8 *e;
    s32 t;
    u32 k;
    u32 n;
    u32 x;
    u32 y;
    u8 *d;
    f = pAnmObj->mResAnm;
    k = f->mUnk_0e;
    t = func_0205b3e0_inline(pAnmObj);
    e = f->mUnk_08;
    d = e + k;
    e = d;
    n = *((u16 *) e) * (u16) dataIdx;
    e += 4;
    t >>= 12;
    e += n;
    x = GetMatColAnmValue_(f, *((u32 *) e), t);
    y = GetMatColAnmValue_(f, *((u32 *) (e + 4)), t);
    pResult->mPrmMatColor0 = pResult->mPrmMatColor0 & 0x8000 | x | y << 16;
    x = GetMatColAnmValue_(f, *((u32 *) (e + 12)), t);
    y = GetMatColAnmValue_(f, *((u32 *) (e + 8)), t);
    pResult->mPrmMatColor1 = pResult->mPrmMatColor1 & 0x8000 | y | x << 16;
    y = GetMatColAnmuAlphaValue_((const NNSG3dResMatCAnm *) f, *((u32 *) (e + 16)), t);
    pResult->mPrmPolygonAttr = pResult->mPrmPolygonAttr & ~0x1f0000 | y << 16;
}

void NNSi_G3dAnmObjInitNsBca(NNSG3dAnmObj *pAnmObj, Unk0205b34cB *pResAnm, NNSG3dResMdl *pResMdl) {
    u32 i;
    u16 *q;

    pAnmObj->mResAnm = pResAnm;
    pAnmObj->mFuncAnm = NNS_G3dFuncAnmJntNsBcaDefault;
    pAnmObj->mNumMapData = pResMdl->mInfo.mNumNode;
    MIi_CpuClear16(0, pAnmObj->mMapData, pAnmObj->mNumMapData * 2);
    if (pResAnm->mUnk_06 > pResMdl->mInfo.mNumNode) {
        pResAnm->mUnk_06 = pResMdl->mInfo.mNumNode;
    }
    q = pResAnm->mUnk_14;
    for (i = 0; i < pResAnm->mUnk_06; i++) {
        pAnmObj->mMapData[i] = (*PTR_AT(u32, pResAnm, q[i]) >> 24) | 0x100;
    }
}

void getMdlTrans_(NNSG3dJntAnmResult *out) {
    NNSG3dRS *rs;
    NNSG3dResDict *nodeInfo;
    NNSG3dResDictEntryHeader *table;
    NNSG3dResNodeData *node;
    const u32 *src;

    rs = NNS_G3dRS;
    nodeInfo = rs->mResNodeInfo;
    table = PTR_AT(NNSG3dResDictEntryHeader, nodeInfo, nodeInfo->mOfsEntry);
    node = PTR_AT(NNSG3dResNodeData, nodeInfo,
                      PTR_AT(NNSG3dResDictEntryHeader, table, table->mSizeUnit * rs->mC[1])->mUnk_04);
    if (node->mFlag & NODE_FLAG_MOVE_OMITTED) {
        out->mFlag |= JOINT_RESULT_BIT_NO_MOVE;
        return;
    }
    src = (const u32 *) node->mTransRotData;
    out->mTrans.x = src[0];
    out->mTrans.y = src[1];
    out->mTrans.z = src[2];
}

const u32 matColorMask_[8] = {0, 0x7fff, 0x7fff0000, 0x7fff7fff, 0x8000, 0xffff, 0x7fff8000, 0x7fffffff};
const u8 pivotUtil_[9][4] = {
    {4, 5, 7, 8}, {3, 5, 6, 8}, {3, 4, 6, 7}, {1, 2, 7, 8}, {0, 2, 6, 8},
    {0, 1, 6, 7}, {1, 2, 4, 5}, {0, 2, 3, 5}, {0, 1, 3, 4},
};
const u8 gRotPivotIndices[9][4] = {
    {4, 5, 7, 8}, {3, 5, 6, 8}, {3, 4, 6, 7}, {1, 2, 7, 8}, {0, 2, 6, 8},
    {0, 1, 6, 7}, {1, 2, 4, 5}, {0, 2, 3, 5}, {0, 1, 3, 4},
};

void getMdlScale_(NNSG3dJntAnmResult *out) {
    NNSG3dRS *rs;
    NNSG3dResDict *nodeInfo;
    NNSG3dResDictEntryHeader *table;
    NNSG3dResNodeData *node;
    s16 *p;
    u8 *c;

    rs = NNS_G3dRS;
    nodeInfo = rs->mResNodeInfo;
    c = rs->mC;
    table = PTR_AT(NNSG3dResDictEntryHeader, nodeInfo, nodeInfo->mOfsEntry);
    node = PTR_AT(NNSG3dResNodeData, nodeInfo,
                      PTR_AT(NNSG3dResDictEntryHeader, table, table->mSizeUnit * c[1])->mUnk_04);
    p = node->mTransRotData;
    if (!(node->mFlag & 1)) {
        p += 6;
    }
    if (!(node->mFlag & 2)) {
        if (node->mFlag & 8) {
            p += 2;
        } else {
            p += 8;
        }
    }
    rs->mFuncJntScale(out, p, c, node->mFlag);
}

void getMdlRot_(NNSG3dJntAnmResult *out) {
    NNSG3dRS *rs;
    u32 k;
    NNSG3dResDict *nodeInfo;
    NNSG3dResDictEntryHeader *table;
    NNSG3dResNodeData *node;
    s16 *p;
    s32 x;
    s32 y;

    rs = NNS_G3dRS;
    nodeInfo = rs->mResNodeInfo;
    table = PTR_AT(NNSG3dResDictEntryHeader, nodeInfo, nodeInfo->mOfsEntry);
    node = PTR_AT(NNSG3dResNodeData, nodeInfo,
                      PTR_AT(NNSG3dResDictEntryHeader, table, table->mSizeUnit * rs->mC[1])->mUnk_04);
    p = node->mTransRotData;
    if (!(node->mFlag & 1)) {
        p += 6;
    }
    if (!(node->mFlag & 2)) {
        if (node->mFlag & 8) {
            k = (node->mFlag & 0xf0) >> 4;
            x = p[0];
            y = p[1];
            MI_Zero36B(&out->mRot);
            out->mRot.mElements[k] = (node->mFlag & 0x100) ? -0x1000 : 0x1000;
            out->mRot.mElements[gRotPivotIndices[k][0]] = x;
            out->mRot.mElements[gRotPivotIndices[k][1]] = y;
            out->mRot.mElements[gRotPivotIndices[k][2]] = (node->mFlag & 0x200) ? -y : y;
            out->mRot.mElements[gRotPivotIndices[k][3]] = (node->mFlag & 0x400) ? -x : x;
        } else {
            out->mRot.mElements[0] = node->mRotFirst;
            out->mRot.mElements[1] = p[0];
            out->mRot.mElements[2] = p[1];
            out->mRot.mElements[3] = p[2];
            out->mRot.mElements[4] = p[3];
            out->mRot.mElements[5] = p[4];
            out->mRot.mElements[6] = p[5];
            out->mRot.mElements[7] = p[6];
            out->mRot.mElements[8] = p[7];
        }
    } else {
        out->mFlag |= 2;
    }
}

static inline s16 func_0205afb4_inline(const TranslationKeyArray *p, u32 k) {
    return *((volatile s16 *) &p->mUnk_00_s16[k]);
}

void getTransData_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    const TranslationKeyArray *p;
    u32 f;
    u32 n;
    u32 i;
    u32 j;
    u32 k;
    s64 e;
    i = frame >> 12;
    p = PTR_AT(const TranslationKeyArray, jntAnm, desc[1]);
    f = desc[0];
    if (f & 0xc0000000) {
        n = (f & 0x1fff0000) >> 16;
        if (f & 0x40000000) {
            if (i & 1) {
                if (i > n) {
                    i = (n >> 1) + 1;
                    goto plain;
                }
                k = i >> 1;
                goto avg;
            }
            i >>= 1;
            goto plain;
        }
        if (i & 3) {
            if (i > n) {
                i = (i & 3) + (n >> 2);
                goto plain;
            }
            if (i & 1) {
                if (i & 2) {
                    j = i >> 2;
                    k = j + 1;
                } else {
                    k = i >> 2;
                    j = k + 1;
                }
                if (f & 0x20000000) {
                    *out = func_0205afb4_inline(p, k) * 3 + p->mUnk_00_s16[j] >> 2;
                } else {
                    e = p->mUnk_00[k];
                    *out = (e << 1) + p->mUnk_00[k] + p->mUnk_00[j] >> 2;
                }
                return;
            }
            k = i >> 2;
            goto avg;
        }
        i >>= 2;
    }
    goto plain;
avg:
    if (f & 0x20000000) {
        *out = p->mUnk_00_s16[k] + (&p->mUnk_00_s16[k])[1] >> 1;
    } else {
        *out = (p->mUnk_00[k] >> 1) + ((&p->mUnk_00[k])[1] >> 1);
    }

    return;
plain:
    if (f & 0x20000000) {
        *out = p->mUnk_00_s16[i];
    } else {
        *out = p->mUnk_00[i];
    }
}

void getTransDataEx_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    const TranslationKeyArray *p;
    s32 w;
    u32 f;
    u32 n;
    u32 i;
    s32 s;
    s32 x;
    s32 m;
    s32 v;
    s32 e;
    s32 g;
    p = PTR_AT(const TranslationKeyArray, jntAnm, desc[1]);
    f = desc[0];
    i = frame >> 12;
    if (i == jntAnm->mNumFrame - 1) {
        if (f & 0xc0000000) {
            if (f & 0x40000000) {
                i = (i & 1) + (i >> 1);
            } else {
                i = (i & 3) + (i >> 2);
            }
        }
        if (jntAnm->mFlag & 2) {
            x = frame & 0xfff;
            if (f & 0x20000000) {
                g = p->mUnk_00_s16[i];
                e = p->mUnk_00_s16[0];
            } else {
                g = p->mUnk_00[i];
                e = p->mUnk_00[0];
            }
            *out = g + (x * (e - g) >> 12);
        } else if (f & 0x20000000) {
            *out = p->mUnk_00_s16[i];
        } else {
            *out = p->mUnk_00[i];
        }
        return;
    }
    if (f & 0xc0000000) {
        n = (f & 0x1fff0000) >> 16;
        if (f & 0x40000000) {
            if (i >= n) {
                i = n >> 1;
                goto plain;
            }
            i >>= 1;
            x = frame & 0x1fff;
            m = 2;
            s = 1;
        } else {
            if (i >= n) {
                i = (i & 3) + (i >> 2);
                goto plain;
            }
            i >>= 2;
            x = frame & 0x3fff;
            m = 4;
            s = 2;
        }
        goto calc;
    }
plain:
    x = frame & 0xfff;

    m = 1;
    s = 0;
calc:
    if (f & 0x20000000) {
        v = p->mUnk_00_s16[i];
        w = (&p->mUnk_00_s16[i])[1];
    } else {
        v = p->mUnk_00[i];
        w = (&p->mUnk_00[i])[1];
    }

    *out = v * m + (x * (w - v) >> 12) >> s;
}

void getScaleData_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    u32 i = frame >> 12;
    u8 *p = (u8 *) jntAnm + desc[1];
    u32 fl = desc[0];
    Unk0205aa80W *q = (Unk0205aa80W *)p;
    Unk0205aa80H *h = (Unk0205aa80H *)p;
    u32 lim;
    u32 j;
    u32 k;

    if (fl & 0xc0000000) {
        lim = (fl & 0x1fff0000) >> 16;
        if (fl & 0x40000000) {
            if (i & 1) {
                if (i > lim) {
                    i = (lim >> 1) + 1;
                    goto L1;
                }
                j = i >> 1;
                goto L2;
            }
            i >>= 1;
            goto L1;
        }
        k = i & 3;
        if (k == 0) {
            goto L3;
        }
        if (i > lim) {
            i = k + (lim >> 2);
            goto L1;
        }
        if (!(i & 1)) {
            goto L4;
        }
        if (i & 2) {
            k = i >> 2;
            j = k + 1;
        } else {
            j = i >> 2;
            k = j + 1;
        }
        if (fl & 0x20000000) {
            out[0] = (h[j].mUnk_00 + h[j].mUnk_00 * 2 + h[k].mUnk_00) >> 2;
            out[1] = (h[j].mUnk_02 + h[j].mUnk_02 * 2 + h[k].mUnk_02) >> 2;
        } else {
            {
                s32 v1 = q[j].mUnk_00;
                out[0] = (((s64) v1 << 1) + v1 + (fl ? q[k].mUnk_00 : q[k].mUnk_00)) >> 2;
            }
            {
                s32 v1 = q[j].mUnk_04;
                s64 v2 = ((s64)v1 << 1) + v1;
                out[1] = (v2 + q[k].mUnk_04) >> 2;
            }
        }
        return;
    L4:
        j = i >> 2;
        goto L2;
    L3:
        i >>= 2;
    }
L1:
    if (fl & 0x20000000) {
        out[0] = h[i].mUnk_00;
        out[1] = h[i].mUnk_02;
    } else {
        out[0] = q[i].mUnk_00;
        out[1] = q[i].mUnk_04;
    }
    return;
L2:
    if (fl & 0x20000000) {
        out[0] = (h[j].mUnk_00 + (h + j)[1].mUnk_00) >> 1;
        out[1] = (h[j].mUnk_02 + (h + j)[1].mUnk_02) >> 1;
    } else {
        out[0] = (q[j].mUnk_00 + (q + j)[1].mUnk_00) >> 1;
        out[1] = (q[j].mUnk_04 + (q + j)[1].mUnk_04) >> 1;
    }
}

void getScaleDataEx_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    u32 n = jntAnm->mNumFrame - 1;
    u8 *p = (u8 *) jntAnm + desc[1];
    Unk0205aa80W *q = (Unk0205aa80W *)p;
    u32 i = frame >> 12;
    Unk0205aa80H *h = (Unk0205aa80H *)p;
    u32 fl = desc[0];
    u32 j;
    u32 lim;
    s32 f;
    s32 w;
    s32 sh;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    if (i == n) {
        if (fl & 0xc0000000) {
            if (fl & 0x40000000) {
                i = (i & 1) + (i >> 1);
            } else {
                i = (i & 3) + (i >> 2);
            }
        }
        if (jntAnm->mFlag & 2) {
            j = 0;
            goto L2;
        }
        if (fl & 0x20000000) {
            out[0] = h[i].mUnk_00;
            out[1] = h[i].mUnk_02;
        } else {
            out[0] = q[i].mUnk_00;
            out[1] = q[i].mUnk_04;
        }
        return;
    }
    if (fl & 0xc0000000) {
        lim = (fl & 0x1fff0000) >> 16;
        if (fl & 0x40000000) {
            if (i >= lim) {
                i = lim >> 1;
                j = i + 1;
                goto L2;
            }
            i >>= 1;
            j = i + 1;
            f = frame & 0x1fff;
            w = 2;
            sh = 1;
        } else {
            if (i >= lim) {
                i = (i & 3) + (i >> 2);
                j = i + 1;
                goto L2;
            }
            i >>= 2;
            j = i + 1;
            f = frame & 0x3fff;
            w = 4;
            sh = 2;
        }
        goto L3;
    }
    j = i + 1;
L2:
    f = frame & 0xfff;

    w = 1;
    sh = 0;
L3:
    if (fl & 0x20000000) {
        x0 = h[i].mUnk_00;
        x1 = h[i].mUnk_02;
        y0 = h[j].mUnk_00;
        y1 = h[j].mUnk_02;
    } else {
        x0 = q[i].mUnk_00;
        x1 = q[i].mUnk_04;
        y0 = q[j].mUnk_00;
        y1 = q[j].mUnk_04;
    }

    out[0] = x0 * w + (f * (y0 - x0) >> 12) >> sh;
    out[1] = x1 * w + (f * (y1 - x1) >> 12) >> sh;
}

void getRotDataEx_(MtxFx33 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm) {
    u32 i;
    u32 n;
    const s16 *p5;
    const s16 *p4;
    u32 fl;
    u32 j;
    u32 lim;
    s32 f;
    s32 w;
    u16 *p8;
    MtxFx33 u;
    MtxFx33 v;
    u32 t;

    i = frame >> 12;
    n = jntAnm->mNumFrame - 1;
    p5 = PTR_AT(const s16, jntAnm, jntAnm->mOfsRot3);
    fl = desc[0];
    p4 = PTR_AT(const s16, jntAnm, jntAnm->mOfsRot5);
    p8 = PTR_AT(u16, jntAnm, desc[1]);
    if (i == n) {
        if (fl & 0xc0000000) {
            if (fl & 0x40000000) {
                i = (i & 1) + (i >> 1);
            } else {
                i = (i & 3) + (i >> 2);
            }
        }
        if (jntAnm->mFlag & 2) {
            j = 0;
            goto L2;
        }
        if (!getRotDataByIdx_(out, p5, p4, p8[i])) {
            return;
        }
        {
            s32 a5 = out->mElements[5];
            s32 a0 = out->mElements[0];
            s32 a2 = out->mElements[2];
            s32 a3 = out->mElements[3];
            s32 a1 = out->mElements[1];
            s32 a4 = out->mElements[4];
            out->mElements[6] = a1 * a5 - a2 * a4 >> 12;
            out->mElements[7] = a2 * a3 - a0 * a5 >> 12;
            out->mElements[8] = a0 * a4 - a1 * a3 >> 12;
        }
        return;
    }
    if (fl & 0xc0000000) {
        lim = (fl & 0x1fff0000) >> 16;
        if (fl & 0x40000000) {
            if (i >= lim) {
                i = lim >> 1;
                j = i + 1;
                goto L1;
            }
            i >>= 1;
            j = i + 1;
            f = frame & 0x1fff;
            w = 2;
        } else {
            if (i >= lim) {
                i = (i & 3) + (i >> 2);
                j = i + 1;
                goto L1;
            }
            i >>= 2;
            j = i + 1;
            f = frame & 0x3fff;
            w = 4;
        }
        goto L3;
    }
    j = i + 1;
L1:
L2:
    f = frame & 0xfff;

    w = 1;
L3:
    t = 0;
    t |= getRotDataByIdx_(&u, p5, p4, p8[i]);

    t |= getRotDataByIdx_(&v, p5, p4, p8[j]);
    out->mElements[0] = u.mElements[0] * w + (f * (v.mElements[0] - u.mElements[0]) >> 12);
    out->mElements[1] = u.mElements[1] * w + (f * (v.mElements[1] - u.mElements[1]) >> 12);
    out->mElements[2] = u.mElements[2] * w + (f * (v.mElements[2] - u.mElements[2]) >> 12);
    out->mElements[3] = u.mElements[3] * w + (f * (v.mElements[3] - u.mElements[3]) >> 12);
    out->mElements[4] = u.mElements[4] * w + (f * (v.mElements[4] - u.mElements[4]) >> 12);
    out->mElements[5] = u.mElements[5] * w + (f * (v.mElements[5] - u.mElements[5]) >> 12);
    VEC_Normalize(&out->mRows[0], &out->mRows[0]);
    VEC_Normalize(&out->mRows[1], &out->mRows[1]);
    switch (t) {
        case 0:
            out->mElements[6] = u.mElements[6] * w + (f * (v.mElements[6] - u.mElements[6]) >> 12);
            out->mElements[7] = u.mElements[7] * w + (f * (v.mElements[7] - u.mElements[7]) >> 12);
            out->mElements[8] = u.mElements[8] * w + (f * (v.mElements[8] - u.mElements[8]) >> 12);
            VEC_Normalize(&out->mRows[2], &out->mRows[2]);
            break;

        default: {
            s32 a5 = out->mElements[5];
            s32 a0 = out->mElements[0];
            s32 a3 = out->mElements[3];
            s32 a1 = out->mElements[1];
            s32 a2 = out->mElements[2];
            s32 a4 = out->mElements[4];
            out->mElements[6] = a1 * a5 - a2 * a4 >> 12;
            out->mElements[7] = a2 * a3 - a0 * a5 >> 12;
            out->mElements[8] = a0 * a4 - a1 * a3 >> 12;
        } break;
    }
}

void *GetFileEntryByIndex(NNSG3dResFileHeader *a, u32 b) {
    Unk0205a70cB *p = PTR_AT(Unk0205a70cB, a, *PTR_AT(s32, a, a->mHeaderSize));
    NNSG3dResDictEntryHeader *d = PTR_AT(NNSG3dResDictEntryHeader, &p->mUnk_08, p->mUnk_08.mOfsEntry);
    s32 *e = PTR_AT(s32, d->mData, d->mSizeUnit * b);

    if (e != 0) {
        return (u8 *) p + *e;
    }
    return 0;
}
