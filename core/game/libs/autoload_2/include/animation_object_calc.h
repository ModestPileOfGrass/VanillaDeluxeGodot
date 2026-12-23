#pragma once

#include "types.h"
#include "render_object_resources_2.h"
#include "animation_lookup.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0205a70cB {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ NNSG3dResDict mUnk_08;
} Unk0205a70cB;

typedef struct NNSG3dResJntAnm {
    /* 00 */ u8 mAnmHeader[4];
    /* 04 */ u16 mNumFrame;
    /* 06 */ u8 mNumNode[2];
    /* 08 */ s32 mFlag;
    /* 0c */ s32 mOfsRot3;
    /* 10 */ s32 mOfsRot5;
    /* 14 */ u16 mUnk_14[1];
} NNSG3dResJntAnm;

typedef struct Unk0205aa80W {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
} Unk0205aa80W;

typedef struct Unk0205aa80H {
    /* 00 */ s16 mUnk_00;
    /* 02 */ s16 mUnk_02;
} Unk0205aa80H;

void *GetFileEntryByIndex(NNSG3dResFileHeader *a, u32 b);
void getRotDataEx_(MtxFx33 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm);
void getScaleDataEx_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm);
void getScaleData_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm);

#ifdef __cplusplus
}
#endif

typedef struct NNSG3dJntAnmResult NNSG3dJntAnmResult;
typedef struct NNSG3dResJntAnm NNSG3dResJntAnm;

#ifdef __cplusplus
extern "C" {
#endif

typedef union TranslationKeyArray {
    /* 00 */ s32 mUnk_00[1];
    /* 00 */ s16 mUnk_00_s16[2];
} TranslationKeyArray;

extern const u32 matColorMask_[];
extern const u8 pivotUtil_[][4];

void getTransDataEx_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm);
void getTransData_(s32 *out, s32 frame, const u32 *desc, const NNSG3dResJntAnm *jntAnm);
void getMdlRot_(NNSG3dJntAnmResult *out);
void getMdlScale_(NNSG3dJntAnmResult *out);

#ifdef __cplusplus
}
#endif

typedef struct NNSG3dJntAnmResult NNSG3dJntAnmResult;

#ifdef __cplusplus
extern "C" {
#endif

#define NODE_FLAG_MOVE_OMITTED 0x1

typedef struct NNSG3dResNodeData {
    /* 00 */ u16 mFlag;
    /* 02 */ s16 mRotFirst;
    /* 04 */ s16 mTransRotData[8];
} NNSG3dResNodeData;

#define JOINT_RESULT_BIT_NO_MOVE 0x4

void getMdlTrans_(NNSG3dJntAnmResult *out);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0205b34cB {
    /* 00 */ u8 mUnk_00[6];
    /* 06 */ u16 mUnk_06;
    /* 08 */ u8 mUnk_08[12];
    /* 14 */ u16 mUnk_14[1];
} Unk0205b34cB;

typedef struct Unk0205b3e0F {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ u8 mUnk_08[6];
    /* 0e */ u16 mUnk_0e;
} Unk0205b3e0F;

typedef struct Unk0205b4acB {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ u8 mUnk_08;
    /* 09 */ u8 mUnk_09;
    /* 0a */ u8 mUnk_0a[4];
    /* 0e */ u16 mUnk_0e;
} Unk0205b4acB;

void NNSi_G3dAnmObjInitNsBca(NNSG3dAnmObj *pAnmObj, Unk0205b34cB *pResAnm, NNSG3dResMdl *pResMdl);
void NNSi_G3dAnmCalcNsBma(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx);
void NNSi_G3dAnmObjInitNsBma(NNSG3dAnmObj *pAnmObj, Unk0205b4acB *pResAnm, NNSG3dResMdl *pResMdl);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResMatCAnm {
    /* 00 */ NNSG3dResAnmHeader mAnmHeader;
    /* 04 */ u16 mNumFrame;
    /* 06 */ u16 mFlag;
    /* 08 */ NNSG3dResDict mDict;
} NNSG3dResMatCAnm;

u16 GetMatColAnmuAlphaValue_(const NNSG3dResMatCAnm *pAnm, u32 info, u32 frame);

#ifdef __cplusplus
}
#endif

typedef struct NNSG3dResTexSRTAnm NNSG3dResTexSRTAnm;
typedef struct Unk0205b4acB Unk0205b4acB;

#ifdef __cplusplus
extern "C" {
#endif

u16 GetMatColAnmValue_(const void *pAnm, u32 info, u32 frame);
void NNSi_G3dAnmCalcNsBta(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx);
void NNSi_G3dAnmObjInitNsBta(NNSG3dAnmObj *pAnmObj, Unk0205b4acB *pResAnm, NNSG3dResMdl *pResMdl);
void GetTexSRTAnm_(const NNSG3dResTexSRTAnm *pTexAnm, u32 idx, u32 frame, NNSG3dMatAnmResult *pResult);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSG3dResTexSRTAnm {
    /* 00 */ NNSG3dResAnmHeader mAnmHeader;
    /* 04 */ u16 mNumFrame;
    /* 06 */ u8 mFlag;
    /* 07 */ u8 mTexMtxMode;
    /* 08 */ NNSG3dResDict mDict;
} NNSG3dResTexSRTAnm;

typedef struct FxPairS16 {
    /* 00 */ s16 mFirst;
    /* 02 */ s16 mSecond;
} FxPairS16;

u32 GetTexSRTAnmSinCosVal_(const NNSG3dResTexSRTAnm *pTexAnm, u32 info, u32 data, u32 frame);
s32 GetTexSRTAnmVectorVal_(const NNSG3dResTexSRTAnm *pTexAnm, u32 info, s32 data, u32 frame);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0205bc54R {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
} Unk0205bc54R;

typedef struct Unk0205bca8R {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} Unk0205bca8R;

typedef struct Unk0205bbd4R {
    /* 00 */ u8 mUnk_00[2];
    /* 02 */ u8 mUnk_02;
    /* 03 */ u8 mUnk_03;
} Unk0205bbd4R;

typedef struct Unk0205bd90B {
    /* 00 */ u8 mUnk_00[12];
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d;
    /* 0e */ u8 mUnk_0e[4];
    /* 12 */ u16 mUnk_12;
} Unk0205bd90B;

typedef struct Unk0205be40F {
    /* 00 */ u8 mUnk_00[6];
    /* 06 */ u16 mUnk_06;
    /* 08 */ u8 mUnk_08[4];
    /* 0c */ u32 mUnk_0c[1];
} Unk0205be40F;

void NNSi_G3dAnmCalcNsBtp(NNSG3dMatAnmResult *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx);
void SetPlttParamaters_(const NNSG3dResTex *pTex, const u32 *pPlttName, NNSG3dMatAnmResult *pResult);
void SetTexParamaters_(const NNSG3dResTex *pTex, const u32 *pTexName, NNSG3dMatAnmResult *pResult);
void NNSi_G3dAnmObjInitNsBtp(NNSG3dAnmObj *pAnmObj, Unk0205bd90B *pResAnm, NNSG3dResMdl *pResMdl);
void NNSi_G3dAnmCalcNsBva(u32 *pResult, NNSG3dAnmObj *pAnmObj, u32 dataIdx);
void NNSi_G3dAnmObjInitNsBva(NNSG3dAnmObj *pAnmObj, void *pResAnm, NNSG3dResMdl *pResMdl);

#ifdef __cplusplus
}
#endif
