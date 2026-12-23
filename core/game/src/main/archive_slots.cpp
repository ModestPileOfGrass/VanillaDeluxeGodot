#include "main/archive_slots.h"
#include "main/file_loading.h"
#include "main/file_system_load_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "decompression_context_and_init.h"
#include "wireless_system_commands.h"
#include "heap_block_free_and_resize.h"
#include "file_archive_access.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "file_archive_access_2.h"
#include "file_archive_access_4.h"
#include "overlay_rom_loader.h"
#include "flush_memcmp_raise_and_string_copy.h"

s8 gLookupLoadedArchiveSlot = -1;
char gVsTamaireArchiveName[] = "m20";
char gMenuCommonArchiveName[] = "a08";
char gVsWreckingCrewArchiveName[] = "m22";
char gVsBalloonFightArchiveName[] = "m18";
char gVsFlowerArchiveName[] = "m1A";
char gMgEntryArchiveName[] = "m0A";
char gMarioModelMgArchiveName[] = "m08";
char gDatInitArchiveName[] = "a05";
char gVsEscapeArchiveName[] = "m19";
char gSnowballArchiveName[] = "m14";
char gMenuTitleArchiveName[] = "a09";
char gVsMoguraArchiveName[] = "m1B";
char gTranpuArchiveName[] = "m16";
char gMgLuigiArchiveName[] = "m0C";
char gHanasagaseArchiveName[] = "m05";
char gPachinkoArchiveName[] = "m12";
char gMgTeresaArchiveName[] = "m0E";
char gDatFortArchiveName[] = "a03";
char gARC0ArchiveName[] = "m00";
char gVsRiversiArchiveName[] = "m1D";
char gVsAmidaArchiveName[] = "m17";
char gArchiveEndName[] = "mff";
char gWreckingCrewArchiveName[] = "m23";
char gDatFieldArchiveName[] = "a02";
char gFlowerYoshiArchiveName[] = "m04";
char gMgTrampolineArchiveName[] = "m0F";
char gMgvsCommonArchiveName[] = "m10";
char gDat2DArchiveName[] = "a00";
char gPHeyhoArchiveName[] = "m11";
char gJumpArchiveName[] = "m06";
char gCardArchiveName[] = "m02";
char gDatPipeArchiveName[] = "a06";
char gCasinoArchiveName[] = "m03";
char gVsPachinkoArchiveName[] = "m1C";
char gVsStepOnArchiveName[] = "m1F";
char gVsTeresaArchiveName[] = "m21";
char gBomthrowArchiveName[] = "m01";
char gMgFlowerArchiveName[] = "m0B";
char gPazzlePanelArchiveName[] = "m13";
char gMgMenuCommonArchiveName[] = "m0D";
char gMessageCommonArchiveName[] = "a0A";
char gDatEnemyArchiveName[] = "a07";
char gLuigiModelMgArchiveName[] = "m07";
char gDatBasementArchiveName[] = "a01";
char gVsSnowballArchiveName[] = "m1E";
char gSnowwarArchiveName[] = "m15";
char gMgCommonArchiveName[] = "m09";
char gDatIceArchiveName[] = "a04";
char gARC0NarcPath[] = "ARC0.narc";
char gCardNarcPath[] = "card.narc";
char gJumpNarcPath[] = "jump.narc";
char gDat2DNarcPath[] = "Dat_2D.narc";
char gCasinoNarcPath[] = "casino.narc";
char gArchiveEndPath[] = "archive_end";
char gTranpuNarcPath[] = "tranpu.narc";
char gDatIceNarcPath[] = "Dat_Ice.narc";
char gPHeyhoNarcPath[] = "p_heyho.narc";
char gSnowwarNarcPath[] = "snowwar.narc";
char gVsAmidaNarcPath[] = "vs_amida.narc";
char gMgEntryNarcPath[] = "mg_entry.narc";
char gMgLuigiNarcPath[] = "mg_luigi.narc";
char gDatFortNarcPath[] = "Dat_Fort.narc";
char gDatInitNarcPath[] = "Dat_Init.narc";
char gDatPipeNarcPath[] = "Dat_Pipe.narc";
char gPachinkoNarcPath[] = "pachinko.narc";
char gBomthrowNarcPath[] = "bomthrow.narc";
char gSnowballNarcPath[] = "snowball.narc";
char gMgCommonNarcPath[] = "mg_common.narc";
char gMgFlowerNarcPath[] = "mg_flower.narc";
char gVsEscapeNarcPath[] = "vs_escape.narc";
char gMgTeresaNarcPath[] = "mg_teresa.narc";
char gVsFlowerNarcPath[] = "vs_flower.narc";
char gDatFieldNarcPath[] = "Dat_Field.narc";
char gVsMoguraNarcPath[] = "vs_mogura.narc";
char gDatEnemyNarcPath[] = "Dat_enemy.narc";
char gVsTeresaNarcPath[] = "vs_teresa.narc";
char gVsStepOnNarcPath[] = "vs_step_on.narc";
char gVsTamaireNarcPath[] = "vs_tamaire.narc";
char gMenuTitleNarcPath[] = "menu_title.narc";
char gVsRiversiNarcPath[] = "vs_riversi.narc";
char gHanasagaseNarcPath[] = "hanasagase.narc";
char gVsPachinkoNarcPath[] = "vs_pachinko.narc";
char gVsSnowballNarcPath[] = "vs_snowball.narc";
char gMgvsCommonNarcPath[] = "mgvs_common.narc";
char gMenuCommonNarcPath[] = "menu_common.narc";
char gDatBasementNarcPath[] = "Dat_Basement.narc";
char gPazzlePanelNarcPath[] = "pazzle_panel.narc";
char gFlowerYoshiNarcPath[] = "flower_yoshi.narc";
char gWreckingCrewNarcPath[] = "wrecking_crew.narc";
char gMgTrampolineNarcPath[] = "mg_trampoline.narc";
char gMessageCommonNarcPath[] = "message_common.narc";
char gLuigiModelMgNarcPath[] = "luigi_model_mg.narc";
char gMarioModelMgNarcPath[] = "mario_model_mg.narc";
char gMgMenuCommonNarcPath[] = "mg_menu_common.narc";
char gVsWreckingCrewNarcPath[] = "vs_wrecking_crew.narc";
char gVsBalloonFightNarcPath[] = "vs_balloon_fight.narc";
void *(*gOpenFileLoadFuncs[2])(FSFile *, s32) = {LoadOpenFileStreamed, LoadOpenFileViaTemporaryBuffer};
ArchiveSlot gArchiveSlots[48] = {
    {NULL, 0, 0xc000, 0xc01c, gDat2DArchiveName, gDat2DNarcPath, NULL},
    {NULL, 0, 0xc100, 0xc10b, gDatBasementArchiveName, gDatBasementNarcPath, NULL},
    {NULL, 0, 0xc200, 0xc20e, gDatFieldArchiveName, gDatFieldNarcPath, NULL},
    {NULL, 0, 0xc300, 0xc30f, gDatFortArchiveName, gDatFortNarcPath, NULL},
    {NULL, 0, 0xc400, 0xc40e, gDatIceArchiveName, gDatIceNarcPath, NULL},
    {NULL, 0, 0xc500, 0xc531, gDatInitArchiveName, gDatInitNarcPath, NULL},
    {NULL, 0, 0xc600, 0xc60e, gDatPipeArchiveName, gDatPipeNarcPath, NULL},
    {NULL, 0, 0xc700, 0xc714, gDatEnemyArchiveName, gDatEnemyNarcPath, NULL},
    {NULL, 0, 0xc800, 0xc80f, gMenuCommonArchiveName, gMenuCommonNarcPath, gMenuCommonArchiveMemory},
    {NULL, 0, 0xc900, 0xc92c, gMenuTitleArchiveName, gMenuTitleNarcPath, NULL},
    {NULL, 0, 0xca00, 0xca06, gMessageCommonArchiveName, gMessageCommonNarcPath, gMessageCommonArchiveMemory},
    {NULL, 0, 0xcb00, 0xcb01, gARC0ArchiveName, gARC0NarcPath, NULL},
    {NULL, 0, 0xcc00, 0xcc0f, gBomthrowArchiveName, gBomthrowNarcPath, NULL},
    {NULL, 0, 0xcd00, 0xcd15, gCardArchiveName, gCardNarcPath, NULL},
    {NULL, 0, 0xce00, 0xce01, gCasinoArchiveName, gCasinoNarcPath, NULL},
    {NULL, 0, 0xcf00, 0xcf06, gFlowerYoshiArchiveName, gFlowerYoshiNarcPath, NULL},
    {NULL, 0, 0xd000, 0xd008, gHanasagaseArchiveName, gHanasagaseNarcPath, NULL},
    {NULL, 0, 0xd100, 0xd106, gJumpArchiveName, gJumpNarcPath, NULL},
    {NULL, 0, 0xd200, 0xd210, gLuigiModelMgArchiveName, gLuigiModelMgNarcPath, NULL},
    {NULL, 0, 0xd300, 0xd310, gMarioModelMgArchiveName, gMarioModelMgNarcPath, NULL},
    {NULL, 0, 0xd400, 0xd406, gMgCommonArchiveName, gMgCommonNarcPath, NULL},
    {NULL, 0, 0xd500, 0xd504, gMgEntryArchiveName, gMgEntryNarcPath, NULL},
    {NULL, 0, 0xd600, 0xd608, gMgFlowerArchiveName, gMgFlowerNarcPath, NULL},
    {NULL, 0, 0xd700, 0xd709, gMgLuigiArchiveName, gMgLuigiNarcPath, NULL},
    {NULL, 0, 0xd800, 0xd81c, gMgMenuCommonArchiveName, gMgMenuCommonNarcPath, NULL},
    {NULL, 0, 0xd900, 0xd90a, gMgTeresaArchiveName, gMgTeresaNarcPath, NULL},
    {NULL, 0, 0xda00, 0xda06, gMgTrampolineArchiveName, gMgTrampolineNarcPath, NULL},
    {NULL, 0, 0xdb00, 0xdb02, gMgvsCommonArchiveName, gMgvsCommonNarcPath, NULL},
    {NULL, 0, 0xdc00, 0xdc02, gPHeyhoArchiveName, gPHeyhoNarcPath, NULL},
    {NULL, 0, 0xdd00, 0xdd02, gPachinkoArchiveName, gPachinkoNarcPath, NULL},
    {NULL, 0, 0xde00, 0xde08, gPazzlePanelArchiveName, gPazzlePanelNarcPath, NULL},
    {NULL, 0, 0xdf00, 0xdf06, gSnowballArchiveName, gSnowballNarcPath, NULL},
    {NULL, 0, 0xe000, 0xe00c, gSnowwarArchiveName, gSnowwarNarcPath, NULL},
    {NULL, 0, 0xe100, 0xe102, gTranpuArchiveName, gTranpuNarcPath, NULL},
    {NULL, 0, 0xe200, 0xe206, gVsAmidaArchiveName, gVsAmidaNarcPath, NULL},
    {NULL, 0, 0xe300, 0xe30f, gVsBalloonFightArchiveName, gVsBalloonFightNarcPath, NULL},
    {NULL, 0, 0xe400, 0xe40a, gVsEscapeArchiveName, gVsEscapeNarcPath, NULL},
    {NULL, 0, 0xe500, 0xe502, gVsFlowerArchiveName, gVsFlowerNarcPath, NULL},
    {NULL, 0, 0xe600, 0xe609, gVsMoguraArchiveName, gVsMoguraNarcPath, NULL},
    {NULL, 0, 0xe700, 0xe708, gVsPachinkoArchiveName, gVsPachinkoNarcPath, NULL},
    {NULL, 0, 0xe800, 0xe80c, gVsRiversiArchiveName, gVsRiversiNarcPath, NULL},
    {NULL, 0, 0xe900, 0xe906, gVsSnowballArchiveName, gVsSnowballNarcPath, NULL},
    {NULL, 0, 0xea00, 0xea07, gVsStepOnArchiveName, gVsStepOnNarcPath, NULL},
    {NULL, 0, 0xeb00, 0xeb09, gVsTamaireArchiveName, gVsTamaireNarcPath, NULL},
    {NULL, 0, 0xec00, 0xec02, gVsTeresaArchiveName, gVsTeresaNarcPath, NULL},
    {NULL, 0, 0xed00, 0xed07, gVsWreckingCrewArchiveName, gVsWreckingCrewNarcPath, NULL},
    {NULL, 0, 0xee00, 0xee06, gWreckingCrewArchiveName, gWreckingCrewNarcPath, NULL},
    {NULL, 0, 0xee07, 0xee07, gArchiveEndName, gArchiveEndPath, NULL},
};

void LoadOverlayOrHalt(u32 overlayId) {
    BOOL isMultibootChild;

    if (TryLoadOverlayAndCountReference(overlayId)) {
        return;
    }
    isMultibootChild = SYSTEM_WORK_PTR->mWmBootBuf.mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;
    if (isMultibootChild) {
        OS_ExitThread();
    } else {
        HaltWithRegisters();
    }
}

void DecrementOverlayCountOrHalt(s32 overlayId) {
    LoadedOverlay *foundEntry;
    u32 i;
    LoadedOverlay *entry;

    foundEntry = NULL;
    entry = gLoadedOverlays;
    for (i = 0; i < 16; i++, entry++) {
        if (entry->mOverlayId == overlayId) {
            entry->mReferenceCount--;
            foundEntry = entry;
        }
    }
    if (foundEntry == NULL) {
        HaltWithRegisters();
    }
}

void InitLoadedOverlays(void) {
    u32 i;
    LoadedOverlay *entry;

    entry = gLoadedOverlays;
    for (i = 0; i < 16; i++, entry++) {
        entry->mOverlayId = -1;
        entry->mAddress = 0;
        entry->mSize = 0;
    }
}

u32 GetUncompressedSize(u32 *headerPtr) {
    return *headerPtr >> 8;
}

void InitFileSystem(void) {
    if (ConnectionMB_IsMultiBootChild() != 0) {
        FS_Init(-1);
    } else {
        FS_Init(2);
    }
    gFileSystemArchive = FS_FindArchive((const u8 *) "rom", 3);
    InitLoadedOverlays();
    SetFileLoadCallback();
}

BOOL SetFileIdCount(u16 fileCount) {
    gFileIdCount = fileCount;
    return TRUE;
}

void RefreshFileIdOffset(s32 fileIndex, s32 tableId) {
    if (fileIndex == 1) {
        gFileIdOffset = tableId - 1;
    }
}

u32 ComputeFileTableId(u32 fileId) {
    BOOL isLinkSession;
    if (fileId & 0xffff0000) {
        isLinkSession = gLinkSessionKind != 0;
        if (isLinkSession) {
            fileId >>= 16;
        } else {
            fileId &= 0xffff;
        }
    }
    return (fileId >= 0x8000) ? ((u16) fileId) : ((u16) (gFileIdOffset + fileId));
}

u16 GetFileIdByPath(const u8 *path) {
    FSFileID id;

    ConvertPathToFileIdOrHalt(&id, path);
    return id.mFileId;
}

void *LoadArchiveFromFile(const char *archiveName, const char *filePath, Heap *heap, s32 alignment) {
    FSFile file;
    void *result;
    void *archiveBlock;
    void *fileBuffer;
    u32 fileSize;
    u32 alignedSize;

    result = NULL;
    FS_InitFile(&file);
    OpenFileOrHalt(&file, (const u8 *) filePath);
    fileSize = file.mProp.w.mUnk_08 - file.mProp.w.mUnk_04;
    alignedSize = (fileSize + 15) & ~15;
    archiveBlock = AllocFromHeapExWrapper(heap, alignedSize + 0x70, alignment);
    fileBuffer = (u8 *) archiveBlock + 0x70;
    FlushCacheRangeOrAll(fileBuffer, alignedSize);
    if (fileSize == ReadFileOrHalt(&file, fileBuffer, fileSize) &&
        ArchiveLoadFromMemory((struct NNSFndArchive *) archiveBlock, (const u8 *) archiveName, fileBuffer)) {
        result = archiveBlock;
    } else {
        FreeToHeapWrapper(heap, archiveBlock);
    }
    FS_CloseFile(&file);
    return result;
}

void UnloadArchiveAndFree(void *archive, Heap *heap) {
    ArchiveUnload((struct NNSFndArchive *) archive);
    FreeToHeapWrapper(heap, archive);
}

BOOL TryLoadArchiveSlot(u32 slotIndex, s32 alignmentSelector, Heap *heap) {
    ArchiveSlot *slot;
    void *archiveBlock;
    s32 alignment;

    slot = &gArchiveSlots[slotIndex];
    if (heap == NULL) {
        heap = gMainHeap;
    }
    if (slot->mMemorySource != NULL) {
        slot->mHeap = heap;
        archiveBlock = AllocFromHeapExWrapper(slot->mHeap, 0x70, 16);
        if (ArchiveLoadFromMemory((struct NNSFndArchive *) archiveBlock, (const u8 *) slot->mArchiveName,
                                  slot->mMemorySource)) {
            slot->mArchive = archiveBlock;
        } else {
            FreeToHeapWrapper(slot->mHeap, archiveBlock);
            slot->mHeap = NULL;
            return FALSE;
        }
        return TRUE;
    }
    if (slot->mArchive == NULL) {
        if (alignmentSelector <= 0) {
            alignment = -16;
        } else {
            alignment = 16;
        }
        slot->mHeap = heap;
        FS_ChangeDir((const u8 *) "/ARCHIVE");
        slot->mArchive = LoadArchiveFromFile(slot->mArchiveName, slot->mFilePath, slot->mHeap, alignment);
    }
    return slot->mArchive != NULL;
}

BOOL TryLoadArchiveSlotNegativeAlignment(u32 slotIndex, Heap *heap) {
    return TryLoadArchiveSlot(slotIndex, 0, heap);
}

BOOL TryLoadArchiveSlotPositiveAlignment(u32 slotIndex, Heap *heap) {
    return TryLoadArchiveSlot(slotIndex, 1, heap);
}

BOOL TryLoadArchiveSlotList(const s32 *slotList, s32 alignmentSelector, Heap *heap) {
    while (*slotList != '/') {
        if (!TryLoadArchiveSlot(*slotList, alignmentSelector, heap)) {
            return FALSE;
        }
        slotList++;
    }
    return TRUE;
}

void UnloadArchiveSlot(u32 slotIndex) {
    ArchiveSlot *slot;

    slot = &gArchiveSlots[slotIndex];
    if (slot->mArchive == NULL) {
        return;
    }
    UnloadArchiveAndFree(slot->mArchive, slot->mHeap);
    slot->mArchive = NULL;
    slot->mHeap = NULL;
}

void UnloadArchiveSlotList(const s32 *slotList) {
    while (*slotList != '/') {
        UnloadArchiveSlot(*slotList);
        slotList++;
    }
}

void UnloadArchiveSlotsLoadedFromFile(void) {
    u32 i;
    ArchiveSlot *slot;
    void *z;

    slot = gArchiveSlots;
    z = NULL;
    for (i = 0; i < 48; i++, slot++) {
        if (slot->mMemorySource == NULL && slot->mArchive != NULL) {
            UnloadArchiveAndFree(slot->mArchive, slot->mHeap);
            slot->mArchive = z;
        }
    }
}

BOOL TryReloadArchiveSlotList(s32 *slotListToLoad, s32 *slotListToUnload, s32 alignmentSelector, Heap *heap) {
    while (*slotListToLoad != '/' && *slotListToUnload != '/' && *slotListToLoad == *slotListToUnload) {
        slotListToLoad++;
        slotListToUnload++;
    }
    UnloadArchiveSlotList(slotListToUnload);
    return TryLoadArchiveSlotList(slotListToLoad, alignmentSelector, heap);
}

void UnloadLookupLoadedArchive(void) {
    if (gLookupLoadedArchiveSlot < 0) {
        return;
    }
    UnloadArchiveSlot(gLookupLoadedArchiveSlot);
    gLookupLoadedArchiveSlot = -1;
}

void *FindOrLoadArchiveFile(u32 fileId) {
    u32 i;
    ArchiveSlot *slot;

    if (fileId < 0x8000) {
        return NULL;
    }
    slot = gArchiveSlots;
    for (i = 0; i < 48; i++, slot++) {
        if (slot->mFirstFileId <= fileId && fileId < slot->mEndFileId) {
            if (slot->mArchive == NULL) {
                if (TryLoadArchiveSlotNegativeAlignment(i, NULL)) {
                    gLookupLoadedArchiveSlot = i;
                }
                if (slot->mArchive == NULL) {
                    HaltWithRegisters();
                    return NULL;
                }
            }
            return NNS_FndGetArchiveFileByIndex((struct NNSFndArchive *) slot->mArchive, fileId - slot->mFirstFileId);
        }
    }
    HaltWithRegisters();
    return NULL;
}

BOOL OpenFileByIdOrHalt(FSFile *file, u32 fileId) {
    BOOL result;
    u32 i;
    ArchiveSlot *slot;
    FSFileID id;

    result = FALSE;
    FS_InitFile(file);
    if (fileId < 0x8000) {
        id = ComputeRomFileId(fileId);
        result = OpenFileFastOrHalt(file, id);
    } else {
        slot = gArchiveSlots;
        for (i = 0; i < 48; i++, slot++) {
            if (slot->mFirstFileId <= fileId && fileId < slot->mEndFileId) {
                if (slot->mArchive == NULL) {
                    if (TryLoadArchiveSlotNegativeAlignment(i, NULL)) {
                        gLookupLoadedArchiveSlot = i;
                    }
                    if (slot->mArchive == NULL) {
                        HaltWithRegisters();
                        return FALSE;
                    }
                }
                result =
                    TryOpenArchiveFileById(file, (struct NNSFndArchive *) slot->mArchive, fileId - slot->mFirstFileId);
                break;
            }
        }
    }
    if (result == 0) {
        HaltWithRegisters();
    }
    return result;
}

FSFileID ComputeRomFileId(u32 fileId) {
    FSFileID id;

    id.mArc = gFileSystemArchive;
    id.mFileId = fileId;
    return id;
}

BOOL DoesStartWithLz77Signature(void *data) {
    return memcmp((const u8 *) data, (const u8 *) "LZ77", 4) == 0;
}

s32 ReadOpenFileToBuffer(FSFile *file, void *buffer, u32 sizeLimit) {
    u32 readSize;
    s32 readResult;

    readSize = file->mProp.w.mUnk_08 - file->mProp.w.mUnk_04;
    if (readSize > sizeLimit) {
        readSize = sizeLimit;
    }
    FlushCacheRangeOrAll(buffer, readSize);
    readResult = ReadFileOrHalt(file, buffer, readSize);
    FS_CloseFile(file);
    UnloadLookupLoadedArchive();
    if (readSize != readResult) {
        return 0;
    }
    DoesStartWithLz77Signature(buffer);
    StoreCacheRangeOrAll(buffer, readSize);
    return readSize;
}

s32 ReadFileIdToBuffer(FSFileID fileId, void *buffer, u32 sizeLimit) {
    FSFile file;

    FS_InitFile(&file);
    if (!OpenFileFastOrHalt(&file, fileId)) {
        HaltWithRegisters();
        return 0;
    }
    return ReadOpenFileToBuffer(&file, buffer, sizeLimit);
}

s32 ReadFileByPathToBuffer(const u8 *path, void *buffer, u32 sizeLimit) {
    FSFileID id;

    ConvertPathToFileIdOrHalt(&id, path);
    return ReadFileIdToBuffer(id, buffer, sizeLimit);
}

void *LoadOpenFileStreamed(FSFile *file, s32 shouldStoreCache) {
    void *result;
    Heap *destHeap;
    void *tempBuffer;
    Heap *mainHeap;
    u32 dataSize;
    u32 headerWords[2];
    s32 uncompressedSize;
    s32 savedHeapBits;
    MIUncompContextLZ ctx;
    s32 heapAllocatableSize;
    MIUncompContextLZ *ctxPointer;

    result = NULL;
    destHeap = NULL;
    mainHeap = gMainHeap;
    if (result == NULL) {
        destHeap = gCurrentHeap;
    }
    dataSize = file->mProp.w.mUnk_08 - file->mProp.w.mUnk_04;
    if (dataSize < 8) {
        result = AllocFromHeapExWrapper(destHeap, dataSize, 4);
        if (result != NULL) {
            ReadFileOrHalt(file, result, dataSize);
        }
    } else if (ReadFileOrHalt(file, headerWords, 8) != -1) {
        if (headerWords[0] == 0x37375a4c || headerWords[0] == 0x4c5a3737) {
            uncompressedSize = headerWords[1] >> 8;
            result = AllocFromHeapExWrapper(destHeap, uncompressedSize, 4);
            if (result != NULL) {
                savedHeapBits = ExchangeHeapBits(mainHeap, 0);
                ExchangeHeapBits(mainHeap, savedHeapBits & ~HEAP_FLAG_HALT_ON_ZERO_RESULT);
                tempBuffer = AllocFromHeapExWrapper(mainHeap, dataSize - 4, -4);
                if (tempBuffer != NULL) {
                    MI_CpuCopy8(&headerWords[1], tempBuffer, 4);
                    DC_StoreAll();
                    DC_FlushAll();
                    if (ReadFileOrHalt(file, (u8 *) tempBuffer + 4, dataSize - 8) != -1) {
                        MI_UncompressLZ8(tempBuffer, result);
                    }
                } else {
                    heapAllocatableSize = GetHeapAllocatableSize(mainHeap, -4);
                    tempBuffer = AllocFromHeapExWrapper(mainHeap, heapAllocatableSize, -4);
                    if (tempBuffer != NULL) {
                        MI_InitUncompContextLZ(&ctx, (u8 *) result, (MICompressionHeader *) &headerWords[1]);
                        ctxPointer = &ctx;
                        s32 chunkBytesRead;
                        while ((chunkBytesRead = ReadFileOrHalt(file, tempBuffer, heapAllocatableSize)) != -1 &&
                               MI_ReadUncompLZ8(ctxPointer, tempBuffer, chunkBytesRead) != 0) {
                        }
                    }
                }
                if (tempBuffer != NULL) {
                    FreeToHeapWrapper(mainHeap, tempBuffer);
                }
                ExchangeHeapBits(mainHeap, savedHeapBits);
                dataSize = uncompressedSize;
            }
        } else {
            result = AllocFromHeapExWrapper(destHeap, dataSize, 4);
            if (result != NULL) {
                MI_CpuCopy8(headerWords, result, 8);
                ReadFileOrHalt(file, (u8 *) result + 8, dataSize - 8);
            }
        }
    }
    if (file->mError != 0 && result != NULL) {
        FreeToHeapWrapper(destHeap, result);
        result = NULL;
    }
    FS_CloseFile(file);
    UnloadLookupLoadedArchive();
    if (shouldStoreCache != 0) {
        StoreCacheRangeOrAll(result, dataSize);
    }
    return result;
}
