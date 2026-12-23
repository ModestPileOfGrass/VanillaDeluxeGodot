#pragma once

#include "types.h"
#include "render_object_resources_5.h"

typedef struct NNSG3dJntAnmResult NNSG3dJntAnmResult;

#ifdef __cplusplus
extern "C" {
#endif

#define JOINT_RESULT_BIT_NO_SCALE 0x1

#define JOINT_RESULT_BIT_NO_SCALE_BOTH_EX 0x18

void NNSi_G3dGetJointScaleBasic(NNSG3dJntAnmResult *pResult, const s32 *scale, const u8 *cmd, u32 srtflag);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern void (*gTexMatrixFillTableNoReset[8])(s32 *a, NNSG3dMatAnmResult *b);
extern void (*gTexMatrixFillTableAfterReset[8])(s32 *a, NNSG3dMatAnmResult *b);

void NNSi_G3dSendJointSRTBasic(NNSG3dJntAnmResult *result);
void NNSi_G3dSendTexSRTSi3d(NNSG3dMatAnmResult *a);
void NNSi_G3dGetJointScaleSi3d(NNSG3dJntAnmResult *a, void *b, u8 *c, u32 d);
void NNSi_G3dSendJointSRTSi3d(NNSG3dJntAnmResult *a);
void NNSi_G3dSendTexSRT3dsMax(NNSG3dMatAnmResult *a);
void FillTexMtxNoResetIdentity(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetScale(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetRotate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetScaleRotate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetScaleTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetRotateTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxNoResetScaleRotateTranslate(s32 *a, NNSG3dMatAnmResult *b);
void NNSi_G3dSendTexSRTXsi(NNSG3dMatAnmResult *a);
void FillTexMtxAfterResetIdentity(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetScale(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetRotate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetScaleRotate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetScaleTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetRotateTranslate(s32 *a, NNSG3dMatAnmResult *b);
void FillTexMtxAfterResetScaleRotateTranslate(s32 *a, NNSG3dMatAnmResult *b);

#ifdef __cplusplus
}
#endif
