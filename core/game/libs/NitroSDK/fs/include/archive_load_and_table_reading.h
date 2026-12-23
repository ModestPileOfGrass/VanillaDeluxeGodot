#pragma once

#include "types.h"
#include "sound_archive_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

// FSi_ReadTable passes mPos to FSArchive.mTable of mArc and adds the count to it.
typedef struct FSiSyncReadParam {
    /* 00 */ FSArchive *mArc;
    /* 04 */ u32 mPos;
} FSiSyncReadParam;

s32 FSi_SeekDirDirect(FSFile *dir, u32 id);
void FSi_ReadTable(FSiSyncReadParam *param, void *dst, u32 len);
s32 FSi_StrNICmp(const u8 *str1, const u8 *str2, u32 len);
void FS_NotifyArchiveAsyncEnd(FSArchive *archive, u32 result);
void FS_SetArchiveProc(FSArchive *archive, FS_ARCHIVE_PROC_FUNC proc, u32 flags);
u32 FS_ResumeArchive(FSArchive *archive);
u32 FS_SuspendArchive(FSArchive *archive);
u32 FS_UnloadArchive(FSArchive *archive);
u32 FS_LoadArchive(FSArchive *archive, u8 *base, u32 fat, u32 fatSize, u32 fnt, u32 fntSize,
                   FS_ARCHIVE_READ_FUNC readFunc, FS_ARCHIVE_WRITE_FUNC writeFunc);

#ifdef __cplusplus
}
#endif
