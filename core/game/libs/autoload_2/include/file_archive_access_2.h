#pragma once

#include "types.h"

typedef struct FSArchive FSArchive;

#ifdef __cplusplus
extern "C" {
#endif

void FS_ReleaseArchiveName(FSArchive *archive);
u32 FS_RegisterArchiveName(FSArchive *archive, const u8 *name, s32 nameLen);
FSArchive *FS_FindArchive(const u8 *name, s32 nameLen);

#ifdef __cplusplus
}
#endif
