#include "ov010/tiled_part_quad_bar.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "ov000/collider.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/coin.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/quad_grid.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "linked_list_ops.h"
#include "model_set_and_texture_getters.h"
#include "matrix_rotation_z.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"
#include "timing.h"

static inline void WriteVtx16(s16 x, s16 y, s16 z) {
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = (u16) z;
}

static inline void WriteTexCoord(s16 textureS, s16 textureT) {
    reg_G3_TEXCOORD = (u16) textureS | (textureT << 16);
}

static inline void SetTextureParamRegisters(TextureParams *textureParams) {
    reg_G3_TEXIMAGE_PARAM = textureParams->mTexImageParam;
    reg_G3_TEXPLTT_BASE = textureParams->mTexPlttBase;
}

static inline void WriteIdentityInMatrixMode() {
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
}

static inline void WriteDiffuseAmbientAndSpecular() {
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
}

void DrawAtSnappedPos(PartQuadBar *drawer, Vector *pos, u16 angle) {
    Vector snappedPos;
    snappedPos.x = pos->x;
    snappedPos.y = pos->y;
    snappedPos.z = pos->z;
    snappedPos.x &= -0x1000;
    snappedPos.y &= -0x1000;
    (drawer->*drawer->mDrawFunc)(&snappedPos, angle);
}

void TextureParams::SetTextureParams(u32 texImageParam, u32 paletteBase) {
    mTexImageParam = texImageParam;
    mTexPlttBase = paletteBase;
}

void LoadIDokanNsbtx(void) {
    AcquireHeapFileInActiveSlots(0xc70406f9, 0);
}

BOOL TryFillIDokanTextureParams(TextureParams *records) {
    const u32 *textureIndexPtr = gIDokanTextureIndices;
    NNSG3dResTex *texture = NNS_G3dGetTex(FindSlotFileData(0xc70406f9));
    s32 recordIndex;
    u32 texImageParam;
    u32 paletteBase;
    for (recordIndex = 0; recordIndex < 6; recordIndex++) {
        if (TryReadTextureImageParam(texture, *textureIndexPtr, &texImageParam) == 0) {
            return FALSE;
        }
        if (TryReadTexturePaletteBase(texture, 0, &paletteBase) == 0) {
            return FALSE;
        }
        records->SetTextureParams(texImageParam, paletteBase);
        textureIndexPtr++;
        records++;
    }
    return TRUE;
}

void RotatedStrip::UpdateStripVertices() {
    s32 sine;
    s16 *vertices;
    s32 tableIndex;
    s32 projectedHorizontal;
    s16 *verticesEnd;
    s32 distance;
    s32 depth;
    s32 depthPerRow;
    s32 horizontal;
    s32 horizontalPerRow;
    s32 cosine;
    s32 projectedVertical;
    vertices = mStripVertices;
    tableIndex = (mAngle >> 4) * 2;
    cosine = FX_SinCosTable_[tableIndex + 1];
    sine = FX_SinCosTable_[tableIndex];
    horizontal = cosine * -96;
    depth = sine * -96;
    depthPerRow = sine * 96;
    horizontalPerRow = cosine * 96;
    verticesEnd = vertices + 18;
    do {
        vertices[2] = (s16) (-depth >> 5);
        vertices[5] = (s16) (-depth >> 5);
        distance = depth + 0x100000;
        projectedHorizontal = FX_Div((s32) ((u32) horizontal << 8), distance);
        vertices[0] = (s16) (projectedHorizontal >> 5);
        vertices[3] = (s16) (projectedHorizontal >> 5);
        projectedVertical = FX_Div(0x2000000, distance);
        vertices[1] = projectedVertical >> 5;
        vertices[4] = -projectedVertical >> 5;
        vertices += 6;
        depth += depthPerRow;
        horizontal += horizontalPerRow;
    } while (vertices < verticesEnd);
}

void LoadIKaitenAmiNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KAITEN_AMI_NSBTX, 0);
}

BOOL TextureHolder::TryLocateIKaitenAmiTexture() {
    return LocateTexture(FindSlotFileData(FILE_ENEMY_I_KAITEN_AMI_NSBTX)) != 0;
}

void RotatedStrip::InitWithAngle(u16 angle) {
    u32 imageParam;
    u32 plttBase;
    mAngle = angle;
    UpdateStripVertices();
    mTextureHolder.TryReadImageParam(&imageParam, 0);
    imageParam &= ~0xf0000;
    mTextureParams.mTexImageParam = imageParam;
    mTextureHolder.TryReadPaletteBase(&plttBase, 0);
    mTextureParams.mTexPlttBase = plttBase;
}

void RotatedStrip::FlushAndDrawStrip(Vector *pos) {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos(*pos);
    s32 translateHorizontal = drawPos.x;
    s32 translateVertical = drawPos.y;
    const s32 translateDepth = drawPos.z;
    if (gZoom[gCurrentSlot] != 0x1000) {
        translateHorizontal += 0x1000;
        translateVertical -= 0x1000;
    }
    reg_G3_MTX_TRANS = translateHorizontal;
    reg_G3_MTX_TRANS = translateVertical;
    reg_G3_MTX_TRANS = translateDepth;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    WriteDiffuseAmbientAndSpecular();
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    WriteIdentityInMatrixMode();
    SetTextureParamRegisters(&mTextureParams);
    reg_G3_BEGIN_VTXS = 3;
    s16 *vertices = mStripVertices;
    s16 *verticesEnd = vertices + 18;
    s32 textureS = 0;
    do {
        WriteTexCoord(textureS, 0);
        WriteVtx16(vertices[0], vertices[1], vertices[2]);
        WriteTexCoord(textureS, 0x400);
        WriteVtx16(vertices[3], vertices[4], vertices[5]);
        vertices += 6;
        textureS += 0x600;
    } while (vertices < verticesEnd);
    reg_G3_END_VTXS = 0;
}

void RotatedStrip::ProjectRotatedPoint(Vector *point, Vector *projected) {
    s16 cosine = FX_CosIdx(mAngle);
    s16 sine = FX_SinIdx(mAngle);
    s32 rotatedX = MUL_FIXED12_ROUNDED(point->x, cosine);
    rotatedX += MUL_FIXED12_ROUNDED(point->z, sine);
    s32 rotatedZ = MUL_FIXED12_ROUNDED(point->x, sine);
    rotatedZ -= MUL_FIXED12_ROUNDED(point->z, cosine);
    s32 depth = rotatedZ + 0x100000;
    projected->z = -rotatedZ;
    projected->x = FX_Div(rotatedX << 8, depth);
    projected->y = FX_Div(point->y << 8, depth);
}

u32 TextureHolder::GetTexImageParam(u32 index) {
    u32 value;
    TryReadImageParam(&value, index);
    return value & 0x3ff0ffff;
}

u32 TextureHolder::GetPlttBase(u32 index) {
    u32 value;
    TryReadPaletteBase(&value, index);
    return value & 0x1fff;
}

void WriteTextureParams(TextureHolder *holder, TextureParams *record, u32 flags, u32 textureIndex, u32 plttIndex) {
    u32 imageParam = holder->GetTexImageParam(textureIndex);
    record->mTexImageParam = imageParam | flags;
    record->mTexPlttBase = holder->GetPlttBase(plttIndex);
}

TextureParams *TextureHolder::WriteTextureParamsForRange(TextureParams *records, u32 flags, u32 index, u32 endIndex) {
    while (index < endIndex) {
        WriteTextureParams(this, records, flags, index, index);
        index++;
        records++;
    }
    return records;
}

void ApplyRotZByAngle(s32 angle) {
    s32 tableIndex = (angle >> 4) * 2;
    G3_RotZ(FX_SinCosTable_[tableIndex], FX_SinCosTable_[tableIndex + 1]);
}

void SetDifAmbAndSpeEmi(void) {
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
}

void ResetTextureMatrix(void) {
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
}

void SetTranslateScaleRotZTwoSidedAttr(Vector &pos, Vector *scale, u16 angle) {
    s32 translateDepth = pos.z;
    s32 translateVertical = pos.y;
    s32 translateHorizontal = pos.x;
    reg_G3_MTX_TRANS = translateHorizontal;
    reg_G3_MTX_TRANS = translateVertical;
    reg_G3_MTX_TRANS = translateDepth;
    s32 scaleDepth = scale->z;
    s32 scaleVertical = scale->y;
    s32 scaleHorizontal = scale->x;
    reg_G3_MTX_SCALE = scaleHorizontal;
    reg_G3_MTX_SCALE = scaleVertical;
    reg_G3_MTX_SCALE = scaleDepth;
    ApplyRotZByAngle(angle);
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    ResetTextureMatrix();
}

void SetTranslateScaleRotZAndAttr(Vector &pos, Vector *scale, u16 angle) {
    s32 translateDepth = pos.z;
    s32 translateVertical = pos.y;
    s32 translateHorizontal = pos.x;
    reg_G3_MTX_TRANS = translateHorizontal;
    reg_G3_MTX_TRANS = translateVertical;
    reg_G3_MTX_TRANS = translateDepth;
    s32 scaleDepth = scale->z;
    s32 scaleVertical = scale->y;
    s32 scaleHorizontal = scale->x;
    reg_G3_MTX_SCALE = scaleHorizontal;
    reg_G3_MTX_SCALE = scaleVertical;
    reg_G3_MTX_SCALE = scaleDepth;
    ApplyRotZByAngle(angle);
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    ResetTextureMatrix();
}

void SetTranslateScaleAndAttr(Vector &pos, Vector *scale) {
    s32 translateDepth = pos.z;
    s32 translateVertical = pos.y;
    s32 translateHorizontal = pos.x;
    reg_G3_MTX_TRANS = translateHorizontal;
    reg_G3_MTX_TRANS = translateVertical;
    reg_G3_MTX_TRANS = translateDepth;
    s32 scaleDepth = scale->z;
    s32 scaleVertical = scale->y;
    s32 scaleHorizontal = scale->x;
    reg_G3_MTX_SCALE = scaleHorizontal;
    reg_G3_MTX_SCALE = scaleVertical;
    reg_G3_MTX_SCALE = scaleDepth;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    ResetTextureMatrix();
}

void SetTexImageParamAndPlttBase(TextureParams *textureParams) {
    reg_G3_TEXIMAGE_PARAM = textureParams->mTexImageParam;
    reg_G3_TEXPLTT_BASE = textureParams->mTexPlttBase;
}

const u32 gIDokanTextureIndices[6] = {0x12, 0x13, 0x14, 0x15, 6, 8};
