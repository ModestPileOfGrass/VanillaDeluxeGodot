#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "file_archive_access_8.h"
#include "thread_scheduler_2.h"
#include "dma_copy_fill_wait_5.h"
#include "file_command_handlers.h"
#include "file_archive_access_3.h"

// Reads up to len bytes from the file position; waits for the result unless async is set.
s32 FSi_ReadFileCore(FSFile *file, void *dst, s32 len, u32 async) {
    s32 start;
    s32 requested;

    start = file->mPosition;
    requested = len;
    if (len > file->mProp.p.mUnk_08 - start) {
        len = file->mProp.p.mUnk_08 - start;
    }
    if (len < 0) {
        len = 0;
    }
    file->mArg.p.mUnk_00 = dst;
    file->mArg.p.mUnk_04 = requested;
    file->mArg.p.mUnk_08 = len;
    if (async == 0) {
        file->mStat |= FILE_STATUS_BIT_SYNC;
    }
    FSi_SendCommand(file, 0);
    if (async == 0) {
        if (FS_WaitAsync(file) != 0) {
            len = file->mPosition - start;
        } else {
            len = -1;
        }
    }
    return len;
}

// Looks up a path and stores the archive and file index.
u32 FS_ConvertPathToFileID(FSFileID *fileID, const u8 *path) {
    FSFile file;

    FS_InitFile(&file);
    return FSi_FindPath(&file, path, (FileCommandData *)fileID, NULL) != 0;
}

// Opens a file from an archive by byte range and file index.
u32 FS_OpenFileDirect(FSFile *file, FSArchive *archive, u32 imageTop, u32 imageBottom, u32 fileIndex) {
    file->mArc = archive;
    file->mArg.w.mUnk_08 = fileIndex;
    file->mArg.w.mUnk_00 = imageTop;
    file->mArg.w.mUnk_04 = imageBottom;
    if (FSi_SendCommand(file, ARCHIVE_COMMAND_INDEX_OPEN_BY_RANGE) == 0) {
        return 0;
    }
    file->mStat |= FILE_STATUS_BIT_IS_FILE;
    file->mStat &= ~FILE_STATUS_BIT_IS_DIRECTORY;
    return 1;
}

// Opens a file from the archive and index found by FS_ConvertPathToFileID.
u32 FS_OpenFileFast(FSFile *file, FSFileID fileID) {
    if (fileID.mArc == 0) {
        return 0;
    }
    file->mArc = fileID.mArc;
    file->mArg.d.mId = fileID;
    if (FSi_SendCommand(file, 6) == 0) {
        return 0;
    }
    file->mStat |= FILE_STATUS_BIT_IS_FILE;
    file->mStat &= ~FILE_STATUS_BIT_IS_DIRECTORY;
    return 1;
}

u32 FS_OpenFile(FSFile *file, const u8 *path) {
    FSFileID fileID;

    if (FS_ConvertPathToFileID(&fileID, path) != 0) {
        if (FS_OpenFileFast(file, fileID) != 0) {
            return 1;
        }
    }
    return 0;
}

u32 FS_CloseFile(FSFile *file) {
    if (FSi_SendCommand(file, 8) == 0) {
        return 0;
    }
    file->mArc = 0;
    file->mCommand = ARCHIVE_COMMAND_INDEX_UNSET;
    file->mStat &= ~(FILE_STATUS_BIT_IS_FILE | FILE_STATUS_BIT_IS_DIRECTORY);
    return 1;
}

// Waits until the file has no command pending; runs the command itself if it has neither started nor been marked to
// wait. Returns 1 when the command finished without error.
u32 FS_WaitAsync(FSFile *file) {
    u32 needsRun;
    u32 savedInterrupts;

    needsRun = 0;
    savedInterrupts = OS_DisableInterrupts();
    if (((file->mStat & FILE_STATUS_BIT_BUSY) ? 1 : 0) != 0) {
        needsRun = (file->mStat & (FILE_STATUS_BIT_SYNC | FILE_STATUS_BIT_STARTED)) == 0;
        if (needsRun) {
            file->mStat |= FILE_STATUS_BIT_SYNC;
            do {
                OS_SleepThread(&file->mQueue);
            } while ((file->mStat & FILE_STATUS_BIT_STARTED) == 0);
        } else {
            do {
                OS_SleepThread(&file->mQueue);
            } while (((file->mStat & FILE_STATUS_BIT_BUSY) ? 1 : 0) != 0);
        }
    }
    OS_RestoreInterrupts(savedInterrupts);
    if (needsRun) {
        return FSi_ExecuteSyncCommand(file);
    }
    return file->mError == ARCHIVE_COMMAND_RESULT_SUCCESS;
}

// Starts a read without waiting for it; returns the byte count that will be read, cut to the end of the file.
s32 FS_ReadFileAsync(FSFile *file, void *dst, s32 len) {
    return FSi_ReadFileCore(file, dst, len, 1);
}
