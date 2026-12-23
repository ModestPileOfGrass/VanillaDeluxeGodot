#include "ov049/plain_ride_height_drawer.h"
#include "ov010/common.h"
#include "ov049/common.h"
#include "main/file_slot_loading.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "registers.h"

static inline void WriteTexCoordSignExtended(s16 coordS, s16 coordT) {
    reg_G3_TEXCOORD = coordS | (coordT << 16);
}

static inline void WriteVertexXYZ(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

void LoadPlainRideHeightDrawerFiles(void) {
    LoadIKinokoAshib3UNsbtx();
    LoadIKinokoKukiU3Nsbtx();
}

BOOL PlainRideHeightDrawer::TryLocateTextures() {
    if (TryLocateIKinokoAshib3UTexture() == 0) {
        return FALSE;
    }
    return mStalkBody.TryLocateIKinokoKukiU3Texture();
}

void PlainRideHeightDrawer::InitSizes(s32 maxHeight, s32 height, s32 widthIndex) {
    mMaxHeight = maxHeight;
    mHeight = height;
    SetupWithOffsetAndWidthIndex((height >> 1) + 0x10000, widthIndex);
    mStalkBody.SetupTextureParams();
}

void PlainRideHeightDrawer::DrawAtPosition(Vector *drawPos) {
    reg_G3_MTX_PUSH = 0;
    {
        Vector capPos;
        capPos.x = drawPos->x;
        capPos.y = drawPos->y;
        capPos.z = drawPos->z;
        capPos.y = capPos.y + (mHeight >> 1);
        DrawCapAtPosition(&capPos);
    }
    reg_G3_MTX_POP = 1;
    Vector bodyPos;
    bodyPos.x = drawPos->x;
    bodyPos.y = drawPos->y;
    bodyPos.z = drawPos->z;
    bodyPos.z = bodyPos.z - 0x400;
    mStalkBody.DrawWithHeights(&bodyPos, mMaxHeight, mHeight);
}

void PlainRideHeightDrawer::SetHeight(s32 height) {
    RefreshVertexYs((height >> 1) + 0x10000);
    mHeight = height;
}

void LoadIKinokoKukiU3Nsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_KUKI_U3_NSBTX, 0);
}

BOOL PlainRideHeightStalkBodyDrawer::TryLocateIKinokoKukiU3Texture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_KUKI_U3_NSBTX)) != 0;
}

void PlainRideHeightStalkBodyDrawer::SetupTextureParams() {
    u32 texImageParam = mTextureHolder.GetTexImageParam(0);
    mSecondQuadTexImageParam = texImageParam;
    mFirstQuadTexImageParam = (texImageParam & -0x3900000) | (((texImageParam & 0xffff) + 0x20) & 0xffff) | 0x820000;
    mTexPlttBase = mTextureHolder.GetPlttBase(0);
}

void PlainRideHeightStalkBodyDrawer::DrawWithHeights(Vector *drawPos, s32 maxHeight, s32 height) {
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    u32 maxHeightTexCoord = (u16) (maxHeight << 8 >> 16) << 16;
    s32 heightVertexY = height << 10 >> 16;
    u32 heightVertexYHigh = (u16) heightVertexY << 16;
    reg_G3_TEXPLTT_BASE = mTexPlttBase;
    s32 offsetVertexYHigh = (u16) ((s16) (heightVertexY + 0x400)) << 16;
    reg_G3_TEXIMAGE_PARAM = mFirstQuadTexImageParam;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = maxHeightTexCoord;
    reg_G3_VTX_16 = 0xfe00;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = maxHeightTexCoord | 0x100;
    reg_G3_VTX_XY = 0x200;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = heightVertexYHigh | 0x200;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = heightVertexYHigh | 0xfe00;
    reg_G3_END_VTXS = 0;
    reg_G3_TEXIMAGE_PARAM = mSecondQuadTexImageParam;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = heightVertexYHigh | 0xfe00;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = heightVertexYHigh | 0x200;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = offsetVertexYHigh | (u32) 0x200;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = offsetVertexYHigh | 0xfe00u;
    reg_G3_END_VTXS = 0;
}

void LoadIKinokoAshib3UNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB3U_NSBTX, 0);
}

BOOL PlainRideHeightDrawer::TryLocateIKinokoAshib3UTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_ASHIB3U_NSBTX)) != 0;
}

void PlainRideHeightDrawer::RefreshVertexYs(s32 offset) {
    mTopVertexY = (offset + 0x11000) >> 6;
    mBottomVertexY = (offset - 0x7000) >> 6;
}

void PlainRideHeightDrawer::SetupWithOffsetAndWidthIndex(s32 offset, s32 widthIndex) {
    RefreshVertexYs(offset);
    s32 leftEdge = ((u32) (-widthIndex << 15) >> 6) - 0x400;
    mLeftVertexX = leftEdge;
    mMiddleEndVertexX = leftEdge + 0x400 + (widthIndex << 10);
    WriteTextureParams(&mTextureHolder, &mTextureParams, 0x50000, 0, 0);
}

void PlainRideHeightDrawer::DrawCapAtPosition(Vector *drawPos) {
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    SetTexImageParamAndPlttBase(&mTextureParams);
    reg_G3_BEGIN_VTXS = 1;
    s16 leftEdge = mLeftVertexX;
    s16 top = mTopVertexY;
    s16 bottom = mBottomVertexY;
    s16 columnX = leftEdge + 0x400;
    WriteTexCoordSignExtended(0, 0);
    WriteVertexXYZ(leftEdge, top, 0);
    WriteTexCoordSignExtended(0, 0x180);
    WriteVertexXY(leftEdge, bottom);
    WriteTexCoordSignExtended(0x100, 0x180);
    WriteVertexXY(columnX, bottom);
    WriteTexCoordSignExtended(0x100, 0);
    WriteVertexXY(columnX, top);
    s16 middleEndX = mMiddleEndVertexX;
    while (columnX < middleEndX) {
        WriteTexCoordSignExtended(0x100, 0);
        WriteVertexXY(columnX, top);
        WriteTexCoordSignExtended(0x100, 0x180);
        WriteVertexXY(columnX, bottom);
        columnX += 0x400;
        WriteTexCoordSignExtended(0x200, 0x180);
        WriteVertexXY(columnX, bottom);
        WriteTexCoordSignExtended(0x200, 0);
        WriteVertexXY(columnX, top);
    }
    WriteTexCoordSignExtended(0x700, 0);
    WriteVertexXY(columnX, top);
    WriteTexCoordSignExtended(0x700, 0x180);
    WriteVertexXY(columnX, bottom);
    columnX += 0x400;
    WriteTexCoordSignExtended(0x800, 0x180);
    WriteVertexXY(columnX, bottom);
    WriteTexCoordSignExtended(0x800, 0);
    WriteVertexXY(columnX, top);
    reg_G3_END_VTXS = 0;
}
