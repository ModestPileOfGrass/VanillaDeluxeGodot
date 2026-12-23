#include "ov060/cloud_surface_drawer.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot_loading.h"
#include "ov010/hanging_strip.h"
#include "ov011/slot_player_state.h"
#include "registers.h"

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

void LoadIKumoNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_KUMO_NSBTX, 0);
}

BOOL CloudSurfaceDrawer::TryLocateIKumoTexture() {
    return mTexture.LocateTexture(FindSlotFileData(FILE_ENEMY_I_KUMO_NSBTX)) != 0;
}

void CloudSurfaceDrawer::InitTextureParams() {
    mStripParams = mTexture.GetTexImageParam(0) | 0x10000;
    mLeftCapParams = mTexture.GetTexImageParam(1);
    mRightCapParams = mTexture.GetTexImageParam(2);
    mTexPlttBase = mTexture.GetPlttBase(0);
}

void CloudSurfaceDrawer::DrawSurface(Vector *drawPosition, PlaneVector *controlPoints, PlaneVector *controlPointsEnd,
                                     PlaneVector *curvePointPtr) {
    PlaneVector *curveEnd = WriteCurveFromControlPoints(controlPoints, controlPointsEnd, curvePointPtr, 4, 0x400);
    SetTranslateScaleAndAttr(*drawPosition, &gDrawScale);
    reg_G3_TEXPLTT_BASE = mTexPlttBase;
    s32 pieceStart = curvePointPtr->mX;
    reg_G3_TEXIMAGE_PARAM = mLeftCapParams;
    reg_G3_BEGIN_VTXS = 3;
    s16 firstHorizontal = curvePointPtr->mX >> 6;
    s16 firstVertical = curvePointPtr->mY >> 6;
    WriteTexCoord(0, 0);
    WriteVertexXYZ(firstHorizontal, firstVertical, 0);
    WriteTexCoord(0, 0x200);
    WriteVertexXY(firstHorizontal, -0x400);
    PlaneVector *firstPoint = curvePointPtr;
    curvePointPtr++;
    do {
        s16 horizontalTextureCoord = (curvePointPtr->mX - pieceStart) >> 8;
        s16 vertexHorizontal = curvePointPtr->mX >> 6;
        s16 vertexVertical = curvePointPtr->mY >> 6;
        WriteTexCoord(horizontalTextureCoord, 0);
        WriteVertexXY(vertexHorizontal, vertexVertical);
        WriteTexCoord(horizontalTextureCoord, 0x200);
        WriteVertexXY(vertexHorizontal, -0x400);
        curvePointPtr++;
    } while (curvePointPtr < firstPoint + 5);
    reg_G3_END_VTXS = 0;
    curvePointPtr--;
    pieceStart = curvePointPtr->mX;
    reg_G3_TEXIMAGE_PARAM = mStripParams;
    reg_G3_BEGIN_VTXS = 3;
    do {
        s16 horizontalTextureCoord = (curvePointPtr->mX - pieceStart) >> 8;
        s16 vertexHorizontal = curvePointPtr->mX >> 6;
        s16 vertexVertical = curvePointPtr->mY >> 6;
        WriteTexCoord(horizontalTextureCoord, 0);
        WriteVertexXY(vertexHorizontal, vertexVertical);
        WriteTexCoord(horizontalTextureCoord, 0x200);
        WriteVertexXY(vertexHorizontal, -0x400);
        curvePointPtr++;
    } while (curvePointPtr < curveEnd - 4);
    reg_G3_END_VTXS = 0;
    curvePointPtr--;
    pieceStart = curvePointPtr->mX;
    reg_G3_TEXIMAGE_PARAM = mRightCapParams;
    reg_G3_BEGIN_VTXS = 3;
    do {
        s16 horizontalTextureCoord = (curvePointPtr->mX - pieceStart) >> 8;
        s16 vertexHorizontal = curvePointPtr->mX >> 6;
        s16 vertexVertical = curvePointPtr->mY >> 6;
        WriteTexCoord(horizontalTextureCoord, 0);
        WriteVertexXY(vertexHorizontal, vertexVertical);
        WriteTexCoord(horizontalTextureCoord, 0x200);
        WriteVertexXY(vertexHorizontal, -0x400);
        curvePointPtr++;
    } while (curvePointPtr < curveEnd);
    reg_G3_END_VTXS = 0;
}
