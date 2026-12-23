#pragma once

#include "types.h"
#include "main/file_ids.h"
#include "sound_archive_stream.h"

struct FSOverlayInfo;

extern char gOpenFileFunctionName[];
extern char gReadFileFunctionName[];
extern char gOpenFileFastFunctionName[];
extern char gConvertPathToFileIdFunctionName[];
extern void *(*gOpenFileLoadFuncs[])(FSFile *, s32);

void HaltWithRegisters(void);

u32 UnloadOverlayWrapper(u32 selector, u32 index);
u32 LoadOverlayWrapper(u32 selector, u32 index);
u32 LoadOverlayInfoWrapper(FSOverlayInfo *info, u32 selector, u32 index);
s32 ReadFileOrHalt(FSFile *file, void *buffer, s32 len);
u32 OpenFileFastOrHalt(FSFile *file, FSFileID fileID);
void ExitThreadWithFunctionName(const char *functionName);
void *LoadCompressedFileToHeap(u32 fileId);
u32 LoadCompressedFileInto(u32 fileId, void *destination);
void FreeBlockIfNotNull(void *block);
void *LoadFileIdToHeapAndStoreCache(u32 fileId);
void *LoadFileToHeapAndStoreCache(u32 fileId);
void *LoadFileToHeapNoCacheStore(u32 fileId);
void *LoadFileToHeap(u32 fileId, s32 storeCache);
void *LoadFileIdToHeap(u32 fileId, s32 storeCache);
s32 ReadFileToBufferWithLimit(u32 fileId, void *buffer, s32 limit);
s32 ReadFileToBuffer(u32 fileId, void *buffer);
void *LoadOpenFileByLevel(FSFile *file, s32 storeCache);
void SetFileLoadLevelToStreamed(void);
void SetFileLoadLevelToTemporaryBuffer(void);
void SetFileLoadLevel(u8 loadLevel);
void *LoadOpenFileViaTemporaryBuffer(FSFile *file, s32 storeCache);

extern u32 gExitThreadFunctionName;
