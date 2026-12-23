#include "ov116/surface_drawer.h"
#include "ov011/slot_player_state.h"
#include "registers.h"
#include "ov010/hanging_strip.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "ov116/common.h"

void LoadIYukiYukaNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_YUKI_YUKA_NSBTX, 0);
}

BOOL SurfaceDrawer::TryLocateIYukiYukaTexture() {
    return LocateTexture(FindSlotFileData(FILE_ENEMY_I_YUKI_YUKA_NSBTX)) != 0;
}

void SurfaceDrawer::DrawStripAlongCurve(PlaneVector *pointPtr, PlaneVector *pointsEnd) {
    SetTexImageParamAndPlttBase(&mStripParams);
    reg_G3_BEGIN_VTXS = 3;
    s32 firstHeight = (s16) (pointPtr->mY >> 6);
    s32 firstTextureCoordinate = (s16) (pointPtr->mX >> 8);
    s32 firstVertexX = (s16) (pointPtr->mX >> 6);
    reg_G3_TEXCOORD = (u16) firstTextureCoordinate;
    reg_G3_VTX_16 = (u16) firstVertexX | (u16) firstHeight << 16;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = (u16) firstTextureCoordinate | 0x2300000;
    reg_G3_VTX_XY = -0x4c00000 | (u16) firstVertexX;
    pointPtr++;
    do {
        s32 vertexX = (s16) (pointPtr->mX >> 6);
        s32 vertexY = (s16) (pointPtr->mY >> 6);
        s32 textureCoordinate = (s16) (pointPtr->mX >> 8);
        pointPtr++;
        reg_G3_TEXCOORD = (u16) textureCoordinate;
        reg_G3_VTX_XY = (u16) vertexX | (u16) vertexY << 16;
        reg_G3_TEXCOORD = (u16) textureCoordinate | 0x2300000;
        reg_G3_VTX_XY = -0x4c00000 | (u16) vertexX;
    } while (pointPtr < pointsEnd);
    reg_G3_END_VTXS = 0;
}

void SurfaceDrawer::DrawLeftCap(s32 endPosition, s32 endHeight) {
    SetTexImageParamAndPlttBase(&mLeftCapParams);
    s16 height = endHeight;
    s32 leftVertexX = ((endPosition - 0x10000) << 10) >> 16;
    s32 rightVertexX = (endPosition << 10) >> 16;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = (u16) leftVertexX | (u16) height << 16;
    reg_G3_TEXCOORD = 0x2300000;
    reg_G3_VTX_XY = -0x4c00000 | (u16) leftVertexX;
    reg_G3_TEXCOORD = 0x2300100;
    reg_G3_VTX_XY = -0x4c00000 | (u16) rightVertexX;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = (u16) rightVertexX | (u16) height << 16;
    reg_G3_END_VTXS = 0;
}

void SurfaceDrawer::DrawRightCap(s32 endPosition, s32 endHeight) {
    SetTexImageParamAndPlttBase(&mRightCapParams);
    s16 height = endHeight;
    s32 leftVertexX = (endPosition << 10) >> 16;
    s32 rightVertexX = ((endPosition + 0x10000) << 10) >> 16;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = (u16) leftVertexX | (u16) height << 16;
    reg_G3_TEXCOORD = 0x2300000;
    reg_G3_VTX_XY = -0x4c00000 | (u16) leftVertexX;
    reg_G3_TEXCOORD = 0x2300100;
    reg_G3_VTX_XY = -0x4c00000 | (u16) rightVertexX;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = (u16) rightVertexX | (u16) height << 16;
    reg_G3_END_VTXS = 0;
}

void SurfaceDrawer::InitTextureParams() {
    WriteTextureParams(this, &mStripParams, 0x10000, 0, 0);
    WriteTextureParams(this, &mLeftCapParams, 0, 1, 1);
    WriteTextureParams(this, &mRightCapParams, 0, 2, 2);
}

void SurfaceDrawer::DrawSurface(Vector *position, PlaneVector *drawPoints, PlaneVector *drawPointsEnd,
                                PlaneVector *curvePoints) {
    PlaneVector *curveEnd = WriteCurveFromControlPoints(drawPoints, drawPointsEnd, curvePoints, 4, 0x400);
    SetTranslateScaleAndAttr(*position, &gDrawScale);
    DrawStripAlongCurve(curvePoints, curveEnd);
    s32 endHeight = curvePoints->mY >> 6;
    DrawLeftCap(curvePoints->mX, endHeight);
    DrawRightCap(curveEnd[-1].mX, endHeight);
}
