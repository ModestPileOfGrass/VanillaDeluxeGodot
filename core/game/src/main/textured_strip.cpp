#include "main/textured_strip.h"
#include "main/file_slot.h"
#include "ov010/slot_player.h"
#include "registers.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/view_bounds_checks.h"
#include "matrix_4x3_basic_2.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "geometry_flush_and_node_opcodes.h"
#include "linked_list_ops.h"
#include "model_material_set.h"
#include "matrix_copy_33_to_43.h"

void DrawTexturedStrip(Vector *translationSource) {
    u16 *pointCursor = gStripPoints;
    u32 *coordCursor = gStripTextureCoords;
    s32 stripPointCount = gStripPointCount;
    s32 pairCount = stripPointCount >> 1;
    s32 i;
    MtxFx43 *viewMatrix = &gViewMatrix;
    if (pointCursor == NULL || coordCursor == NULL || stripPointCount < 4 || (stripPointCount & 1) != 0) {
        return;
    }
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(viewMatrix);
    s32 z = translationSource->z;
    s32 y = translationSource->y;
    s32 x = translationSource->x;
    reg_G3_MTX_TRANS = x;
    reg_G3_MTX_TRANS = y;
    reg_G3_MTX_TRANS = z;
    s32 scaleZ = gStripScale.z;
    s32 scaleY = gStripScale.y;
    s32 scaleX = gStripScale.x;
    reg_G3_MTX_SCALE = scaleX;
    reg_G3_MTX_SCALE = scaleY;
    reg_G3_MTX_SCALE = scaleZ;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x031f00c0;
    reg_G3_TEXIMAGE_PARAM = gStripTextureImageParam;
    reg_G3_TEXPLTT_BASE = gStripTexturePaletteBase;
    reg_G3_BEGIN_VTXS = 3;
    reg_G3_TEXCOORD = coordCursor[0];
    reg_G3_VTX_16 = pointCursor[0] | (pointCursor[1] << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = coordCursor[1];
    reg_G3_VTX_XY = pointCursor[2] | (pointCursor[3] << 16);
    coordCursor += 2;
    pointCursor += 4;
    for (i = 1; i < pairCount; i++) {
        reg_G3_TEXCOORD = coordCursor[0];
        reg_G3_VTX_XY = pointCursor[0] | (pointCursor[1] << 16);
        reg_G3_TEXCOORD = coordCursor[1];
        reg_G3_VTX_XY = pointCursor[2] | (pointCursor[3] << 16);
        coordCursor += 2;
        pointCursor += 4;
    }
    reg_G3_END_VTXS = 0;
}

void DrawTexturedStripVertices(void) {
    u16 *pointCursor = gStripPoints;
    s32 stripPointCount = gStripPointCount;
    u32 *coordCursor = gStripTextureCoords;
    s32 pairCount = stripPointCount >> 1;
    s32 i;
    if (pointCursor == NULL || coordCursor == NULL || stripPointCount < 4 || (stripPointCount & 1) != 0) {
        return;
    }
    reg_G3_TEXIMAGE_PARAM = gStripTextureImageParam;
    reg_G3_TEXPLTT_BASE = gStripTexturePaletteBase;
    reg_G3_BEGIN_VTXS = 3;
    reg_G3_TEXCOORD = coordCursor[0];
    reg_G3_VTX_16 = pointCursor[0] | (pointCursor[1] << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = coordCursor[1];
    reg_G3_VTX_XY = pointCursor[2] | (pointCursor[3] << 16);
    coordCursor += 2;
    pointCursor += 4;
    for (i = 1; i < pairCount; i++) {
        reg_G3_TEXCOORD = coordCursor[0];
        reg_G3_VTX_XY = pointCursor[0] | (pointCursor[1] << 16);
        reg_G3_TEXCOORD = coordCursor[1];
        reg_G3_VTX_XY = pointCursor[2] | (pointCursor[3] << 16);
        coordCursor += 2;
        pointCursor += 4;
    }
    reg_G3_END_VTXS = 0;
}

void SetNodeTranslationAndRotateZ(NNSG3dRS *renderState) {
    s32 nodeIndex;
    u16 *nodeRecord;
    NNSG3dJntAnmResult *nodeAnimResult;
    SlotPlayer *userData;
    MtxFx43 rotationMatrix;
    NNSG3dResDict *dict = renderState->mResNodeInfo;

    if ((renderState->mFlag & 0x10) != 0) {
        nodeIndex = renderState->mCurrentNodeDesc;
    } else {
        nodeIndex = -1;
    }
    NNSG3dResDictEntryHeader *entryHeader = PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mOfsEntry);
    nodeRecord =
        PTR_AT(u16, dict, PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * nodeIndex)->mUnk_04);
    nodeAnimResult = renderState->mJntAnmResult;
    if (nodeIndex != 1) {
        if ((*nodeRecord & 1) == 0) {
            s32 *translation = (s32 *) (nodeRecord + 2);
            nodeAnimResult->mTrans.x = translation[0];
            nodeAnimResult->mTrans.y = translation[1];
            nodeAnimResult->mTrans.z = translation[2];
        }
    }
    if (nodeIndex != 15) {
        return;
    }
    userData = (SlotPlayer *) renderState->mRenderObj->mPtrUser;
    if (userData == NULL) {
        return;
    }
    if (userData->mIsAiming == 0) {
        return;
    }
    *nodeRecord &= ~2;
    MTX_Copy33To43_(&nodeAnimResult->mRot, &rotationMatrix);
    WriteRotationMatrixZ(&gScratchMatrix, userData->mAimAngle);
    MTX_Concat43(&rotationMatrix, &gScratchMatrix, &gScratchMatrix);
    CopyMatrix(gScratchMatrix.mAxes.mElements, nodeAnimResult->mRot.mElements);
}

u16 *gStripPoints;
u32 gStripTexturePaletteBase;
s32 gStripPointCount;
u32 gStripTextureImageParam;
u32 *gStripTextureCoords;
Vector gStripScale(0, 0, 0);
