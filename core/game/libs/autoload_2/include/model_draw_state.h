#pragma once

#include "types.h"
#include "particle_system.h"
#include "render_object_resources_5.h"

typedef struct NNSG3dResMdl NNSG3dResMdl;

#ifdef __cplusplus
extern "C" {
#endif

// Header of an animation resource.
typedef struct NNSG3dResAnmHeader {
    /* 00 */ u8 mCategory0;
    /* 01 */ u8 mRevision;
    /* 02 */ u16 mCategory1;
} NNSG3dResAnmHeader;

u32 NNS_G3dAnmObjCalcSizeRequired(const NNSG3dResAnmHeader *anm, const NNSG3dResMdl *mdl);

#ifdef __cplusplus
}
#endif

typedef struct MtxFx43 MtxFx43;

#ifdef __cplusplus
extern "C" {
#endif

MtxFx43 *NNS_G3dGlbGetInvWV(void);
MtxFx43 *NNS_G3dGlbGetWV(void);
void calcSrtCameraMtx_(void);
MtxFx43 *NNS_G3dGlbGetInvV(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Four rows of four words.
typedef struct MtxFx44 {
    /* 00 */ Vec4 mRows[4];
} MtxFx44;

typedef struct NNSG3dGlb NNSG3dGlb;

typedef struct NNSG3dGlb {
    /* 000 */ u32 mCmd0;
    /* 004 */ u32 mMtxModeProj;
    /* 008 */ MtxFx44 mProjMtx;
    /* 048 */ u32 mMtxModePosVec;
    /* 04c */ MtxFx43 mCameraMtx;
    /* 07c */ u32 mCmd1;
    /* 080 */ u32 mLightVec[4];
    /* 090 */ u32 mCmd2;
    /* 094 */ u32 mPrmMatColor0;
    /* 098 */ u32 mPrmMatColor1;
    /* 09c */ u32 mPrmPolygonAttr;
    /* 0a0 */ u32 mPrmViewPort;
    /* 0a4 */ u32 mCmd3;
    /* 0a8 */ u32 mLightColor[4];
    /* 0b8 */ u32 mCmd4;
    /* 0bc */ MtxFx33 mPrmBaseRot;
    /* 0e0 */ Vec3 mPrmBaseTrans;
    /* 0ec */ Vec3 mPrmBaseScale;
    /* 0f8 */ u32 mPrmTexImageParam;
    /* 0fc */ u32 mFlag;
    /* 100 */ MtxFx43 mInvCameraMtx;
    /* 130 */ MtxFx43 mSrtCameraMtx;
    /* 160 */ MtxFx43 mInvSrtCameraMtx;
    /* 190 */ MtxFx43 mInvBaseMtx;
    /* 1c0 */ MtxFx44 mInvProjMtx;
    /* 200 */ MtxFx44 mInvCameraProjMtx;
    /* 240 */ Vec3 mCamPos;
    /* 24c */ Vec3 mCamUp;
    /* 258 */ Vec3 mCamTarget;
} NNSG3dGlb;

void NNS_G3dGlbPolygonAttr(u32 light, u32 polyMode, u32 cullMode, u32 polygonId, u32 alpha, u32 extra);
void NNS_G3dGlbMaterialColorSpecEmi(u32 specular, u32 emission, u32 shininess);
void NNS_G3dGlbMaterialColorDiffAmb(u32 diffuse, u32 ambient, u32 vtxColor);
void NNS_G3dGlbLightColor(u32 lightId, u32 rgb);

extern NNSG3dGlb NNS_G3dGlb;

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void NNS_G3dGlbLightVector(u32 lightId, s16 vectorX, s16 vectorY, s16 vectorZ);
void NNS_G3dGlbSetBaseScale(const Vec3 *a);
void NNS_G3dGlbSetBaseTrans(Vec3 *a);
void NNS_G3dGlbFlushP(void);
void NNS_G3dGlbInit(void);
BOOL NNSi_G3dAnmBlendVis(NNSG3dVisAnmResult *result, NNSG3dAnmObj *anmObj, u32 nodeId);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void blendScaleVec_(Vec3 *dest, const Vec3 *src, s32 weight, u32 srcIsOne);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

BOOL NNSi_G3dAnmBlendMat(NNSG3dMatAnmResult *result, NNSG3dAnmObj *anmObj, u32 matId);

#ifdef __cplusplus
}
#endif
