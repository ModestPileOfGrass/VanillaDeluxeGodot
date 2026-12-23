#pragma once

#include "types.h"
#include "main/file_ids.h"
#include "sound_archive_stream.h"
#include "frame_heap_alloc_and_archive_files.h"

struct MIUncompContextLZ;
class Heap;

struct NNSFndArchive;

struct ArchiveSlot {
    /* 00 */ void *mArchive;
    /* 04 */ Heap *mHeap;
    /* 08 */ u16 mFirstFileId;
    /* 0a */ u16 mEndFileId;
    /* 0c */ const char *mArchiveName;
    /* 10 */ const char *mFilePath;
    /* 14 */ void *mMemorySource;
};

struct LoadedOverlay {
    /* 00 */ s32 mOverlayId;
    /* 04 */ s32 mAddress;
    /* 08 */ s32 mSize;
    /* 0c */ s32 mReferenceCount;
};

extern ArchiveSlot gArchiveSlots[];
extern u8 gMenuCommonArchiveMemory[];
extern u8 gMessageCommonArchiveMemory[];
extern s8 gLookupLoadedArchiveSlot;

extern "C" {
void DC_StoreAll(void);
void DC_FlushAll(void);
void MI_UncompressLZ8(void *a, void *b);
s32 MI_ReadUncompLZ8(MIUncompContextLZ *a, void *b, u32 c);
}

void HaltWithRegisters(void);
u32 OpenFileOrHalt(FSFile *file, const u8 *path);
u32 ConvertPathToFileIdOrHalt(FSFileID *fileID, const u8 *path);
void FlushCacheRangeOrAll(const void *startAddress, u32 byteSize);
void StoreCacheRangeOrAll(const void *startAddress, u32 byteSize);
BOOL TryLoadOverlayAndCountReference(u32 overlayId);

void *LoadOpenFileStreamed(FSFile *file, s32 shouldStoreCache);
s32 ReadFileByPathToBuffer(const u8 *path, void *buffer, u32 sizeLimit);
s32 ReadFileIdToBuffer(FSFileID fileId, void *buffer, u32 sizeLimit);
s32 ReadOpenFileToBuffer(FSFile *file, void *buffer, u32 sizeLimit);
BOOL DoesStartWithLz77Signature(void *data);
FSFileID ComputeRomFileId(u32 fileId);
BOOL OpenFileByIdOrHalt(FSFile *file, u32 fileId);
void *FindOrLoadArchiveFile(u32 fileId);
void UnloadLookupLoadedArchive(void);
BOOL TryReloadArchiveSlotList(s32 *slotListToLoad, s32 *slotListToUnload, s32 alignmentSelector, Heap *heap);
void UnloadArchiveSlotsLoadedFromFile(void);
void UnloadArchiveSlotList(const s32 *slotList);
void UnloadArchiveSlot(u32 slotIndex);
BOOL TryLoadArchiveSlotList(const s32 *slotList, s32 alignmentSelector, Heap *heap);
BOOL TryLoadArchiveSlotPositiveAlignment(u32 slotIndex, Heap *heap);
BOOL TryLoadArchiveSlotNegativeAlignment(u32 slotIndex, Heap *heap);
BOOL TryLoadArchiveSlot(u32 slotIndex, s32 alignmentSelector, Heap *heap);
void UnloadArchiveAndFree(void *archive, Heap *heap);
void *LoadArchiveFromFile(const char *archiveName, const char *filePath, Heap *heap, s32 alignment);
u16 GetFileIdByPath(const u8 *path);
u32 ComputeFileTableId(u32 fileId);
void RefreshFileIdOffset(s32 fileIndex, s32 tableId);
BOOL SetFileIdCount(u16 fileCount);
void InitFileSystem(void);
u32 GetUncompressedSize(u32 *headerPtr);
void InitLoadedOverlays(void);
void DecrementOverlayCountOrHalt(s32 overlayId);
void LoadOverlayOrHalt(u32 overlayId);
