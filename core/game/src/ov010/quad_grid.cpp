#include "ov010/quad_grid.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov010/tiled_part_quad_bar.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "model_set_and_texture_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"

const TextureSource gTextureSourceTable[142] = {
    {0xc70406f9, 4, 0},
    {0xc70406f9, 5, 0},
    {0xc70406f9, 0xa, 0},
    {0xc70406f9, 0xb, 0},
    {0xc70406f9, 0xc, 0},
    {0xc70406f9, 0xd, 0},
    {0xc70406f9, 0xe, 0},
    {0xc70406f9, 0xf, 0},
    {0xc70406f9, 0x10, 0},
    {0xc70406f9, 0x11, 0},
    {0xc70406f9, 0x12, 0},
    {0xc70406f9, 0x13, 0},
    {0xc70406f9, 0x14, 0},
    {0xc70406f9, 0x15, 0},
    {0xc70406f9, 0x16, 0},
    {0xc70406f9, 0x17, 0},
    {0xc70406f9, 0x18, 0},
    {0xc70406f9, 0x19, 0},
    {0xc70406f9, 0x1a, 0},
    {0xc70406f9, 0x1b, 0},
    {0xc70406f9, 0, 0},
    {0xc70406f9, 2, 0},
    {0xc70406f9, 1, 0},
    {0xc70406f9, 3, 0},
    {0xc70406f9, 6, 0},
    {0xc70406f9, 7, 0},
    {0xc70406f9, 8, 0},
    {0xc70406f9, 9, 0},
    {0xc70406f9, 4, 0x20},
    {0xc70406f9, 5, 0x20},
    {0xc70406f9, 0x12, 0x20},
    {0xc70406f9, 0x13, 0x20},
    {0xc70406f9, 0x14, 0x20},
    {0xc70406f9, 0x15, 0x20},
    {0xc70406f9, 0x16, 0x20},
    {0xc70406f9, 0x17, 0x20},
    {0xc70406f9, 0x18, 0x20},
    {0xc70406f9, 0x19, 0x20},
    {0xc70406f9, 0x1a, 0x20},
    {0xc70406f9, 0x1b, 0x20},
    {0xc70406f9, 0, 0x20},
    {0xc70406f9, 2, 0x20},
    {0xc70406f9, 1, 0x20},
    {0xc70406f9, 3, 0x20},
    {0xc70406f9, 6, 0x20},
    {0xc70406f9, 7, 0x20},
    {0xc70406f9, 8, 0x20},
    {0xc70406f9, 9, 0x20},
    {0xc70406f9, 4, 0x40},
    {0xc70406f9, 5, 0x40},
    {0xc70406f9, 0x12, 0x40},
    {0xc70406f9, 0x13, 0x40},
    {0xc70406f9, 0x14, 0x40},
    {0xc70406f9, 0x15, 0x40},
    {0xc70406f9, 0x16, 0x40},
    {0xc70406f9, 0x17, 0x40},
    {0xc70406f9, 0x18, 0x40},
    {0xc70406f9, 0x19, 0x40},
    {0xc70406f9, 0x1a, 0x40},
    {0xc70406f9, 0x1b, 0x40},
    {0xc70406f9, 0, 0x40},
    {0xc70406f9, 2, 0x40},
    {0xc70406f9, 1, 0x40},
    {0xc70406f9, 3, 0x40},
    {0xc70406f9, 6, 0x40},
    {0xc70406f9, 7, 0x40},
    {0xc70406f9, 8, 0x40},
    {0xc70406f9, 9, 0x40},
    {0x726, 0, 0},
    {0x72f, 0, 0},
    {0x730, 0, 0},
    {0x731, 0, 0},
    {0x732, 0, 0},
    {0x733, 0, 0},
    {0x734, 0, 0},
    {0x735, 0, 0},
    {0x736, 0, 0},
    {0x727, 0, 0},
    {0x728, 0, 0},
    {0x729, 0, 0},
    {0x72a, 0, 0},
    {0x72b, 0, 0},
    {0x72c, 0, 0},
    {0x72d, 0, 0},
    {0x72e, 0, 0},
    {0x6f5, 0, 0},
    {0x6f6, 0, 0},
    {0x6f7, 0, 0},
    {0x6f8, 0, 0},
    {0x707, 0, 0},
    {0x708, 0, 0},
    {0x709, 0, 0},
    {0x70a, 0, 0},
    {0x70b, 0, 0},
    {0x70c, 0, 0},
    {0x70d, 0, 0},
    {0x70e, 0, 0},
    {0x700, 0, 0},
    {0x6fd, 0, 0},
    {0x703, 0, 0},
    {0x6fe, 0, 0},
    {0x6fb, 0, 0},
    {0x701, 0, 0},
    {0x6ff, 0, 0},
    {0x6fc, 0, 0},
    {0x702, 0, 0},
    {0x704, 0, 0},
    {0x704, 1, 0},
    {0x704, 2, 0},
    {0x704, 3, 0},
    {0x704, 4, 0},
    {0x704, 5, 0},
    {0x704, 6, 0},
    {0x704, 7, 0},
    {0x704, 8, 0},
    {0x704, 9, 0},
    {0x704, 0xa, 0},
    {0x704, 0xb, 0},
    {0x705, 0, 0},
    {0x706, 1, 0},
    {0x706, 0, 0},
    {0x70f, 0, 0},
    {0x710, 0, 0},
    {0x71d, 0, 0},
    {0x71e, 0, 0},
    {0x71f, 0, 0},
    {0x720, 0, 0},
    {0x721, 0, 0},
    {0x722, 0, 0},
    {0x723, 0, 0},
    {0x711, 0, 0},
    {0x715, 0, 0},
    {0x716, 0, 0},
    {0x717, 0, 0},
    {0x718, 0, 0},
    {0x719, 0, 0},
    {0x71a, 0, 0},
    {0x71b, 0, 0},
    {0x71c, 0, 0},
    {0x712, 0, 0},
    {0x713, 0, 0},
    {0x714, 0, 0},
};

QuadGrid::QuadGrid() {}

QuadGrid::~QuadGrid() {}

void LoadTextureParamTable(void *unusedTileMapView) {
    TextureParams *tableRecord = gTextureParamTable;
    const TextureSource *sourceRow = gTextureSourceTable;
    BOOL limited = gLinkSessionKind != 0;
    const TextureSource *rowsEnd = sourceRow + (limited ? 0x44 : 0x8e);
    do {
        LoadedFile *file = AcquireHeapFileInActiveSlots(sourceRow->mFileId, 0);
        if (file != NULL) {
            NNSG3dResTex *texture = NNS_G3dGetTex((NNSG3dResFileHeader *) file);
            if (texture != NULL) {
                TryReadTextureImageParam(texture, sourceRow->mTextureIndex, &tableRecord->mTexImageParam);
                TryReadTexturePaletteBase(texture, 0, &tableRecord->mTexPlttBase);
            }
        }
        sourceRow++;
        tableRecord++;
    } while (sourceRow < rowsEnd);
}

s32 NopAlwaysTrueAfterTextureParams(void *quadGrid) {
    return 1;
}

void InitTextureParamTable(QuadGrid *owner) {
    TextureParams *ownRecord = &owner->mTextureParams[1];
    TextureParams *ownRecordsEnd = &owner->mTextureParams[143];
    TextureParams *tableRecord = gTextureParamTable;
    const TextureSource *sourceRow = gTextureSourceTable;
    for (; ownRecord < ownRecordsEnd; ownRecord++) {
        ownRecord->mTexImageParam = tableRecord->mTexImageParam;
        ownRecord->mTexPlttBase = tableRecord->mTexPlttBase + sourceRow->mPlttBaseOffset;
        tableRecord++;
        sourceRow++;
    }
}

void FillQuadGridWithEntry(QuadGrid *owner, s32 entryHandle) {
    if (entryHandle != 0) {
        entryHandle = (s32) owner->mTextureParams + entryHandle * 8;
        FillQuadGrid(owner->mCells, entryHandle);
    } else {
        FillQuadGrid(owner->mCells, 0);
    }
}

void InitQuadGrid(QuadGrid *owner) {
    InitTextureParamTable(owner);
    FillQuadGridWithEntry(owner, 0);
}

void FlushAndDrawQuadGrid(QuadGrid *owner, Vector *pos, Vector *viewCenterOffset, u32 alpha, u16 rotationAngle) {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    DrawQuadGrid(&owner->mCells[0][0], pos, viewCenterOffset, alpha, rotationAngle);
}

s32 FillQuadGrid(void *grid, s32 value) {
    s32 *cell;
    for (cell = (s32 *) grid; cell < (s32 *) grid + 0x268; cell++) {
        *cell = value;
    }
    return value;
}

void DrawQuadGrid(TextureParams **cells, Vector *pos, Vector *viewCenterOffset, u32 alpha, u16 rotationAngle) {
    s16 rowY;
    s16 columnX;
    s32 translateDepth = pos->z;
    s32 translateVertical = pos->y;
    s32 translateHorizontal = pos->x;
    s32 nextRowY;
    reg_G3_MTX_TRANS = translateHorizontal;
    reg_G3_MTX_TRANS = translateVertical;
    reg_G3_MTX_TRANS = translateDepth;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = alpha << 16 | 0x80;
    ResetTextureMatrix();
    for (rowY = 0; rowY < 0x5800; rowY += 0x400) {
        for (columnX = 0; columnX < 0x7000; columnX += 0x400) {
            if (*cells != NULL) {
                SetTexImageParamAndPlttBase(*cells);
                reg_G3_BEGIN_VTXS = 1;
                reg_G3_TEXCOORD = 0;
                nextRowY = rowY + 0x400;
                reg_G3_VTX_16 = (u16) columnX | (u16) ((s16) nextRowY) << 16;
                reg_G3_VTX_16 = 0;
                reg_G3_TEXCOORD = 0x1000000;
                reg_G3_VTX_XY = (u16) rowY << 16 | (u16) columnX;
                reg_G3_TEXCOORD = 0x01000100;
                reg_G3_VTX_XY = (u16) rowY << 16 | (u16) ((s16) (columnX + 0x400));
                reg_G3_TEXCOORD = 0x100;
                reg_G3_VTX_XY = (u16) ((s16) (columnX + 0x400)) | (u16) ((s16) nextRowY) << 16;
                reg_G3_END_VTXS = 0;
            }
            cells++;
        }
    }
}

TextureParams gTextureParamTable[142];
