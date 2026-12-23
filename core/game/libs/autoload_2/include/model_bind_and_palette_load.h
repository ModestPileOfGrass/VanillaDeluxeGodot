#pragma once

#include "types.h"
#include "render_object_resources_2.h"

typedef struct NNSG3dResMat NNSG3dResMat;
typedef struct NNSG3dResMdl NNSG3dResMdl;
typedef struct NNSG3dResMdlSet NNSG3dResMdlSet;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResDictPlttData {
    /* 00 */ u16 mOffset;
    /* 02 */ u16 mFlag;
} NNSG3dResDictPlttData;

typedef struct NNSG3dResDictTexToMatIdxData {
    /* 00 */ u16 mOffset;
    /* 02 */ u8 mNumIdx;
    /* 03 */ u8 mFlag;
} NNSG3dResDictTexToMatIdxData;

typedef struct NNSG3dResDictTexData {
    /* 00 */ u32 mTexImageParam;
    /* 04 */ u32 mExtraParam;
} NNSG3dResDictTexData;

typedef struct Unk0205768cE {
    /* 00 */ u8 mUnk_00[0x14];
    /* 14 */ u32 mUnk_14;
    /* 18 */ u8 mUnk_18[4];
    /* 1c */ u16 mUnk_1c;
    /* 1e */ u8 pad_1e[2];
    /* 20 */ u16 mUnk_20;
    /* 22 */ u16 mUnk_22;
    /* 24 */ s32 mUnk_24;
    /* 28 */ s32 mUnk_28;
} Unk0205768cE;

BOOL NNS_G3dBindMdlSet(NNSG3dResMdlSet *mdlSet, NNSG3dResTex *tex);
BOOL NNS_G3dBindMdlPltt(NNSG3dResMdl *mdl, NNSG3dResTex *tex);
void bindMdlPltt_Internal_(NNSG3dResMat *mat, NNSG3dResDictTexToMatIdxData *data, NNSG3dResTex *tex,
                           NNSG3dResDictPlttData *plttData);
BOOL NNS_G3dBindMdlTex(NNSG3dResMdl *mdl, NNSG3dResTex *tex);
void bindMdlTex_Internal_(NNSG3dResMat *mat, NNSG3dResDictTexToMatIdxData *data, NNSG3dResTex *tex,
                          NNSG3dResDictTexData *texData);
void NNS_G3dPlttLoad(NNSG3dResTex *pTex, BOOL execBeginEnd);

#ifdef __cplusplus
}
#endif
