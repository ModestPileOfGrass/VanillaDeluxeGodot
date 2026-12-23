#pragma once

#include "types.h"

struct QueuedUpload;

struct NNSG3dResMdl;

void StaffrollSceneClearQueuedUploads(void);
void UploadLastQueued(void);

BOOL QueueModelTextureAndPalette(NNSG3dResMdl *model, const char *materialName, u8 *textureData, u32 textureSize,
                                 u8 *palette, s32 paletteSize, u32 extraTextureOffset, u32 extraPaletteOffset);

void StaffrollClearQueuedUploads(void);

BOOL IsAnyUploadQueued(void);

extern u32 gUploadChunkSizes[5];
extern QueuedUpload gQueuedUploads[10];

BOOL QueueUpload(u8 *data, s32 vramOffset, s32 size, u8 kind);

extern s32 gQueuedUploadCount;
