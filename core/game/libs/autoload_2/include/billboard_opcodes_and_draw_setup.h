#pragma once

#include "types.h"
#include "render_object_resources_5.h"

typedef struct NNSG3dRS NNSG3dRS;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02059950T {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u8 mUnk_04[20];
    /* 18 */ u32 mUnk_18;
    /* 1c */ u32 mUnk_1c;
    /* 20 */ s16 mUnk_20;
    /* 22 */ s16 mUnk_22;
    /* 24 */ u32 mUnk_24;
    /* 28 */ u32 mUnk_28;
    /* 2c */ u16 mUnk_2c;
    /* 2e */ u16 mUnk_2e;
    /* 30 */ u32 mUnk_30;
    /* 34 */ u32 mUnk_34;
} Unk02059950T;

void NNSi_G3dFuncSbc_BBY(NNSG3dRS *state, u32 mode);
void NNSi_G3dFuncSbc_BB(NNSG3dRS *state, u32 mode);
void SbcUpdateHintVec_(u32 *a, NNSG3dAnmObj *b);
void NNS_G3dDraw1Mat1Shp(NNSG3dResMdl *resMdl, s32 matId, s32 shpId, s32 sendMat);
void NNS_G3dGeUseFastDma(s32 enabled);
BOOL NNS_G3dResDefaultSetup(u32 *file);
void NNS_G3dInit(void);
void NNS_G3dGetCurrentMtx(void *pos, void *vec);
void NNS_G3dMdlSetMdlFogEnableFlagAll(NNSG3dResMdl *mdl, s32 flag);
void NNS_G3dMdlSetMdlAlphaAll(NNSG3dResMdl *mdl, u32 alpha);
void NNS_G3dMdlSetMdlPolygonIDAll(NNSG3dResMdl *mdl, u32 polygonId);
void NNS_G3dMdlSetMdlPolygonModeAll(NNSG3dResMdl *mdl, u32 polyMode);
void NNS_G3dMdlSetMdlLightEnableFlagAll(NNSG3dResMdl *mdl, u32 light);
void NNS_G3dMdlSetMdlAmbAll(NNSG3dResMdl *mdl, u32 color);
void NNS_G3dMdlSetMdlDiffAll(NNSG3dResMdl *mdl, u32 color);

#ifdef __cplusplus
}
#endif
