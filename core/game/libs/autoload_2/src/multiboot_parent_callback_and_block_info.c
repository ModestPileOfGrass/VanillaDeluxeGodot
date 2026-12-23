#include "autoload_3/wireless_buffer_state.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "wireless_link_control.h"
#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "file_archive_access_5.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "file_archive_access_2.h"
#include "file_archive_access_6.h"
#include "multiboot_parent_state_machine.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "multiboot_beacon_and_game_info.h"
#include "multiboot_cache_and_task_info.h"
#include "game_info_block_types.h"

extern Unk02097edc *mbrsp;
#include "main/autoload_callback.h"
#include "autoload_3/multiboot_send_and_receive_state.h"
#include "multiboot_beacon_and_game_info.h"
#include "multiboot_cache_and_task_info.h"
#include "cache_all_ops_and_dma_start.h"

#include "main/halt_with_registers.h"
#include "signed_unsigned_division.h"
#include "autoload_2/multiboot_load_segments.h"

Unk02076718L *mbi_seg_header = gSegmentReadRangeTable;
u8 gSegmentRomArchiveName[4] = {'r', 'o', 'm', 0};

void MBi_CheckSeqNoFixed(s32 entryIndex) {
    if (brecvBuffp->mUnk_05 == mbrsp->mUnk_10[entryIndex].mUnk_4b3) {
        return;
    }
    MB_DeleteRecvGameInfoWithoutBssdesc(entryIndex);
    MBi_LockScanTarget(entryIndex);
    mbrsp->mUnk_10[entryIndex].mUnk_4b3 = brecvBuffp->mUnk_05;
}

void MBi_CheckSeqNoVolat(s32 entryIndex) {
    if (brecvBuffp->mUnk_06 == mbrsp->mUnk_10[entryIndex].mUnk_4b4) {
        return;
    }
    MBi_LockScanTarget(entryIndex);
}

void MBi_InvalidateGameInfoBssID(u8 *a) {
    s32 i;
    u8 *p;
    for (i = 0; i < 16; i++) {
        if (mbrsp->mUnk_00 & (1 << i)) {
            p = mbrsp->mUnk_10[i].mUnk_4c4;
            if (a[0] == p[0] && a[1] == p[1] && a[2] == p[2] && a[3] == p[3] && a[4] == p[4] && a[5] == p[5]) {
                mbrsp->mUnk_10[i].mUnk_58a = 0;
            }
        }
    }
}

void MBi_RecvFixedBeacon(s32 entryIndex) {
    Unk02097edcE *e;
    u8 *p;
    u8 *lim;

    e = &mbrsp->mUnk_10[entryIndex];
    lim = &e->mUnk_358;
    if (e->mUnk_4b3 == brecvBuffp->mUnk_05) {
        if (e->mUnk_580 & (1 << brecvBuffp->mUnk_0a)) {
            return;
        }
    }
    if (brecvBuffp->mUnk_04a == 0) {
        p = e->mUnk_000;
    } else {
        p = e->mUnk_220;
    }
    p = p + brecvBuffp->mUnk_0a * 98;
    if (p + *(u8 *) &brecvBuffp->mUnk_0c > lim) {
        return;
    }
    MIi_CpuCopy16(&brecvBuffp->mUnk_0e, p, *(u8 *) &brecvBuffp->mUnk_0c);
    e->mUnk_4b2 = brecvBuffp->mUnk_04a;
    e->mUnk_580 |= 1 << brecvBuffp->mUnk_0a;
    e->mUnk_584 = (1 << brecvBuffp->mUnk_0b) - 1;
}

void MBi_RecvVolatBeacon(s32 entryIndex) {
    Unk02097edcE *e;
    s32 k;
    s32 i;
    u8 *p;
    e = &mbrsp->mUnk_10[entryIndex];
    if (e->mUnk_4b4 != brecvBuffp->mUnk_06) {
        if ((u8) (e->mUnk_4b4 + 1) == brecvBuffp->mUnk_06) {
            p = e->mUnk_35e[0];
            for (i = 0; i < 15; i++) {
                if (brecvBuffp->mUnk_0e & 2 << i) {
                    MIi_CpuClear16(0, p, 22);
                }
                p += 22;
            }

            e->mUnk_588 &= ~brecvBuffp->mUnk_0e;
            mbrsp->mUnk_04 &= ~(1 << entryIndex);
        } else {
            MIi_CpuClear16(0, e->mUnk_35e, 330);
            e->mUnk_588 = 0;
            mbrsp->mUnk_04 &= ~(1 << entryIndex);
        }
        e->mUnk_4b4 = brecvBuffp->mUnk_06;
    } else if (e->mUnk_588 == brecvBuffp->mUnk_0c.mH) {
        return;
    }
    e->mUnk_358 = brecvBuffp->mUnk_0a;
    e->mUnk_35a = brecvBuffp->mUnk_0c.mH;
    e->mUnk_35c = brecvBuffp->mUnk_0e;
    e->mUnk_588 |= 1;
    for (i = 0; i < 8; i++) {
        e->mUnk_4a8[i] = brecvBuffp->mUnk_68[i];
    }

    for (i = 0; i < (u32) 4; i++) {
        k = brecvBuffp->mUnk_10[i].mUnk_00b;
        if (k != 0) {
            MIi_CpuCopy16(&brecvBuffp->mUnk_10[i], e->mUnk_35e[k - 1], 22);
            e->mUnk_588 |= 1 << k;
        }
    }
}

void MBi_LockScanTarget(s32 a) {
    if (mbrsp->mUnk_06 != 0) {
        return;
    }
    if (sLockFunc != 0) {
        sLockFunc(mbrsp->mUnk_10[a].mUnk_4c4);
    }
    mbrsp->mUnk_0c = 22;
    mbrsp->mUnk_06 = 1 << a;
    mbrsp->mUnk_08 = 801;
}

void MBi_UnlockScanTarget(void) {
    if (mbrsp->mUnk_06 == 0) {
        return;
    }
    if (sUnlockFunc != 0) {
        sUnlockFunc();
    }
    mbrsp->mUnk_0c = 1;
    mbrsp->mUnk_06 = 0;
    mbrsp->mUnk_0a = 0;
}

void MB_DeleteRecvGameInfo(s32 a) {
    mbrsp->mUnk_02 &= ~(1 << a);
    mbrsp->mUnk_04 &= ~(1 << a);
    MIi_CpuClear16(0, &mbrsp->mUnk_10[a], 1424);
}

void MB_DeleteRecvGameInfoWithoutBssdesc(s32 entryIndex) {
    mbrsp->mUnk_02 &= ~(1 << entryIndex);
    mbrsp->mUnk_04 &= ~(1 << entryIndex);
    mbrsp->mUnk_10[entryIndex].mUnk_580 = 0;
    mbrsp->mUnk_10[entryIndex].mUnk_584 = 0;
    mbrsp->mUnk_10[entryIndex].mUnk_588 = 0;
    mbrsp->mUnk_10[entryIndex].mUnk_58c = 0;
    MIi_CpuClear16(0, &mbrsp->mUnk_10[entryIndex], 1216);
}

Unk02097edcE *MB_GetGameInfoRecvList(s32 entryIndex) {
    s32 b;
    b = !(mbrsp->mUnk_02 & 1 << entryIndex);
    if (b) {
        return 0;
    }
    return &mbrsp->mUnk_10[entryIndex];
}

s32 MBi_BlockHeaderEnd(s32 a, u16 b, void *c) {
    DC_FlushRange(c, (a + 31) & ~31);
    DC_WaitWriteBufferEmpty();
    return MBi_SendMP((u32) c, a, b);
}

u16 MBi_calc_cksum(const u16 *data, s32 byteCount) {
    u32 sum;
    s32 n;

    n = byteCount >> 1;
    sum = 0;
    while (n > 0) {
        sum += *data++;
        n--;
    }
    sum = (sum & 0xffff) + (sum >> 16);
    sum = sum + (sum >> 16);
    return sum ^ 0xffff;
}

u32 MB_GetSegmentLength(FSFile *file) {
    Unk02076b84H buf;
    Unk02076b84H *hdr;
    u32 r;
    s32 off;

    hdr = 0;
    r = 0;
    if (file != 0) {
        off = file->mPosition - file->mProp.w.mUnk_04;
        if ((u32) FS_ReadFile(file, &buf, 96) >= 96) {
            hdr = &buf;
        }
        FS_SeekFile(file, off, 0);
    } else {
        hdr = (Unk02076b84H *) HW_PTR(0x027ffe00);
    }
    if (hdr != 0) {
        r = hdr->mUnk_2c + 616 + hdr->mUnk_3c;
        if (r < 65536) {
            r = 65536;
        }
    }
    return r;
}

s32 MB_ReadSegment(FSFile *a, SegmentBuffer *b, u32 c) {
    s32 ok;
    s32 opened;
    u32 rem;
    u8 *p;
    Unk02076718Q *q;
    Unk02076718X *x;
    u32 base;
    s32 off;
    s32 i;
    FSFile file;
    MBiSegmentHeaderInfo r;
    Unk02076718L *l;
    s8 *nm;
    SegmentBuffer *rom;

    ok = 0;
    if (c >= 356) {
        rem = c;
        p = (u8 *) b;
        opened = 0;
        q = 0;
        x = 0;
        p += 352;
        rem -= 352;
        if (a != 0) {
            off = a->mPosition - a->mProp.w.mUnk_04;
            if (FS_ReadFile(a, b, 352) < 352) {
                rem = 0;
            }
            base = b->mUnk_080;
            if (base == 0) {
                base = 0x1000000;
            }
        } else {
            rom = (SegmentBuffer *) HW_PTR(0x027ffe00);
            base = rom->mUnk_080;
            if (base == 0) {
                base = 0x1000000;
            }
            opened = 1;
            FS_InitFile(&file);
            FS_OpenFileDirect(&file, FS_FindArchive(gSegmentRomArchiveName, 3), 0, base + 136, -1);
            a = &file;
            off = a->mPosition - a->mProp.w.mUnk_04;
            MI_CpuCopy8(rom, b, 352);
            b->mUnk_060 |= 0x406000;
        }
        if (rem < 136) {
            rem = 0;
        } else {
            FS_SeekFile(a, off + base, 0);
            FS_ReadFile(a, p, 136);
            p += 136;
            rem -= 136;
        }
        if (rem >= 112) {
            q = (Unk02076718Q *) p;
            MBi_InitCache(p);
            p += 112;
            rem -= 112;
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, 0, 352, (u8 *) b, 3);
            nm = (s8 *) a->mArc;
            i = 0;
            while (i < 3 && nm[i] != 0) {
                i++;
            }
            MI_CpuCopy8(nm, q->mUnk_10, i);
            q->mUnk_14 = i;
        } else {
            rem = 0;
        }
        if (rem < 16) {
            rem = 0;
        } else {
            *(u32 *) p = 0;
            ((Unk02076718X *) p)->mUnk_04 = b->mUnk_020 + (off + a->mProp.w.mUnk_04);
            ((Unk02076718X *) p)->mUnk_08 = b->mUnk_030 + (off + a->mProp.w.mUnk_04);
            x = (Unk02076718X *) p;
            p += 16;
            rem -= 16;
        }
        if (rem >= b->mMainRamRange[1] + b->mSubRamRange[1]) {
            base = a->mProp.w.mUnk_04;
            FS_SeekFile(a, x->mUnk_04 - base, 0);
            FS_ReadFile(a, p, b->mMainRamRange[1]);
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, x->mUnk_04, b->mMainRamRange[1], p, 3);
            p += b->mMainRamRange[1];
            FS_SeekFile(a, x->mUnk_08 - base, 0);
            FS_ReadFile(a, p, b->mSubRamRange[1]);
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, x->mUnk_08, b->mSubRamRange[1], p, 3);
            ok = 1;
        } else if (rem >= 52224) {
            base = a->mProp.w.mUnk_04;
            i = x->mUnk_04;
            FS_SeekFile(a, i - base, 0);
            FS_ReadFile(a, p, 17408);
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, i, 17408, p, 3);
            FS_SeekFile(a, i + 17408 - base, 0);
            FS_ReadFile(a, p + 17408, 17408);
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, i + 17408, 17408, p + 17408, 2);
            FS_SeekFile(a, i + 34816 - base, 0);
            FS_ReadFile(a, p + 34816, 17408);
            MBi_AttachCacheBuffer((struct MBiCacheList *) q, i + 34816, 17408, (p + 34816), 2);
            ok = 1;
        }
        FS_SeekFile(a, off, 0);
        if (opened != 0) {
            FS_CloseFile(&file);
            if (ok != 0) {
                r.mRomSrc = b->mUnk_020;
                r.mMemSrc = (u8 *) (b->mMainRamRange[0] - b->mUnk_020);
                l = mbi_seg_header;
                r.mMemDst = q->mUnk_48 - b->mUnk_020;
                r.mLen = c;
                MBi_ReadSegmentHeader(&r, 16384, 32768, 1);
                for (; ((s32 *) l)[1] != 0; l++) {
                    MBi_ReadSegmentHeader(&r, l->mUnk_00, l->mUnk_00 + l->mUnk_04, 0);
                }
                {
                    u32 v = b->mMainRamRange[0];
                    u32 c = (u32) AutoloadCallback;
                    u8 *z = q->mUnk_48;
                    z += c - v;
                    *(u32 *) z = 0xe12fff1e;
                }
            }
        }
        if (ok != 0) {
            DC_FlushRange(b, c);
        }
    }
    return ok;
}

void MBi_ReadSegmentHeader(MBiSegmentHeaderInfo *segmentHeader, u32 offsetStart, u32 offsetEnd, s32 fillFlag) {
    if (offsetStart < 16384) {
        offsetStart = 16384;
    }
    if (offsetEnd > 32768) {
        offsetEnd = 32768;
    }
    if (offsetStart < segmentHeader->mRomSrc) {
        offsetStart = segmentHeader->mRomSrc;
    }
    if (offsetEnd > segmentHeader->mRomSrc + segmentHeader->mLen) {
        offsetEnd = segmentHeader->mRomSrc + segmentHeader->mLen;
    }
    if (offsetStart >= offsetEnd) {
        return;
    }
    if (fillFlag != 0) {
        MI_CpuFill8(segmentHeader->mMemDst + offsetStart, 0, offsetEnd - offsetStart);
    } else {
        MI_CpuCopy8(segmentHeader->mMemSrc + offsetStart, segmentHeader->mMemDst + offsetStart,
                    offsetEnd - offsetStart);
    }
}

s32 MB_RegisterFile(u8 *rangeTable, SegmentBuffer *source) {
    Unk02074b6cE *e;
    u8 idx;
    u32 intr;
    u8 i;

    idx = 255;
    intr = OS_DisableInterrupts();
    if (MBi_IsStarted() == 0) {
        OS_RestoreInterrupts(intr);
        return 0;
    }
    if (mbc->mEntryCount + 1 > 16) {
        OS_RestoreInterrupts(intr);
        return 0;
    }
    i = 0;
    do {
        if (mbc->mEntries[i].mUnk_5a4.mUnk_14 == rangeTable) {
            OS_RestoreInterrupts(intr);
            return 0;
        }
        if (mbc->mEntries[i].mUnk_5ca == 0) {
            idx = i;
            break;
        }
        i++;
    } while (i < 16);
    if (i == 16) {
        OS_RestoreInterrupts(intr);
        return 0;
    }
    mbc->mEntries[idx].mUnk_5a4.mUnk_14 = rangeTable;
    e = &mbc->mEntries[idx];
    MBi_MakeDownloadFileInfo(e, source);
    MI_CpuCopy8(rangeTable + 28, e->mUnk_0c4, 32);
    if (MBi_MakeBlockInfoTable(&mbc->mEntries[idx].mUnk_5a4, e) == 0) {
        OS_RestoreInterrupts(intr);
        return 0;
    }
    MBi_MakeGameInfo((struct GameInfoEntry *) (mbc->mEntries[idx].mUnk_0e4),
                     (struct MBGameRegistry *) rangeTable, &mbc->mUnk_1300);
    mbc->mEntries[idx].mUnk_599 = idx;
    MB_AddGameInfo((struct GameInfoEntry *) (mbc->mEntries[idx].mUnk_0e4));
    mbc->mEntries[idx].mUnk_597 = gNextSeqNoFixed++;
    mbc->mEntries[idx].mUnk_5c6 = 1;
    mbc->mEntries[idx].mUnk_5a4.mUnk_18 = source;
    mbc->mEntries[idx].mUnk_5cc = &source->mCacheList;
    mbc->mEntries[idx].mUnk_5d0 = source->mCardMapping;
    if (mbc->mEntries[idx].mUnk_5cc->mUnk_30[3].mState != 0) {
        if (MBi_IsTaskAvailable() == 0) {
            MBi_InitTaskInfo(&mbc->mTaskInfo);
            MBi_InitTaskThread((struct Unk02098080 *) mbc->mTaskThreadBuffer, 2048);
        }
    }
    mbc->mEntries[idx].mUnk_5ca = 1;
    mbc->mEntryCount++;
    OS_RestoreInterrupts(intr);
    return 1;
}

void MBi_MakeDownloadFileInfo(Unk02074b6cE *record, SegmentBuffer *source) {
    u32 *t;
    u32 limit;
    MbSegmentInfo *s;
    s32 i;
    u8 *src;

    limit = 0x022c0000;
    record->mUnk_000 = source->mMainEntryAddress;
    src = source->mAuthCode;
    record->mUnk_004 = source->mSubEntryAddress;
    t = MBi_defaultLoadSegList;
    s = record->mUnk_00c;
    for (i = 0; i < 3; i++) {
        MBi_SetSegmentInfo(source, t, s, &limit);
        s++;
        t++;
    }
    MI_CpuCopy8(src, record->mUnk_03c, 136);
}

void MBi_SetSegmentInfo(SegmentBuffer *source, u32 *kindWord, MbSegmentInfo *range, u32 *nextAddress) {
    u32 *q;
    s32 f1;
    s32 f2;
    u32 end;
    u32 x;
    u32 n;

    switch (*kindWord) {
        case 0:
            q = source->mMainRamRange;
            if (q[0] >= 0x02000000 && q[0] < 0x022c0000 && q[0] + q[1] <= 0x022c0000) {
                range->mUnk_08 = q[1];
                range->mUnk_04 = q[0];
                range->mUnk_00 = range->mUnk_04;
                range->mUnk_0c = 0;
                return;
            }
            HaltWithRegisters();
            return;
        case 1:
            q = source->mSubRamRange;
            x = q[0];
            n = q[1];
            f1 = 0;
            f2 = 0;
            end = x + n;
            if (x >= 0x02000000 && x < 0x023fe800) {
                if (end > 0x02300000) {
                    if (end < 0x023fe800 && n <= 0x40000) {
                        f2 = 1;
                    } else {
                        f1 = 1;
                    }
                }
            } else if (x >= 0x037f8000 && x < 0x0380f000) {
                if (end <= 0x0380f000) {
                    f2 = 1;
                } else {
                    f1 = 1;
                }
            } else {
                f1 = 1;
            }
            if (f1 == 1) {
                HaltWithRegisters();
            }
            range->mUnk_08 = q[1];
            range->mUnk_04 = q[0];
            if (f2 == 0) {
                range->mUnk_00 = range->mUnk_04;
            } else {
                range->mUnk_00 = *nextAddress;
                *nextAddress = *nextAddress + range->mUnk_08;
            }
            range->mUnk_0c = 1;
            return;
        case 2:
            range->mUnk_08 = 352;
            range->mUnk_04 = 0x027ffe00;
            range->mUnk_00 = range->mUnk_04;
            range->mUnk_0c = 0;
            return;
    }
}

static inline u32 func_02076094_inline(Unk0209804c *g) {
    return g->mChunkSize;
}

s32 MBi_MakeBlockInfoTable(Unk02074b6cA *a, Unk02074b6cE *b) {
    u16 *h;
    u8 j;
    u32 sum;
    u8 i;
    MbSegmentInfo *s;
    u16 v;
    h = a->mUnk_0c;
    sum = 0;
    if (b == 0) {
        return 0;
    }
    j = 0;
    do {
        a->mUnk_00[j] = sum;
        sum += b->mUnk_00c[j].mUnk_08;
        j++;
    } while (j < 3);
    h[0] = 0;
    i = 0;
    do {
        s = &b->mUnk_00c[i];
        v = h[i] +
            (u16) _u32_div_f((sum = s->mUnk_08) + func_02076094_inline(mbc) - 1, mbc->mChunkSize);
        if (IsAbleToLoad(i, s->mUnk_04, sum) == 0) {
            return 0;
        }
        if (i < 2) {
            h[i + 1] = v;
        } else {
            a->mUnk_12 = v;
        }
        i = i + 1;
        i = (u8) i;
    } while (i < 3);
    return 1;
}

s32 MBi_get_blockinfo(Unk02074b6cO *a, Unk02074b6cA *b, u32 c, Unk02074b6cE *d) {
    s8 i;
    u32 off;
    u32 t;
    MbSegmentInfo *s;

    if (c >= b->mUnk_12) {
        return 0;
    }
    i = 2;
    do {
        if (c >= b->mUnk_0c[i]) {
            break;
        }
        i = i - 1;
    } while (i >= 0);
    if (i < 0) {
        return 0;
    }
    t = c - b->mUnk_0c[i];
    off = t * mbc->mChunkSize;
    s = &d->mUnk_00c[i];
    a->mUnk_04 = s->mUnk_08 - off;
    if (a->mUnk_04 > mbc->mChunkSize) {
        a->mUnk_04 = mbc->mChunkSize;
    }
    a->mUnk_08 = off + b->mUnk_00[i];
    a->mUnk_00 = off + s->mUnk_00;
    a->mUnk_0c = i;
    return 1;
}

s32 MBi_IsAbleToRecv(s32 rangeIndex, u32 address, u32 size) {
    switch (MBi_defaultLoadSegList[rangeIndex]) {
        case 2:
            if (address >= 0x027ffe00 && address + size <= 0x027fff60) {
                return 1;
            }
            break;
        case 0:
            if (address >= 0x02000000 && address + size <= 0x022c0000) {
                return 1;
            }
            break;
        case 1:
            if (address >= 0x022c0000 && address + size <= 0x02300000) {
                return 1;
            }
            if (address >= 0x02000000 && address + size <= 0x02300000) {
                return 1;
            }
            break;
        default:
            return 0;
    }
    return 0;
}

s32 IsAbleToLoad(s32 rangeIndex, u32 address, u32 size) {
    u32 e;

    switch (MBi_defaultLoadSegList[rangeIndex]) {
        case 0:
        case 2:
            return MBi_IsAbleToRecv(rangeIndex, address, size);
        case 1:
            if (address >= 0x02000000 && address < 0x023fe800) {
                e = address + size;
                if (address < 0x02300000) {
                    if (e > 0x02300000) {
                        return 0;
                    }
                }
                if (e <= 0x02300000) {
                    return 1;
                }
                if (e < 0x023fe800) {
                    if (size <= 262144) {
                        return 1;
                    }
                }
                return 0;
            }
            if (address >= 0x037f8000 && address < 0x0380f000) {
                e = address + size;
                if (e <= 0x0380f000) {
                    return 1;
                }
                return 0;
            }
            break;
        default:
            return 0;
    }
    return 0;
}

void MB_CommSetParentStateCallback(void (*a)(s32, s32, s32)) {
    u32 intr;

    intr = OS_DisableInterrupts();
    mbc->mStateCallback = a;
    OS_RestoreInterrupts(intr);
}

u8 *MB_CommGetChildUser(s32 child) {
    u32 intr;

    intr = OS_DisableInterrupts();
    if (mbc != 0) {
        if (IsChildAidValid(child) != 0) {
            MI_CpuCopy8(&mbc->mUnk_1340[child - 1], mbc->mUnk_1772, 22);
            OS_RestoreInterrupts(intr);
            return mbc->mUnk_1772;
        }
    }
    OS_RestoreInterrupts(intr);
    return 0;
}

s32 MB_CommIsBootable(s32 a) {
    if (mbc != 0) {
        if (IsChildAidValid(a) != 0) {
            if (mbc->mChildState[a - 1] == 7) {
                return 1;
            }
        }
    }
    return 0;
}

s32 MB_CommResponseRequest(s32 child, s32 pairIndex) {
    s32 y;
    s32 c;
    u32 intr;

    intr = OS_DisableInterrupts();
    switch (pairIndex) {
        case 0:
            c = 10;
            y = 4;
            break;
        case 1:
            c = 10;
            y = 3;
            break;
        case 2:
            c = 14;
            y = 2;
            break;
        case 3:
            c = 7;
            y = 5;
            break;
        default:
            OS_RestoreInterrupts(intr);
            return 0;
    }
    if (mbc != 0) {
        if (IsChildAidValid(child) != 0) {
            if (c == mbc->mChildState[child - 1]) {
                mbc->mUnk_1754[child - 1] = y;
                OS_RestoreInterrupts(intr);
                return 1;
            }
        }
    }
    OS_RestoreInterrupts(intr);
    return 0;
}

void MBi_CommChangeParentState(s32 child, s32 value, s32 data) {
    if (IsChildAidValid(child) != 0) {
        mbc->mChildState[child - 1] = value;
    }
    MBi_CommChangeParentStateCallbackOnly(child, value, data);
}

s32 MBi_CommChangeParentStateCallbackOnly(s32 a, s32 b, s32 c) {
    if (mbc->mStateCallback != 0) {
        mbc->mStateCallback(a, b, c);
    }
}

void MBi_CommParentCallback(s32 eventCode, WirelessMessage *eventData) {
    s32 i;
    u8 k;
    s32 id;
    s32 id1;
    s8 slot;
    void (*cb)(s32 eventCode, s32 eventData, s32 c);

    switch (eventCode) {
        case 21:
            MBi_CommChangeParentState(0, 1, (s32) eventData);
            break;
        case 0:
            if (eventData->mLength != 0 && eventData->mLength < 16) {
                MBi_CommChangeParentState(eventData->mLength, 2, (s32) eventData);
            }
            break;
        case 1:
            if (eventData->mLength != 0 && eventData->mLength < 16) {
                mbc->mUnk_148a[eventData->mLength - 1] = 0;
                MI_CpuFill8(&mbc->mUnk_14a8[eventData->mLength - 1], 0, 4);
                MI_CpuFill8(&mbc->mUnk_1340[eventData->mLength - 1], 0, 22);
                MBi_ClearParentPieceBuffer(eventData->mLength);
                mbc->mUnk_1754[eventData->mLength - 1] = 0;
                id = eventData->mLength;
                id1 = id - 1;
                slot = mbc->mEntryOfChild[id1];
                if (slot != -1) {
                    k = slot;
                    UNK_ENTRY(k).mUnk_5c6 &= ~(1 << id);
                    UNK_ENTRY(k).mUnk_5c8 |= 1 << id;
                    mbc->mEntryOfChild[id1] = -1;
                    UNK_ENTRY(k).mUnk_5c4 &= ~(1 << id);
                }
                if (mbc->mAssignedChildMask & (1 << eventData->mLength)) {
                    mbc->mAssignedChildCount--;
                    mbc->mAssignedChildMask &= ~(1 << eventData->mLength);
                }
                if (mbc->mChildState[eventData->mLength - 1] == 8) {
                    MBi_CommChangeParentState(eventData->mLength, 9, 0);
                }
                MBi_CommChangeParentState(eventData->mLength, 3, (s32) eventData);
                mbc->mChildState[eventData->mLength - 1] = 0;
            }
            break;
        case 3:
            MBi_CommParentRecvData(eventData);
            break;
        case 25:
            MBi_CommParentSendData();
            break;
        case 28:
            for (k = 0; k < 16; k++) {
                if (mbc->mEntries[k].mUnk_5ca != 0 && mbc->mEntries[k].mUnk_5c8 != 0) {
                    MB_UpdateGameInfoMember((struct GameInfoEntry *) mbc->mEntries[k].mUnk_0e4,
                                            mbc->mUnk_1340, mbc->mEntries[k].mUnk_5c6,
                                            mbc->mEntries[k].mUnk_5c8);
                    mbc->mEntries[k].mUnk_5c8 = 0;
                }
            }
            MB_SendGameInfoBeacon(MBi_GetGgid(), MBi_GetTgid(), MBi_GetAttribute());
            break;
        case 17:
            break;
        case 255:
            switch (eventData->mResultCode) {
                case 1:
                case 4:
                case 5:
                case 6:
                case 8:
                case 9:
                    MBi_CommCallParentError(0, 9);
                    break;
                case 0:
                case 2:
                case 3:
                case 7:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                default:
                    MBi_CommCallParentError(0, 8);
                    break;
            }
            break;
        case 256:
            switch (eventData->mCommand) {
                case 0:
                case 7:
                case 8:
                case 13:
                case 14:
                case 15:
                case 17:
                case 18:
                case 21:
                case 25:
                case 29:
                    MBi_CommCallParentError(0, 9);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 9:
                case 10:
                case 11:
                case 12:
                case 16:
                case 19:
                case 20:
                case 22:
                case 23:
                case 24:
                case 26:
                case 27:
                case 28:
                default:
                    MBi_CommCallParentError(0, 8);
                    break;
            }
            break;
    }
    if (eventCode == 17) {
        cb = mbc->mStateCallback;
        MIi_CpuClearFast(0, mbc, 32000);
        mbc = 0;
        if (cb != 0) {
            cb(0, 12, 0);
        }
    }
}
