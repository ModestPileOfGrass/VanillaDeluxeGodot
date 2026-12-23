#include "autoload_3/wireless_buffer_state.h"
#include "multiboot_parent_state_machine_2.h"
#include "file_archive_access_7.h"
#include "file_handle_setup.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "file_archive_access_2.h"
#include "file_archive_access_6.h"
#include "wireless_link_control.h"
#include "multiboot_parent_state_machine_3.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "multiboot_cache_and_task_info.h"
#include "multiboot_parent_callback_and_block_info.h"

#include "autoload_3/multiboot_send_and_receive_state.h"
#include "multiboot_cache_and_task_info.h"
#include "multiboot_parent_state_machine.h"

#include "main/halt_with_registers.h"

u8 prev_fid = 0xff;

void MBi_CommParentRecvData(void *header) {
    u16 i;
    u16 *p;
    for (i = 0; i < 16; i++) {
        if (mbc->mEntries[i].mUnk_5ca != 0) {
            mbc->mEntries[i].mUnk_5c2 = 0;
        }
    }
    gNextSendBlockSetMask = 0;
    for (i = 1; i <= 15; i++) {
        p = (u16 *) WM_ReadMPData(header, i);
        if (p != 0 && *p != 0xffff && *p != 0) {
            MBi_CommParentRecvDataPerChild((u8 *) p, i);
        }
    }
}

s32 MBi_CommParentSendMsg(u32 messageKind, u16 childMask) {
    Unk02074b6cM m;
    m.mUnk_00 = messageKind;
    MBi_MakeParentSendBuffer((MBCommParentBlockHeader *) &m, (u8 *) mbc);
    return MBi_BlockHeaderEnd(6, childMask, mbc);
}

s32 MBi_CommParentSendDLFileInfo(void) {
    u8 cnt[16];
    Unk02074b6cM m;
    u16 i;
    u8 j;
    u8 idx;
    s8 sel;
    u16 mask;
    void *p;

    mask = 0;
    sel = -1;
    MI_CpuFill8(cnt, 0, 16);
    for (i = 1; i <= 15; i++) {
        if (mbc->mChildState[i - 1] == 5) {
            cnt[mbc->mEntryOfChild[i - 1]]++;
        }
    }
    idx = prev_fid;
    for (j = 0; j < 16; j++) {
        idx = (idx + 1) % 16;
        if (mbc->mEntries[idx].mUnk_5ca != 0) {
            if (cnt[idx] != 0) {
                sel = idx;
                break;
            }
        }
    }
    if (sel == -1) {
        return 21;
    }
    prev_fid = sel;
    for (i = 1; i <= 15; i++) {
        if (mbc->mChildState[i - 1] == 5) {
            if (sel == mbc->mEntryOfChild[i - 1]) {
                mask = mask | (1 << i);
            }
        }
    }
    m.mUnk_00 = 3;
    m.mUnk_02 = sel;
    p = MBi_MakeParentSendBuffer((MBCommParentBlockHeader *) &m, (u8 *) mbc);
    if (p != 0) {
        MI_CpuCopy8(&mbc->mEntries[sel], p, 228);
    }
    return MBi_BlockHeaderEnd(234, mask, mbc);
}

void MBi_ReloadCache(Unk02074b6cT *job) {
    FSFile file;
    MBiCacheInfo *slot;
    Unk02074b6cP *q;
    u32 start;
    s32 n;

    q = job->mUnk_14;
    slot = job->mUnk_10;
    FS_InitFile(&file);
    start = slot->mSrc;
    if (FS_OpenFileDirect(&file, FS_FindArchive((const u8 *) &q->mUnk_10, q->mUnk_14), start, start + slot->mLen, -1) !=
        0) {
        n = FS_ReadFile(&file, (void *) slot->mPtr, slot->mLen);
        if (slot->mLen == n) {
            slot->mState = 2;
        }
        FS_CloseFile(&file);
    }
    if (slot->mState != 2) {
        HaltWithRegisters();
    }
}

s32 MBi_CommParentSendBlock(void) {
    Unk02074b6cM m;
    Unk02074b6cO o;
    void *p;
    u32 addr;
    Unk02074b6cP *q;
    Unk02074b6cT *t;
    MBiCacheInfo *best;
    MBiCacheInfo *v1;
    s32 k;
    u8 i;

    if (mbc->mEntryCount == 0) {
        return 21;
    }
    i = 0;
    do {
        mbc->mSendEntryIndex = (mbc->mSendEntryIndex + 1) % 16;
        if (mbc->mEntries[mbc->mSendEntryIndex].mUnk_5ca != 0 &&
            mbc->mEntries[mbc->mSendEntryIndex].mUnk_5c4 != 0) {
            break;
        }
        i++;
    } while (i < 16);
    if (i == 16) {
        return 21;
    }
    MBi_calc_sendblock(mbc->mSendEntryIndex);
    if (MBi_get_blockinfo(&o, &mbc->mEntries[mbc->mSendEntryIndex].mUnk_5a4,
                          mbc->mEntries[mbc->mSendEntryIndex].mUnk_5c0,
                          &mbc->mEntries[mbc->mSendEntryIndex]) == 0) {
        return 21;
    }
    m.mUnk_00 = 4;
    m.mUnk_02 = mbc->mSendEntryIndex;
    m.mUnk_04 = mbc->mEntries[mbc->mSendEntryIndex].mUnk_5c0;
    p = MBi_MakeParentSendBuffer((MBCommParentBlockHeader *) &m, (u8 *) mbc);
    addr = (o.mUnk_08 - UNK_ENTRY(mbc->mSendEntryIndex).mUnk_5a4.mUnk_00[o.mUnk_0c]) +
           UNK_ENTRY(mbc->mSendEntryIndex).mUnk_5d0[o.mUnk_0c];
    q = UNK_ENTRY(mbc->mSendEntryIndex).mUnk_5cc;
    if (MBi_ReadFromCache((MBiCacheList *) q, addr, p, o.mUnk_04) == 0) {
        t = &mbc->mTaskInfo;
        if (MBi_IsTaskBusy((struct Unk0207a414 *) t) == 0) {
            if (q->mUnk_00 != 0) {
                q->mUnk_00 = q->mUnk_00 - 1;
            } else {
                v1 = q->mUnk_30;
                best = 0;
                for (k = 0; k < 4; k++) {
                    if (v1[k].mState == 2) {
                        if (best == 0 || best->mSrc > v1[k].mSrc) {
                            best = &v1[k];
                        }
                    }
                }
                if (best == 0) {
                    HaltWithRegisters();
                }
                q->mUnk_00 = 2;
                best->mState = 1;
                best->mSrc = addr & ~31;
                t->mUnk_10 = best;
                t->mUnk_14 = q;
                MBi_SetTask((struct Unk0207a414 *) t, MBi_ReloadCache, 0, 4);
            }
        }
        return 21;
    }
    return MBi_BlockHeaderEnd(o.mUnk_04 + 6, mbc->mEntries[mbc->mSendEntryIndex].mUnk_5c4,
                              mbc);
}
