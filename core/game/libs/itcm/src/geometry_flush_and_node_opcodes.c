#include "geometry_flush_and_node_opcodes.h"
#include "linked_list_ops.h"
#include "animation_object_calc.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_3.h"
#include "model_draw_state.h"
#include "geometry_buffer_op_write.h"

typedef struct Unk027e00c8 {
    u8 mUnk_00[0x94];
    u32 mUnk_94;
    u32 mUnk_98;
    u32 mUnk_9c;
} Unk027e00c8;

extern void (*NNS_G3dFuncSbcMatTable[])(NNSG3dRS *a, void *b, NNSG3dResMatData *c, u32 d);
#include "autoload_3/model_render_state.h"
#include "autoload_3/geometry_buffer_state.h"
#include "geometry_render_state_2.h"
#include "zero_36_bytes.h"

void MI_SendGXCommandAsyncFast(u32 a, void *b, u32 c, void (*d)(u32), u32 e);
struct MtxFx33;

static inline NNSG3dResDictEntryHeader *func_01ff9898_inline(NNSG3dResDictEntryHeader *e, u32 i) {
    return PTR_AT(NNSG3dResDictEntryHeader, e, e->mSizeUnit * i);
}

void NNSi_G3dFuncSbc_NODEDESC(NNSG3dRS *renderState, u32 option) {
    s32 y;
    s32 z;
    u32 x;
    u32 x2;
    u32 x3;
    u32 t;
    u32 t2;
    u32 h;
    u32 i;
    u32 c;
    u32 n;
    NNSG3dJntAnmResult *r;
    NNSG3dResDictEntryHeader *e;
    NNSG3dResDict *d;
    s16 *f;
    NNSG3dResNodeData *nd;
    s32 l;
    u32 o;
    NNSG3dRenderObj *q;
    s32 w;
    i = renderState->mC[1];
    n = 4;
    renderState->mCurrentNodeDesc = i;
    renderState->mFlag |= 0x10;
    h = renderState->mFlag;
    if (h & 0x400) {
        if (option == 0x40 || option == 0x60) {
            n++;
        }
        if (option == 0x20 || option == 0x60) {
            n++;
            if (!(h & 0x100)) {
                x = renderState->mC[4];
                NNS_G3dGeBufferOP_N(0x14, &x, 1);
            }
        }
        renderState->mC += n;
        return;
    }
    if (option == 0x40 || option == 0x60) {
        if (option == 0x40) {
            x2 = renderState->mC[4];
        } else {
            x2 = renderState->mC[5];
        }
        n++;
        if (!(renderState->mFlag & 0x100)) {
            NNS_G3dGeBufferOP_N(0x14, &x2, 1);
        }
    }
    renderState->mJntAnmResult = &renderState->mTmpJntAnmResult;
    c = (renderState->mCbVecFunc[6]) ? (renderState->mCbVecTiming[6]) : (0);
    if (c == 1) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[6](renderState);
        c = (renderState->mCbVecFunc[6]) ? (renderState->mCbVecTiming[6]) : (0);
        t = renderState->mFlag & 0x40;
    } else {
        t = 0;
    }
    if (!t) {
        q = renderState->mRenderObj;
        if (q->mRecJntAnm) {
            r = q->mRecJntAnm + i;
            t = !(renderState->mFlag & 0x80);
        } else {
            r = &renderState->mTmpJntAnmResult;
            t = 0;
        }
        if (!t) {
            r->mFlag = 0;
            q = renderState->mRenderObj;
            if (!q->mAnmJnt || !q->mFuncBlendJnt(r, q->mAnmJnt, i)) {
                d = renderState->mResNodeInfo;
                o = d->mOfsEntry;
                e = PTR_AT(NNSG3dResDictEntryHeader, d, o);
                e = func_01ff9898_inline(e, i);
                nd = PTR_AT(NNSG3dResNodeData, d, e->mUnk_04);
                f = nd->mTransRotData;
                if (nd->mFlag & 1) {
                    r->mFlag |= 4;
                } else {
                    r->mTrans.x = ((s32 *) f)[0];
                    r->mTrans.y = ((s32 *) f)[1];
                    r->mTrans.z = ((s32 *) f)[2];
                    f += 6;
                }
                l = nd->mFlag;
                if (l & 2) {
                    r->mFlag |= 2;
                } else if (l & 8) {
                    w = (l & 0xf0) >> 4;
                    y = f[0];
                    z = f[1];
                    MI_Zero36B(r->mRot.mElements);
                    f += 2;
                    r->mRot.mElements[w] = (nd->mFlag & 0x100) ? (-0x1000) : (0x1000);
                    r->mRot.mElements[pivotUtil_[w][0]] = y;
                    r->mRot.mElements[pivotUtil_[w][1]] = z;
                    if (nd->mFlag & 0x200) {
                        z = -z;
                    }
                    r->mRot.mElements[pivotUtil_[w][2]] = z;
                    if (nd->mFlag & 0x400) {
                        y = -y;
                    }
                    r->mRot.mElements[pivotUtil_[w][3]] = y;
                } else {
                    r->mRot.mElements[0] = nd->mRotFirst;
                    r->mRot.mElements[1] = f[0];
                    r->mRot.mElements[2] = f[1];
                    r->mRot.mElements[3] = f[2];
                    r->mRot.mElements[4] = f[3];
                    r->mRot.mElements[5] = f[4];
                    r->mRot.mElements[6] = f[5];
                    r->mRot.mElements[7] = f[6];
                    r->mRot.mElements[8] = f[7];
                    f += 8;
                }
                renderState->mFuncJntScale(r, f, renderState->mC, nd->mFlag);
            }
        }
        renderState->mJntAnmResult = r;
    }
    if (c == 2) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[6](renderState);
        c = (renderState->mCbVecFunc[6]) ? (renderState->mCbVecTiming[6]) : (0);
        t = renderState->mFlag & 0x40;
    } else {
        t = 0;
    }
    if (!t && !(renderState->mFlag & 0x100)) {
        renderState->mFuncJntMtx(renderState->mJntAnmResult);
    }
    renderState->mJntAnmResult = 0;
    t2 = 0;
    if (c == 3) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[6](renderState);
        t2 = renderState->mFlag & 0x40;
    }
    if (option == 0x20 || option == 0x60) {
        n++;
        if (!t2 && !(renderState->mFlag & 0x100)) {
            x3 = renderState->mC[4];
            NNS_G3dGeBufferOP_N(0x13, &x3, 1);
        }
    }
    renderState->mC += n;
}

void NNSi_G3dFuncSbc_NODE(NNSG3dRS *a) {
    u32 c;
    u32 t;
    u32 i;
    NNSG3dRenderObj *q;

    if (!(a->mFlag & 0x200)) {
        a->mCurrentNode = a->mC[1];
        i = a->mCurrentNode;
        a->mFlag |= 4;
        a->mVisAnmResult = &a->mTmpVisAnmResult;
        c = a->mCbVecFunc[2] ? a->mCbVecTiming[2] : 0;
        if (c == 1) {
            a->mFlag &= ~0x40;
            a->mCbVecFunc[2](a);
            c = a->mCbVecFunc[2] ? a->mCbVecTiming[2] : 0;
            t = a->mFlag & 0x40;
        } else {
            t = 0;
        }
        if (!t) {
            q = a->mRenderObj;
            if (!q->mAnmVis || !(q->mHintVisAnmExist[i >> 5] & (1 << (i & 31))) ||
                !q->mFuncBlendVis(a->mVisAnmResult, q->mAnmVis, i)) {
                a->mVisAnmResult->mIsVisible = a->mC[2] & 1;
            }
        }
        if (c == 2) {
            a->mFlag &= ~0x40;
            a->mCbVecFunc[2](a);
            c = a->mCbVecFunc[2] ? a->mCbVecTiming[2] : 0;
            t = a->mFlag & 0x40;
        } else {
            t = 0;
        }
        if (!t) {
            if (a->mVisAnmResult->mIsVisible) {
                a->mFlag |= 1;
            } else {
                a->mFlag &= ~1;
            }
        }
        if (c == 3) {
            a->mFlag &= ~0x40;
            a->mCbVecFunc[2](a);
        }
    }
    a->mC += 3;
}

void NNSi_G3dFuncSbc_MTX(NNSG3dRS *a) {
    u32 c;
    u32 t;
    u32 x;
    u32 h;

    h = a->mFlag;
    if (!(h & 0x200) && (h & 1)) {
        c = a->mCbVecFunc[3] ? a->mCbVecTiming[3] : 0;
        if (c == 1) {
            a->mFlag &= ~0x40;
            a->mCbVecFunc[3](a);
            c = a->mCbVecFunc[3] ? a->mCbVecTiming[3] : 0;
            t = a->mFlag & 0x40;
        } else {
            t = 0;
        }
        if (!t) {
            x = a->mC[1];
            if (!(a->mFlag & 0x100)) {
                NNS_G3dGeBufferOP_N(0x14, &x, 1);
            }
        }
        if (c == 3) {
            a->mFlag &= ~0x40;
            a->mCbVecFunc[3](a);
        }
    }
    a->mC += 2;
}

void NNSi_G3dFuncSbc_MAT_InternalDefault(NNSG3dRS *renderState, u32 option, NNSG3dResMatData *matData,
                                         u32 materialIndex) {
    NNSG3dMatAnmResult *r;
    u32 m[7];
    u32 e;
    u32 t;
    u32 *w;
    NNSG3dRenderObj *q;
    NNSG3dMatAnmResult *k;
    NNSG3dResMat *p;
    NNSG3dResDictEntryHeader *g;
    u32 h;
    NNSG3dResDictEntryHeader *f;
    NNSG3dResMatData *md;
    renderState->mCurrentMat = materialIndex;
    renderState->mFlag |= 8;
    renderState->mMatAnmResult = &renderState->mTmpMatAnmResult;
    e = (renderState->mCbVecFunc[4]) ? (renderState->mCbVecTiming[4]) : (0);
    if (e == 1) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[4](renderState);
        e = (renderState->mCbVecFunc[4]) ? (renderState->mCbVecTiming[4]) : (0);
        t = renderState->mFlag & 0x40;
    } else {
        t = 0;
    }
    if (!t) {
        k = renderState->mRenderObj->mRecMatAnm;
        if (k && !(renderState->mFlag & 0x80)) {
            r = k + materialIndex;
        } else {
            if (option == 0x20 || option == 0x40) {
                if (renderState->mIsMatCached[materialIndex >> 5] & 1 << (materialIndex & 31)) {
                    if (k) {
                        r = k + materialIndex;
                    } else {
                        r = NNS_G3dRSOnGlb.mMatCache + materialIndex;
                    }
                    goto done;
                }
            }
            if (k) {
                renderState->mIsMatCached[materialIndex >> 5] |= 1 << (materialIndex & 31);
                r = renderState->mRenderObj->mRecMatAnm + materialIndex;
            } else if (option == 0x40) {
                renderState->mIsMatCached[materialIndex >> 5] |= 1 << (materialIndex & 31);
                r = NNS_G3dRSOnGlb.mMatCache + materialIndex;
            } else {
                r = &renderState->mTmpMatAnmResult;
            }
            r->mFlag = 0;
            p = renderState->mResMat;
            g = PTR_AT(NNSG3dResDictEntryHeader, &p->mDict, p->mDict.mOfsEntry);
            f = PTR_AT(NNSG3dResDictEntryHeader, g, g->mSizeUnit * materialIndex);
            g = f;
            md = PTR_AT(NNSG3dResMatData, p, g->mUnk_04);
            if (md->mFlag & 0x20) {
                r->mFlag |= 0x20;
            }
            r->mPrmMatColor0 = NNS_G3dGlb.mPrmMatColor0 & ~matColorMask_[matData->mFlag >> 6 & 7] |
                               matData->mDiffAmb & matColorMask_[matData->mFlag >> 6 & 7];
            r->mPrmMatColor1 = NNS_G3dGlb.mPrmMatColor1 & ~matColorMask_[matData->mFlag >> 9 & 7] |
                               matData->mSpecEmi & matColorMask_[matData->mFlag >> 9 & 7];
            r->mPrmPolygonAttr =
                NNS_G3dGlb.mPrmPolygonAttr & ~matData->mPolyAttrMask | matData->mPolyAttr & matData->mPolyAttrMask;
            r->mPrmTexImage = matData->mTexImageParam;
            r->mPrmTexPltt = matData->mTexPlttBase;
            if (matData->mFlag & 1) {
                w = matData->mTexMtxData;
                if (!(matData->mFlag & 2)) {
                    r->mScaleST[0] = w[0];
                    r->mScaleST[1] = w[1];
                    w += 2;
                } else {
                    r->mFlag |= 1;
                }
                if (!(matData->mFlag & 4)) {
                    r->mSinCosR[0] = *((s16 *) w);
                    r->mSinCosR[1] = *((s16 *) w + 1);
                    w += 1;
                } else {
                    r->mFlag |= 2;
                }
                if (!(matData->mFlag & 8)) {
                    r->mTransST[0] = w[0];
                    r->mTransST[1] = w[1];
                } else {
                    r->mFlag |= 4;
                }
                r->mFlag |= 8;
            }
            q = renderState->mRenderObj;
            if (q->mAnmMat && q->mHintMatAnmExist[materialIndex >> 5] & 1 << (materialIndex & 31)) {
                q->mFuncBlendMat(r, q->mAnmMat, materialIndex);
            }
            if (r->mFlag & 0x18) {
                r->mOrigWidth = matData->mOrigWidth;
                r->mOrigHeight = matData->mOrigHeight;
                r->mMagW = matData->mMagW;
                r->mMagH = matData->mMagH;
            }
        }
    done:
        renderState->mMatAnmResult = r;
    }
    if (e == 2) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[4](renderState);
        e = (renderState->mCbVecFunc[4]) ? (renderState->mCbVecTiming[4]) : (0);
        t = renderState->mFlag & 0x40;
    } else {
        t = 0;
    }
    if (!t) {
        r = renderState->mMatAnmResult;
        h = r->mPrmPolygonAttr;
        if (h & 0x1f0000) {
            if (r->mFlag & 0x20) {
                r->mPrmPolygonAttr = h & ~0x1f0000;
            }
            renderState->mFlag &= ~2;
            if (!(renderState->mFlag & 0x100)) {
                m[0] = 0x293130;
                m[1] = r->mPrmMatColor0;
                m[2] = r->mPrmMatColor1;
                m[3] = r->mPrmPolygonAttr;
                m[4] = 0x2b2a;
                m[5] = r->mPrmTexImage;
                m[6] = r->mPrmTexPltt;
                NNS_G3dGeBufferOP_N(m[0], &m[1], 6);
                if (r->mFlag & 0x18) {
                    renderState->mFuncTexMtx(r);
                }
            }
        } else {
            renderState->mFlag |= 2;
        }
    }
    if (e == 3) {
        renderState->mFlag &= ~0x40;
        renderState->mCbVecFunc[4](renderState);
    }
}

void NNSi_G3dFuncSbc_MAT(NNSG3dRS *renderState, void *option) {
    u32 h;
    NNSG3dResMat *d;
    NNSG3dResDictEntryHeader *e;
    NNSG3dResMatData *f;
    u32 c;

    h = renderState->mFlag;
    if ((h & 0x200) == 0) {
        c = *(&renderState->mC[1]);
        if ((h & 1) != 0 || (h & 8) == 0 || c != renderState->mCurrentMat) {
            d = renderState->mResMat;
            e = PTR_AT(NNSG3dResDictEntryHeader, &d->mDict, d->mDict.mOfsEntry);
            f = PTR_AT(NNSG3dResMatData, d, PTR_AT(NNSG3dResDictEntryHeader, e, e->mSizeUnit * c)->mUnk_04);
            NNS_G3dFuncSbcMatTable[f->mItemTag](renderState, option, f, c);
        }
    }
    renderState->mC += 2;
}

void NNS_G3dGeWaitSendDL(void) {
    while (NNS_G3dFlagGXDmaAsync != 0) {
    }
}

void NNS_G3dGeSendDL(u32 *commands, u32 commandLength) {
    if (commandLength < 0x100 || GXi_DmaId == -1) {
        NNS_G3dGeBufferOP_N(commands[0], commands + 1, (commandLength >> 2) - 1);
        return;
    }
    NNS_G3dGeFlushBuffer();
    NNS_G3dFlagGXDmaAsync = 1;
    if (NNS_G3dFlagUseFastDma != 0) {
        MI_SendGXCommandAsyncFast(GXi_DmaId, commands, commandLength, (void (*)(u32)) ClearFirstWord,
                                  (u32) &NNS_G3dFlagGXDmaAsync);
    } else {
        MI_SendGXCommandAsync(GXi_DmaId, commands, commandLength, (void (*)(u32)) ClearFirstWord,
                              (u32) &NNS_G3dFlagGXDmaAsync);
    }
}

void NNS_G3dGeFlushBuffer(void) {
    if (NNS_G3dFlagGXDmaAsync != 0) {
        NNS_G3dGeWaitSendDL();
    }
    if (NNS_G3dGeBuffer != 0 && NNS_G3dGeBuffer->mUnk_00 != 0) {
        MIi_CpuSend32(NNS_G3dGeBuffer->mUnk_04, (void *) HW_PTR(0x04000400), NNS_G3dGeBuffer->mUnk_00 << 2);
        NNS_G3dGeBuffer->mUnk_00 = 0;
    }
}
