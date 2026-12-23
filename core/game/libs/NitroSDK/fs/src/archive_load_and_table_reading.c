#include "archive_load_and_table_reading.h"
#include "thread_scheduler_2.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_5.h"
#include "file_command_handlers.h"
#include "file_archive_access_3.h"
#include "fifo_callback_and_command_translation.h"

// Sets the archive memory image, table offsets and read and write callbacks (the memory copy ones when none is given).
u32 FS_LoadArchive(FSArchive *archive, u8 *base, u32 fat, u32 fatSize, u32 fnt, u32 fntSize,
                   FS_ARCHIVE_READ_FUNC readFunc, FS_ARCHIVE_WRITE_FUNC writeFunc) {
    archive->mBase = base;
    archive->mFatSize = fatSize;
    archive->mFatBak = fat;
    archive->mFat = archive->mFatBak;
    archive->mFntSize = fntSize;
    archive->mFntBak = fnt;
    archive->mFnt = archive->mFntBak;
    archive->mRead = (readFunc == 0) ? FSi_ReadMemCallback : readFunc;
    archive->mWrite = (writeFunc == 0) ? FSi_WriteMemCallback : writeFunc;
    archive->mTable = archive->mRead;
    archive->mLoadMem = 0;
    archive->mFlag |= ARCHIVE_FLAG_BIT_LOADED;
    return 1;
}

// If the archive is loaded, cancels its queued commands and clears its memory image and table offsets.
u32 FS_UnloadArchive(FSArchive *archive) {
    u32 savedInterrupts;
    FSFile *file;
    FSFile *next;
    u32 suspendedHere;

    savedInterrupts = OS_DisableInterrupts();
    if (((archive->mFlag & ARCHIVE_FLAG_BIT_LOADED) ? 1 : 0) != 0) {
        archive->mFlag;
        suspendedHere = FS_SuspendArchive(archive);
        archive->mFlag |= ARCHIVE_FLAG_BIT_UNLOADING;
        file = archive->mList.mNext;
        if (file != 0) {
            do {
                next = file->mLink.mNext;
                FSi_ReleaseCommand(file, ARCHIVE_COMMAND_RESULT_CANCELED);
                file = next;
            } while (next != 0);
        }
        archive->mList.mNext = 0;
        if (suspendedHere != 0) {
            FS_ResumeArchive(archive);
        }
        archive->mBase = 0;
        archive->mFat = 0;
        archive->mFatSize = 0;
        archive->mFnt = 0;
        archive->mFntSize = 0;
        archive->mFntBak = 0;
        archive->mFatBak = archive->mFntBak;
        archive->mFlag &= ~(ARCHIVE_FLAG_BIT_LOADED | ARCHIVE_FLAG_BIT_CANCEL_PENDING | ARCHIVE_FLAG_BIT_UNLOADING);
    }
    OS_RestoreInterrupts(savedInterrupts);
    return 1;
}

// Stops the archive from starting commands, waiting for a running command to finish; returns whether it was not already
// suspended.
u32 FS_SuspendArchive(FSArchive *archive) {
    u32 savedInterrupts;
    u32 result;

    savedInterrupts = OS_DisableInterrupts();
    result = ((archive->mFlag & ARCHIVE_FLAG_BIT_SUSPENDED) ? 1 : 0) == 0;
    if (result) {
        if (archive->mFlag & ARCHIVE_FLAG_BIT_RUNNING) {
            archive->mFlag |= ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED;
            do {
                OS_SleepThread(&archive->mStatQ);
            } while (archive->mFlag & ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED);
        } else {
            archive->mFlag |= ARCHIVE_FLAG_BIT_SUSPENDED;
        }
    }
    OS_RestoreInterrupts(savedInterrupts);
    return result;
}

// Lets a suspended archive start commands again; returns whether it was not suspended.
u32 FS_ResumeArchive(FSArchive *archive) {
    FSFile *next;
    u32 savedInterrupts;
    u32 result;

    next = 0;
    savedInterrupts = OS_DisableInterrupts();
    result = ((archive->mFlag & ARCHIVE_FLAG_BIT_SUSPENDED) ? 1 : 0) == 0;
    if (!result) {
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_SUSPENDED;
        next = FSi_NextCommand(archive);
    }
    OS_RestoreInterrupts(savedInterrupts);
    if (next != 0) {
        FSi_ExecuteAsyncCommand(next);
    }
    return result;
}

// Sets the archive's own command handler and the flags of the commands it handles; no handler or no flags clears both.
void FS_SetArchiveProc(FSArchive *archive, FS_ARCHIVE_PROC_FUNC proc, u32 flags) {
    if (flags == 0) {
        proc = 0;
    } else if (proc == 0) {
        flags = 0;
    }
    archive->mProc = proc;
    archive->mProcFlag = flags;
}

// Ends a command the archive left running in the background with the given result: finishes the queued asynchronous
// command and starts the next, or wakes the thread waiting on the archive's sync queue.
void FS_NotifyArchiveAsyncEnd(FSArchive *archive, u32 result) {
    u32 savedInterrupts;
    FSFile *file;

    if (archive->mFlag & ARCHIVE_FLAG_BIT_ASYNC_COMMAND) {
        file = archive->mList.mNext;
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_ASYNC_COMMAND;
        FSi_ReleaseCommand(file, result);
        file = FSi_NextCommand(archive);
        if (file != 0) {
            FSi_ExecuteAsyncCommand(file);
        }
    } else {
        file = archive->mList.mNext;
        savedInterrupts = OS_DisableInterrupts();
        file->mError = result;
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_SYNC_COMMAND;
        OS_WakeupThread(&archive->mSyncQ);
        OS_RestoreInterrupts(savedInterrupts);
    }
}

// Compares two names for len characters, ignoring case; returns the difference of the first pair that differs.
s32 FSi_StrNICmp(const u8 *str1, const u8 *str2, u32 len) {
    u32 charIndex;
    u32 firstChar;
    u32 secondChar;

    for (charIndex = 0; charIndex < len; charIndex++) {
        firstChar = str1[charIndex] - 0x41;
        secondChar = str2[charIndex] - 0x41;
        if (firstChar <= 0x19) {
            firstChar += 0x20;
        }
        if (secondChar <= 0x19) {
            secondChar += 0x20;
        }
        if (firstChar != secondChar) {
            return firstChar - secondChar;
        }
    }
    return 0;
}

// Reads len bytes of the archive tables through FSArchive.mTable, waiting if it runs in the background; advances
// the position.
void FSi_ReadTable(FSiSyncReadParam *param, void *dst, u32 len) {
    FSArchive *archive;
    s32 result;
    u32 savedInterrupts;

    archive = param->mArc;
    archive->mFlag |= ARCHIVE_FLAG_BIT_SYNC_COMMAND;
    result = archive->mTable(archive, dst, param->mPos, len);
    switch (result) {
        case ARCHIVE_COMMAND_RESULT_SUCCESS:
        case ARCHIVE_COMMAND_RESULT_FAILED:
            archive->mFlag &= ~ARCHIVE_FLAG_BIT_SYNC_COMMAND;
            break;
        case ARCHIVE_COMMAND_RESULT_RUNNING_IN_BACKGROUND:
            savedInterrupts = OS_DisableInterrupts();
            if (archive->mFlag & ARCHIVE_FLAG_BIT_SYNC_COMMAND) {
                do {
                    OS_SleepThread(&archive->mSyncQ);
                } while (archive->mFlag & ARCHIVE_FLAG_BIT_SYNC_COMMAND);
            }
            OS_RestoreInterrupts(savedInterrupts);
            break;
    }
    param->mPos += len;
}

// Moves a directory file to the directory with the given number.
s32 FSi_SeekDirDirect(FSFile *dir, u32 id) {
    dir->mStat |= FILE_STATUS_BIT_SYNC;
    dir->mArg.h.mArc = dir->mArc;
    dir->mArg.w.mUnk_08 = 0;
    dir->mArg.h.mIndex = 0;
    dir->mArg.h.mOwnId = id;
    return FSi_TranslateCommand(dir, ARCHIVE_COMMAND_INDEX_MOVE_DIR_CURSOR);
}
