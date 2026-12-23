#pragma once

#include "types.h"

typedef struct FSArchive FSArchive;
typedef struct FSFile FSFile;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0206a7a8 {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} Unk0206a7a8;

void FS_Init(u32 dmaNo);
u32 FS_CreateFileFromRom(FSFile *p_file, u32 offset, u32 size);
void FSi_InitRom(u32 dmaNo);
s32 FSi_EmptyArchiveProc(FSFile *file, u32 command);
s32 FSi_ReadDummyCallback(FSArchive *archive, void *dst, u32 src, u32 len);
s32 FSi_RomArchiveProc(FSFile *file, u32 command);
s32 FSi_WriteDummyCallback(FSArchive *archive, const void *src, u32 dst, u32 len);
s32 FSi_ReadRomCallback(FSArchive *archive, void *dst, u32 src, u32 len);
void FSi_OnRomReadDone(FSArchive *a);
void FS_AttachOverlayTable(u32 selector, u32 data, u32 size);

#ifdef __cplusplus
}
#endif

typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

u32 FS_UnloadOverlay(u32 selector, u32 index);
u32 FS_LoadOverlay(u32 selector, u32 index);
u32 FS_UnloadOverlayImage(FSOverlayInfo *info);

#ifdef __cplusplus
}
#endif

typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0206ac14 {
    /* 00 */ struct Unk0206ac14 *mUnk_00;
    /* 04 */ void (*mUnk_04)(u32);
    /* 08 */ u32 mUnk_08;
} Unk0206ac14;

typedef struct Unk0206ae18 {
    /* 00 */ u8 mUnk_00[0x14];
} Unk0206ae18;

extern Unk0206ae18 OverlaySignatures[];

void FS_EndOverlay(FSOverlayInfo *info);
void FS_StartOverlay(FSOverlayInfo *info);
u32 FSi_CompareDigest(const Unk0206ae18 *expected, const u8 *data, u32 size);

#ifdef __cplusplus
}
#endif

typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

u32 FS_LoadOverlayImage(FSOverlayInfo *info);

#ifdef __cplusplus
}
#endif

typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

u32 FS_LoadOverlayInfo(FSOverlayInfo *info, u32 selector, u32 index);

#ifdef __cplusplus
}
#endif

typedef struct FSArchive FSArchive;
typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

u32 FSi_LoadOverlayInfoCore(FSOverlayInfo *info, u32 selector, u32 index, FSArchive *archive, u8 *base0, u32 size0,
                            u8 *base1, u32 size1);

#ifdef __cplusplus
}
#endif

typedef struct FSFileID FSFileID;
typedef struct FSOverlayInfo FSOverlayInfo;

#ifdef __cplusplus
extern "C" {
#endif

void FS_GetOverlayFileID(FSFileID *fileID, FSOverlayInfo *info);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// The info of one overlay: its id, RAM address and sizes, static initializers, file id, compressed size with its flags,
// the table selector and the file offset and length.
typedef struct FSOverlayInfo {
    /* 00 */ u32 mId;
    /* 04 */ u8 *mRamAddress;
    /* 08 */ s32 mRamSize;
    /* 0c */ s32 mBssSize;
    /* 10 */ void (**mSinitInit)(void);
    /* 14 */ void (**mSinitInitEnd)(void);
    /* 18 */ s32 mFileId;
    /* 1c */ union {
        struct {
            u32 mCompressed : 24;
        } f;
        u8 bytes[4];
    } mCompressedSizeAndFlags;
    /* 20 */ u32 mTarget;
    /* 24 */ u32 mFileOffset;
    /* 28 */ u32 mFileLength;
} FSOverlayInfo;

void FS_ClearOverlayImage(FSOverlayInfo *info);
s32 FSi_GetOverlayBinarySize(FSOverlayInfo *info);

#ifdef __cplusplus
}
#endif
