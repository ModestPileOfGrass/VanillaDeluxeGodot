#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "types.h"
#include "main/slot_players.h"
#include "ov008/fixed_orthographic_camera.h"
#include "ov008/staffroll_scene.h"
#include "ov008/line_glyphs.h"
#include "main/second_startup_screen.h"
#include "ov008/staffroll_and_end.h"
#include "main/screen_transition.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "model_material_set.h"
#include "main/archive_slots.h"
#include "vram_load_3d_graphics.h"
#include "flush_memcmp_raise_and_string_copy.h"

class UploadQueueStaticInitStub {
public:
    UploadQueueStaticInitStub();
};

inline UploadQueueStaticInitStub::UploadQueueStaticInitStub() {}

static UploadQueueStaticInitStub sUnk020e57e0;

u32 gUploadChunkSizes[5] = {0x4000, 0, 0, 0, 0};
s32 gQueuedUploadCount;
QueuedUpload gQueuedUploads[10];

void StaffrollSceneClearQueuedUploads(void) {
    gQueuedUploadCount = 0;
}

void StaffrollClearQueuedUploads(void) {
    gQueuedUploadCount = 0;
}

void UploadLastQueued(void) {
    s32 index = gQueuedUploadCount;
    QueuedUpload *record;
    if (index <= 0) {
        return;
    }
    index = index - 1;
    gQueuedUploadCount = index;
    record = &gQueuedUploads[index];
    switch (record->mKind) {
        case 0:
            UploadTexture(record->mData, record->mVramOffset, record->mSize);
            break;
        case 1:
            UploadTexturePalette(record->mData, record->mVramOffset, record->mSize);
            break;
    }
}

BOOL IsAnyUploadQueued(void) {
    return gQueuedUploadCount > 0;
}

BOOL QueueModelTextureAndPalette(NNSG3dResMdl *model, const char *materialName, u8 *textureData, u32 textureSize,
                                 u8 *palette, s32 paletteSize, u32 extraTextureOffset, u32 extraPaletteOffset) {
    NNSG3dResMat *materialBlock = PTR_AT(NNSG3dResMat, model, model->mOfsMat);
    NNSG3dResDictEntryHeader *entryHeader;
    NNSG3dResMatData *materialEntry;
    s32 textureOffset;
    s32 paletteOffset;
    BOOL allQueued;
    s32 materialIndex;
    materialIndex = GetMaterialIndexByName(model, materialName);
    entryHeader = PTR_AT(NNSG3dResDictEntryHeader, &materialBlock->mDict, materialBlock->mDict.mOfsEntry);
    materialEntry =
        PTR_AT(NNSG3dResMatData, materialBlock,
               PTR_AT(NNSG3dResDictEntryHeader, entryHeader, entryHeader->mSizeUnit * materialIndex)->mUnk_04);
    textureOffset = extraTextureOffset + ComputeTextureOffset(materialEntry);
    paletteOffset = extraPaletteOffset + ComputePaletteOffset(materialEntry);
    allQueued = TRUE;
    while (textureSize > gUploadChunkSizes[0]) {
        allQueued = allQueued & QueueUpload(textureData, textureOffset, gUploadChunkSizes[0], 0);
        textureSize = textureSize - gUploadChunkSizes[0];
        textureData = textureData + gUploadChunkSizes[0];
        textureOffset = textureOffset + gUploadChunkSizes[0];
    }
    allQueued = allQueued & QueueUpload(textureData, textureOffset, textureSize, 0);
    return allQueued & QueueUpload(palette, paletteOffset, paletteSize, 1);
}

BOOL QueueUpload(u8 *data, s32 vramOffset, s32 size, u8 kind) {
    s32 index = gQueuedUploadCount;
    QueuedUpload *record;
    if (index >= 10) {
        return FALSE;
    }
    record = &gQueuedUploads[index];
    record->mKind = kind;
    record->mData = data;
    gQueuedUploads[index].mVramOffset = vramOffset;
    record->mSize = size;
    gQueuedUploadCount = gQueuedUploadCount + 1;
    return TRUE;
}

void UploadTexture(const void *src, u32 offset, u32 size) {
    FlushCacheRangeOrAll(src, size);
    GX_BeginLoadTex();
    GX_LoadTex(src, offset, size);
    GX_EndLoadTex();
}

void UploadTexturePalette(const void *src, u32 offset, u32 size) {
    FlushCacheRangeOrAll(src, size);
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, offset, size);
    GX_EndLoadTexPltt();
}

s32 GetDictionaryIndexByName(NNSG3dResDict *dict, const u8 *name) {
    Unk0205a390K nameBuffer;
    nameBuffer.mUnk_00 = 0;
    nameBuffer.mUnk_04 = 0;
    nameBuffer.mUnk_08 = 0;
    nameBuffer.mUnk_0c = 0;
    strcpy((u8 *) &nameBuffer, name);
    return NNS_G3dGetResDictIdxByName(dict, &nameBuffer);
}

u32 ComputeTextureOffset(NNSG3dResMatData *material) {
    return (material->mTexImageParam & 0xffff) << 3;
}

s32 ComputePaletteOffset(NNSG3dResMatData *material) {
    if (((material->mTexImageParam & 0x1c000000) >> 26) == 2) {
        return material->mTexPlttBase << 3;
    } else {
        return material->mTexPlttBase << 4;
    }
}

s32 GetMaterialIndexByName(NNSG3dResMdl *model, const char *name) {
    return GetDictionaryIndexByName(&PTR_AT(NNSG3dResMat, model, model->mOfsMat)->mDict, (const u8 *) name);
}
