#include "node_opcodes_and_joint_send.h"
#include "render_object_resources.h"
#include "geometry_buffer_op_write.h"
#include "geometry_flush_and_node_opcodes.h"

typedef struct Unk02090cbc {
    Vec3 mUnk_00;
    u8 pad_c[0xc];
} Unk02090cbc;

typedef struct Unk01ffa0fcLocal {
    u32 mUnk_00;
    u32 mUnk_04;
    s32 mUnk_08[2];
    u32 mUnk_10[2];
    s32 mUnk_18[2];
    u32 mUnk_20[6];
    s32 mUnk_38;
    s32 mUnk_3c;
    u32 mUnk_40;
    u32 mUnk_44;
    u32 mUnk_48;
} Unk01ffa0fcLocal;

extern void (*NNS_G3dFuncSbcShpTable[])(UnkStruct_01ff9cd8 *a, u32 b, u8 *c, u32 d);
#include "autoload_3/model_render_scale_cache_and_state_records.h"
#include "linked_list_ops.h"
#include "autoload_3/model_render_state.h"
extern void (*calcTexMtx_[])(void *a, NNSG3dMatAnmResult *b);

void NNSi_G3dSendTexSRTMaya(NNSG3dMatAnmResult *matAnmResult) {
    Unk01ffa0fcLocal x;
    u32 z;
    z = 0;
    if ((matAnmResult->mFlag & 8) != 0) {
        x.mUnk_00 = 0x101610;
    } else {
        x.mUnk_00 = 0x101810;
    }
    x.mUnk_04 = 3;
    x.mUnk_48 = 2;
    x.mUnk_40 = z;
    x.mUnk_44 = 0x1000;
    x.mUnk_20[5] = z;
    x.mUnk_20[4] = z;
    x.mUnk_20[3] = z;
    x.mUnk_20[2] = z;
    x.mUnk_20[1] = z;
    x.mUnk_20[0] = z;
    x.mUnk_10[1] = z;
    x.mUnk_10[0] = z;
    calcTexMtx_[matAnmResult->mFlag & 7](x.mUnk_08, matAnmResult);
    if (matAnmResult->mMagW != 0x1000) {
        x.mUnk_08[0] = (s64) matAnmResult->mMagW * x.mUnk_08[0] >> 12;
        x.mUnk_08[1] = (s64) matAnmResult->mMagW * x.mUnk_08[1] >> 12;
        x.mUnk_38 = (s64) matAnmResult->mMagW * x.mUnk_38 >> 12;
    }
    if (matAnmResult->mMagH != 0x1000) {
        x.mUnk_18[0] = (s64) matAnmResult->mMagH * x.mUnk_18[0] >> 12;
        x.mUnk_18[1] = (s64) matAnmResult->mMagH * x.mUnk_18[1] >> 12;
        x.mUnk_3c = (s64) matAnmResult->mMagH * x.mUnk_3c >> 12;
    }
    NNS_G3dGeBufferOP_N(x.mUnk_00, (u32 *) (&x) + 1, 18);
}

void NNSi_G3dSendJointSRTMaya(NNSG3dJntAnmResult *jntAnmResult) {
    u32 b;
    u32 c;

    c = jntAnmResult->mFlag;
    b = 0;
    if ((c & 4) == 0) {
        b = 1;
    }
    if ((c & 0x20) != 0 && (c & 8) == 0) {
        if (b != 0) {
            NNS_G3dGeBufferOP_N(0x1c, &jntAnmResult->mTrans, 3);
            b = 0;
        }
        NNS_G3dGeBufferOP_N(0x1b, &jntAnmResult->mScaleEx0, 3);
    }
    if ((jntAnmResult->mFlag & 2) == 0) {
        if (b != 0) {
            NNS_G3dGeBufferOP_N(0x19, &jntAnmResult->mRot, 12);
        } else {
            NNS_G3dGeBufferOP_N(0x1a, &jntAnmResult->mRot, 9);
        }
    } else if (b != 0) {
        NNS_G3dGeBufferOP_N(0x1c, &jntAnmResult->mTrans, 3);
    }
    if ((jntAnmResult->mFlag & 1) != 0) {
        return;
    }
    NNS_G3dGeBufferOP_N(0x1b, &jntAnmResult->mScale, 3);
}

void NNSi_G3dGetJointScaleMaya(NNSG3dJntAnmResult *jntAnmResult, Unk01ff9eec *scaleValues, JointScaleCommand *command,
                               u32 srtFlags) {
    u32 e;
    u32 f;
    u32 g;
    u32 *h;

    e = command->mScaleCacheFlags;
    if ((srtFlags & 4) != 0) {
        jntAnmResult->mFlag |= 1;
        if ((e & 2) != 0) {
            f = command->mNodeDescIndex;
            h = NNS_G3dRS->mIsScaleCacheOne;
            h[f >> 5] |= 1 << (f & 31);
        }
    } else {
        jntAnmResult->mScale.x = scaleValues->mUnk_00.x;
        jntAnmResult->mScale.y = scaleValues->mUnk_00.y;
        jntAnmResult->mScale.z = scaleValues->mUnk_00.z;
        if ((e & 2) != 0) {
            f = command->mNodeDescIndex;
            h = NNS_G3dRS->mIsScaleCacheOne;
            h[f >> 5] &= ~(1 << (f & 31));
            ((Unk02090cbc *) &NNS_G3dRSOnGlb.mScaleCache[0][3])[f].mUnk_00.x = scaleValues->mUnk_0c;
            ((u32(*)[6]) & NNS_G3dRSOnGlb.mScaleCache[0][4])[f][0] = scaleValues->mUnk_10;
            ((u32(*)[6]) & NNS_G3dRSOnGlb.mScaleCache[0][5])[f][0] = scaleValues->mUnk_14;
        }
    }
    if ((e & 1) != 0) {
        f = command->mParentId;
        jntAnmResult->mFlag |= 0x20;
        g = NNS_G3dRS->mIsScaleCacheOne[f >> 5];
        if (((1 << (f & 31)) & g) != 0) {
            jntAnmResult->mFlag |= 8;
        } else {
            jntAnmResult->mScaleEx0 = ((Unk02090cbc *) &NNS_G3dRSOnGlb.mScaleCache[0][3])[f].mUnk_00;
        }
    }
    jntAnmResult->mFlag |= 0x10;
}

void NNSi_G3dFuncSbc_SHP_InternalDefault(UnkStruct_01ff9cd8 *renderState, u32 option, Unk01ff9e04 *shpData) {
    u32 d;
    u32 e;

    if (renderState->mUnk_20 != 0) {
        d = renderState->mUnk_91;
    } else {
        d = 0;
    }
    if (d == 1) {
        renderState->mUnk_08 &= ~0x40;
        renderState->mUnk_20(renderState);
        if (renderState->mUnk_20 != 0) {
            d = renderState->mUnk_91;
        } else {
            d = 0;
        }
        e = renderState->mUnk_08 & 0x40;
    } else {
        e = 0;
    }
    if (e == 0 && (renderState->mUnk_08 & 0x100) == 0) {
        NNS_G3dGeSendDL(PTR_AT(u32, shpData, shpData->mUnk_08), shpData->mUnk_0c);
    }
    if (d == 2) {
        renderState->mUnk_08 &= ~0x40;
        renderState->mUnk_20(renderState);
        if (renderState->mUnk_20 != 0) {
            d = renderState->mUnk_91;
        } else {
            d = 0;
        }
    }
    if (d == 3) {
        renderState->mUnk_08 &= ~0x40;
        renderState->mUnk_20(renderState);
    }
}

void NNSi_G3dFuncSbc_SHP(UnkStruct_01ff9cd8 *renderState, u32 option) {
    u32 c;
    u8 *d;
    u8 *e;
    u8 *f;
    u32 g;
    c = renderState->mUnk_08;
    if ((c & 0x200) == 0 && (c & 1) != 0 && (c & 2) == 0) {
        d = renderState->mUnk_dc;
        g = renderState->mUnk_00[1];
        e = d + *((u16 *) (d + 6));
        f = d + *((u32 *) (e + *((u16 *) e) * g + 4));
        NNS_G3dFuncSbcShpTable[*((u16 *) f)](renderState, option, f, g);
    }
    renderState->mUnk_00 += 2;
}

void NNSi_G3dFuncSbc_RET(UnkStruct_01ff9cd8 *a) {
    if (a->mUnk_10 != 0) {
        a->mUnk_10(a);
    }
    a->mUnk_08 |= 0x20;
}

void NNSi_G3dFuncSbc_POSSCALE(UnkStruct_01ff9cd8 *renderState, u32 option) {
    u32 c[3];
    u32 d;

    if ((renderState->mUnk_08 & 0x100) == 0 && (renderState->mUnk_08 & 0x200) == 0) {
        if (option == 0) {
            d = renderState->mUnk_e0;
            c[2] = d;
            c[1] = d;
            c[0] = d;
        } else {
            d = renderState->mUnk_e4;
            c[2] = d;
            c[1] = d;
            c[0] = d;
        }
        NNS_G3dGeBufferOP_N(0x1b, c, 3);
    }
    renderState->mUnk_00 += 1;
}

void NNSi_G3dFuncSbc_NOP(UnkStruct_01ff9cd8 *a) {
    if (a->mUnk_0c != 0) {
        a->mUnk_0c(a);
    }
    a->mUnk_00 += 1;
}
