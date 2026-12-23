#include "ov090/rocking_mushroom_drawer.h"
#include "fixed12.h"
#include "types.h"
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
#include "ov054/common.h"
#include "ov054/curve_band.h"
#include "ov090/common.h"
#include "main/file_ids.h"

const u32 gCapTextureFileIds[] = {FILE_ENEMY_I_KINOKO_ASHIBA_NSBTX, FILE_ENEMY_I_KINOKO_ASHIBA2_NSBTX,
                                  FILE_ENEMY_I_KINOKO_ASHIB_S_NSBTX};

static inline void WriteTexCoordSignExtended(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteVertexXYZ(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteVertexXY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

RockingMushroomDrawer::~RockingMushroomDrawer() {}

void LoadRockingMushroomDrawerFiles(u32 tableIndex) {
    LoadCapTextureFileByTableIndex(tableIndex);
    LoadTextureByIdWrapper(0x53b);
}

BOOL RockingMushroomDrawer::TryLocateTextures(u32 tableIndex) {
    if (mCapDrawer.TryLocateTextureByTableIndex(tableIndex) == 0) {
        return FALSE;
    }
    return mStalkBand.TryLocateTextureByIdWrapper(0x53b);
}

void RockingMushroomDrawer::InitSizes(s32 height, s32 widthIndex, s32 unusedValue) {
    mCapDrawer.SetupWithOffsetAndWidthIndex(height >> 1, widthIndex);
    mStalkBand.InitBand(height, 16, 0x20000, 0);
}

void RockingMushroomDrawer::DrawAtAngle(Vector *drawPos, s32 angle) {
    reg_G3_MTX_PUSH = 0;
    mCapDrawer.DrawAtAngle(drawPos, angle);
    reg_G3_MTX_POP = 1;
    Vector bandPos = *drawPos;
    bandPos.z = 0x20000;
    mStalkBand.DrawAtAngle(&bandPos, angle);
}

void RockingMushroomDrawer::SetHeight(s32 height) {
    mCapDrawer.RefreshVertexYs(height >> 1);
    mStalkBand.mLength = height;
}

BOOL LoadTextureByIdWrapper(u32 textureId) {
    return LoadTextureById(textureId);
}

BOOL StalkBand::TryLocateTextureByIdWrapper(u32 textureId) {
    return TryLocateTextureById(textureId);
}

void StalkBand::RefreshControlPoints(s32 angle) {
    s32 tableIndex = (u16) (angle + 0x4000) >> 4;
    s32 length = mLength;
    mControlPoints[0].mX = MUL_FIXED12_ROUNDED(length, FX_SinCosTable_[tableIndex * 2 + 1]);
    mControlPoints[0].mY = MUL_FIXED12_ROUNDED(length, FX_SinCosTable_[tableIndex * 2]);
    s32 lowerOffset = -length;
    if (gZoom[gCurrentSlot] == 0x1000) {
        lowerOffset = lowerOffset - 0x2000;
    } else {
        lowerOffset = lowerOffset - 0x4000;
    }
    mControlPoints[2].mX = 0;
    mControlPoints[2].mY = lowerOffset;
    mUnk_15c = length;
    mUnk_160 = length;
}

void StalkBand::InitBand(s32 length, u8 halfWidth, s32 textureHeight, u16 angle) {
    mLength = length;
    RefreshControlPoints(angle);
    mControlPoints[1].mX = 0;
    mControlPoints[1].mY = 0;
    InitDrawParams(halfWidth, textureHeight, 0, 3);
}

void StalkBand::DrawAtAngle(Vector *drawPos, s32 angle) {
    RefreshControlPoints(angle);
    BuildPointsAndDraw(drawPos, mControlPoints, mControlPoints + 3, &mUnk_15c, mBandPoints, 0);
}

void LoadCapTextureFileByTableIndex(u32 tableIndex) {
    AcquireHeapFileInActiveSlots(gCapTextureFileIds[tableIndex], 0);
}

BOOL AngledCapDrawer::TryLocateTextureByTableIndex(u32 tableIndex) {
    return mTextureHolder.LocateTexture(FindSlotFileData(gCapTextureFileIds[tableIndex])) != 0;
}

void AngledCapDrawer::RefreshVertexYs(s32 offset) {
    mTopVertexY = (offset + 0xc000) >> 6;
    mBottomVertexY = (offset - 0xc000) >> 6;
}

void AngledCapDrawer::SetupWithOffsetAndWidthIndex(s32 offset, s32 widthIndex) {
    RefreshVertexYs(offset);
    s32 leftEdge = ((u32) (-widthIndex << 16) >> 6) - 0x800;
    mLeftVertexX = leftEdge;
    mMiddleEndVertexX = leftEdge + 0x800 + (widthIndex << 11);
    WriteTextureParams(&mTextureHolder, &mTextureParams, 0x50000, 0, 0);
}

void AngledCapDrawer::DrawAtAngle(Vector *drawPos, s32 angle) {
    s32 posZ = drawPos->z;
    s32 posY = drawPos->y;
    s32 posX = drawPos->x;
    reg_G3_MTX_TRANS = posX;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    ApplyRotZByAngle(angle);
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    ResetTextureMatrix();
    SetTexImageParamAndPlttBase(&mTextureParams);
    reg_G3_BEGIN_VTXS = 1;
    s16 leftEdge = mLeftVertexX;
    s16 top = mTopVertexY;
    s16 bottom = mBottomVertexY;
    s16 segmentRightX = leftEdge + 0x800;
    WriteTexCoordSignExtended(0, 0);
    WriteVertexXYZ(leftEdge, top, 0);
    WriteTexCoordSignExtended(0, 0x180);
    WriteVertexXY(leftEdge, bottom);
    WriteTexCoordSignExtended(0x200, 0x180);
    WriteVertexXY(segmentRightX, bottom);
    WriteTexCoordSignExtended(0x200, 0);
    WriteVertexXY(segmentRightX, top);
    s16 middleEndX = mMiddleEndVertexX;
    while (segmentRightX < middleEndX) {
        WriteTexCoordSignExtended(0x200, 0);
        WriteVertexXY(segmentRightX, top);
        WriteTexCoordSignExtended(0x200, 0x180);
        WriteVertexXY(segmentRightX, bottom);
        segmentRightX += 0x800;
        WriteTexCoordSignExtended(0x400, 0x180);
        WriteVertexXY(segmentRightX, bottom);
        WriteTexCoordSignExtended(0x400, 0);
        WriteVertexXY(segmentRightX, top);
    }
    WriteTexCoordSignExtended(0x600, 0);
    WriteVertexXY(segmentRightX, top);
    WriteTexCoordSignExtended(0x600, 0x180);
    WriteVertexXY(segmentRightX, bottom);
    segmentRightX += 0x800;
    WriteTexCoordSignExtended(0x800, 0x180);
    WriteVertexXY(segmentRightX, bottom);
    WriteTexCoordSignExtended(0x800, 0);
    WriteVertexXY(segmentRightX, top);
    reg_G3_END_VTXS = 0;
}
