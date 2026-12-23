#include "file_archive_access_3.h"
#include "file_handle_setup.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler_2.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_5.h"
#include "file_command_handlers.h"
#include "sound_archive_stream.h"
#include "fifo_callback_and_command_translation.h"

// Packs a name of at most three characters into a word, one byte each, upper case folded to lower; a longer name gives
// 0.
u32 FSi_GetPackedName(const u8 *name, s32 nameLen) {
    u32 packed;
    u32 diff;
    int charIndex;

    packed = 0;
    if (nameLen <= 3) {
        for (charIndex = 0; charIndex < nameLen; charIndex++) {
            if (name[charIndex] == 0) {
                break;
            }
            diff = name[charIndex] - 0x41;
            packed |= ((diff <= 0x19) ? diff + 0x61 : diff + 0x41) << (charIndex * 8);
        }
    }
    return packed;
}

// Archive read callback that copies from the archive memory image.
s32 FSi_ReadMemCallback(FSArchive *archive, void *dst, u32 pos, u32 size) {
    MI_CpuCopy8(archive->mBase + pos, dst, size);
    return ARCHIVE_COMMAND_RESULT_SUCCESS;
}

// Archive write callback that copies into the archive memory image.
s32 FSi_WriteMemCallback(FSArchive *archive, const void *src, u32 pos, u32 size) {
    MI_CpuCopy8(src, archive->mBase + pos, size);
    return ARCHIVE_COMMAND_RESULT_SUCCESS;
}

// Cancels flagged commands, then starts the first queued command and returns it; returns 0 when a suspend is requested
// or done, or when the command's own thread waits for it (that thread is woken instead). With nothing to run it stops
// the archive's run and completes a requested suspend.
FSFile *FSi_NextCommand(FSArchive *archive) {
    FSFile procFile;
    FSFile *file;
    FSFile *next;
    u32 savedInterrupts;
    u32 first;

    savedInterrupts = OS_DisableInterrupts();
    if (archive->mFlag & ARCHIVE_FLAG_BIT_CANCEL_PENDING) {
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_CANCEL_PENDING;
        file = archive->mList.mNext;
        if (file != 0) {
            do {
                next = file->mLink.mNext;
                if (((file->mStat & FILE_STATUS_BIT_CANCEL) ? 1 : 0) != 0) {
                    if (archive->mList.mNext == file) {
                        archive->mList.mNext = next;
                    }
                    FSi_ReleaseCommand(file, ARCHIVE_COMMAND_RESULT_CANCELED);
                    if (next == 0) {
                        next = archive->mList.mNext;
                    }
                }
                file = next;
            } while (next != 0);
        }
    }
    if (!(archive->mFlag & ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED) &&
        ((archive->mFlag & ARCHIVE_FLAG_BIT_SUSPENDED) ? 1 : 0) == 0 && (file = archive->mList.mNext) != 0) {
        first = ((archive->mFlag & ARCHIVE_FLAG_BIT_RUNNING) ? 1 : 0) == 0;
        if (first != 0) {
            archive->mFlag |= ARCHIVE_FLAG_BIT_RUNNING;
        }
        OS_RestoreInterrupts(savedInterrupts);
        if (first != 0 && (archive->mProcFlag & ARCHIVE_HANDLED_COMMAND_START_RUN)) {
            archive->mProc(file, ARCHIVE_COMMAND_INDEX_START_RUN);
        }
        savedInterrupts = OS_DisableInterrupts();
        file->mStat |= FILE_STATUS_BIT_STARTED;
        if (((file->mStat & FILE_STATUS_BIT_SYNC) ? 1 : 0) != 0) {
            OS_WakeupThread(&file->mQueue);
            OS_RestoreInterrupts(savedInterrupts);
            return 0;
        }
        OS_RestoreInterrupts(savedInterrupts);
        return file;
    }
    if (archive->mFlag & ARCHIVE_FLAG_BIT_RUNNING) {
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_RUNNING;
        if (archive->mProcFlag & ARCHIVE_HANDLED_COMMAND_STOP_RUN) {
            FS_InitFile(&procFile);
            procFile.mArc = archive;
            archive->mProc(&procFile, ARCHIVE_COMMAND_INDEX_STOP_RUN);
        }
    }
    if (archive->mFlag & ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED) {
        archive->mFlag &= ~ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED;
        archive->mFlag |= ARCHIVE_FLAG_BIT_SUSPENDED;
        OS_WakeupThread(&archive->mStatQ);
    }
    OS_RestoreInterrupts(savedInterrupts);
    return 0;
}

// Runs the given command and then the following queued ones, until one continues in the background or one has a thread
// waiting for it (that thread is woken).
void FSi_ExecuteAsyncCommand(FSFile *file) {
    FSArchive *archive;
    u32 savedInterrupts;

    archive = file->mArc;
    if (file == 0) {
        return;
    }
    do {
        savedInterrupts = OS_DisableInterrupts();
        file->mStat |= FILE_STATUS_BIT_STARTED;
        if (((file->mStat & FILE_STATUS_BIT_SYNC) ? 1 : 0) != 0) {
            OS_WakeupThread(&file->mQueue);
            OS_RestoreInterrupts(savedInterrupts);
            return;
        }
        file->mStat |= FILE_STATUS_BIT_ASYNC;
        OS_RestoreInterrupts(savedInterrupts);
        if (FSi_TranslateCommand(file, file->mCommand) == ARCHIVE_COMMAND_RESULT_RUNNING_IN_BACKGROUND) {
            return;
        }
        file = FSi_NextCommand(archive);
    } while (file != 0);
}

// Runs one command to completion, then runs the commands queued behind it; returns 1 when the command finished without
// error.
u32 FSi_ExecuteSyncCommand(FSFile *file) {
    FSFile *next;

    FSi_ReleaseCommand(file, FSi_TranslateCommand(file, file->mCommand));
    next = FSi_NextCommand(file->mArc);
    if (next != 0) {
        FSi_ExecuteAsyncCommand(next);
    }
    return file->mError == ARCHIVE_COMMAND_RESULT_SUCCESS;
}

// Queues a command on its archive; returns 0 if the archive is unloading. A command not waited for is started or left
// queued and 1 is returned; a waited-for one runs here once it is its turn and its result is returned.
u32 FSi_SendCommand(FSFile *file, u32 command) {
    FSArchive *archive;
    FSFile *tail;
    FSFile *prev;
    u32 mask;
    FSFile *next;
    u32 savedInterrupts;

    archive = file->mArc;
    file->mCommand = command;
    mask = 1 << command;
    file->mError = ARCHIVE_COMMAND_RESULT_PENDING;
    file->mStat |= FILE_STATUS_BIT_BUSY;
    savedInterrupts = OS_DisableInterrupts();
    if (archive->mFlag & ARCHIVE_FLAG_BIT_UNLOADING) {
        FSi_ReleaseCommand(file, ARCHIVE_COMMAND_RESULT_CANCELED);
        OS_RestoreInterrupts(savedInterrupts);
        return 0;
    }
    if (mask & ARCHIVE_SYNC_COMMAND_BITS_MASK) {
        file->mStat |= FILE_STATUS_BIT_SYNC;
    }
    prev = file->mLink.mPrev;
    tail = (FSFile *) &archive->mList;
    next = file->mLink.mNext;
    if (prev != 0) {
        prev->mLink.mNext = next;
    }
    if (next != 0) {
        next->mLink.mPrev = prev;
    }
    while (tail->mLink.mNext != 0) {
        tail = tail->mLink.mNext;
    }
    tail->mLink.mNext = file;
    file->mLink.mPrev = tail;
    file->mLink.mNext = 0;
    if (((archive->mFlag & ARCHIVE_FLAG_BIT_SUSPENDED) ? 1 : 0) == 0 &&
        (archive->mFlag & ARCHIVE_FLAG_BIT_RUNNING) == 0) {
        archive->mFlag |= ARCHIVE_FLAG_BIT_RUNNING;
        OS_RestoreInterrupts(savedInterrupts);
        if (archive->mProcFlag & ARCHIVE_HANDLED_COMMAND_START_RUN) {
            archive->mProc(file, ARCHIVE_COMMAND_INDEX_START_RUN);
        }
        savedInterrupts = OS_DisableInterrupts();
        file->mStat |= FILE_STATUS_BIT_STARTED;
        if (((file->mStat & FILE_STATUS_BIT_SYNC) ? 1 : 0) == 0) {
            OS_RestoreInterrupts(savedInterrupts);
            FSi_ExecuteAsyncCommand(file);
            return 1;
        }
        OS_RestoreInterrupts(savedInterrupts);
    } else {
        if (((file->mStat & FILE_STATUS_BIT_SYNC) ? 1 : 0) == 0) {
            OS_RestoreInterrupts(savedInterrupts);
            return 1;
        }
        do {
            OS_SleepThread(&file->mQueue);
        } while ((file->mStat & FILE_STATUS_BIT_STARTED) == 0);
        OS_RestoreInterrupts(savedInterrupts);
    }
    return FSi_ExecuteSyncCommand(file);
}

// Clears an archive and its thread queues.
void FS_InitArchive(FSArchive *archive) {
    MI_CpuFill8(archive, 0, sizeof(FSArchive));
    archive->mSyncQ.mTail = 0;
    archive->mSyncQ.mHead = archive->mSyncQ.mTail;
    archive->mStatQ.mTail = 0;
    archive->mStatQ.mHead = archive->mStatQ.mTail;
}
