#include "file_archive_access_6.h"
#include "sound_archive_stream.h"
#include "file_archive_access_7.h"

s32 FS_ReadFile(FSFile *file, void *dst, s32 len) {
    return FSi_ReadFileCore(file, dst, len, 0);
}
