#include "main/view_bounds_checks.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "autoload_3/touch_history_and_file_callback.h"
#include "main/file_system_load_state.h"
#include "main/connection_callback_queue.h"
#include "main/file_loading.h"
#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "overlay_rom_loader.h"
#include "vram_load_2d_graphics.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "file_archive_access.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "cpu_clear_copy_fill_bytes.h"

const s32 gStartupArchiveSlotList[3] = {0x8, 0xa, 0x2f};
const s32 gUnloadableArchiveSlotList[4] = {0x1b, 0x18, 0xb, 0x2f};

void *LoadFileIntoSlot(FileSlot *slot, u32 fileId, u8 compression) {
    u32 alignedSize;

    slot->mData = gSlotBufferNext;
    if (compression == 1) {
        slot->mSize = LoadCompressedFileInto(fileId, slot->mData);
    } else {
        slot->mSize = ReadFileToBuffer(fileId, slot->mData);
    }
    alignedSize = (slot->mSize + 15) & ~15;
    gSlotBufferNext = (u8 *) slot->mData + alignedSize;
    gSlotBufferRemaining = gSlotBufferRemaining - alignedSize;
    slot->mId = fileId;
    slot->mCompressionMode = compression;
    slot->mHeap = NULL;
    DC_StoreRange(slot->mData, slot->mSize);
    return slot->mData;
}

void *AllocHeapBlockIntoSlot(FileSlot *slot, u32 size) {
    slot->mData = AllocFromCurrentHeap(size);
    if (slot->mData != NULL) {
        slot->mId = FILE_TABLE_ENTRY_END_FILE_ID;
        slot->mCompressionMode = 0;
        slot->mHeap = gCurrentHeap;
        slot->mSize = GetHeapBlockSize(gCurrentHeap, slot->mData);
    }
    return slot->mData;
}

void FreeSlotHeapBlock(FileSlot *slot) {
    if (slot->mHeap == NULL) {
        return;
    }
    FreeToHeapWrapper(slot->mHeap, slot->mData);
}

void AssignFileSlotIndices(void) {
    s16 i;
    FileSlot *slot;

    slot = gFileSlots;
    for (i = 0; i < 128; i++, slot++) {
        slot->mUnk_04 = i;
    }
    slot = gAlternateFileSlots;
    for (i = 0; i < 128; i++, slot++) {
        slot->mUnk_04 = i + 128;
    }
}

FileSlot *FindOrLoadHeapFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, s32 allowLoad, u8 compression) {
    FileSlot *freeSlot;
    s32 i;

    freeSlot = NULL;
    for (i = 0; i < slotCount; i++, slots++) {
        if (slots->mReferenceCount != 0) {
            if ((u16) fileId == slots->mId) {
                return slots;
            }
        } else if (allowLoad != 0) {
            freeSlot = slots;
        }
    }
    if (freeSlot != NULL) {
        if (freeSlot->LoadFile(fileId, compression) == NULL) {
            return NULL;
        }
    }
    return freeSlot;
}

FileSlot *FindOrLoadFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, s32 allowLoad, u8 compression) {
    FileSlot *freeSlot;
    s32 i;

    freeSlot = NULL;
    for (i = 0; i < slotCount; i++, slots++) {
        if (slots->mReferenceCount != 0) {
            if ((u16) fileId == slots->mId) {
                return slots;
            }
        } else if (allowLoad != 0) {
            freeSlot = slots;
        }
    }
    if (freeSlot != NULL) {
        if (LoadFileIntoSlot(freeSlot, fileId, compression) == NULL) {
            return NULL;
        }
    }
    return freeSlot;
}

FileSlot *AllocHeapBlockInFreeSlot(u32 size, FileSlot *slots, s32 slotCount) {
    FileSlot *slot;
    s32 i;

    slot = NULL;
    for (i = 0; i < slotCount; i++, slots++) {
        if (slots->mReferenceCount == 0) {
            slot = slots;
            break;
        }
    }
    if (slot != NULL) {
        if (AllocHeapBlockIntoSlot(slot, size) == NULL) {
            return NULL;
        }
    }
    return slot;
}

void *AcquireHeapFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, u8 compression) {
    FileSlot *slot;
    void *data;

    slot = FindOrLoadHeapFileSlot(fileId, slots, slotCount, 1, compression);
    if (slot == NULL) {
        return NULL;
    }
    data = slot->mData;
    if (slot->mReferenceCount == 0) {
        SetupResourceFile((NNSG3dResFileHeader *) data, 1);
    }
    slot->mReferenceCount++;
    return data;
}

void *AcquireBufferFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, u8 compression) {
    FileSlot *slot;
    void *data;

    slot = FindOrLoadFileSlot(fileId, slots, slotCount, 1, compression);
    if (slot == NULL) {
        return NULL;
    }
    data = slot->mData;
    if (slot->mReferenceCount == 0) {
        SetupResourceFile((NNSG3dResFileHeader *) data, 0);
    }
    slot->mReferenceCount++;
    return data;
}

BOOL SetupResourceFile(NNSG3dResFileHeader *resourceFile, s32 shouldResize) {
    NNSG3dResTex *textureBlock;

    if (resourceFile->mSigVal == 0x30444d42 || resourceFile->mSigVal == 0x30585442) {
        if (NNS_G3dResDefaultSetup((u32 *) resourceFile) == 0) {
            return FALSE;
        }
        textureBlock = NNS_G3dGetTex(resourceFile);
        if (textureBlock != NULL) {
            u32 z = (u8 *) textureBlock + textureBlock->mTexInfo.mOfsTex - (u8 *) resourceFile;
            if (shouldResize != 0) {
                ResizeHeapBlockOrNull(gCurrentHeap, resourceFile, z);
            }
        }
    }
    return TRUE;
}

void *AcquireHeapBlockInFreeSlot(u32 size, FileSlot *slots, s32 slotCount) {
    FileSlot *slot;

    slot = AllocHeapBlockInFreeSlot(size, slots, slotCount);
    if (slot == NULL) {
        return NULL;
    }
    slot->mReferenceCount++;
    return slot->mData;
}

BOOL ReleaseSlotFile(u32 fileId, FileSlot *slots, s32 slotCount) {
    FileSlot *slot;

    slot = FindOrLoadHeapFileSlot(fileId, slots, slotCount, 0, 0);
    if (slot == NULL) {
        return FALSE;
    }
    slot->mReferenceCount--;
    if (slot->mReferenceCount == 0) {
        slot->~FileSlot();
    }
    return TRUE;
}

void ReleaseAllSlotFiles(FileSlot *slots, s32 slotCount) {
    s32 i;

    for (i = 0; i < slotCount; i++, slots++) {
        slots->~FileSlot();
    }
}

FileSlot *FindFileSlotInBothSets(u32 fileId) {
    FileSlot *slot;

    slot = FindOrLoadHeapFileSlot(fileId, gFileSlots, 128, 0, 0);
    if (slot != NULL) {
        return slot;
    }
    slot = FindOrLoadHeapFileSlot(fileId, gAlternateFileSlots, 128, 0, 0);
    if (slot == NULL) {
        return NULL;
    }
    return slot;
}

NNSG3dResFileHeader *FindSlotFileData(u32 fileId) {
    FileSlot *slot;

    slot = FindFileSlotInBothSets(fileId);
    if (slot != NULL) {
        return (NNSG3dResFileHeader *) slot->mData;
    }
    return NULL;
}

LoadedFile *AcquireHeapFileInActiveSlots(u32 fileId, u8 compression) {
    if (gIsAlternateFileSlotsActive == 0) {
        return (LoadedFile *) AcquireHeapFileSlot(fileId, gFileSlots, 128, compression);
    }
    return (LoadedFile *) AcquireHeapFileSlot(fileId, gAlternateFileSlots, 128, compression);
}

void *AcquireBufferFileInActiveSlots(u32 fileId, u8 compression) {
    if (gIsAlternateFileSlotsActive == 0) {
        return AcquireBufferFileSlot(fileId, gFileSlots, 128, compression);
    }
    return AcquireBufferFileSlot(fileId, gAlternateFileSlots, 128, compression);
}

void *AcquireHeapBlockInActiveSlots(u32 size) {
    if (gIsAlternateFileSlotsActive == 0) {
        return AcquireHeapBlockInFreeSlot(size, gFileSlots, 128);
    }
    return AcquireHeapBlockInFreeSlot(size, gAlternateFileSlots, 128);
}

BOOL ReleaseSlotFileInBothSets(u32 fileId) {
    ReleaseSlotFile(fileId, gAlternateFileSlots, 128);
    ReleaseSlotFile(fileId, gFileSlots, 128);
    return TRUE;
}

void ReleaseAllSlotFilesInBothSets(void) {
    ReleaseAllSlotFiles(gAlternateFileSlots, 128);
    ReleaseAllSlotFiles(gFileSlots, 128);
}

u32 GetFileSizeById(u32 fileId) {
    FSFile file;
    u32 fileSize;

    fileSize = 0;
    FS_InitFile(&file);
    FSFileID id = ComputeRomFileId(ComputeFileTableId(fileId));
    if (OpenFileFastOrHalt(&file, id) != 0) {
        fileSize = file.mProp.p.mUnk_08 - file.mProp.p.mUnk_04;
        FS_CloseFile(&file);
    }
    return fileSize;
}

u32 GetFileUncompressedSize(u32 fileId) {
    u32 headerWord;

    ReadFileToBufferWithLimit(fileId, &headerWord, 4);
    return headerWord >> 8;
}

void UploadSlotFileToMainObjVram(u32 fileId, u32 offset) {
    void *data;

    data = FindSlotFileData(fileId);
    if (data == NULL) {
        return;
    }
    MI_CpuCopy8(data, (void *) (offset + HW_ADDR(0x6400000)), FindFileSlotInBothSets(fileId)->mSize);
}

void LoadMainObjPalette(u32 fileId, u32 offset, s32 isCompressed) {
    void *paletteData;

    if (isCompressed != 0) {
        paletteData = LoadCompressedFileToHeap(fileId);
    } else {
        paletteData = LoadFileToHeapAndStoreCache(fileId);
    }
    if (paletteData == NULL) {
        return;
    }
    GX_LoadOBJPltt(paletteData, offset, GetHeapBlockSize(gCurrentHeap, paletteData));
    FreeBlockIfNotNull(paletteData);
}

void LoadMainObjExtendedPalette(u32 fileId, u32 offset, s32 isCompressed) {
    void *paletteData;
    u32 heapBlockSize;

    if (isCompressed != 0) {
        paletteData = LoadCompressedFileToHeap(fileId);
    } else {
        paletteData = LoadFileToHeapAndStoreCache(fileId);
    }
    if (paletteData == NULL) {
        return;
    }
    heapBlockSize = GetHeapBlockSize(gCurrentHeap, paletteData);
    GX_BeginLoadOBJExtPltt();
    GX_LoadOBJExtPltt(paletteData, offset, heapBlockSize);
    GX_EndLoadOBJExtPltt();
    FreeBlockIfNotNull(paletteData);
}

void UploadMainObjExtendedPalette(u32 fileId, u32 offset) {
    void *paletteFileData;
    u32 heapBlockSize;

    paletteFileData = FindSlotFileData(fileId);
    if (paletteFileData == NULL) {
        return;
    }
    heapBlockSize = GetHeapBlockSize(gCurrentHeap, paletteFileData);
    GX_BeginLoadOBJExtPltt();
    GX_LoadOBJExtPltt(paletteFileData, offset, heapBlockSize);
    GX_EndLoadOBJExtPltt();
}

void LoadMainBgPalette(u32 fileId, u32 offset, s32 isCompressed) {
    void *paletteData;

    if (isCompressed != 0) {
        paletteData = LoadCompressedFileToHeap(fileId);
    } else {
        paletteData = LoadFileToHeapAndStoreCache(fileId);
    }
    if (paletteData == NULL) {
        return;
    }
    GX_LoadBGPltt(paletteData, offset, GetHeapBlockSize(gCurrentHeap, paletteData));
    FreeBlockIfNotNull(paletteData);
}

void UploadMainBgExtendedPalette(u32 fileId, u32 offset) {
    void *paletteFileData;
    u32 heapBlockSize;

    paletteFileData = FindSlotFileData(fileId);
    heapBlockSize = GetHeapBlockSize(gCurrentHeap, paletteFileData);
    if (paletteFileData == NULL) {
        return;
    }
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(paletteFileData, offset, heapBlockSize);
    GX_EndLoadBGExtPltt();
}

void LoadSubBgPalette(u32 fileId, u32 offset) {
    void *paletteData;
    u32 heapBlockSize;

    paletteData = LoadFileToHeapAndStoreCache(fileId);
    heapBlockSize = GetHeapBlockSize(gCurrentHeap, paletteData);
    if (paletteData == NULL) {
        return;
    }
    GXS_LoadBGPltt(paletteData, offset, heapBlockSize);
    FreeBlockIfNotNull(paletteData);
}

void *InitReferenceCountedFileAndReturn(void *file, u32 fileId) {
    InitReferenceCountedFileById(file, fileId);
    return file;
}

void SetFileLoadCallback(void) {
    gFileLoadCallback = LoadFileIdToHeapCallback;
}

void InitReferenceCountedFileById(void *file, u32 fileId) {
    InitReferenceCountedFile((struct ReferenceCountedFile *) file, ComputeFileTableId(fileId));
}

void *LoadFileIdToHeapCallback(u32 fileId) {
    return LoadFileIdToHeapAndStoreCache(fileId);
}

BOOL TryLoadUnloadableArchiveSlotList(void) {
    return TryLoadArchiveSlotList(gUnloadableArchiveSlotList, 0, NULL);
}

void UnloadUnloadableArchiveSlotList(void) {
    UnloadArchiveSlotList(gUnloadableArchiveSlotList);
}

void LoadStartupArchiveSlotList(void) {
    TryLoadArchiveSlotList(gStartupArchiveSlotList, 0, NULL);
}

void InvalidateOverlayCaches(FSOverlayInfo *overlayInfo) {
    u8 *address;
    s32 size;

    address = overlayInfo->mRamAddress;
    size = overlayInfo->mRamSize + overlayInfo->mBssSize;
    IC_InvalidateRange(address, size);
    DC_InvalidateRange(address, size);
}

static inline BOOL IsWirelessStageOrStatusBitOrValue(u32 fallbackValue) {
    if ((gCurrentStage != 0 && IsWirelessState8To10() != 0) || (gStatusBits & 0x2000) != 0) {
        return TRUE;
    }
    return fallbackValue;
}

BOOL TryLoadOverlayAndCountReference(u32 overlayId) {
    LoadedOverlay *freeEntry;
    u32 i;
    u32 startAddress;
    u32 j;
    LoadedOverlay *otherEntry;
    u32 loadResult;
    u32 size;
    u32 endAddress;
    LoadedOverlay *entry;
    FSOverlayInfo info;
    FSFileID id;

    entry = gLoadedOverlays;
    freeEntry = NULL;
    for (i = 0; i < 16; i++, entry++) {
        if (entry->mOverlayId == overlayId) {
            entry->mReferenceCount++;
            return TRUE;
        }
        if (entry->mOverlayId == -1 && freeEntry == NULL) {
            freeEntry = entry;
        }
    }
    LoadOverlayInfoWrapper(&info, 0, overlayId);
    if (IsWirelessStageOrStatusBitOrValue(0) != 0) {
        return FALSE;
    }
    FS_GetOverlayFileID(&id, &info);
    startAddress = (u32) info.mRamAddress;
    size = info.mRamSize + info.mBssSize;
    endAddress = startAddress + size;
    otherEntry = gLoadedOverlays;
    for (j = 0; j < 16; otherEntry++, j++) {
        if (otherEntry->mOverlayId == overlayId || otherEntry->mOverlayId == -1) {
            continue;
        }
        if (otherEntry->mAddress + otherEntry->mSize <= startAddress || endAddress <= otherEntry->mAddress) {
            continue;
        }
        if (otherEntry->mReferenceCount == 0) {
            UnloadOverlayWrapper(0, otherEntry->mOverlayId);
            LoadOverlayInfoWrapper(&info, 0, otherEntry->mOverlayId);
            if (IsWirelessStageOrStatusBitOrValue(0) != 0) {
                return FALSE;
            }
            InvalidateOverlayCaches(&info);
            otherEntry->mOverlayId = -1;
            otherEntry->mAddress = 0;
            otherEntry->mSize = 0;
            if (freeEntry == NULL) {
                freeEntry = otherEntry;
            }
        } else {
            HaltWithRegisters();
        }
    }
    if (freeEntry != NULL) {
        freeEntry->mOverlayId = overlayId;
        freeEntry->mAddress = startAddress;
        freeEntry->mSize = size;
        freeEntry->mReferenceCount++;
    }
    loadResult = LoadOverlayWrapper(0, overlayId);
    if (gCurrentStage != 0) {
        IsWirelessState8To10();
    }
    return loadResult != 0;
}
