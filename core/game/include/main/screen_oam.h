#pragma once

#include "types.h"

struct OamRecord {
    /* 00 */ u32 mPositionAndFlags;
    union {
        /* 04 */ u32 mTileAndMatrixBits;
        struct {
            u16 mTileBits;
            u16 mMatrixValue;
        };
    };
};

extern const u8 gOamWidthTable[12];

extern const u8 gOamHeightTable[12];

extern u8 gIsMainOamOnly;

void InitScreenOamBuffers(void);

void UploadOam(void);

void FlushScreenOamBuffers(void);

void ResetScreenOamBuffers(void);

void AddCenteredScreenOamEntry(u32 screenIndex, u32 centerX, u32 centerY, u32 tile, u32 palette, s32 attributes,
                               u32 priority);

u8 GetOamWidth(u32 shape, u32 size);

u8 GetOamHeight(u32 shape, u32 size);

struct OamRecord;

class VirtualRoot {
public:
    VirtualRoot() {}
    virtual ~VirtualRoot();
};

extern s32 gSecondScreenOamEntryCount;

extern s32 gSecondScreenMatrixRecordCount;

extern OamRecord *gOamBufferFirstScreen;

extern OamRecord *gOamBufferSecondScreen;

extern s32 gFirstScreenOamEntryCount;

extern s32 gFirstScreenMatrixRecordCount;
