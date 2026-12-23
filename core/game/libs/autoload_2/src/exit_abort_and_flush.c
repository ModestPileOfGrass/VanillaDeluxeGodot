#include "exit_abort_and_flush.h"
#include "thread_sync_and_console_info_7.h"
#include "swi_runtime_support_3.h"
#include "thread_scheduler_2.h"
#include "print_memory_multibyte_write.h"

#include "autoload_3/runtime_locks_and_stdio_buffers.h"
#include "autoload_3/exit_handler_state.h"

#include "autoload_3/thread_and_vram_state.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "swi_runtime_support.h"
#include "swi_runtime_support_4.h"
FILE gStdioFiles[3] = {{0,
                          0,
                          1,
                          1,
                          2,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          {0},
                          0,
                          gStdioFile0Buffer,
                          0x100,
                          gStdioFile0Buffer,
                          0,
                          0,
                          0,
                          0,
                          0,
                          SwiReadBytes,
                          SwiWriteBytes,
                          SwiCloseFile,
                          0},
                         {1,
                          0,
                          2,
                          1,
                          2,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          {0},
                          0,
                          gStdioFile1Buffer,
                          0x100,
                          gStdioFile1Buffer,
                          0,
                          0,
                          0,
                          0,
                          0,
                          SwiReadBytes,
                          SwiWriteBytes,
                          SwiCloseFile,
                          0},
                         {2,
                          0,
                          2,
                          0,
                          2,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          0,
                          {0},
                          0,
                          gStdioFile2Buffer,
                          0x100,
                          gStdioFile2Buffer,
                          0,
                          0,
                          0,
                          0,
                          0,
                          SwiReadBytes,
                          SwiWriteBytes,
                          SwiCloseFile,
                          0}};

s32 FileFlushBuffer(FILE *stream, u32 *writtenOut) {
    s32 r;
    u32 n;

    n = stream->mBufferNext - stream->mBuffer;
    if (n != 0) {
        stream->mBufferRemaining = n;
        if (stream->mNoNewlineConversion == 0) {
            ConvertNewlinesNop(stream->mBuffer, &stream->mBufferRemaining);
        }
        r = stream->mWriteFunc(stream->mWriteFuncFirstArg, stream->mBuffer, &stream->mBufferRemaining,
                               stream->mWriteFuncLastArg);
        if (writtenOut != 0) {
            *writtenOut = stream->mBufferRemaining;
        }
        if (r != 0) {
            return r;
        }
        stream->mPosition += stream->mBufferRemaining;
    }
    FileResetBuffer(stream);
    return 0;
}

s32 Abs(s32 a) {
    if (a < 0) {
        a = -a;
    }
    return a;
}

s32 FflushAll(void) {
    s32 r;
    s32 i;
    FILE *p;

    r = 0;
    i = 1;
    p = gStdioFiles;
    do {
        if (p->mKind != 0) {
            if (fflush(p) != 0) {
                r = -1;
            }
        }
        p = i < 3 ? &gStdioFiles[i++] : 0;
    } while (p != 0);
    return r;
}

void abort(void) {
    raise(1);
    gAborted = 1;
    exit(1);
}

void exit(s32 status) {
    if (gAborted == 0) {
        RunListNodeCallbacks();
        if (gExitCallback != 0) {
            ((void (*)(void)) gExitCallback)();
            gExitCallback = 0;
        }
    }
    ExitTail(status);
}

void ExitTail(s32 status) {
    if (OS_TryLockMutex(&gLockMutexes[0]) == 0) {
        gLockOwnerThreadIds[0] = OSi_ThreadInfo.mUnk_04->mId;
        gLockHoldCounts[0] = 1;
    } else if (gLockOwnerThreadIds[0] == OSi_ThreadInfo.mUnk_04->mId) {
        gLockHoldCounts[0] = gLockHoldCounts[0] + 1;
    } else {
        OS_LockMutex(&gLockMutexes[0]);
        gLockOwnerThreadIds[0] = OSi_ThreadInfo.mUnk_04->mId;
        gLockHoldCounts[0] = 1;
    }
    while (gExitFunctionCount > 0) {
        gExitFunctions[--gExitFunctionCount]();
    }
    if (--gLockHoldCounts[0] == 0) {
        OS_UnlockMutex(&gLockMutexes[0]);
    }
    if (gExitTailCallback != 0) {
        ((void (*)(void)) gExitTailCallback)();
        gExitTailCallback = 0;
    }
    fflush(0);
    ExitViaSwi();
}

s32 gExitTailCallback;
s32 gAborted;
s32 gExitCallback;
s32 gExitFunctionCount;
void (*gExitFunctions[64])(void);
