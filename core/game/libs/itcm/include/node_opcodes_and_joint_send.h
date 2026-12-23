#pragma once

#include "types.h"
#include "render_object_resources_5.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UnkStruct_01ff9cd8 UnkStruct_01ff9cd8;

struct UnkStruct_01ff9cd8 {
    /* 00 */ u8 *mUnk_00;
    /* 04 */ u8 pad_4[4];
    /* 08 */ u32 mUnk_08;
    /* 0c */ void (*mUnk_0c)(UnkStruct_01ff9cd8 *a);
    /* 10 */ void (*mUnk_10)(UnkStruct_01ff9cd8 *a);
    /* 14 */ u8 pad_14[0xc];
    /* 20 */ void (*mUnk_20)(UnkStruct_01ff9cd8 *a);
    /* 24 */ u8 pad_24[0x6c];
    /* 90 */ u8 pad_90;
    /* 91 */ u8 mUnk_91;
    /* 92 */ u8 pad_92[0x4a];
    /* dc */ u8 *mUnk_dc;
    /* e0 */ u32 mUnk_e0;
    /* e4 */ u32 mUnk_e4;
};

typedef struct Unk01ff9e04 {
    /* 00 */ u8 pad_0[8];
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
} Unk01ff9e04;

typedef struct Unk01ff9eec {
    /* 00 */ Vec3 mUnk_00;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u32 mUnk_14;
} Unk01ff9eec;

typedef struct JointScaleCommand {
    /* 00 */ u8 pad_0[1];
    /* 01 */ u8 mNodeDescIndex;
    /* 02 */ u8 mParentId;
    /* 03 */ u8 mScaleCacheFlags;
} JointScaleCommand;

void NNSi_G3dSendTexSRTMaya(NNSG3dMatAnmResult *matAnmResult);
void NNSi_G3dSendJointSRTMaya(NNSG3dJntAnmResult *jntAnmResult);
void NNSi_G3dGetJointScaleMaya(NNSG3dJntAnmResult *jntAnmResult, Unk01ff9eec *scaleValues, JointScaleCommand *command,
                               u32 srtFlags);
void NNSi_G3dFuncSbc_SHP_InternalDefault(UnkStruct_01ff9cd8 *renderState, u32 option, Unk01ff9e04 *shpData);
void NNSi_G3dFuncSbc_SHP(UnkStruct_01ff9cd8 *renderState, u32 option);
void NNSi_G3dFuncSbc_RET(UnkStruct_01ff9cd8 *a);
void NNSi_G3dFuncSbc_POSSCALE(UnkStruct_01ff9cd8 *renderState, u32 option);
void NNSi_G3dFuncSbc_NOP(UnkStruct_01ff9cd8 *a);

#ifdef __cplusplus
}
#endif
