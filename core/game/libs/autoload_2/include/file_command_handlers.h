#pragma once

#include "types.h"
#include "sound_archive_stream.h"

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

// Bits of FSFile.mStat.
enum {
    FILE_STATUS_BIT_BUSY = 0x1,
    FILE_STATUS_BIT_CANCEL = 0x2,
    FILE_STATUS_BIT_SYNC = 0x4,
    FILE_STATUS_BIT_ASYNC = 0x8,
    FILE_STATUS_BIT_IS_FILE = 0x10,
    FILE_STATUS_BIT_IS_DIRECTORY = 0x20,
    FILE_STATUS_BIT_STARTED = 0x40,
    FILE_STATUS_BIT_COMMAND_MASK = FILE_STATUS_BIT_BUSY | FILE_STATUS_BIT_CANCEL | FILE_STATUS_BIT_SYNC |
                                   FILE_STATUS_BIT_ASYNC | FILE_STATUS_BIT_STARTED,
};

void FSi_ReleaseCommand(FSFile *file, s32 result);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 FSi_CloseFileCommand(void);

#ifdef __cplusplus
}
#endif

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

// One file table entry: the top and bottom of a file. FSi_OpenFileFastCommand reads it from FSArchive.mFat and copies
// it into FSFile.mArg.
typedef struct FSArchiveFAT {
    /* 00 */ u32 mTop;
    /* 04 */ u32 mBottom;
} FSArchiveFAT;

s32 FSi_OpenFileDirectCommand(FSFile *file);
s32 FSi_OpenFileFastCommand(FSFile *file);

#ifdef __cplusplus
}
#endif

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02068edc {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u8 mUnk_14[128];
} Unk02068edc;

s32 FSi_GetPathCommand(FSFile *file);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

struct FSDirEntry {
    /* 00 */ FileCommandData mUnk_00;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u8 mUnk_14[0x80];
};

s32 FSi_FindPathCommand(FSFile *dir);
s32 FSi_ReadDirCommand(FSFile *dir);

#ifdef __cplusplus
}
#endif

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

#define DIR_ID_LOW12_MASK 0xfff

// Eight bytes read by FSi_SeekDirCommand.
typedef struct FSArchiveFNT {
    /* 00 */ u32 mStart;
    /* 04 */ u16 mIndex;
    /* 06 */ u16 mParent;
} FSArchiveFNT;

s32 FSi_SeekDirCommand(FSFile *dir);

#ifdef __cplusplus
}
#endif

typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

s32 FSi_WriteFileCommand(FSFile *file);
s32 FSi_ReadFileCommand(FSFile *file);

#ifdef __cplusplus
}
#endif
