#pragma once

#include "types.h"

typedef struct FSFile FSFile;
typedef union FileCommandData FileCommandData;

#ifdef __cplusplus
extern "C" {
#endif

u32 FSi_FindPath(FSFile *dir, const u8 *path, FileCommandData *fileID, FileCommandData *dirPos);

#ifdef __cplusplus
}
#endif
