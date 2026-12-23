#include "ov088/lift_drawer.h"
#include "ov010/common.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "ov088/common.h"

static inline void WriteTexCoordSignExtended(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteVertexXYZSignExtendedY(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | (y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXYSignExtendedY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | (y << 16);
}

void LoadBLiftNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_B_LIFT_NSBTX, 0);
}

BOOL TryLocateBLiftTexture(TextureHolder *holder) {
    return holder->LocateTexture(FindSlotFileData(FILE_ENEMY_B_LIFT_NSBTX)) != 0;
}

void LiftDrawer::InitSegments() {
    u8 *textureIndexCursor = mSegmentTextureIndices;
    u8 *textureIndexEnd = textureIndexCursor + 7;
    do {
        *textureIndexCursor = 0;
        textureIndexCursor++;
    } while (textureIndexCursor < textureIndexEnd);
    mTextureHolder.WriteTextureParamsForRange(mTextureParams, 0, 0, 9);
}

void LiftDrawer::DrawSegments(Vector *translation, u16 angleZ) {
    SetTranslateScaleRotZAndAttr(*translation, &gDrawScale, angleZ);
    u8 *textureIndexCursor = mSegmentTextureIndices;
    u8 *textureIndexEnd = textureIndexCursor + 7;
    s16 edgeX = -0xe00;
    SetTexImageParamAndPlttBase(&mTextureParams[*textureIndexCursor]);
    reg_G3_BEGIN_VTXS = 1;
    WriteTexCoordSignExtended(0, 0);
    WriteVertexXYZSignExtendedY(edgeX, 0x200, 0);
    WriteTexCoordSignExtended(0, 0x100);
    WriteVertexXYSignExtendedY(edgeX, -0x200);
    edgeX += 0x400;
    WriteTexCoordSignExtended(0x100, 0x100);
    WriteVertexXYSignExtendedY(edgeX, -0x200);
    WriteTexCoordSignExtended(0x100, 0);
    WriteVertexXYSignExtendedY(edgeX, 0x200);
    reg_G3_END_VTXS = 0;
    textureIndexCursor++;
    do {
        SetTexImageParamAndPlttBase(&mTextureParams[*textureIndexCursor]);
        reg_G3_BEGIN_VTXS = 1;
        WriteTexCoordSignExtended(0, 0);
        WriteVertexXYSignExtendedY(edgeX, 0x200);
        WriteTexCoordSignExtended(0, 0x100);
        WriteVertexXYSignExtendedY(edgeX, -0x200);
        edgeX += 0x400;
        WriteTexCoordSignExtended(0x100, 0x100);
        WriteVertexXYSignExtendedY(edgeX, -0x200);
        WriteTexCoordSignExtended(0x100, 0);
        WriteVertexXYSignExtendedY(edgeX, 0x200);
        reg_G3_END_VTXS = 0;
        textureIndexCursor++;
    } while (textureIndexCursor < textureIndexEnd);
}
