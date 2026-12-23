#include "overlay_rom_loader.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cache_range_operations.h"
#include "autoload_3/file_system_rom_state.h"
#include "sound_archive_stream.h"
#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "file_archive_access_6.h"
#include "wireless_system_commands.h"
#include "dma_copy_fill_wait.h"
#include "dma_copy_fill_wait_5.h"
#include "main/file_loading.h"
#include "digest_hmac_overlay_hash.h"
#include "main/uncompress_backward.h"
#include "autoload_2/file_system_command_handlers_and_digest_key.h"
#include "file_archive_access_2.h"
#include "card_enable_and_lock.h"
#include "file_archive_access_3.h"
#include "archive_load_and_table_reading.h"
#include "lock_id_get.h"

s32 FSi_GetOverlayBinarySize(FSOverlayInfo *info) {
    if (info->mCompressedSizeAndFlags.bytes[3] & 1) {
        return info->mCompressedSizeAndFlags.f.mCompressed;
    }
    return info->mRamSize;
}

// Invalidates the caches over the overlay and zeroes its uninitialized part.
void FS_ClearOverlayImage(FSOverlayInfo *info) {
    u8 *image;
    s32 imageSize;
    s32 totalSize;

    imageSize = info->mRamSize;
    totalSize = imageSize + info->mBssSize;
    image = info->mRamAddress;
    IC_InvalidateRange(image, totalSize);
    DC_InvalidateRange(image, totalSize);
    MI_CpuFill8(image + imageSize, 0, totalSize - imageSize);
}

void FS_GetOverlayFileID(FSFileID *fileID, FSOverlayInfo *info) {
    FSFileID id;

    id.mArc = &fsi_arc_rom;
    id.mFileId = info->mFileId;
    *fileID = id;
}

u32 FSi_LoadOverlayInfoCore(FSOverlayInfo *info, u32 selector, u32 index, FSArchive *archive, u8 *base0, u32 size0,
                            u8 *base1, u32 size1) {
    FSFile file;
    FSFileID fileID;
    u32 offset;
    u8 *base;
    u32 size;

    if (selector == 0) {
        size = size0;
        base = base0;
    } else {
        size = size1;
        base = base1;
    }
    offset = index << 5;
    if (offset >= size) {
        return 0;
    }
    FS_InitFile(&file);
    if (FS_OpenFileDirect(&file, archive, (u32) (base + offset), (u32) (base + size), -1) == 0) {
        return 0;
    }
    if (FS_ReadFile(&file, info, 0x20) != 0x20) {
        FS_CloseFile(&file);
        return 0;
    }
    FS_CloseFile(&file);
    info->mTarget = selector;
    FS_GetOverlayFileID(&fileID, info);
    if (FS_OpenFileFast(&file, fileID) == 0) {
        return 0;
    }
    info->mFileOffset = file.mProp.p.mUnk_04;
    info->mFileLength = file.mProp.p.mUnk_08 - file.mProp.p.mUnk_04;
    FS_CloseFile(&file);
    return 1;
}

u32 FS_LoadOverlayInfo(FSOverlayInfo *info, u32 selector, u32 index) {
    FSFile d;
    FSFileID e;
    Unk0206a7a8 *f;
    u32 g;
    CARDRomRegion *h;
    CARDRomRegion *i;

    if (selector == 0) {
        f = &fsi_ovt9;
    } else {
        f = &fsi_ovt7;
    }
    g = f->mUnk_00;
    if (g != 0) {
        if (index << 5 >= f->mUnk_04) {
            return 0;
        }
        MI_CpuCopy8((u8 *) (g + (index << 5)), info, 0x20);
        info->mTarget = selector;
        FS_InitFile(&d);
        FS_GetOverlayFileID(&e, info);
        if (FS_OpenFileFast(&d, e) == 0) {
            return 0;
        }
        info->mFileOffset = d.mProp.p.mUnk_04;
        info->mFileLength = d.mProp.p.mUnk_08 - d.mProp.p.mUnk_04;
        FS_CloseFile(&d);
        return 1;
    }
    h = &((OSSystemWork *) 0x027ffc00)->mRomHeader.mHead.mOverlayTable0;
    i = &((OSSystemWork *) 0x027ffc00)->mRomHeader.mHead.mOverlayTable1;
    return FSi_LoadOverlayInfoCore(info, selector, index, &fsi_arc_rom, h->mOffset, h->mLength, i->mOffset,
                                   i->mLength);
}

u32 FS_LoadOverlayImage(FSOverlayInfo *info) {
    FSFileID fileID;
    FSFile file;
    s32 size;

    FS_InitFile(&file);
    FS_GetOverlayFileID(&fileID, info);
    if (FS_OpenFileFast(&file, fileID) == 0) {
        return 0;
    }
    size = FSi_GetOverlayBinarySize(info);
    FS_ClearOverlayImage(info);
    if (size != FS_ReadFile(&file, info->mRamAddress, size)) {
        FS_CloseFile(&file);
        return 0;
    }
    FS_CloseFile(&file);
    return 1;
}

extern Unk0206ac14 *gGlobalDestructorChain;
extern Unk0206ae18 SDK_OVERLAY_DIGEST_END;

u8 *fsi_digest_key_ptr = gDigestKeyBytes;
u8 gRomArchiveLabel[4] = {'r', 'o', 'm', 0};
u32 fsi_digest_key_len = 0x40;

u32 FSi_CompareDigest(const Unk0206ae18 *expected, const u8 *data, u32 size) {
    u8 d[0x14];
    u8 e[0x40];
    u32 f;
    u32 *g;
    MI_CpuFill8(d, 0, sizeof(d));
    MI_CpuCopy8(fsi_digest_key_ptr, e, fsi_digest_key_len);
    DGT_Hash2CalcHmac(d, data, size, e, fsi_digest_key_len);
    f = 0;
    g = (u32 *) d;
    do {
        if (*g != *((u32 *) ((u8 *) expected + f))) {
            break;
        }
        f = (u32) (f + 4);
        g++;
    } while (f < 0x14);
    return f == 0x14;
}

void FS_StartOverlay(FSOverlayInfo *info) {
    s32 b;
    u32 c;
    void (**d)(void);
    void (**e)(void);

    b = FSi_GetOverlayBinarySize(info);
    if (((OSSystemWork *) 0x027ffc00)->mWmBootBuf.mBootType == 2) {
        c = 0;
        if (info->mCompressedSizeAndFlags.bytes[3] & 2) {
            if (info->mId < (&SDK_OVERLAY_DIGEST_END - OverlaySignatures)) {
                c = FSi_CompareDigest(&OverlaySignatures[info->mId], info->mRamAddress, b);
            }
        }
        if (c == 0) {
            MI_CpuFill8(info->mRamAddress, 0, b);
            HaltWithRegisters();
            return;
        }
    }
    if (info->mCompressedSizeAndFlags.bytes[3] & 1) {
        MIi_UncompressBackward(info->mRamAddress + b);
    }
    DC_FlushRange(info->mRamAddress, info->mRamSize);
    d = info->mSinitInit;
    e = info->mSinitInitEnd;
    for (; d < e; d++) {
        if (*d != 0) {
            (*d)();
        }
    }
}

void FS_EndOverlay(FSOverlayInfo *info) {
    Unk0206ac14 *d;
    Unk0206ac14 *g;
    Unk0206ac14 *h;
    Unk0206ac14 *e;
    Unk0206ac14 *f;
    Unk0206ac14 *c;
    u32 i;
    u32 j;
    OSIntrMode k;
    u32 b;
    while (1) {
        i = (u32) info->mRamAddress;
        j = i + (info->mRamSize + info->mBssSize);
        g = 0;
        h = 0;
        k = OS_DisableInterrupts();
        e = gGlobalDestructorChain;
        d = 0;
        for (f = e; f != 0; f = c) {
            c = f->mUnk_00;
            b = (u32) f->mUnk_04;
            if (f->mUnk_08 == 0 && b >= i && (u32) f->mUnk_04 < j || f->mUnk_08 >= i && f->mUnk_08 < j) {
                if (h != 0) {
                    h->mUnk_00 = f;
                } else {
                    g = f;
                }
                if (e == f) {
                    gGlobalDestructorChain = c;
                    e = c;
                }
                f->mUnk_00 = 0;
                h = f;
                if (d != 0) {
                    d->mUnk_00 = c;
                }
            } else {
                d = f;
            }
        }

        OS_RestoreInterrupts(k);
        if (g == 0) {
            return;
        }
        do {
            f = g->mUnk_00;
            if (g->mUnk_04 != 0) {
                g->mUnk_04(g->mUnk_08);
            }
            g = f;
        } while (f != 0);
    }
}

u32 FS_UnloadOverlayImage(FSOverlayInfo *info) {
    FS_EndOverlay(info);
    return 1;
}

// Loads an overlay and starts it.
u32 FS_LoadOverlay(u32 selector, u32 index) {
    FSOverlayInfo info;

    if (FS_LoadOverlayInfo(&info, selector, index) == 0 || FS_LoadOverlayImage(&info) == 0) {
        return 0;
    }
    FS_StartOverlay(&info);
    return 1;
}

// Ends a loaded overlay.
u32 FS_UnloadOverlay(u32 selector, u32 index) {
    FSOverlayInfo info;

    if (FS_LoadOverlayInfo(&info, selector, index) == 0 || FS_UnloadOverlayImage(&info) == 0) {
        return 0;
    }
    return 1;
}

extern void CARDi_ReadRom(u32 dma, u32 src, u32 dst, u32 len, void (*callback)(void *dma), void *callbackArg,
                          s32 isAsync);

#include "autoload_3/file_system_rom_state.h"
#include "card_backup_identify_and_requests.h"
#include "main/file_loading.h"
extern u8 SDK_OVERLAYTABLE_DIGEST[];

void FS_AttachOverlayTable(u32 selector, u32 data, u32 size) {
    OSIntrMode d;
    u32 e;
    Unk0206a7a8 *f;

    if (data != 0 && selector == 0) {
        e = DGT_SetOverlayTableMode(1);
        if (FSi_CompareDigest((const Unk0206ae18 *)SDK_OVERLAYTABLE_DIGEST, (const u8 *)data, size) == 0) {
            HaltWithRegisters();
        }
        DGT_SetOverlayTableMode(e);
    }
    if (selector == 0) {
        f = &fsi_ovt9;
    } else {
        f = &fsi_ovt7;
    }
    d = OS_DisableInterrupts();
    f->mUnk_00 = data;
    f->mUnk_04 = size;
    OS_RestoreInterrupts(d);
}

void FSi_OnRomReadDone(FSArchive *a) {
    FS_NotifyArchiveAsyncEnd(a, 0);
}

s32 FSi_ReadRomCallback(FSArchive *archive, void *dst, u32 src, u32 len) {
    CARDi_ReadRom(fsi_default_dma_no, src, (u32) dst, len, (void (*)(void *)) FSi_OnRomReadDone, archive, 1);
    return 6;
}

s32 FSi_WriteDummyCallback(FSArchive *archive, const void *src, u32 dst, u32 len) {
    return 1;
}

s32 FSi_RomArchiveProc(FSFile *file, u32 command) {
    switch (command) {
        case 9:
            CARD_LockRom(fsi_card_lock_id);
            return 0;
        case 10:
            CARD_UnlockRom(fsi_card_lock_id);
            return 0;
        case 1:
            return 4;
        default:
            return 8;
    }
}

s32 FSi_ReadDummyCallback(FSArchive *archive, void *dst, u32 src, u32 len) {
    return 1;
}

s32 FSi_EmptyArchiveProc(FSFile *file, u32 command) {
    return 4;
}

static inline const CARDRomRegion *func_0206a820_inline1(void) {
    return (const CARDRomRegion *) 0x027ffe40;
}

static inline const CARDRomRegion *func_0206a820_inline2(void) {
    return (const CARDRomRegion *) 0x027ffe48;
}

void FSi_InitRom(u32 dmaNo) {
    fsi_default_dma_no = dmaNo;
    fsi_card_lock_id = OS_GetLockID();
    fsi_ovt9.mUnk_00 = 0;
    fsi_ovt9.mUnk_04 = 0;
    fsi_ovt7.mUnk_00 = 0;
    fsi_ovt7.mUnk_04 = 0;
    CARD_Init();
    FS_InitArchive(&fsi_arc_rom);
    FS_RegisterArchiveName(&fsi_arc_rom, gRomArchiveLabel, 3);
    if (((OSSystemWork *) 0x027ffc00)->mWmBootBuf.mBootType == 2) {
        fsi_ovt9.mUnk_00 = -1;
        fsi_ovt9.mUnk_04 = 0;
        fsi_ovt7.mUnk_00 = -1;
        fsi_ovt7.mUnk_04 = 0;
        FS_SetArchiveProc(&fsi_arc_rom, FSi_EmptyArchiveProc, -1);
        FS_LoadArchive(&fsi_arc_rom, 0, 0, 0, 0, 0, FSi_ReadDummyCallback, FSi_WriteDummyCallback);
    } else {
        const CARDRomRegion *const v1 = func_0206a820_inline1();
        const CARDRomRegion *const v2 = func_0206a820_inline2();
        FS_SetArchiveProc(&fsi_arc_rom, FSi_RomArchiveProc, 0x602);
        if (v1->mOffset == (void *) -1 || v1->mOffset == 0 || v2->mOffset == (void *) -1 || v2->mOffset == 0) {
            return;
        }
        FS_LoadArchive(&fsi_arc_rom, 0, (u32) v2->mOffset, v2->mLength, (u32) v1->mOffset, v1->mLength,
                       FSi_ReadRomCallback, FSi_WriteDummyCallback);
    }
}

u32 FS_CreateFileFromRom(FSFile *p_file, u32 offset, u32 size) {
    return FS_OpenFileDirect(p_file, &fsi_arc_rom, offset, offset + size, 0xffff);
}

void FS_Init(u32 dmaNo) {
    if (is_init != 0) {
        return;
    }
    is_init = 1;
    FSi_InitRom(dmaNo);
}
