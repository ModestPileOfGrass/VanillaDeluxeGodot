#include "ov106/n_lift_line_quad.h"
#include "registers.h"
#include "main/file_slot_loading.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov106/common.h"

void LoadNLiftLineNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_N_LIFT_LINE_NSBTX, 0);
}

BOOL NLiftLineQuad::TryLocateNLiftLineTexture() {
    return mTexture.LocateTexture(FindSlotFileData(FILE_ENEMY_N_LIFT_LINE_NSBTX)) != 0;
}

void NLiftLineQuad::DrawQuadAtPosition(Vector *position, s32 scaleY, s32 angle) {
    s32 positionZ = position->z;
    s32 positionY = position->y;
    s32 positionX = position->x;
    reg_G3_MTX_TRANS = positionX;
    reg_G3_MTX_TRANS = positionY;
    reg_G3_MTX_TRANS = positionZ;
    ApplyRotZByAngle(angle);
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = scaleY << 6;
    reg_G3_MTX_SCALE = 0x40000;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    ResetTextureMatrix();
    SetTexImageParamAndPlttBase(&mTextureParams);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_16 = 0xffc0;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = 0x100000;
    reg_G3_VTX_XY = 0x40ffc0;
    reg_G3_TEXCOORD = 0x100020;
    reg_G3_VTX_XY = 0x400040;
    reg_G3_TEXCOORD = 0x20;
    reg_G3_VTX_XY = 0x40;
    reg_G3_END_VTXS = 0;
}
