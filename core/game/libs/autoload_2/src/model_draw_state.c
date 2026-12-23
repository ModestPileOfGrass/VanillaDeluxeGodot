#include "model_draw_state.h"
#include "vram_alloc_joint_srt.h"
#include "node_opcodes_and_joint_send.h"
#include "geometry_buffer_op_write.h"
#include "matrix_copy_43_to_44_and_identity.h"
#include "matrix_copy_44_to_43_and_identity.h"
#include "animation_blend_and_joint_calc.h"
#include "matrix_4x3_basic_2.h"
#include "render_object_resources_5.h"

void *NNS_G3dGetJointScale_FuncArray[3] = {NNSi_G3dGetJointScaleBasic, NNSi_G3dGetJointScaleMaya,
                          NNSi_G3dGetJointScaleSi3d};
void *NNS_G3dSendJointSRT_FuncArray[3] = {NNSi_G3dSendJointSRTBasic, NNSi_G3dSendJointSRTMaya,
                          NNSi_G3dSendJointSRTSi3d};
void *NNS_G3dSendTexSRT_FuncArray[4] = {NNSi_G3dSendTexSRTMaya, NNSi_G3dSendTexSRTSi3d, NNSi_G3dSendTexSRT3dsMax,
                          NNSi_G3dSendTexSRTXsi};

BOOL NNSi_G3dAnmBlendMat(NNSG3dMatAnmResult *result, NNSG3dAnmObj *anmObj, u32 matId) {
    BOOL d;
    u16 e;

    d = 0;
    do {
        e = anmObj->mMapData[matId];
        if ((e & 0x100) != 0) {
            anmObj->mFuncAnm(result, anmObj, e & 0xff);
            d = 1;
        }
        anmObj = anmObj->mNext;
    } while (anmObj != 0);
    return d;
}

void blendScaleVec_(Vec3 *dest, const Vec3 *src, s32 weight, u32 srcIsOne) {
    if (srcIsOne != 0) {
        dest->x += weight;
        dest->y += weight;
        dest->z += weight;
    } else {
        dest->x += (weight * src->x) >> 12;
        dest->y += (weight * src->y) >> 12;
        dest->z += (weight * src->z) >> 12;
    }
}

BOOL NNSi_G3dAnmBlendVis(NNSG3dVisAnmResult *result, NNSG3dAnmObj *anmObj, u32 nodeId) {
    u32 d;
    BOOL e;
    u16 f;

    e = 0;
    result->mIsVisible = 0;
    do {
        f = anmObj->mMapData[nodeId];
        if ((f & 0x100) != 0) {
            anmObj->mFuncAnm(&d, anmObj, f & 0xff);
            result->mIsVisible |= d;
            e = 1;
        }
        anmObj = anmObj->mNext;
    } while (anmObj != 0);
    return e;
}

void NNS_G3dGlbInit(void) {
    NNS_G3dGlb.mCmd0 = 0x17101610;
    NNS_G3dGlb.mMtxModeProj = 0;
    NNS_G3dGlb.mMtxModePosVec = 2;
    NNS_G3dGlb.mCmd1 = 0x32323232;
    NNS_G3dGlb.mCmd2 = 0x60293130;
    NNS_G3dGlb.mCmd3 = 0x33333333;
    NNS_G3dGlb.mCmd4 = 0x002a1b19;
    MTX_Identity43_(&NNS_G3dGlb.mCameraMtx);
    MTX_Identity44_(&NNS_G3dGlb.mProjMtx);
    NNS_G3dGlb.mLightVec[0] = 0x2d8b62d8;
    NNS_G3dGlb.mLightVec[1] = 0x40000200;
    NNS_G3dGlb.mLightVec[2] = 0x800001ff;
    NNS_G3dGlb.mLightVec[3] = 0xc0080000;
    NNS_G3dGlb.mPrmMatColor0 = 0x4210c210;
    NNS_G3dGlb.mPrmMatColor1 = 0x4210c210;
    NNS_G3dGlb.mPrmPolygonAttr = 0x001f008f;
    NNS_G3dGlb.mPrmViewPort = 0xbfff0000;
    NNS_G3dGlb.mLightColor[0] = 0x00007fff;
    NNS_G3dGlb.mLightColor[1] = 0x4000001f;
    NNS_G3dGlb.mLightColor[2] = 0x800003e0;
    NNS_G3dGlb.mLightColor[3] = 0xc0007c00;
    NNS_G3dGlb.mPrmBaseTrans.x = 0;
    NNS_G3dGlb.mPrmBaseTrans.y = 0;
    NNS_G3dGlb.mPrmBaseTrans.z = 0;
    MTX_Identity33_(&NNS_G3dGlb.mPrmBaseRot);
    NNS_G3dGlb.mPrmBaseScale.x = 0x1000;
    NNS_G3dGlb.mPrmBaseScale.y = 0x1000;
    NNS_G3dGlb.mPrmBaseScale.z = 0x1000;
    NNS_G3dGlb.mPrmTexImageParam = 0;
    NNS_G3dGlb.mFlag = 0;
    NNS_G3dGlb.mCamPos.z = 0;
    NNS_G3dGlb.mCamPos.y = 0;
    NNS_G3dGlb.mCamPos.x = 0;
    NNS_G3dGlb.mCamUp.z = 0;
    NNS_G3dGlb.mCamUp.x = 0;
    NNS_G3dGlb.mCamUp.y = 0x1000;
    NNS_G3dGlb.mCamTarget.y = 0;
    NNS_G3dGlb.mCamTarget.x = 0;
    NNS_G3dGlb.mCamTarget.z = -0x1000;
}

void NNS_G3dGlbFlushP(void) {
    u32 *a;

    a = (u32 *) &NNS_G3dGlb;
    NNS_G3dGeBufferOP_N(*a++, a, 0x3e);
    NNS_G3dGlb.mFlag &= ~1;
    NNS_G3dGlb.mFlag &= ~2;
}

void NNS_G3dGlbSetBaseTrans(Vec3 *a) {
    NNS_G3dGlb.mPrmBaseTrans = *a;
    NNS_G3dGlb.mFlag &= ~0xa4;
}

void NNS_G3dGlbSetBaseScale(const Vec3 *a) {
    NNS_G3dGlb.mPrmBaseScale = *a;
    NNS_G3dGlb.mFlag &= ~0xa4;
}

void NNS_G3dGlbLightVector(u32 lightId, s16 vectorX, s16 vectorY, s16 vectorZ) {
    NNS_G3dGlb.mLightVec[lightId] = ((vectorX >> 3) & 0x3ff) | (((vectorY >> 3) & 0x3ff) << 10) |
                                    (((vectorZ >> 3) & 0x3ff) << 20) | (lightId << 30);
}

void NNS_G3dGlbLightColor(u32 lightId, u32 rgb) {
    NNS_G3dGlb.mLightColor[lightId] = rgb | (lightId << 30);
}

// Sets the diffuse and ambient colors.
void NNS_G3dGlbMaterialColorDiffAmb(u32 diffuse, u32 ambient, u32 vtxColor) {
    NNS_G3dGlb.mPrmMatColor0 = diffuse | (ambient << 16) | ((vtxColor != 0) << 15);
}

// Sets the specular and emission colors.
void NNS_G3dGlbMaterialColorSpecEmi(u32 specular, u32 emission, u32 shininess) {
    NNS_G3dGlb.mPrmMatColor1 = specular | (emission << 16) | ((shininess != 0) << 15);
}

// Sets the polygon attributes.
void NNS_G3dGlbPolygonAttr(u32 light, u32 polyMode, u32 cullMode, u32 polygonId, u32 alpha, u32 extra) {
    NNS_G3dGlb.mPrmPolygonAttr =
        (extra | (light | (polyMode << 4) | (cullMode << 6))) | (polygonId << 24) | (alpha << 16);
}

MtxFx43 *NNS_G3dGlbGetInvV(void) {
    if ((NNS_G3dGlb.mFlag & 8) == 0) {
        MTX_Inverse43(&NNS_G3dGlb.mCameraMtx, &NNS_G3dGlb.mInvCameraMtx);
        NNS_G3dGlb.mFlag |= 8;
    }
    return &NNS_G3dGlb.mInvCameraMtx;
}

void calcSrtCameraMtx_(void) {
    MTX_Concat43((MtxFx43 *) &NNS_G3dGlb.mPrmBaseRot, &NNS_G3dGlb.mCameraMtx, &NNS_G3dGlb.mSrtCameraMtx);
    MTX_ScaleApply43(&NNS_G3dGlb.mSrtCameraMtx, &NNS_G3dGlb.mSrtCameraMtx, NNS_G3dGlb.mPrmBaseScale.x,
                     NNS_G3dGlb.mPrmBaseScale.y, NNS_G3dGlb.mPrmBaseScale.z);
    MTX_Inverse43(&NNS_G3dGlb.mSrtCameraMtx, &NNS_G3dGlb.mInvSrtCameraMtx);
}

MtxFx43 *NNS_G3dGlbGetWV(void) {
    if ((NNS_G3dGlb.mFlag & 0x80) == 0) {
        calcSrtCameraMtx_();
        NNS_G3dGlb.mFlag |= 0x80;
    }
    return &NNS_G3dGlb.mSrtCameraMtx;
}

MtxFx43 *NNS_G3dGlbGetInvWV(void) {
    if ((NNS_G3dGlb.mFlag & 0x80) == 0) {
        calcSrtCameraMtx_();
        NNS_G3dGlb.mFlag |= 0x80;
    }
    return &NNS_G3dGlb.mInvSrtCameraMtx;
}

u32 NNS_G3dAnmObjCalcSizeRequired(const NNSG3dResAnmHeader *anm, const NNSG3dResMdl *mdl) {
    switch (anm->mCategory0) {
        case 'M':
            return ((mdl->mInfo.mNumMat << 1) + 0x1c) & ~3;
        case 'J':
        case 'V':
            return ((mdl->mInfo.mNumNode << 1) + 0x1c) & ~3;
        default:
            return 0;
    }
}
