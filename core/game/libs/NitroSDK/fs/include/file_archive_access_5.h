#pragma once

#include "types.h"

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

// Values of the origin of FS_SeekFile.
enum {
    FILE_SEEK_FROM_START = 0,
    FILE_SEEK_FROM_CURRENT = 1,
    FILE_SEEK_FROM_END = 2,
};

u32 FS_SeekFile(FSFile *file, s32 offset, u32 origin);

#ifdef __cplusplus
}
#endif
