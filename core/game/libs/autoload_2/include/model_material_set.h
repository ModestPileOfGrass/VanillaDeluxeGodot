#pragma once

#include "types.h"
#include "render_object_resources_2.h"

typedef struct NNSG3dResMdl NNSG3dResMdl;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResDictEntryHeader {
    /* 00 */ u16 mSizeUnit;
    /* 02 */ u16 mOfsName;
    union {
        /* 04 */ u8 mData[4];
        /* 04 */ u32 mUnk_04;
    };
} NNSG3dResDictEntryHeader;

#define POLYATTR_FOG_BIT 0x8000

typedef struct NNSG3dResMatData {
    /* 00 */ u16 mItemTag;
    /* 02 */ u16 mSize;
    /* 04 */ u32 mDiffAmb;
    /* 08 */ u32 mSpecEmi;
    /* 0c */ u32 mPolyAttr; // bits 16-20 are the alpha
    /* 10 */ u32 mPolyAttrMask;
    /* 14 */ u32 mTexImageParam;
    /* 18 */ u32 mTexImageParamMask;
    /* 1c */ u16 mTexPlttBase;
    /* 1e */ u16 mFlag; // bits 0-3, 5 and 13 are tested
    /* 20 */ u16 mOrigWidth;
    /* 22 */ u16 mOrigHeight;
    /* 24 */ s32 mMagW;
    /* 28 */ s32 mMagH;
    /* 2c */ u32 mTexMtxData[1]; // optional texture matrix words follow
} NNSG3dResMatData;

void NNS_G3dMdlSetMdlFogEnableFlag(NNSG3dResMdl *mdl, u32 matId, s32 flag);

#ifdef __cplusplus
}
#endif

typedef struct NNSG3dResMdl NNSG3dResMdl;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0205a094E {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
} Unk0205a094E;

void NNS_G3dMdlSetMdlAlpha(NNSG3dResMdl *mdl, s32 matId, u32 alpha);
void NNS_G3dMdlSetMdlPolygonID(NNSG3dResMdl *mdl, s32 matId, u32 polygonId);
void NNS_G3dMdlSetMdlPolygonMode(NNSG3dResMdl *mdl, s32 matId, u32 polyMode);
void NNS_G3dMdlSetMdlLightEnableFlag(NNSG3dResMdl *mdl, s32 matId, u32 light);
void NNS_G3dMdlSetMdlEmi(NNSG3dResMdl *mdl, s32 matId, u32 color);
void NNS_G3dMdlSetMdlAmb(NNSG3dResMdl *mdl, s32 matId, u32 color);
void NNS_G3dMdlSetMdlDiff(NNSG3dResMdl *mdl, s32 matId, u32 color);
void CombineOrClearPolyAttrMasks(NNSG3dResMdl *a, s32 b, u32 c);
void CombineOrClearAllMaterialFlags(NNSG3dResMdl *a, s32 b, u16 c);

#ifdef __cplusplus
}
#endif
