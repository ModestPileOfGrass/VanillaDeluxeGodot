#include "flush_memcmp_raise_and_string_copy.h"
#include "exit_abort_and_flush.h"
#include "thread_sync_and_console_info_7.h"


#include "autoload_3/runtime_locks_and_stdio_buffers.h"
#include "autoload_3/signal_handler_table.h"
#include "autoload_3/thread_and_vram_state.h"
#include "thread_scheduler_2.h"
#include "print_memory_multibyte_write.h"

s32 strlen(const u8 *string) {
    s32 n;

    n = -1;
    do {
        n++;
    } while (*string++ != 0);
    return n;
}

u8 *strcpy(u8 *dst, const u8 *src) {
    u8 *d;
    u32 k;
    u32 w;

    d = dst;
    k = (u32) src & 3;
    if (((u32) dst & 3) == k) {
        if (k != 0) {
            *dst = *src;
            if (*dst == 0) {
                return dst;
            }
            k = 3 - k;
            if (k != 0) {
                do {
                    *++d = *++src;
                    if (*d == 0) {
                        return dst;
                    }
                } while (--k != 0);
            }
            d++;
            src++;
        }
        w = *(u32 *) src;
        if (((w + 0xfefefeff) & 0x80808080) == 0) {
            d -= 4;
            do {
                *(u32 *) (d += 4) = w;
                w = *(u32 *) (src += 4);
            } while (((w + 0xfefefeff) & 0x80808080) == 0);
            d += 4;
        }
    }
    *d = *src;
    if (*d == 0) {
        return dst;
    }
    do {
        *++d = *++src;
    } while (*d != 0);
    return dst;
}

s32 raise(s32 signalNumber) {
    void (*f)(s32);

    if (signalNumber < 1 || signalNumber > 7) {
        return -1;
    }
    if (OS_TryLockMutex(&gLockMutexes[7]) == 0) {
        gLockOwnerThreadIds[7] = OSi_ThreadInfo.mUnk_04->mId;
        gLockHoldCounts[7] = 1;
    } else if (gLockOwnerThreadIds[7] == OSi_ThreadInfo.mUnk_04->mId) {
        gLockHoldCounts[7] = gLockHoldCounts[7] + 1;
    } else {
        OS_LockMutex(&gLockMutexes[7]);
        gLockOwnerThreadIds[7] = OSi_ThreadInfo.mUnk_04->mId;
        gLockHoldCounts[7] = 1;
    }
    f = gRaiseHandlers[signalNumber - 1];
    if ((u32) f != 1) {
        gRaiseHandlers[signalNumber - 1] = 0;
    }
    if (--gLockHoldCounts[7] == 0) {
        OS_UnlockMutex(&gLockMutexes[7]);
    }
    if ((u32) f == 1 || (f == 0 && signalNumber == 1)) {
        return 0;
    }
    if (f == 0) {
        exit(0);
    }
    f(signalNumber);
    return 0;
}

s32 memcmp(const u8 *left, const u8 *right, u32 count) {
    for (; count != 0; count--) {
        if (*left++ != *right++) {
            return left[-1] < right[-1] ? -1 : 1;
        }
    }
    return 0;
}

s32 fflush(FILE *stream) {
    if (stream == 0) {
        return FflushAll();
    }
    if (stream->mFailed != 0 || stream->mKind == 0) {
        return -1;
    }
    if (stream->mWriteMode == 1) {
        return 0;
    }
    if (stream->mWriteState >= 3) {
        stream->mWriteState = 2;
    }
    if (stream->mWriteState == 2) {
        stream->mBufferRemaining = 0;
    }
    if (stream->mWriteState != 1) {
        stream->mWriteState = 0;
        return 0;
    }
    if (FileFlushBuffer(stream, 0) != 0) {
        stream->mFailed = 1;
        stream->mBufferRemaining = 0;
        return -1;
    }
    stream->mWriteState = 0;
    stream->mPosition = 0;
    stream->mBufferRemaining = 0;
    return 0;
}

void ConvertNewlinesNop(u8 *buffer, u32 *length) {}
