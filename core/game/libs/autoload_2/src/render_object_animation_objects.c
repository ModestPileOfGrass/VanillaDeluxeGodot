#include "render_object_animation_objects.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_resources.h"
#include "animation_object_calc.h"
#include "model_draw_state.h"
#include "animation_blend_and_joint_calc.h"

typedef void (*Unk02057e20Fn)(NNSG3dAnmObj *, const NNSG3dResAnmHeader *, const NNSG3dResMdl *);
NNSG3dFuncAnmBlendMat NNS_G3dFuncBlendMatDefault = NNSi_G3dAnmBlendMat;
NNSG3dFuncAnmBlendJnt NNS_G3dFuncBlendJntDefault = NNSi_G3dAnmBlendJnt;
NNSG3dFuncAnmBlendVis NNS_G3dFuncBlendVisDefault = NNSi_G3dAnmBlendVis;
NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBmaDefault = (NNSG3dFuncAnm) NNSi_G3dAnmCalcNsBma;
NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBtpDefault = (NNSG3dFuncAnm) NNSi_G3dAnmCalcNsBtp;
NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBtaDefault = (NNSG3dFuncAnm) NNSi_G3dAnmCalcNsBta;
NNSG3dFuncAnm NNS_G3dFuncAnmJntNsBcaDefault = (NNSG3dFuncAnm) NNSi_G3dAnmCalcNsBca;
NNSG3dFuncAnm NNS_G3dFuncAnmVisNsBvaDefault = (NNSG3dFuncAnm) NNSi_G3dAnmCalcNsBva;
NNSG3dAnmObjInitFunc NNS_G3dAnmObjInitFuncArray[10] = {{0x4d, 0x4d41, (Unk02057e20Fn) NNSi_G3dAnmObjInitNsBma},
                                  {0x4d, 0x5450, (Unk02057e20Fn) NNSi_G3dAnmObjInitNsBtp},
                                  {0x4d, 0x5441, (Unk02057e20Fn) NNSi_G3dAnmObjInitNsBta},
                                  {0x56, 0x5641, (Unk02057e20Fn) NNSi_G3dAnmObjInitNsBva},
                                  {0x4a, 0x4341, (Unk02057e20Fn) NNSi_G3dAnmObjInitNsBca}};
u32 NNS_G3dAnmFmtNum = 5;

void NNS_G3dAnmObjInit(NNSG3dAnmObj *a, const NNSG3dResAnmHeader *b, const NNSG3dResMdl *c, const NNSG3dResTex *d) {
    u32 e;

    a->mFrame = 0;
    a->mResAnm = b;
    a->mNext = 0;
    a->mPriority = 0x7f;
    a->mRatio = 0x1000;
    a->mResTex = d;
    for (e = 0; e < NNS_G3dAnmFmtNum; e++) {
        if (b->mCategory0 == NNS_G3dAnmObjInitFuncArray[e].mUnk_00 && b->mCategory1 == NNS_G3dAnmObjInitFuncArray[e].mCategory1) {
            NNS_G3dAnmObjInitFuncArray[e].mUnk_04(a, b, c);
            return;
        }
    }
}

void NNS_G3dRenderObjInit(NNSG3dRenderObj *renderObj, NNSG3dResMdl *resMdl) {
    MIi_CpuClear32(0, renderObj, 0x54);
    renderObj->mFuncBlendMat = NNS_G3dFuncBlendMatDefault;
    renderObj->mFuncBlendJnt = NNS_G3dFuncBlendJntDefault;
    renderObj->mFuncBlendVis = NNS_G3dFuncBlendVisDefault;
    renderObj->mResMdl = resMdl;
}

void addLink_(NNSG3dAnmObj **head, NNSG3dAnmObj *item) {
    NNSG3dAnmObj *c;
    NNSG3dAnmObj *d;
    NNSG3dAnmObj *e;

    c = *head;
    if (c == 0) {
        *head = item;
        return;
    }
    d = c->mNext;
    if (d == 0) {
        if (c->mPriority > item->mPriority) {
            e = item;
            while (e->mNext != 0) {
                e = e->mNext;
            }
            e->mNext = c;
            *head = item;
            return;
        }
        c->mNext = item;
        return;
    }
    while (d != 0) {
        if (d->mPriority >= item->mPriority) {
            e = item;
            while (e->mNext != 0) {
                e = e->mNext;
            }
            c->mNext = item;
            e->mNext = d;
            return;
        }
        c = d;
        d = d->mNext;
    }
    c->mNext = item;
}

void NNS_G3dRenderObjAddAnmObj(NNSG3dRenderObj *pRenderObj, NNSG3dAnmObj *pAnmObj) {
    void *c;

    c = pAnmObj->mResAnm;
    switch (*(u8 *) c) {
    case 'M':
        updateHintVec_(pRenderObj->mHintMatAnmExist, pAnmObj);
        addLink_(&pRenderObj->mAnmMat, pAnmObj);
        break;
    case 'J':
        updateHintVec_(pRenderObj->mHintJntAnmExist, pAnmObj);
        addLink_(&pRenderObj->mAnmJnt, pAnmObj);
        break;
    case 'V':
        updateHintVec_(pRenderObj->mHintVisAnmExist, pAnmObj);
        addLink_(&pRenderObj->mAnmVis, pAnmObj);
        break;
    }
}

BOOL removeLink_(NNSG3dAnmObj **head, NNSG3dAnmObj *item) {
    NNSG3dAnmObj *d;
    NNSG3dAnmObj *c;

    c = *head;
    if (c == 0) {
        return 0;
    }
    if (c == item) {
        *head = c->mNext;
        item->mNext = 0;
        return 1;
    }
    d = c->mNext;
    while (d != 0) {
        if (d == item) {
            c->mNext = d->mNext;
            d->mNext = 0;
            return 1;
        }
        c = d;
        d = d->mNext;
    }
    return 0;
}

void NNS_G3dRenderObjRemoveAnmObj(NNSG3dRenderObj *pRenderObj, NNSG3dAnmObj *pAnmObj) {
    if (removeLink_(&pRenderObj->mAnmMat, pAnmObj) || removeLink_(&pRenderObj->mAnmJnt, pAnmObj) ||
        removeLink_(&pRenderObj->mAnmVis, pAnmObj)) {
        pRenderObj->mFlag |= 0x10;
    }
}
