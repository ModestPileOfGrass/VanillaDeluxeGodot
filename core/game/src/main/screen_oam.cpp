#include "main/screen_oam.h"
#include "main/file_loading.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "vram_load_2d_graphics.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "registers.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/archive_slots.h"

#pragma thumb on
const u8 gOamWidthTable[12] = {0x8, 0x10, 0x20, 0x40, 0x10, 0x20, 0x20, 0x40, 0x8, 0x8, 0x10, 0x20};
const u8 gOamHeightTable[12] = {0x8, 0x10, 0x20, 0x40, 0x8, 0x8, 0x10, 0x20, 0x10, 0x20, 0x20, 0x40};

void InitScreenOamBuffers(void) {
    if (gOamBufferFirstScreen == NULL) {
        gOamBufferFirstScreen = (OamRecord *) AllocFromCurrentHeapEx(0x400, 32);
    }
    if (gOamBufferSecondScreen == NULL) {
        gOamBufferSecondScreen = (OamRecord *) AllocFromCurrentHeapEx(0x400, 32);
    }
    ResetScreenOamBuffers();
}

void UploadOam(void) {
    if (gIsMainOamOnly != 0) {
        if (((reg_GX_POWCNT & 0x8000) >> 15) == 1) {
            GX_LoadOAM(gOamBufferFirstScreen, 0, 0x400);
            return;
        }
        GX_LoadOAM(gOamBufferSecondScreen, 0, 0x400);
        return;
    }
    if (((reg_GX_POWCNT & 0x8000) >> 15) == 1) {
        GX_LoadOAM(gOamBufferFirstScreen, 0, 0x400);
        GXS_LoadOAM(gOamBufferSecondScreen, 0, 0x400);
        return;
    }
    GX_LoadOAM(gOamBufferSecondScreen, 0, 0x400);
    GXS_LoadOAM(gOamBufferFirstScreen, 0, 0x400);
}

void FlushScreenOamBuffers(void) {
    FlushCacheRangeOrAll(gOamBufferFirstScreen, 0x400);
    FlushCacheRangeOrAll(gOamBufferSecondScreen, 0x400);
}

void ResetScreenOamBuffers(void) {
    OamRecord *firstRecord = gOamBufferFirstScreen;
    firstRecord->mPositionAndFlags = 0xc0;
    firstRecord->mTileBits = 0;
    MIi_CpuCopy32(gOamBufferFirstScreen, gOamBufferFirstScreen + 1, 24);
    MIi_CpuCopyFast(gOamBufferFirstScreen, gOamBufferFirstScreen + 4, 0x3e0);
    MIi_CpuCopyFast(gOamBufferFirstScreen, gOamBufferSecondScreen, 0x400);
    gSecondScreenOamEntryCount = 0;
    gFirstScreenOamEntryCount = 0;
    gSecondScreenMatrixRecordCount = 0;
    gFirstScreenMatrixRecordCount = 0;
}

static inline u32 ComputeOamXFieldFromCenter(s32 sizeIndex, s32 shapeIndex, u32 centerX) {
    return (centerX - (GetOamWidth(shapeIndex, sizeIndex) >> 1) & 0x1ff) << 16;
}

void AddCenteredScreenOamEntry(u32 screenIndex, u32 centerX, u32 centerY, u32 tile, u32 palette, s32 attributes,
                               u32 priority) {
    s32 j;
    OamRecord *entry;
    s32 *countPtr;
    s32 k;
    if (screenIndex == 0) {
        countPtr = &gFirstScreenOamEntryCount;
        j = *countPtr;
        if (j >= 128) {
            return;
        }
        entry = gOamBufferFirstScreen + j;
    } else {
        countPtr = &gSecondScreenOamEntryCount;
        j = *countPtr;
        if (j >= 128) {
            return;
        }
        entry = gOamBufferSecondScreen + j;
    }
    j = (attributes & 0xc000) >> 14;
    centerY = (u32) (centerY - (GetOamHeight(j, ((u32) attributes & 0xc0000000) >> 30) >> 1));
    centerY = (u32) centerY;
    k = ComputeOamXFieldFromCenter(((u32) attributes & 0xc0000000) >> 30, (s64) j, centerX);
    entry->mPositionAndFlags = k | (attributes | centerY & 0xff);
    entry->mTileBits = palette << 12 | (tile | priority << 10);
    *countPtr = *countPtr + 1;
}

u8 GetOamWidth(u32 shape, u32 size) {
    return (gOamWidthTable + size)[shape * 4];
}

u8 GetOamHeight(u32 shape, u32 size) {
    return (gOamHeightTable + size)[shape * 4];
}
#pragma thumb off

u8 gIsMainOamOnly;
OamRecord *gOamBufferFirstScreen;
OamRecord *gOamBufferSecondScreen;
s32 gFirstScreenOamEntryCount;
s32 gFirstScreenMatrixRecordCount;
s32 gSecondScreenMatrixRecordCount;
s32 gSecondScreenOamEntryCount;
