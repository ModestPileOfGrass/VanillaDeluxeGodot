#pragma once

#include "types.h"
#include "sound_archive_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 FS_ReadFileAsync(FSFile *file, void *dst, s32 len);
u32 FS_WaitAsync(FSFile *file);
u32 FS_CloseFile(FSFile *file);
u32 FS_OpenFile(FSFile *file, const u8 *path);
u32 FS_OpenFileFast(FSFile *file, FSFileID fileID);
u32 FS_OpenFileDirect(FSFile *file, FSArchive *archive, u32 imageTop, u32 imageBottom, u32 fileIndex);
u32 FS_ConvertPathToFileID(FSFileID *fileID, const u8 *path);
s32 FSi_ReadFileCore(FSFile *file, void *dst, s32 len, u32 async);

#ifdef __cplusplus
}
#endif
