#include "file_archive_access_5.h"
#include "sound_archive_stream.h"

// Moves the file position, clamped to the file range; origin 0 is the start, 1 the current position, 2 the end; any
// other origin returns 0 and moves nothing.
u32 FS_SeekFile(FSFile *file, s32 offset, u32 origin) {
    switch (origin) {
        case FILE_SEEK_FROM_START:
            offset += file->mProp.p.mUnk_04;
            break;
        case FILE_SEEK_FROM_CURRENT:
            offset += file->mPosition;
            break;
        case FILE_SEEK_FROM_END:
            offset += file->mProp.p.mUnk_08;
            break;
        default:
            return 0;
    }
    if (offset < file->mProp.p.mUnk_04) {
        offset = file->mProp.p.mUnk_04;
    }
    if (offset > file->mProp.p.mUnk_08) {
        offset = file->mProp.p.mUnk_08;
    }
    file->mPosition = offset;
    return 1;
}
