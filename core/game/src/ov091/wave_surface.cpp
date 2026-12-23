#include "ov091/wave_surface.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov091/sine_wave_surface.h"
#include "types.h"
#include "main/second_startup_screen.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/transition_view_and_toon_state.h"

void WaveSurface::InitSegments() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = segment + 32;
    s32 startX = 0;
    do {
        segment->SetupFromArgs(this, startX, 0, startX + 0x8000, 0);
        segment->mLineFlags |= 1;
        segment->AddToList();
        segment++;
        startX += 0x8000;
    } while (segment < segmentsEnd);
}

void WaveSurface::SetSegmentEnds() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = segment + 32;
    s32 startX = 0;
    s32 *waveValuePtr = mWaveValues;
    do {
        segment->SortCoordinatesLeftToRight(startX, waveValuePtr[0], startX + 0x8000, waveValuePtr[1]);
        segment++;
        startX += 0x8000;
        waveValuePtr++;
    } while (segment < segmentsEnd);
}

void WaveSurface::UpdateSegmentPointsFromOwner() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = segment + 32;
    do {
        segment->RefreshPointsFromOwner();
        segment++;
    } while (segment < segmentsEnd);
}

s32 WaveSurface::TryInitOnCreate() {
    mPendingReactions = 1;
    MIi_CpuClear32(0, mWaveValues, 0x84);
    InitSegments();
    return TRUE;
}

BOOL WaveSurface::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    SetSegmentEnds();
    UpdateSegmentPointsFromOwner();
    return TRUE;
}

s32 WaveSurface::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    s32 posZ = mPos.z;
    s32 vertexCoordinate = 0;
    s32 *waveValuePtr = mWaveValues;
    s32 posY = mPos.y;
    s32 posX = mPos.x;
    reg_G3_MTX_TRANS = posX;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_DIF_AMB = 0x8000;
    reg_G3_SPE_EMI = vertexCoordinate;
    reg_G3_POLYGON_ATTR = 0x100080;
    reg_G3_TEXIMAGE_PARAM = vertexCoordinate;
    reg_G3_BEGIN_VTXS = 3;
    reg_G3_COLOR = 0x3ff;
    reg_G3_VTX_16 = (u16) ((mWaveValues[0] << 10) >> 16) << 16;
    reg_G3_VTX_16 = vertexCoordinate;
    reg_G3_COLOR = 0x210;
    reg_G3_VTX_XY = vertexCoordinate;
    s32 *waveValuesEnd = waveValuePtr + 33;
    vertexCoordinate += 0x200;
    waveValuePtr++;
    do {
        reg_G3_COLOR = 0x3ff;
        u16 vertexX = (s16) vertexCoordinate;
        reg_G3_VTX_XY = vertexX | (u16) ((*waveValuePtr << 10) >> 16) << 16;
        reg_G3_COLOR = 0x210;
        waveValuePtr++;
        reg_G3_VTX_XY = vertexX;
        vertexCoordinate += 0x200;
    } while (waveValuePtr < waveValuesEnd);
    reg_G3_END_VTXS = 0;
    return TRUE;
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline WaveSurface::~WaveSurface() {}
