#include "file_archive_access_2.h"
#include "dma_copy_fill_wait_5.h"
#include "dma_copy_fill_wait.h"
#include "sound_archive_stream.h"

#include "autoload_3/sound_shared_work.h"
#include "autoload_3/file_archive_list_and_fifo_flag.h"
#include "file_archive_access_3.h"

FSArchive *FS_FindArchive(const u8 *name, s32 nameLen) {
    OSIntrMode e;
    u32 g;
    FSArchive *f;

    g = FSi_GetPackedName(name, nameLen);
    e = OS_DisableInterrupts();
    f = arc_list;
    while (f != 0 && f->mName != g) {
        f = f->mNext;
    }
    OS_RestoreInterrupts(e);
    return f;
}

u32 FS_RegisterArchiveName(FSArchive *archive, const u8 *name, s32 nameLen) {
    OSIntrMode e;
    FSArchive *f;
    u32 g;

    g = 0;
    e = OS_DisableInterrupts();
    if (FS_FindArchive(name, nameLen) == 0) {
        if (arc_list == 0) {
            arc_list = archive;
            current_dir_pos.h.mArc = archive;
            current_dir_pos.h.mPos = 0;
            current_dir_pos.h.mIndex = 0;
            current_dir_pos.h.mOwnId = 0;
        } else {
            f = arc_list;
            while (f->mNext != 0) {
                f = f->mNext;
            }
            f->mNext = archive;
            archive->mPrev = f;
        }
        archive->mName = FSi_GetPackedName(name, nameLen);
        archive->mFlag |= 1;
        g = 1;
    }
    OS_RestoreInterrupts(e);
    return g;
}

void FS_ReleaseArchiveName(FSArchive *archive) {
    OSIntrMode e;

    if (archive->mName == 0) {
        return;
    }
    e = OS_DisableInterrupts();
    if (archive->mNext != 0) {
        archive->mNext->mPrev = archive->mPrev;
    }
    if (archive->mPrev != 0) {
        archive->mPrev->mNext = archive->mNext;
    }
    archive->mName = 0;
    archive->mPrev = 0;
    archive->mNext = archive->mPrev;
    archive->mFlag &= ~1;
    if (current_dir_pos.h.mArc == archive) {
        current_dir_pos.h.mPos = 0;
        current_dir_pos.h.mIndex = 0;
        current_dir_pos.h.mArc = arc_list;
        current_dir_pos.h.mOwnId = 0;
    }
    OS_RestoreInterrupts(e);
}
