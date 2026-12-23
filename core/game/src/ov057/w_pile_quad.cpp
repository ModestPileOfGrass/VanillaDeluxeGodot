#include "ov057/w_pile_quad.h"
#include "ov010/common.h"
#include "ov057/common.h"
#include "main/file_slot_loading.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "registers.h"

void LoadWPileNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_PILE_NSBTX, 0);
}

BOOL WPileQuad::TryLocateWPileTexture() {
    return mWPileNsbtx.LocateTexture(FindSlotFileData(FILE_ENEMY_W_PILE_NSBTX)) != 0;
}

void WPileQuad::InitTextureParams() {
    WriteTextureParams(&mWPileNsbtx, &mTextureParams, 0, 0, 0);
}

void WPileQuad::DrawWithHeight(Vector *position, s32 height) {
    SetTranslateScaleAndAttr(*position, &gDrawScale);
    SetTexImageParamAndPlttBase(&mTextureParams);
    s32 vertexHeight = height << 10 >> 16;
    s32 packedVertexHeight = (u16) vertexHeight << 16;
    s32 textureCoordHeight = height << 8 >> 16;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_16 = packedVertexHeight | 0xfe00u;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = ((u16) textureCoordHeight << 16);
    reg_G3_VTX_XY = 0xfe00;
    reg_G3_TEXCOORD = ((u16) textureCoordHeight << 16) | 0x100;
    reg_G3_VTX_XY = 0x200;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = packedVertexHeight | (u32) 0x200;
    reg_G3_END_VTXS = 0;
}
