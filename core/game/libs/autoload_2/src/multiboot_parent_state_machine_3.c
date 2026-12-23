#include "autoload_3/wireless_buffer_state.h"
#include "multiboot_parent_state_machine_3.h"
#include "multiboot_parent_state_machine.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "multiboot_parent_callback_and_block_info.h"

#include "autoload_3/multiboot_send_and_receive_state.h"

void MBi_CommParentRecvDataPerChild(u8 *childData, u32 child) {
    Unk02075178 c;
    s32 f;
    s32 e;
    u8 *d;
    u8 g;
    u8 h;
    u8 i;
    u16 j;
    Unk02074b6cP *l;

    if (child == 0) {
        return;
    }
    if (child > 15) {
        return;
    }
    d = MBi_SetRecvBufferFromChild(childData + 10, (Unk0207c474 *) &c, child);
    e = child - 1;
    f = mbc->mChildState[e];
    g = c.mUnk_00;
    switch (g) {
    case 7:
        if (f == 2) {
            if (d == 0) {
                return;
            }
            MI_CpuCopy8(d, &c.mUnk_14, 29);
            mbc->mUnk_14a8[child - 1] = c.mUnk_14;
            mbc->mUnk_148a[child - 1] = c.mUnk_2e;
            MI_CpuCopy8(c.mUnk_18, &mbc->mUnk_1340[child - 1], 22);
            mbc->mUnk_1340[child - 1].mUnk_0_4 = child;
            MBi_CommChangeParentState(child, 10, (s32) c.mUnk_18);
        }
        if (f != 10) {
            return;
        }
        g = d[28];
        h = 0;
        if (g >= 16 || mbc->mEntries[g].mUnk_5ca == 0 ||
            mbc->mUnk_14a8[e] !=
                (l = (Unk02074b6cP *) mbc->mEntries[g].mUnk_5a4.mUnk_14)->mUnk_14) {
            mbc->mUnk_1754[e] = 4;
        } else {
            j = mbc->mEntries[g].mUnk_5c6;
            i = h;
            do {
                if ((1 << i) & j) {
                    h++;
                }
                i++;
            } while (i < 16);
            if (h >= l->mUnk_18) {
                mbc->mUnk_1754[e] = 0;
                MBi_CommChangeParentState(child, 11, 0);
                return;
            }
        }
        switch (mbc->mUnk_1754[e]) {
        case 3: {
            u32 m = 1 << child;
            if (mbc->mAssignedChildMask & m) {
                return;
            }
            mbc->mAssignedChildCount++;
            mbc->mAssignedChildMask |= m;
            mbc->mEntryOfChild[child - 1] = g;
            UNK_ENTRY(g).mUnk_5c6 |= m;
            UNK_ENTRY(g).mUnk_5c8 |= m;
            mbc->mUnk_1754[child - 1] = 0;
            MBi_CommChangeParentState(child, 5, 0);
            break;
        }
        case 4:
            mbc->mUnk_1754[e] = 0;
            MBi_CommChangeParentState(child, 4, 0);
            break;
        }
        break;
    case 8:
        if (f == 5) {
            MBi_CommChangeParentState(child, 14, 0);
            return;
        }
        if (f != 14) {
            return;
        }
        if (mbc->mUnk_1754[e] != 2) {
            return;
        }
        g = mbc->mEntryOfChild[e];
        UNK_ENTRY(g).mUnk_5c4 |= 1 << child;
        UNK_ENTRY(g).mUnk_5c0 = 0;
        mbc->mUnk_1754[e] = 0;
        MBi_CommChangeParentState(child, 6, 0);
        break;
    case 9:
        if (f != 6) {
            return;
        }
        g = mbc->mEntryOfChild[e];
        if (g == 0xff) {
            return;
        }
        UNK_ENTRY(g).mUnk_5c2 = MBi_calc_nextsendblock(UNK_ENTRY(g).mUnk_5c2, c.mUnk_02);
        gNextSendBlockSetMask |= 1 << g;
        break;
    case 10:
        if (f == 6) {
            g = mbc->mEntryOfChild[e];
            if (g == 0xff) {
                return;
            }
            UNK_ENTRY(g).mUnk_5c4 &= ~(1 << child);
            MBi_CommChangeParentState(child, 7, 0);
            return;
        }
        if (f != 7) {
            return;
        }
        if (mbc->mUnk_1754[e] != 5) {
            return;
        }
        mbc->mUnk_1754[e] = 0;
        MBi_CommChangeParentState(child, 8, 0);
        break;
    case 11:
        break;
    }
}
