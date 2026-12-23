#pragma once

#include "types.h"
#include "main/file_ids.h"
#include "file_references_touch_and_rotation_matrices.h"

struct FSOverlayInfo;
struct NNSG3dResFileHeader;
class FileSlot;

struct ReferenceCountedFile;

struct LoadedFile {
    /* 00 */ u8 pad_00[0x18];
    /* 18 */ s32 mBlockSize;
};

extern const s32 gStartupArchiveSlotList[3];
extern const s32 gUnloadableArchiveSlotList[4];

extern "C" {
void IC_InvalidateRange(void *address, u32 size);
void DC_InvalidateRange(void *address, u32 size);
void DC_StoreRange(const void *address, u32 size);
}

void HaltWithRegisters(void);

void InvalidateOverlayCaches(FSOverlayInfo *overlayInfo);
void LoadStartupArchiveSlotList(void);
void UnloadUnloadableArchiveSlotList(void);
BOOL TryLoadUnloadableArchiveSlotList(void);
void *LoadFileIdToHeapCallback(u32 fileId);
void InitReferenceCountedFileById(void *file, u32 fileId);
void SetFileLoadCallback(void);
void *InitReferenceCountedFileAndReturn(void *file, u32 fileId);
void LoadSubBgPalette(u32 fileId, u32 offset);
void UploadMainBgExtendedPalette(u32 fileId, u32 offset);
void LoadMainBgPalette(u32 fileId, u32 offset, s32 isCompressed);
void UploadMainObjExtendedPalette(u32 fileId, u32 offset);
void LoadMainObjExtendedPalette(u32 fileId, u32 offset, s32 isCompressed);
void LoadMainObjPalette(u32 fileId, u32 offset, s32 isCompressed);
void UploadSlotFileToMainObjVram(u32 fileId, u32 offset);
u32 GetFileUncompressedSize(u32 fileId);
u32 GetFileSizeById(u32 fileId);
void ReleaseAllSlotFilesInBothSets(void);
BOOL ReleaseSlotFileInBothSets(u32 fileId);
void *AcquireHeapBlockInActiveSlots(u32 size);
void *AcquireBufferFileInActiveSlots(u32 fileId, u8 compression);
LoadedFile *AcquireHeapFileInActiveSlots(u32 fileId, u8 compression);
NNSG3dResFileHeader *FindSlotFileData(u32 fileId);
FileSlot *FindFileSlotInBothSets(u32 fileId);
void ReleaseAllSlotFiles(FileSlot *slots, s32 slotCount);
BOOL ReleaseSlotFile(u32 fileId, FileSlot *slots, s32 slotCount);
void *AcquireHeapBlockInFreeSlot(u32 size, FileSlot *slots, s32 slotCount);
BOOL SetupResourceFile(NNSG3dResFileHeader *resourceFile, s32 shouldResize);
void *AcquireBufferFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, u8 compression);
void *AcquireHeapFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, u8 compression);
FileSlot *AllocHeapBlockInFreeSlot(u32 size, FileSlot *slots, s32 slotCount);
FileSlot *FindOrLoadFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, s32 allowLoad, u8 compression);
FileSlot *FindOrLoadHeapFileSlot(u32 fileId, FileSlot *slots, s32 slotCount, s32 allowLoad, u8 compression);
void AssignFileSlotIndices(void);
void FreeSlotHeapBlock(FileSlot *slot);
void *AllocHeapBlockIntoSlot(FileSlot *slot, u32 size);
void *LoadFileIntoSlot(FileSlot *slot, u32 fileId, u8 compression);

extern u8 *gSlotBufferNext;
extern s32 gIsAlternateFileSlotsActive;
extern u32 gSlotBufferRemaining;
