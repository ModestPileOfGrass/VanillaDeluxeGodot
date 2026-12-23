#pragma once

#include "types.h"
#include "render_object_resources_2.h"
#include "render_object_resources_5.h"

typedef struct NNSG3dResAnmHeader NNSG3dResAnmHeader;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dAnmObjInitFunc {
    /* 00 */ u8 mUnk_00;
    /* 02 */ u16 mCategory1;
    /* 04 */ void (*mUnk_04)(NNSG3dAnmObj *, const NNSG3dResAnmHeader *, const NNSG3dResMdl *);
} NNSG3dAnmObjInitFunc;

extern NNSG3dFuncAnm NNS_G3dFuncAnmJntNsBcaDefault;
extern NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBmaDefault;
extern NNSG3dFuncAnm NNS_G3dFuncAnmVisNsBvaDefault;
extern NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBtpDefault;
extern NNSG3dFuncAnm NNS_G3dFuncAnmMatNsBtaDefault;

void NNS_G3dRenderObjRemoveAnmObj(NNSG3dRenderObj *pRenderObj, NNSG3dAnmObj *pAnmObj);
BOOL removeLink_(NNSG3dAnmObj **head, NNSG3dAnmObj *item);
void NNS_G3dRenderObjAddAnmObj(NNSG3dRenderObj *pRenderObj, NNSG3dAnmObj *pAnmObj);
void addLink_(NNSG3dAnmObj **head, NNSG3dAnmObj *item);
void NNS_G3dRenderObjInit(NNSG3dRenderObj *renderObj, NNSG3dResMdl *resMdl);
void NNS_G3dAnmObjInit(NNSG3dAnmObj *a, const NNSG3dResAnmHeader *b, const NNSG3dResMdl *c, const NNSG3dResTex *d);

#ifdef __cplusplus
}
#endif
