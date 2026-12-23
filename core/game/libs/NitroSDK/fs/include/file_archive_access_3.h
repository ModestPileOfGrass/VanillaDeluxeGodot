#pragma once

#include "types.h"

typedef struct FSArchive FSArchive;
typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

// Command indexes: FSFile.mCommand and the second argument of FSi_TranslateCommand, which picks the archive handler.
typedef enum ArchiveCommand {
    ARCHIVE_COMMAND_INDEX_MOVE_DIR_CURSOR = 2,
    ARCHIVE_COMMAND_INDEX_LIST_DIR_ENTRY = 3,
    ARCHIVE_COMMAND_INDEX_OPEN_BY_RANGE = 7,
    ARCHIVE_COMMAND_INDEX_START_RUN = 9,
    ARCHIVE_COMMAND_INDEX_STOP_RUN = 10,
    ARCHIVE_COMMAND_INDEX_UNSET = 14
} ArchiveCommand;

// Bits of FSArchive.mProcFlag: the commands the archive handles itself (bit n is command n).
enum {
    ARCHIVE_HANDLED_COMMAND_START_RUN = 1 << ARCHIVE_COMMAND_INDEX_START_RUN,
    ARCHIVE_HANDLED_COMMAND_STOP_RUN = 1 << ARCHIVE_COMMAND_INDEX_STOP_RUN,
};

// when the archive is unloading).
#define ARCHIVE_SYNC_COMMAND_BITS_MASK 0x1fc

enum {
    ARCHIVE_COMMAND_RESULT_SUCCESS = 0,
    ARCHIVE_COMMAND_RESULT_FAILED = 1,
    ARCHIVE_COMMAND_RESULT_PENDING = 2,
    ARCHIVE_COMMAND_RESULT_CANCELED = 3,
    ARCHIVE_COMMAND_RESULT_UNSUPPORTED = 4,
    ARCHIVE_COMMAND_RESULT_RUNNING_IN_BACKGROUND = 6,
    ARCHIVE_COMMAND_RESULT_USE_DEFAULT = 7,
    ARCHIVE_COMMAND_RESULT_NOT_HANDLED = 8,
};

// Bits of FSArchive.mFlag.
enum {
    ARCHIVE_FLAG_BIT_LOADED = 0x2,
    ARCHIVE_FLAG_BIT_TABLES_IN_MEMORY = 0x4,
    ARCHIVE_FLAG_BIT_SUSPENDED = 0x8,
    ARCHIVE_FLAG_BIT_RUNNING = 0x10,
    ARCHIVE_FLAG_BIT_CANCEL_PENDING = 0x20,
    ARCHIVE_FLAG_BIT_SUSPEND_REQUESTED = 0x40,
    ARCHIVE_FLAG_BIT_UNLOADING = 0x80,
    ARCHIVE_FLAG_BIT_ASYNC_COMMAND = 0x100,
    ARCHIVE_FLAG_BIT_SYNC_COMMAND = 0x200,
};

void FS_InitArchive(FSArchive *archive);
u32 FSi_SendCommand(FSFile *file, u32 command);
u32 FSi_ExecuteSyncCommand(FSFile *file);
void FSi_ExecuteAsyncCommand(FSFile *file);
FSFile *FSi_NextCommand(FSArchive *archive);
s32 FSi_WriteMemCallback(FSArchive *archive, const void *src, u32 pos, u32 size);
s32 FSi_ReadMemCallback(FSArchive *archive, void *dst, u32 pos, u32 size);
u32 FSi_GetPackedName(const u8 *name, s32 nameLen);

#ifdef __cplusplus
}
#endif
