#include "packet_receive_hook_call.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "block_transfer_replies.h"
#include "multiboot_parent_state_machine.h"

s32 WBT_CallPacketRecvHook(Unk02072498 *transfer, s32 entryIndex, u8 *cursor, s32 packetSize) {
    s32 n;
    s32 p;
    Unk02072498S *s;
    Unk02072498B *q;
    s32 t;
    u16 w;
    u8 i;

    s = &transfer->mUnk_1d4[entryIndex];
    q = &transfer->mUnk_1d4[entryIndex].mUnk_24;
    s->mUnk_00 = 1;
    n = 0;
    p = 1;
    if (packetSize == 0) {
        return 0;
    }
    while (n < packetSize) {
        switch (p) {
        case 1:
            MI_CpuCopy8(cursor, &s->mUnk_01, 1);
            cursor += 1;
            n += 1;
            p = 2;
            break;
        case 2:
            MI_CpuCopy8(cursor, s->mUnk_08, 2);
            cursor += 2;
            n += 2;
            w = ((u16 *) s)[4];
            if (WBT_GetOwnAid() == -1) {
                t = 0;
            } else if (w & (1 << WBT_GetOwnAid())) {
                t = 1;
            } else {
                t = 0;
            }
            if (t == 0) {
                return n;
            }
            p = 3;
            break;
        case 3:
            MI_CpuCopy8(cursor, &s->mUnk_02, 1);
            cursor += 1;
            n += 1;
            i = s->mUnk_01;
            switch (i) {
            case 1:
                return n;
            case 2:
                p = 5;
                break;
            case 3:
                p = 4;
                break;
            case 11:
                if (transfer->mUnk_00.mUnk_00 == 10) {
                    WBTi_NotifyCompletionCallback(transfer, i, entryIndex);
                }
                return n;
            case 10:
                p = 10;
                break;
            default:
                p = 7;
                break;
            }
            break;
        case 10:
            MI_CpuCopy8(cursor, &s->mUnk_0d, 1);
            cursor += 1;
            n += 1;
            p = 9;
            break;
        case 9:
            s->mUnk_20 = cursor;
            WBTi_NotifySystemCallback(transfer, s->mUnk_01, entryIndex, 0);
            s->mUnk_00 = 2;
            return n + 9;
        case 4:
            MI_CpuCopy8(cursor, &s->mUnk_0a, 2);
            cursor += 2;
            n += 2;
            if (s->mUnk_01 == 3) {
                p = 5;
            }
            break;
        case 5:
            MI_CpuCopy8(cursor, &s->mUnk_06, 2);
            MI_CpuCopy8(cursor + 2, &s->mUnk_04, 2);
            if (WBT_GetOwnAid() != 0) {
                SetSendChunkSize(s->mUnk_04);
                SetReceiveChunkSize(s->mUnk_06);
            }
            i = s->mUnk_01;
            switch (i) {
            case 2:
                WBTi_NotifySystemCallback(transfer, i, entryIndex, 0);
                s->mUnk_00 = 2;
                return n + 4;
            case 3:
                if (transfer->mUnk_00.mUnk_00 == 2) {
                    WBTi_NotifyCompletionCallback(transfer, i, entryIndex);
                }
                return n + 4;
            default:
                WBTi_NotifySystemCallback(transfer, 15, entryIndex, 3);
                return n + 4;
            }
        case 7:
            MI_CpuCopy8(cursor, &s->mUnk_10, 4);
            cursor += 4;
            n += 4;
            i = s->mUnk_01;
            switch (i) {
            case 8:
                WBTi_NotifySystemCallback(transfer, i, entryIndex, 0);
                s->mUnk_00 = 2;
                return n;
            case 9:
                if (transfer->mUnk_00.mUnk_00 == 4) {
                    if (transfer->mUnk_00.mUnk_14.a.mUnk_14 == s->mUnk_10) {
                        WBTi_NotifyCompletionCallback(transfer, 5, entryIndex);
                    }
                } else if (transfer->mUnk_00.mUnk_00 == 6) {
                    if (transfer->mUnk_00.mUnk_14.a.mUnk_14 == s->mUnk_10) {
                        WBTi_NotifyCompletionCallback(transfer, 7, entryIndex);
                    }
                }
                return n;
            case 4:
            case 5:
            case 6:
            case 7:
                p = 8;
                break;
            default:
                WBTi_NotifySystemCallback(transfer, 15, entryIndex, 3);
                break;
            }
            break;
        case 8:
            MI_CpuCopy8(cursor, &s->mUnk_14, 4);
            cursor += 4;
            n += 4;
            switch (s->mUnk_01) {
            case 4:
            case 6:
                s->mUnk_00 = 2;
                return n;
            case 5:
            case 7:
                s->mUnk_20 = cursor;
                if (transfer->mUnk_00.mUnk_00 == 4 || transfer->mUnk_00.mUnk_00 == 6) {
                    if (s->mUnk_10 == transfer->mUnk_00.mUnk_14.a.mUnk_14) {
                        if (transfer->mUnk_00.mUnk_08 & (u16) (1 << entryIndex)) {
                            if (IsChunkReceived(q, s->mUnk_14) == 0) {
                                if (StoreReceivedChunk(q, s->mUnk_14, s->mUnk_20) == 1) {
                                    MarkChunkReceived(q, s->mUnk_14);
                                } else {
                                    WBTi_NotifySystemCallback(transfer, 15, entryIndex, 6);
                                }
                            }
                        }
                    }
                }
                return n;
            default:
                WBTi_NotifySystemCallback(transfer, 15, entryIndex, 3);
                break;
            }
            break;
        default:
            WBTi_NotifySystemCallback(transfer, 15, entryIndex, 4);
            break;
        }
    }
    WBTi_NotifySystemCallback(transfer, 15, entryIndex, 5);
    return n;
}
