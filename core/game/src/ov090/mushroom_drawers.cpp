#include "ov090/mushroom_drawers.h"
#include "fixed12.h"
#include "types.h"
#include "ov090/rocking_mushroom_drawer.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "ov090/common.h"
#include "main/file_ids.h"

const u32 gRideHeightCapFileIds[] = {FILE_ENEMY_I_KINOKO_ASHIB_U_NSBTX, FILE_ENEMY_I_KINOKO_ASHIB2U_NSBTX};

static inline void WriteTexCoord(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = (u16) horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteVertexXYZ(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

void LoadRideHeightMushroomDrawerFiles(void) {
    LoadRideHeightMushroomCapFiles();
    LoadIKinokoKukiUNsbtx();
}

BOOL RideHeightMushroomDrawer::TryLocateTextures(u32 tableIndex) {
    if (mCapDrawer.TryLocateTextureByTableIndex(tableIndex) == 0) {
        return FALSE;
    }
    return mStalkBody.TryLocateIKinokoKukiUTexture();
}

void RideHeightMushroomDrawer::InitSizes(s32 maxHeight, s32 height, s32 widthIndex) {
    mMaxHeight = maxHeight;
    mHeight = height;
    mCapDrawer.SetupWithOffsetAndWidthIndex((height >> 1) + 0x10000, widthIndex);
    mStalkBody.RefreshTextureParams();
}

void RideHeightMushroomDrawer::DrawAtPosition(Vector *drawPos) {
    reg_G3_MTX_PUSH = 0;
    {
        Vector capPos = *drawPos;
        capPos.y = capPos.y + (mHeight >> 1);
        mCapDrawer.DrawAtPosition(&capPos);
    }
    reg_G3_MTX_POP = 1;
    Vector bodyPos = *drawPos;
    bodyPos.z = bodyPos.z - 0x400;
    mStalkBody.DrawAtPositionWithHeights(&bodyPos, mMaxHeight, mHeight);
}

void RideHeightMushroomDrawer::SetHeight(s32 height) {
    mCapDrawer.RefreshVertexYs((height >> 1) + 0x10000);
    mHeight = height;
}

void LoadIKinokoKukiUNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_KUKI_U_NSBTX, 0);
}

BOOL RideHeightStalkBodyDrawer::TryLocateIKinokoKukiUTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_KUKI_U_NSBTX)) != 0;
}

void RideHeightStalkBodyDrawer::RefreshTextureParams() {
    u32 texImageParam = mTextureHolder.GetTexImageParam(0);
    mTexImageParam = texImageParam;
    mDerivedTexImageParam = (texImageParam & -0x3900000) | (((texImageParam & 0xffff) + 32) & 0xffff) | 0x820000;
    mTexPlttBase = mTextureHolder.GetPlttBase(0);
}

void RideHeightStalkBodyDrawer::DrawAtPositionWithHeights(Vector *drawPos, s32 maxHeight, s32 height) {
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    u32 shiftedTexCoordT = (u16) (maxHeight << 8 >> 16) << 16;
    s32 vertexY = height << 10 >> 16;
    u32 shiftedVertexY = (u16) vertexY << 16;
    reg_G3_TEXPLTT_BASE = mTexPlttBase;
    s32 shiftedOffsetVertexY = (u16) ((s16) (vertexY + 0x400)) << 16;
    reg_G3_TEXIMAGE_PARAM = mDerivedTexImageParam;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = shiftedTexCoordT;
    reg_G3_VTX_16 = 0xfe00;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = shiftedTexCoordT | 0x100;
    reg_G3_VTX_XY = 0x200;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = shiftedVertexY | 0x200;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = shiftedVertexY | 0xfe00;
    reg_G3_END_VTXS = 0;
    reg_G3_TEXIMAGE_PARAM = mTexImageParam;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = shiftedVertexY | 0xfe00;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = shiftedVertexY | 0x200;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = shiftedOffsetVertexY | (u32) 0x200;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = shiftedOffsetVertexY | 0xfe00u;
    reg_G3_END_VTXS = 0;
}

void LoadRideHeightMushroomCapFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB_U_NSBTX, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB2U_NSBTX, 0);
}

BOOL RideHeightCapDrawer::TryLocateTextureByTableIndex(u32 tableIndex) {
    return mTextureHolder.LocateTexture(FindSlotFileData(gRideHeightCapFileIds[tableIndex])) != 0;
}

void RideHeightCapDrawer::RefreshVertexYs(s32 offset) {
    mTopVertexY = (offset + 0x11000) >> 6;
    mBottomVertexY = (offset - 0x7000) >> 6;
}

void RideHeightCapDrawer::SetupWithOffsetAndWidthIndex(s32 offset, s32 widthIndex) {
    RefreshVertexYs(offset);
    s32 leftVertexX = ((u32) (-widthIndex << 15) >> 6) - 0x400;
    mLeftVertexX = leftVertexX;
    mMiddleEndVertexX = leftVertexX + 0x400 + (widthIndex << 10);
    WriteTextureParams(&mTextureHolder, &mTextureParams, 0x50000, 0, 0);
}

void RideHeightCapDrawer::DrawAtPosition(Vector *drawPos) {
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    SetTexImageParamAndPlttBase(&mTextureParams);
    reg_G3_BEGIN_VTXS = 1;
    s16 leftEdge = mLeftVertexX;
    s16 top = mTopVertexY;
    s16 bottom = mBottomVertexY;
    s16 vertexX = leftEdge + 0x400;
    WriteTexCoord(0, 0);
    WriteVertexXYZ(leftEdge, top, 0);
    WriteTexCoord(0, 0x180);
    WriteVertexXY(leftEdge, bottom);
    WriteTexCoord(0x100, 0x180);
    WriteVertexXY(vertexX, bottom);
    WriteTexCoord(0x100, 0);
    WriteVertexXY(vertexX, top);
    s16 middleEndX = mMiddleEndVertexX;
    while (vertexX < middleEndX) {
        WriteTexCoord(0x100, 0);
        WriteVertexXY(vertexX, top);
        WriteTexCoord(0x100, 0x180);
        WriteVertexXY(vertexX, bottom);
        vertexX += 0x400;
        WriteTexCoord(0x200, 0x180);
        WriteVertexXY(vertexX, bottom);
        WriteTexCoord(0x200, 0);
        WriteVertexXY(vertexX, top);
    }
    WriteTexCoord(0x700, 0);
    WriteVertexXY(vertexX, top);
    WriteTexCoord(0x700, 0x180);
    WriteVertexXY(vertexX, bottom);
    vertexX += 0x400;
    WriteTexCoord(0x800, 0x180);
    WriteVertexXY(vertexX, bottom);
    WriteTexCoord(0x800, 0);
    WriteVertexXY(vertexX, top);
    reg_G3_END_VTXS = 0;
}

void LoadSeesawMushroomDrawerFiles(void) {
    LoadIKinokoAshibSNsbtx();
    LoadIKinokoKukiSLTexture();
}

BOOL SeesawMushroomDrawer::TryLocateTextures() {
    if (mCapDrawer.TryLocateIKinokoAshibSTexture() == 0) {
        return FALSE;
    }
    return mStalkBand.TryLocateIKinokoKukiSLTexture();
}

void SeesawMushroomDrawer::InitSizes(s32 widthIndex) {
    mCapDrawer.SetupWithOffsetAndWidthIndex(0x32000, widthIndex);
    mStalkBand.InitBand(0x64000, 16, 0x20000, 0);
}

void SeesawMushroomDrawer::DrawAtAngle(Vector *drawPos, u16 angle) {
    reg_G3_MTX_PUSH = 0;
    mCapDrawer.DrawAtAngle(drawPos, angle);
    reg_G3_MTX_POP = 1;
    Vector bandPos = *drawPos;
    bandPos.z = bandPos.z - 0x400;
    mStalkBand.DrawAtAngle(&bandPos, angle);
}

BOOL LoadIKinokoKukiSLTexture(void) {
    return LoadTextureByIdWrapper(0x53d);
}

BOOL StalkBand::TryLocateIKinokoKukiSLTexture() {
    return TryLocateTextureByIdWrapper(0x53d);
}

void LoadIKinokoAshibSNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB_S_NSBTX, 0);
}

BOOL AngledCapDrawer::TryLocateIKinokoAshibSTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_ASHIB_S_NSBTX)) != 0;
}

void LoadPulsingMushroomDrawerFiles(void) {
    LoadIKinokoAshibYNsbtx();
    LoadIKinokoKukiYLTexture();
}

BOOL PulsingMushroomDrawer::TryLocateTextures() {
    if (mCapDrawer.TryLocateIKinokoAshibYTexture() == 0) {
        return FALSE;
    }
    return mStalkBand.TryLocateIKinokoKukiYLTexture();
}

void PulsingMushroomDrawer::InitSizes(Vector *drawPos, s32 height, s32 capThickness) {
    mDrawPos.x = drawPos->x;
    mDrawPos.y = drawPos->y;
    s32 stalkLength = height;
    mDrawPos.z = drawPos->z;
    stalkLength = stalkLength - capThickness;
    mHeight = height;
    mStalkLength = stalkLength + 0x8000;
    mCapDrawer.SetupWithTopAndBottom(height, stalkLength);
    mStalkBand.InitBand(stalkLength + 0x8000, 8, 0x10000, 0);
}

void PulsingMushroomDrawer::DrawWithExtraWidth(s32 extraWidth) {
    reg_G3_MTX_PUSH = 0;
    mCapDrawer.DrawWithExtraWidth(&mDrawPos, extraWidth);
    reg_G3_MTX_POP = 1;
    Vector bandPos = mDrawPos;
    bandPos.y = bandPos.y + (mStalkLength >> 1);
    bandPos.z = 0x20000;
    mStalkBand.DrawAtAngle(&bandPos, 0);
}

void PulsingMushroomDrawer::SetCapThickness(s32 capThickness) {
    s32 stalkLength = mHeight - capThickness + 0x8000;
    mStalkLength = stalkLength;
    mStalkBand.mLength = stalkLength;
    mCapDrawer.RefreshBottomVertexY(mHeight - capThickness);
}

BOOL LoadIKinokoKukiYLTexture(void) {
    return LoadTextureByIdWrapper(0x543);
}

BOOL StalkBand::TryLocateIKinokoKukiYLTexture() {
    return TryLocateTextureByIdWrapper(0x543);
}

void LoadIKinokoAshibYNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB_Y_NSBTX, 0);
}

BOOL PulsingCapDrawer::TryLocateIKinokoAshibYTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_ASHIB_Y_NSBTX)) != 0;
}

void PulsingCapDrawer::RefreshTopVertexY(s32 top) {
    mTopVertexY = top >> 6;
}

void PulsingCapDrawer::RefreshBottomVertexY(s32 bottom) {
    mBottomVertexY = bottom >> 6;
}

void PulsingCapDrawer::SetupWithTopAndBottom(s32 top, s32 bottom) {
    RefreshTopVertexY(top);
    RefreshBottomVertexY(bottom);
    WriteTextureParams(&mTextureHolder, &mTextureParams, 0x50000, 0, 0);
}

void PulsingCapDrawer::DrawWithExtraWidth(Vector *drawPos, s32 extraWidth) {
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    SetTexImageParamAndPlttBase(&mTextureParams);
    s32 negatedWidth = -extraWidth;
    reg_G3_BEGIN_VTXS = 1;
    s32 halfNegatedWidth = negatedWidth >> 1;
    u16 vertexXFirst = (halfNegatedWidth - 0x10000) << 10 >> 16;
    u16 vertexXSecond = halfNegatedWidth << 10 >> 16;
    s32 thirdVertexBase = extraWidth + (negatedWidth >> 1);
    u16 vertexXThird = thirdVertexBase << 10 >> 16;
    u16 top = mTopVertexY;
    u16 bottom = mBottomVertexY;
    reg_G3_TEXCOORD = 0;
    u16 vertexXFourth = (thirdVertexBase + 0x10000) << 10 >> 16;
    reg_G3_VTX_16 = vertexXFirst | top << 16;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = vertexXFirst | bottom << 16;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = vertexXSecond | bottom << 16;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = vertexXSecond | top << 16;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = vertexXSecond | top << 16;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = vertexXSecond | bottom << 16;
    reg_G3_TEXCOORD = 0x1000200;
    reg_G3_VTX_XY = vertexXThird | bottom << 16;
    reg_G3_TEXCOORD = 0x200;
    reg_G3_VTX_XY = vertexXThird | top << 16;
    reg_G3_TEXCOORD = 0x300;
    reg_G3_VTX_XY = vertexXThird | top << 16;
    reg_G3_TEXCOORD = 0x1000300;
    reg_G3_VTX_XY = vertexXThird | bottom << 16;
    reg_G3_TEXCOORD = 0x1000400;
    reg_G3_VTX_XY = vertexXFourth | bottom << 16;
    reg_G3_TEXCOORD = 0x400;
    reg_G3_VTX_XY = vertexXFourth | top << 16;
    reg_G3_END_VTXS = 0;
}

void LoadSpringMushroomDrawerFiles(void) {
    LoadIKinokoAshibTNsbtx();
    LoadIKinokoKukiTLTexture();
}

BOOL SpringMushroomDrawer::TryLocateTextures() {
    if (mCapDrawer.TryLocateIKinokoAshibTTexture() == 0) {
        return FALSE;
    }
    return mStalkBand.TryLocateIKinokoKukiTLTexture();
}

void SpringMushroomDrawer::InitSizes(s32 height) {
    mCapDrawer.SetupWithOffset(height >> 1);
    mStalkBand.InitBand(height, 8, 0x10000, 0);
}

void SpringMushroomDrawer::DrawWithDisplacement(Vector *drawPos, s32 displacement) {
    reg_G3_MTX_PUSH = 0;
    mCapDrawer.DrawWithDisplacement(drawPos, displacement);
    reg_G3_MTX_POP = 1;
    Vector bandPos = *drawPos;
    bandPos.z = bandPos.z - 0x400;
    mStalkBand.DrawAtAngle(&bandPos, 0);
}

BOOL LoadIKinokoKukiTLTexture(void) {
    return LoadTextureByIdWrapper(0x53f);
}

BOOL StalkBand::TryLocateIKinokoKukiTLTexture() {
    return TryLocateTextureByIdWrapper(0x53f);
}

void LoadIKinokoAshibTNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KINOKO_ASHIB_T_NSBTX, 0);
}

BOOL SpringCapDrawer::TryLocateIKinokoAshibTTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KINOKO_ASHIB_T_NSBTX)) != 0;
}

void SpringCapDrawer::RefreshVertexYs(s32 offset) {
    mTopVertexY = (offset + 0xc000) >> 6;
    mBottomVertexY = (offset - 0xc000) >> 6;
}

void SpringCapDrawer::SetupWithOffset(s32 offset) {
    RefreshVertexYs(offset);
    WriteTextureParams(&mTextureHolder, &mTextureParams, 0, 0, 0);
}

void SpringCapDrawer::DrawWithDisplacement(Vector *drawPos, s32 displacement) {
    s16 bottom;
    s32 top;
    s16 vertexX;
    s32 angle;
    s32 i;
    s32 texCoordS;
    s32 sineValue;
    s32 vertexYOffset;
    SetTranslateScaleAndAttr(*drawPos, &gDrawScale);
    SetTexImageParamAndPlttBase(&mTextureParams);
    reg_G3_BEGIN_VTXS = 3;
    top = mTopVertexY;
    bottom = mBottomVertexY;
    vertexX = -0xc00;
    WriteTexCoord(0, 0);
    reg_G3_VTX_16 = (u16) vertexX | ((u16) top << 16);
    reg_G3_VTX_16 = 0;
    WriteTexCoord(0, 0x180);
    WriteVertexXY(vertexX, bottom);
    vertexX += 0x600;
    angle = 0x2000;
    texCoordS = 0x180;
    for (i = 0; i < 4; i++) {
        sineValue = FX_SinIdx(angle);
        vertexYOffset = MUL_FIXED12_ROUNDED(displacement, sineValue) >> 6;
        WriteTexCoord(texCoordS, 0);
        WriteVertexXY(vertexX, top + vertexYOffset);
        WriteTexCoord(texCoordS, 0x180);
        WriteVertexXY(vertexX, bottom - vertexYOffset);
        vertexX += 0x600;
        angle = (u16) (angle + 0x2000);
        texCoordS += 0x180;
    }
    reg_G3_END_VTXS = 0;
}
