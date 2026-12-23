#include "ov091/wave_surface.h"
#include "fixed12.h"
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

inline WaveSurface::~WaveSurface() {}

ProcessKindRecord gSineWaveSurfaceRecord = {{CreateSineWaveSurface, 0xcf, 0xfe}, NULL};

Process *CreateSineWaveSurface(void) {
    return new SineWaveSurface;
}

void WaveSurface::ComputeWaveValues() {
    u16 sampleAngle = mWaveAngle;
    s32 *fillCursor = &mWaveValues[1];
    s32 *fillEnd = fillCursor + 32;
    do {
        *fillCursor++ = (FX_SinIdx(sampleAngle) << 4) + 0x20000;
        sampleAngle += 0x2000;
    } while (fillCursor < fillEnd);
    s32 *headCursor = &mWaveValues[0];
    s32 *tailCursor = &mWaveValues[33];
    *headCursor = 0x30000;
    *--tailCursor = 0x30000;
    headCursor++;
    s32 edgeWeight = 0;
    s32 *headEnd = headCursor + 4;
    do {
        *headCursor = MUL_FIXED12_ROUNDED(*headCursor - 0x30000, edgeWeight) + 0x30000;
        headCursor++;
        tailCursor--;
        *tailCursor = MUL_FIXED12_ROUNDED(*tailCursor - 0x30000, edgeWeight) + 0x30000;
        edgeWeight += 0x400;
    } while (headCursor < headEnd);
}

s32 SineWaveSurface::TryInitOnCreate() {
    if (WaveSurface::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mWaveAngle = 0;
    ComputeWaveValues();
    return TRUE;
}

BOOL SineWaveSurface::AdvanceNormalState() {
    mWaveAngle += 0x200;
    ComputeWaveValues();
    return WaveSurface::AdvanceNormalState();
}
