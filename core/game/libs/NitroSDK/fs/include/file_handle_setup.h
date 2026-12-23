#pragma once

#include "types.h"

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

void FS_InitFile(FSFile *file);

#ifdef __cplusplus
}
#endif
