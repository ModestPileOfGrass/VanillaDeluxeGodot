#pragma once

#include "types.h"
#include "render_object_resources_2.h"
#include "model_draw_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResDictTexPatAnmData {
    /* 00 */ u16 mNumFV;
    /* 02 */ u16 mFlag;
    /* 04 */ s16 mRatioDataFrame;
    /* 06 */ u16 mOffset;
} NNSG3dResDictTexPatAnmData;

typedef struct NNSG3dResTexPatAnm {
    /* 00 */ NNSG3dResAnmHeader mAnmHeader;
    /* 04 */ u16 mNumFrame;
    /* 06 */ u8 mNumTex;
    /* 07 */ u8 mNumPltt;
    /* 08 */ u16 mOfsTexName;
    /* 0a */ u16 mOfsPlttName;
    /* 0c */ NNSG3dResDict mDict;
} NNSG3dResTexPatAnm;

NNSG3dResDictTexPatAnmData *NNSi_G3dGetTexPatAnmDataByIdx(const NNSG3dResTexPatAnm *pPatAnm, u32 idx);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResTexPatAnmFV {
    /* 00 */ u16 mIdxFrame;
    /* 02 */ u16 mIdTex;
} NNSG3dResTexPatAnmFV;

NNSG3dResTexPatAnmFV *NNSi_G3dGetTexPatAnmFV(void *pPatAnm, u32 idx, u32 frame);

#ifdef __cplusplus
}
#endif

typedef struct NNSG3dResTexPatAnm NNSG3dResTexPatAnm;

#ifdef __cplusplus
extern "C" {
#endif

const u32 *NNSi_G3dGetTexPatAnmPlttNameByIdx(const NNSG3dResTexPatAnm *pPatAnm, u8 plttIdx);
const u32 *NNSi_G3dGetTexPatAnmTexNameByIdx(const NNSG3dResTexPatAnm *pPatAnm, u8 texIdx);

#ifdef __cplusplus
}
#endif
