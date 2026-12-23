#include "file_command_handlers.h"
#include "sound_archive_stream.h"
#include "archive_load_and_table_reading.h"
#include "file_archive_access_3.h"
#include "fifo_callback_and_command_translation.h"
#include "file_handle_setup.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_5.h"

s32 FSi_ReadFileCommand(FSFile *file) {
    FSArchive *archive;
    void *dst;
    u32 pos;
    u32 len;

    pos = file->mPosition;
    len = file->mArg.p.mUnk_08;
    archive = file->mArc;
    dst = file->mArg.p.mUnk_00;
    file->mPosition = pos + len;
    return archive->mRead(archive, dst, pos, len);
}

// File write command: advances FSFile position and calls FSArchive.mWrite.
s32 FSi_WriteFileCommand(FSFile *file) {
    FSArchive *archive;
    void *src;
    u32 pos;
    u32 len;

    pos = file->mPosition;
    len = file->mArg.p.mUnk_08;
    archive = file->mArc;
    src = file->mArg.p.mUnk_00;
    file->mPosition = pos + len;
    return archive->mWrite(archive, src, pos, len);
}

s32 FSi_SeekDirCommand(FSFile *dir) {
    FSArchive *archive;
    FileCommandData *arg;
    FSArchiveFNT tableEntry;
    FSiSyncReadParam readParam;

    archive = dir->mArc;
    arg = &dir->mArg;
    readParam.mArc = archive;
    readParam.mPos = archive->mFnt + arg->h.mOwnId * 8;
    FSi_ReadTable(&readParam, &tableEntry, 8);
    dir->mProp = *arg;
    if (arg->h.mIndex == 0 && arg->h.mPos == 0) {
        dir->mProp.h.mIndex = tableEntry.mIndex;
        dir->mProp.h.mPos = archive->mFnt + tableEntry.mStart;
    }
    dir->mParentId = tableEntry.mParent & DIR_ID_LOW12_MASK;
    return ARCHIVE_COMMAND_RESULT_SUCCESS;
}

s32 FSi_ReadDirCommand(FSFile *dir) {
    struct FSDirEntry *e;
    FSiSyncReadParam p;
    u8 b;
    u16 h;

    e = dir->mArg.e.mEntry;
    p.mArc = dir->mArc;
    p.mPos = dir->mProp.h.mPos;
    FSi_ReadTable(&p, &b, 1);
    e->mUnk_10 = b & 0x7f;
    e->mUnk_0c = (b >> 7) & 1;
    if (e->mUnk_10 == 0) {
        return 1;
    }
    if (dir->mArg.e.mSkipString != 0) {
        p.mPos += e->mUnk_10;
    } else {
        FSi_ReadTable(&p, e->mUnk_14, e->mUnk_10);
        e->mUnk_14[e->mUnk_10] = 0;
    }
    if (e->mUnk_0c != 0) {
        FSi_ReadTable(&p, &h, 2);
        e->mUnk_00.h.mArc = dir->mArc;
        e->mUnk_00.h.mOwnId = h & 0xfff;
        e->mUnk_00.h.mIndex = 0;
        e->mUnk_00.h.mPos = 0;
    } else {
        e->mUnk_00.d.mId.mArc = dir->mArc;
        e->mUnk_00.d.mId.mFileId = dir->mProp.h.mIndex;
        dir->mProp.h.mIndex++;
    }
    dir->mProp.h.mPos = p.mPos;
    return 0;
}

static inline BOOL func_0206929c_inline(u32 c) {
    BOOL b = FALSE;
    if (c != 0 && c != '/' && c != '\\') {
        b = TRUE;
    }
    return b;
}
s32 FSi_FindPathCommand(FSFile *dir) {
    struct FSDirEntry e;
    const u8 *p;
    u32 d;
    u32 b;
    u32 c;
    s32 l;
    p = dir->mPath;
    d = dir->mFindDirectory;
    FSi_TranslateCommand(dir, 2);
    while (*p != 0) {
        for (l = 0; func_0206929c_inline(c = p[l]); l++) {
        }

        if (c != 0 || d != 0) {
            c = 1;
        }
        if (l == 0) {
            return 1;
        }
        if (*p == '.') {
            if (l == 1) {
                p = p + 1;
                goto next;
            }
            if (l == 2 & p[1] == '.') {
                if (dir->mProp.h.mOwnId != 0) {
                    FSi_SeekDirDirect(dir, dir->mParentId);
                }
                p = p + 2;
                goto next;
            }
        }
        if (l > 0x7f) {
            return 1;
        }
        dir->mArg.e.mEntry = &e;
        dir->mArg.e.mSkipString = 0;
        do {
            if (FSi_TranslateCommand(dir, 3) != 0) {
                return 1;
            }
        } while (c != e.mUnk_0c || l != e.mUnk_10 || FSi_StrNICmp(p, e.mUnk_14, l) != 0);
        if (c != 0) {
            dir->mArg = e.mUnk_00;
            p = p + l;
            FSi_TranslateCommand(dir, 2);
        } else {
            if (d != 0) {
                return 1;
            }
            dir->mResult->d.mId = e.mUnk_00.d.mId;
            return 0;
        }
    next:
        p += *p != 0;
    }

    if (d == 0) {
        return 1;
    }
    *dir->mResult = dir->mProp;
    return 0;
}

u8 gColonSlashAfterArchiveName[2] = {0x3a, 0x2f};

static inline s32 func_02068edc_inline(FSFile *a) {
    if (a->mStat & FILE_STATUS_BIT_IS_DIRECTORY) {
        return 1;
    }
    return 0;
}

s32 FSi_GetPathCommand(FSFile *file) {
    FSArchive *arc;
    Unk02068edc e;
    FSFile f;
    u32 b;
    u8 *p;
    u32 d;
    u32 g;
    u32 h;
    u32 c;
    u32 i;
    FileCommandData *q;
    u32 j;
    arc = file->mArc;
    q = &file->mArg;
    FS_InitFile(&f);
    f.mArc = file->mArc;
    if (func_02068edc_inline(file)) {
        b = file->mProp.h.mOwnId;
        c = 0x10000;
    } else if (c = file->mProp.w.mUnk_00, q->b.mTotalLen != 0) {
        b = q->b.mDirId;
    } else {
        g = 0;
        h = 0;
        b = 0x10000;
        do {
            FSi_SeekDirDirect(&f, g);
            if (g == 0) {
                h = f.mPosition;
            }
            f.mArg.e.mEntry = (struct FSDirEntry *) (&e);
            f.mArg.e.mSkipString = 1;
            if (FSi_TranslateCommand(&f, 3) == 0) {
                do {
                    if (e.mUnk_0c == 0 && *((u32 *) (&e.mUnk_04)) == c) {
                        b = f.mProp.h.mOwnId;
                        break;
                    }
                } while (FSi_TranslateCommand(&f, 3) == 0);
            }
            if (b != 0x10000) {
                break;
            }
            g++;
        } while (g < h);
    }
    if (b == 0x10000) {
        q->b.mTotalLen = 0;
        return 1;
    }
    if (q->b.mTotalLen == 0) {
        u32 n = 0;
        if (*((u32 *) arc) <= 0xff) {
            n = n + 1;
        } else if (*((u32 *) arc) <= 0xff00) {
            n = n + 2;
        } else {
            n = n + 3;
        }
        n = n + 2;
        if (c != 0x10000) {
            n = n + e.mUnk_10;
        }
        j = b;
        if (b != 0) {
            FSi_SeekDirDirect(&f, b);
            do {
                FSi_SeekDirDirect(&f, f.mPosition);
                f.mArg.e.mEntry = (struct FSDirEntry *) (&e);
                f.mArg.e.mSkipString = 1;
                if (FSi_TranslateCommand(&f, 3) == 0) {
                    do {
                        if (e.mUnk_0c != 0 && e.mUnk_04 == j) {
                            n = n + (e.mUnk_10 + 1);
                            break;
                        }
                    } while (FSi_TranslateCommand(&f, 3) == 0);
                }
                j = f.mProp.h.mOwnId;
            } while (j != 0);
        }
        q->b.mTotalLen = n + 1;
        q->b.mDirId = b;
    }
    p = q->b.mBuf;
    if (p == 0) {
        return 0;
    }
    i = q->b.mTotalLen;
    if (q->b.mBufLen < i) {
        return 1;
    }
    {
        u32 n = 0;
        u32 m;
        if (*((u32 *) arc) <= 0xff) {
            m = 1;
        } else if (*((u32 *) arc) <= 0xff00) {
            m = 2;
        } else {
            m = 3;
        }
        MI_CpuCopy8(arc, p + n, m);
        n += m;
        MI_CpuCopy8(gColonSlashAfterArchiveName, p + n, 2);
    }
    FSi_SeekDirDirect(&f, b);
    if (c != 0x10000) {
        f.mArg.e.mEntry = (struct FSDirEntry *) (&e);
        f.mArg.e.mSkipString = 0;
        if (FSi_TranslateCommand(&f, 3) == 0) {
            do {
                if (e.mUnk_0c == 0 && *((u32 *) (&e.mUnk_04)) == c) {
                    break;
                }
            } while (FSi_TranslateCommand(&f, 3) == 0);
        }
        c = e.mUnk_10 + 1;
        MI_CpuCopy8(e.mUnk_14, p + i - c, c);
        i = i - c;
    } else {
        (p - 1)[i] = 0;
        i = i - 1;
    }
    if (b != 0) {
        do {
            FSi_SeekDirDirect(&f, f.mPosition);
            f.mArg.e.mEntry = (struct FSDirEntry *) (&e);
            f.mArg.e.mSkipString = 0;
            *(p + i - 1) = 47;
            i = i - 1;
            if (FSi_TranslateCommand(&f, 3) == 0) {
                do {
                    if (e.mUnk_0c != 0 && e.mUnk_04 == b) {
                        u32 k = e.mUnk_10;
                        MI_CpuCopy8(e.mUnk_14, p + i - k, k);
                        i = i - k;
                        break;
                    }
                } while (FSi_TranslateCommand(&f, 3) == 0);
            }
            b = f.mProp.h.mOwnId;
        } while (b != 0);
    }
    return 0;
}

s32 FSi_OpenFileFastCommand(FSFile *file) {
    FSArchive *archive;
    u32 index;
    u32 offset;
    FSArchiveFAT range;
    FSiSyncReadParam readParam;

    archive = file->mArc;
    index = file->mArg.w.mUnk_04;
    offset = index << 3;
    if (offset >= archive->mFatSize) {
        return ARCHIVE_COMMAND_RESULT_FAILED;
    }
    readParam.mArc = archive;
    readParam.mPos = archive->mFat + offset;
    FSi_ReadTable(&readParam, &range, 8);
    file->mArg.w.mUnk_00 = range.mTop;
    file->mArg.w.mUnk_04 = range.mBottom;
    file->mArg.w.mUnk_08 = index;
    return FSi_TranslateCommand(file, ARCHIVE_COMMAND_INDEX_OPEN_BY_RANGE);
}

// Open command by byte range: sets the file range and position.
s32 FSi_OpenFileDirectCommand(FSFile *file) {
    file->mProp.w.mUnk_04 = file->mArg.w.mUnk_00;
    file->mPosition = file->mArg.w.mUnk_00;
    file->mProp.w.mUnk_08 = file->mArg.w.mUnk_04;
    file->mProp.w.mUnk_00 = file->mArg.w.mUnk_08;
    return ARCHIVE_COMMAND_RESULT_SUCCESS;
}

s32 FSi_CloseFileCommand(void) {
    return 0;
}

void FSi_ReleaseCommand(FSFile *file, s32 result) {
    u32 enabled;
    FSFile *prev;
    FSFile *next;

    enabled = OS_DisableInterrupts();
    prev = file->mLink.mPrev;
    next = file->mLink.mNext;
    if (prev != 0) {
        prev->mLink.mNext = next;
    }
    if (next != 0) {
        next->mLink.mPrev = prev;
    }
    file->mLink.mPrev = 0;
    file->mLink.mNext = file->mLink.mPrev;
    file->mStat &= ~FILE_STATUS_BIT_COMMAND_MASK;
    file->mError = result;
    OS_WakeupThread(&file->mQueue);
    OS_RestoreInterrupts(enabled);
}
