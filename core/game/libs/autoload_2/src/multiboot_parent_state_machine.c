#include "multiboot_parent_state_machine.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "dma_copy_fill_wait_5.h"
#include "block_transfer_next_command.h"
#include "block_transfer_replies.h"

#include "autoload_3/multiboot_block_transfer_state.h"
#include "autoload_3/multiboot_send_and_receive_state.h"
#include "packet_receive_hook_call.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "multiboot_parent_state_machine_2.h"
#include "autoload_3/wireless_buffer_state.h"

s32 gLastReplyIndex = 1;
s32 gLastSentChunkIndex = -1;
u32 gLastSentBlockId = -1;
s32 gPrevSentChunkIndex = -1;
u32 gOwnIndex = -1;

s32 MBi_CommParentSendData(void) {
    u16 f[5];
    u16 i;
    Unk0209804c *p;
    s32 r;

    MIi_CpuClear16(0, f, 10);
    p = mbc;
    for (i = 1; i <= 15; i++) {
        switch (p->mChildState[i - 1]) {
        case 2:
            f[0] |= 1 << i;
            break;
        case 5:
            f[1] |= 1 << i;
            break;
        case 4:
            f[2] |= 1 << i;
            break;
        case 8:
            f[3] |= 1 << i;
            break;
        case 11:
            f[4] |= 1 << i;
            break;
        }
    }
    if (f[3] != 0) {
        r = MBi_CommParentSendMsg(5, f[3]);
    } else if (f[0] != 0) {
        r = MBi_CommParentSendMsg(1, f[0]);
    } else if (f[4] != 0) {
        r = MBi_CommParentSendMsg(6, f[4]);
    } else if (f[2] != 0) {
        r = MBi_CommParentSendMsg(2, f[2]);
    } else if (f[1] != 0) {
        r = MBi_CommParentSendDLFileInfo();
    } else {
        r = MBi_CommParentSendBlock();
    }
    if (r != 21) {
        return r;
    }
    return MBi_CommParentSendMsg(0, 0xffff);
}

void MBi_calc_sendblock(u32 a) {
    u16 t;
    u16 s;
    Unk0209804c *e;

    if (!(gNextSendBlockSetMask & (1 << a))) {
        return;
    }
    e = (Unk0209804c *) ((u8 *) mbc + a * 0x5d4);
    if (e->mEntries[0].mUnk_5ca == 0) {
        return;
    }
    if (e->mEntries[0].mUnk_5c4 == 0) {
        return;
    }
    s = e->mEntries[0].mUnk_5c0;
    t = e->mEntries[0].mUnk_5c2;
    if (t <= s) {
        if (s <= t + 2) {
            e->mEntries[0].mUnk_5c0 = s + 1;
            return;
        }
    }
    e->mEntries[0].mUnk_5c0 = t;
}

u32 MBi_calc_nextsendblock(u32 first, u32 second) {
    if (second <= first) {
        second = first;
    }
    return second;
}

u32 IsChildAidValid(u32 a) {
    if (a >= 1 && a <= 15) {
        return 1;
    }
    return 0;
}

s32 MBi_CommCallParentError(u32 aid, u16 errcode) {
    u16 t;

    t = errcode;
    return MBi_CommChangeParentStateCallbackOnly(aid, 13, (s32) (&t));
}

u32 GetRequestId(void) {
    return gRequestId;
}

void AdvanceRequestId(void) {
    gRequestId++;
    if (gRequestId == 0) {
        gRequestId++;
    }
}

void ResetRequestId(void) {
    gRequestId = 0;
}

s16 WBT_GetPeerPacketLength(void) {
    return gReceiveChunkSize;
}

s16 WBT_GetOwnPacketLength(void) {
    return gSendChunkSize;
}

void SetReceiveChunkSize(s32 a) {
    gReceiveChunkSize = a;
}

void SetSendChunkSize(s32 a) {
    gSendChunkSize = a;
}

Unk02072498 *GetBlockTransfer(void) {
    return &gBlockTransfer;
}

Unk02072498E *GetNextRequestAddress(void) {
    return &gBlockTransfer.mUnk_9c;
}

s32 TrySetNextRequest(Unk02072498E *a) {
    u32 s;
    Unk02072498E *p;

    s = OS_DisableInterrupts();
    if (gBlockTransferSetupFlag != 1) {
        OS_RestoreInterrupts(s);
        return 0;
    }
    p = GetNextRequestAddress();
    if (p == 0 || p->mUnk_00 != 0) {
        OS_RestoreInterrupts(s);
        return 0;
    }
    MIi_CpuCopy32(a, &gBlockTransfer.mUnk_9c, 156);
    OS_RestoreInterrupts(s);
    return 1;
}

WBTBlockInfoList *GetBlockListHead(void) {
    return gBlockListHead;
}

void SetBlockListHead(WBTBlockInfoList *a) {
    gBlockListHead = a;
}

WBTBlockInfoList *FindBlockById(u32 a) {
    WBTBlockInfoList *n;

    n = GetBlockListHead();
    while (n != 0) {
        if (n->mUnk_00 == a) {
            return n;
        }
        n = n->mUnk_28;
    }
    return 0;
}

void WBT_SetOwnAid(u32 index) {
    gOwnIndex = index;
}

u32 WBT_GetOwnAid(void) {
    return gOwnIndex;
}

s32 WBT_AidbitmapToAid(s32 mask) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if ((mask >> i) & 1) {
            return i;
        }
    }
    return -1;
}

s32 WBT_CalcPacketbitmapSize(s32 a) {
    s32 s;
    s32 t;
    s32 u;
    s32 q;

    s = WBT_GetPeerPacketLength();
    u = (a % s != 0) ? 1 : 0;
    q = a / s;
    t = q + u;
    return (((t & 31) != 0 ? 1 : 0) + (t >> 5)) * 4;
}

s32 WBT_SetPacketSize(s32 a, s32 b) {
    Unk02072498 *c;

    c = GetBlockTransfer();
    if (c->mUnk_00.mUnk_00 == 4 || c->mUnk_00.mUnk_00 == 6) {
        return 0;
    }
    SetSendChunkSize(a - 14);
    SetReceiveChunkSize(b - 14);
    return 1;
}

s32 WBT_NumOfRegisteredBlock(void) {
    WBTBlockInfoList *n;
    s32 i;

    i = 0;
    n = GetBlockListHead();
    while (n != 0) {
        n = n->mUnk_28;
        i++;
    }
    return i;
}

s32 WBT_RegisterBlock(WBTBlockInfoList *node, u32 blockId, void *userId, void *data, u32 size, u16 permissionBmp) {
    u32 s;
    WBTBlockInfoList *t;

    s = OS_DisableInterrupts();
    if (GetBlockListHead() == 0) {
        SetBlockListHead(node);
    } else {
        t = GetBlockListHead();
        while (t->mUnk_28 != 0) {
            t = t->mUnk_28;
        }
        t->mUnk_28 = node;
    }
    if (data == 0) {
        node->mUnk_32 = 1;
    } else {
        node->mUnk_2c = data;
        node->mUnk_32 = 0;
    }
    node->mUnk_28 = 0;
    node->mUnk_00 = blockId;
    node->mUnk_04 = size;
    node->mUnk_30 = permissionBmp;
    if (userId != 0) {
        MI_CpuCopy8(userId, node->mUnk_08, 32);
    } else {
        MI_CpuFill8(node->mUnk_08, 0, 32);
    }
    OS_RestoreInterrupts(s);
    return 1;
}

WBTBlockInfoList *WBT_UnregisterBlock(u32 blockId) {
    WBTBlockInfoList *p;
    WBTBlockInfoList *n;
    u32 s;

    s = OS_DisableInterrupts();
    n = GetBlockListHead();
    if (n == 0) {
        OS_RestoreInterrupts(s);
        return 0;
    }
    if (n->mUnk_00 == blockId) {
        SetBlockListHead(n->mUnk_28);
        OS_RestoreInterrupts(s);
        return n;
    }
    p = n->mUnk_28;
    while (p != 0) {
        if (p->mUnk_00 == blockId) {
            n->mUnk_28 = p->mUnk_28;
            OS_RestoreInterrupts(s);
            return p;
        }
        n = p;
        p = p->mUnk_28;
    }
    OS_RestoreInterrupts(s);
    return 0;
}

s32 TryRequestBlockCount(s32 targetBitmap, u32 messageHandler) {
    Unk02072498E request;

    request.mUnk_08 = targetBitmap;
    request.mUnk_00 = 2;
    request.mUnk_10.mUnk_w = messageHandler;
    return TrySetNextRequest(&request);
}

s32 TryRequestBlockNode(s32 targetBitmap, s32 blockId, void *bufferTable, u32 messageHandler) {
    Unk02072498E request;

    request.mUnk_14.d.mUnk_14 = blockId;
    request.mUnk_08 = targetBitmap;
    request.mUnk_00 = 6;
    request.mUnk_10.mUnk_w = messageHandler;
    request.mUnk_14.d.mUnk_18 = 40;
    MIi_CpuCopy32(bufferTable, request.mUnk_14.d.mUnk_1c, 64);
    return TrySetNextRequest(&request);
}

s32 TryRequestBlockData(s32 targetBitmap, s32 blockId, void *bufferTable, s32 blockSize, void *bitmapTable,
                        u32 messageHandler) {
    Unk02072498E request;

    request.mUnk_14.d.mUnk_14 = blockId;
    request.mUnk_08 = targetBitmap;
    request.mUnk_00 = 4;
    request.mUnk_10.mUnk_w = messageHandler;
    request.mUnk_14.d.mUnk_18 = blockSize;
    MIi_CpuCopy32(bufferTable, request.mUnk_14.d.mUnk_1c, 64);
    MIi_CpuCopy32(bitmapTable, request.mUnk_14.d.mUnk_5c, 64);
    return TrySetNextRequest(&request);
}

s32 TrySendBytes(u16 targetBitmap, void *bytes, s32 byteCount, u32 messageHandler) {
    Unk02072498E request;

    if (byteCount < 0 || byteCount > 9) {
        return 0;
    }
    request.mUnk_08 = targetBitmap;
    request.mUnk_00 = 10;
    request.mUnk_10.mUnk_w = messageHandler;
    MI_CpuCopy8(bytes, request.mUnk_14.c.mUnk_14, byteCount);
    request.mUnk_14.c.mUnk_1d = byteCount;
    return TrySetNextRequest(&request);
}

s32 CancelRequestForAids(u16 targetBitmap) {
    u32 s;
    s32 i;
    s32 r;
    Unk02072498 *c;
    u16 m;

    r = 0;
    s = OS_DisableInterrupts();
    if (gBlockTransferSetupFlag == 1) {
        c = GetBlockTransfer();
        if (c->mUnk_00.mUnk_00 != 0) {
            for (i = 0; i < 16; i++) {
                m = 1 << i;
                if (targetBitmap & (c->mUnk_00.mUnk_08 & m)) {
                    c->mUnk_00.mUnk_08 &= ~m;
                    r = 1;
                    c->mUnk_00.mUnk_04 = 16;
                    c->mUnk_00.mUnk_0a = m;
                    if (c->mUnk_00.mUnk_10.mUnk_cb != 0) {
                        c->mUnk_00.mUnk_10.mUnk_cb(&c->mUnk_00);
                    }
                }
            }
            c->mUnk_00.mUnk_00 = 0;
        }
    }
    OS_RestoreInterrupts(s);
    return r;
}

s32 BuildParentPacketUnchecked(u8 *a, s32 b) {
    Unk02072498 *c;
    s32 i;
    s32 r;

    c = GetBlockTransfer();
    i = gLastReplyIndex;
    do {
        i++;
        if (i > 15) {
            i = 1;
        }
        r = ReplyToBytesPacket(c, i, a, b);
        if (r != 0) {
            gLastReplyIndex = i;
            return r;
        }
        r = ReplyToBlockCountRequest(c, i, a, b);
        if (r != 0) {
            gLastReplyIndex = i;
            return r;
        }
        r = ReplyToBlockNodeRequest(c, i, a, b);
        if (r != 0) {
            gLastReplyIndex = i;
            return r;
        }
        r = ReplyToNoMissingChunk(c, i, a, b);
        if (r != 0) {
            gLastReplyIndex = i;
            return r;
        }
    } while (i != gLastReplyIndex);
    r = WBTi_CheckRequest(c, a, b);
    if (r != 0) {
        return r;
    }
    r = WBTi_SwitchNextCommand((Unk02072230 *) c, a, b);
    if (r != 0) {
        return r;
    }
    i = gLastReplyIndex;
    do {
        i++;
        if (i > 15) {
            i = 1;
        }
        r = ReplyToBlockDataRequest(c, i, a, b);
        if (r != 0) {
            gLastReplyIndex = i;
            return r;
        }
    } while (i != gLastReplyIndex);
    i = 1;
    do {
        r = ReplyToBlockNodeRequestAlways(c, i, a, b);
        if (r != 0) {
            return r;
        }
        i++;
    } while (i < 16);
    return WriteEmptyPacket(a, 0xfffe, 0);
}

void ReceivePacketFromIndex(s32 a, u8 *b, s32 c) {
    if (c <= 0) {
        return;
    }
    WBT_CallPacketRecvHook(GetBlockTransfer(), a, b, c);
}

void ReceiveParentPacket(u8 *a, s32 b) {
    WBT_CallPacketRecvHook(GetBlockTransfer(), 0, a, b);
}

s32 BuildChildPacketUnchecked(u8 *a, s32 b) {
    Unk02072498 *c;
    s32 r;

    c = GetBlockTransfer();
    r = ReplyToBytesPacket(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = ReplyToBlockCountRequest(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = ReplyToBlockNodeRequest(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = ReplyToNoMissingChunk(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = ReplyToBlockDataRequest(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = ReplyToBlockNodeRequestAlways(c, 0, a, b);
    if (r != 0) {
        return r;
    }
    r = WBTi_CheckRequest(c, a, b);
    if (r != 0) {
        return r;
    }
    r = WBTi_SwitchNextCommand((Unk02072230 *) c, a, b);
    if (r != 0) {
        return r;
    }
    return WriteEmptyPacket(a, 0xffff, 0);
}

void SetupBlockTransferParent(s32 sendPacketSize, s32 receivePacketSize, u32 messageHandler) {
    Unk02072498E request;
    u32 s;
    Unk02072498 *p;
    s32 i;

    s = OS_DisableInterrupts();
    if (gBlockTransferSetupFlag == 1) {
        OS_RestoreInterrupts(s);
        return;
    }
    gBlockTransferSetupFlag = 1;
    WBT_SetOwnAid(0);
    SetBlockListHead(0);
    p = GetBlockTransfer();
    p->mUnk_00.mUnk_00 = 0;
    p->mUnk_00.mUnk_08 = 0;
    p->mUnk_00.mUnk_0a = 0;
    p->mUnk_00.mUnk_10.mUnk_w = 0;
    p->mUnk_138.mUnk_00 = 0;
    p->mUnk_138.mUnk_08 = 0;
    p->mUnk_138.mUnk_0a = 0;
    p->mUnk_138.mUnk_10.mUnk_w = messageHandler;
    for (i = 0; i < 16; i++) {
        p->mUnk_1d4[i].mUnk_03 = 0;
    }
    request.mUnk_00 = 0;
    TrySetNextRequest(&request);
    ResetRequestId();
    SetSendChunkSize(sendPacketSize - 14);
    SetReceiveChunkSize(receivePacketSize - 14);
    OS_RestoreInterrupts(s);
}

void SetupBlockTransferChild(u32 messageHandler) {
    Unk02072498E request;
    u32 s;
    Unk02072498 *p;
    s32 i;
    u8 j;
    s32 b;
    s = OS_DisableInterrupts();
    if (gBlockTransferSetupFlag == 1) {
        OS_RestoreInterrupts(s);
        return;
    }
    gBlockTransferSetupFlag = 1;
    WBT_SetOwnAid(-1);
    SetBlockListHead(0);
    p = GetBlockTransfer();
    p->mUnk_00.mUnk_00 = 0;
    p->mUnk_00.mUnk_08 = 0;
    p->mUnk_00.mUnk_0a = 0;
    p->mUnk_00.mUnk_10.mUnk_w = 0;
    p->mUnk_138.mUnk_00 = 0;
    p->mUnk_138.mUnk_08 = 0;
    p->mUnk_138.mUnk_0a = 0;
    p->mUnk_138.mUnk_10.mUnk_w = messageHandler;
    i = 0;
    b = i;
    i = b;
    if (i < 16) {
        do {
            j = b;
            p->mUnk_1d4[i].mUnk_03 = j;
            i++;
        } while (i < 16);
    }
    request.mUnk_00 = j;
    TrySetNextRequest(&request);
    ResetRequestId();
    SetSendChunkSize(0);
    SetReceiveChunkSize(0);
    OS_RestoreInterrupts(s);
}

void WBT_End(void) {
    Unk02072498E ev;
    u32 s;
    Unk02072498 *p;
    s32 i;
    u8 j;
    s32 a;
    s = OS_DisableInterrupts();
    if (gBlockTransferSetupFlag == 0) {
        OS_RestoreInterrupts(s);
        return;
    }
    gBlockTransferSetupFlag = 0;
    WBT_SetOwnAid(-1);
    SetBlockListHead(0);
    p = GetBlockTransfer();
    p->mUnk_00.mUnk_00 = 0;
    p->mUnk_00.mUnk_08 = 0;
    p->mUnk_00.mUnk_0a = 0;
    p->mUnk_00.mUnk_10.mUnk_w = 0;
    p->mUnk_138.mUnk_00 = 0;
    p->mUnk_138.mUnk_08 = 0;
    p->mUnk_138.mUnk_0a = 0;
    p->mUnk_138.mUnk_10.mUnk_w = 0;
    i = 0;
    a = (u8) i;
    i = a;
    if (i < 16) {
        do {
            j = a;
            p->mUnk_1d4[i].mUnk_03 = j;
            i = i + 1;
        } while (i < 16);
    }
    ev.mUnk_00 = j;
    TrySetNextRequest(&ev);
    ResetRequestId();
    SetSendChunkSize(-1);
    SetReceiveChunkSize(-1);
    OS_RestoreInterrupts(s);
}

u32 WBT_MpParentSendHook(u8 *buffer, s32 bufferSize) {
    u16 r;

    r = 0;
    if (bufferSize > 0 && buffer != 0) {
        r = BuildParentPacketUnchecked(buffer, bufferSize);
    }
    return r;
}

void WBT_MpParentRecvHook(u8 *a, s32 b, s32 c) {
    if (a == 0) {
        return;
    }
    if (b == 0) {
        return;
    }
    if (b == 0xffff) {
        return;
    }
    ReceivePacketFromIndex(c, a, b);
}

u32 WBT_MpChildSendHook(u8 *a, s32 b) {
    if (b <= 0) {
        return;
    }
    if (a == 0) {
        return;
    }
    BuildChildPacketUnchecked(a, b);
}

void WBT_MpChildRecvHook(u8 *a, s32 b) {
    if (a == 0) {
        return;
    }
    if (b == 0) {
        return;
    }
    if (b == 0xffff) {
        return;
    }
    ReceiveParentPacket(a, b);
}

static inline u8 *func_02073b90_inline(const void *a, u8 *b, u32 c) {
    MI_CpuCopy8(a, b, c);
    return b + c;
}

s32 WriteEmptyPacket(u8 *a, s32 b, u8 c) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 1;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    return p - a;
}

s32 WriteBlockCountRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 2;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 2);
    p = func_02073b90_inline(&e, p, 2);
    return p - a;
}

s32 WriteBlockCountReplyPacket(u8 *a, s32 b, u8 c, s16 d, s16 e, s16 f) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 3;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 2);
    p = func_02073b90_inline(&e, p, 2);
    p = func_02073b90_inline(&f, p, 2);
    return p - a;
}

s32 WriteBlockDataRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 4;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    p = func_02073b90_inline(&e, p, 4);
    return p - a;
}

s32 WriteBlockDataPacket(u8 *a, s32 b, u8 c, u32 d, u32 e, const void *f, u32 g) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 5;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    p = func_02073b90_inline(&e, p, 4);
    if (f == 0) {
        MI_CpuFill8(p, 0, g);
    } else {
        MI_CpuCopy8(f, p, g);
    }
    return p + g - a;
}

s32 WriteBlockNodeRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 6;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    p = func_02073b90_inline(&e, p, 4);
    return p - a;
}

s32 WriteBlockNodePacket(u8 *a, s32 b, u8 c, u32 d, u32 e, const void *f, u32 g) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 7;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    p = func_02073b90_inline(&e, p, 4);
    if (f == 0) {
        MI_CpuFill8(p, 0, g);
    } else {
        MI_CpuCopy8(f, p, g);
    }
    return p + g - a;
}

s32 WriteNoMissingChunkPacket(u8 *a, s32 b, u8 c, u32 d) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 8;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    return p - a;
}

s32 WriteNoMissingChunkReplyPacket(u8 *a, s32 b, u8 c, u32 d) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 9;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&d, p, 4);
    return p - a;
}

s32 WriteBytesPacket(u8 *a, s32 b, u8 c, const void *d, u8 e) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 10;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    p = func_02073b90_inline(&e, p, 1);
    p = func_02073b90_inline(d, p, 9);
    return p - a;
}

s32 WriteBytesReplyPacket(u8 *a, s32 b, u8 c) {
    u8 t;
    u16 h;
    u8 *p;

    h = b;
    t = 11;
    p = func_02073b90_inline(&t, a, 1);
    p = func_02073b90_inline(&h, p, 2);
    p = func_02073b90_inline(&c, p, 1);
    return p - a;
}

s32 PickSendChunkIndex(u32 a, s32 b) {
    s32 j;
    WBTBlockInfoList *n;
    s32 s;

    n = GetBlockListHead();
    if (a < 1000) {
        return b;
    }
    while (n != 0) {
        if (n->mUnk_00 == a) {
            if (a == gLastSentBlockId) {
                j = 0;
                while (b == gPrevSentChunkIndex || b == gLastSentChunkIndex) {
                    b++;
                    s = WBT_GetOwnPacketLength();
                    if (b > (n->mUnk_04 + s - 1) / WBT_GetOwnPacketLength() - 1) {
                        b = 0;
                    }
                    j++;
                    if (j > 2) {
                        break;
                    }
                }
            }
            gLastSentBlockId = a;
            gLastSentChunkIndex = gPrevSentChunkIndex;
            gPrevSentChunkIndex = b;
            return b;
        }
        n = n->mUnk_28;
    }
    return -1;
}

u8 *WBTi_GetPacketBuffer(u32 blockIdOrPosition, s32 chunkIndex) {
    WBTBlockInfoList *n;
    u32 i;
    u8 *q;

    n = GetBlockListHead();
    if (blockIdOrPosition < 1000) {
        i = 0;
        while (TRUE) {
            if (n == 0) {
                break;
            }
            if (i == blockIdOrPosition) {
                return (u8 *) n + chunkIndex * WBT_GetOwnPacketLength();
            }
            i++;
            n = n->mUnk_28;
        }
        return 0;
    }
    while (n != 0) {
        if (n->mUnk_00 == blockIdOrPosition) {
            q = n->mUnk_2c;
            return q + chunkIndex * WBT_GetOwnPacketLength();
        }
        n = n->mUnk_28;
    }
    return 0;
}

void WBTi_InitBitmap(Unk02072498B *bitmap, s32 size, u32 *chunkBitmap, u8 *buffer) {
    s32 s;
    s32 t;
    s32 q;

    s = WBT_GetPeerPacketLength();
    bitmap->mUnk_00 = size;
    bitmap->mUnk_08 = 0;
    bitmap->mUnk_0c = 0;
    bitmap->mUnk_10 = 0;
    t = (size % s != 0) ? 1 : 0;
    q = size / s;
    bitmap->mUnk_04 = q + t;
    bitmap->mUnk_14 = chunkBitmap;
    bitmap->mUnk_18 = buffer;
    MI_CpuFill8(chunkBitmap, 0, WBT_CalcPacketbitmapSize(size));
}

s32 IsChunkReceived(Unk02072498B *a, s32 b) {
    u32 *p;
    u32 w;

    p = a->mUnk_14;
    w = p[b >> 5];
    if (w & (1 << (b & 31))) {
        return 1;
    }
    return 0;
}

void MarkChunkReceived(Unk02072498B *a, s32 b) {
    a->mUnk_10 += 1;
    a->mUnk_0c = b;
    a->mUnk_14[b >> 5] |= 1 << (b & 31);
}

s32 WBTi_FindBitmapIndex(Unk02072498B *bitmap) {
    s32 i;
    s32 j;
    s32 k;
    u32 *p;
    s32 n;
    u32 *base;

    i = bitmap->mUnk_0c + 1;
    n = bitmap->mUnk_04;
    if (i >= n) {
        i = 0;
    }
    base = bitmap->mUnk_14;
    p = base + (i >> 5);
    j = i;
    k = i & 31;
    for (;;) {
        if (*p & (1 << k)) {
            i++;
            if (i < n) {
                k++;
                if (k > 31) {
                    k = 0;
                    p++;
                }
            } else {
                i = 0;
                k = 0;
                p = base;
            }
            if (i == j) {
                break;
            }
        } else {
            bitmap->mUnk_08 = i;
            return i;
        }
    }
    return -1;
}

s32 StoreReceivedChunk(Unk02072498B *a, s32 b, void *c) {
    s32 s;
    u8 *d;
    s32 r;
    s = WBT_GetPeerPacketLength();
    d = a->mUnk_18;
    if (b < a->mUnk_04) {
        if (b == a->mUnk_04 - 1) {
            r = a->mUnk_00 % s;
            if (r != 0) {
                MI_CpuCopy8(c, d + b * s, r);
            } else {
                MI_CpuCopy8(c, d + b * s, s);
            }
        } else {
            MI_CpuCopy8(c, d + b * s, s);
        }
    } else {
        return 0;
    }
    return 1;
}

void WBTi_NotifySystemCallback(Unk02072498 *a, s32 b, s32 c, u16 d) {
    Unk02072498E *e;
    Unk02072498S *s;

    s = &a->mUnk_1d4[c];
    e = &a->mUnk_138;
    if (b != 13) {
        if (s->mUnk_02 == s->mUnk_03) {
            return;
        }
    }
    if (b == 8) {
        if (s->mUnk_10 < 1000) {
            return;
        }
    }
    e->mUnk_00 = 12;
    e->mUnk_0a = 1 << c;
    s->mUnk_03 = s->mUnk_02;
    e->mUnk_0d = s->mUnk_02;
    e->mUnk_0e = d;
    switch (b) {
    case 8:
        e->mUnk_14.a.mUnk_14 = s->mUnk_10;
        break;
    case 2:
        e->mUnk_14.b.mUnk_14 = s->mUnk_0a;
        e->mUnk_14.b.mUnk_16 = s->mUnk_06;
        e->mUnk_14.b.mUnk_18 = s->mUnk_04;
        break;
    case 10:
        if (s->mUnk_0d > 9) {
            e->mUnk_14.c.mUnk_1d = 0;
        } else {
            e->mUnk_14.c.mUnk_1d = s->mUnk_0d;
            MI_CpuCopy8(s->mUnk_20, e->mUnk_14.c.mUnk_14, e->mUnk_14.c.mUnk_1d);
        }
        break;
    case 12:
    case 14:
        break;
    }
    e->mUnk_04 = b;
    if (e->mUnk_10.mUnk_cb != 0) {
        e->mUnk_10.mUnk_cb(e);
    }
}

void WBTi_NotifyCompletionCallback(Unk02072498 *transfer, s32 event, s32 entryIndex) {
    Unk02072498S *s;
    u16 m;

    s = &transfer->mUnk_1d4[entryIndex];
    m = 1 << entryIndex;
    transfer->mUnk_00.mUnk_0a = m;
    if (transfer->mUnk_00.mUnk_0c != s->mUnk_02) {
        return;
    }
    transfer->mUnk_00.mUnk_0d = s->mUnk_02;
    if (transfer->mUnk_00.mUnk_08 & m) {
        transfer->mUnk_00.mUnk_08 &= ~m;
        switch (event) {
            case 0:
            case 1:
            case 2:
                break;
            case 3:
                transfer->mUnk_00.mUnk_14.b.mUnk_14 = s->mUnk_0a;
                transfer->mUnk_00.mUnk_14.b.mUnk_16 = s->mUnk_06;
                transfer->mUnk_00.mUnk_14.b.mUnk_18 = s->mUnk_04;
                break;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
                break;
        }
        transfer->mUnk_00.mUnk_04 = event;
        transfer->mUnk_00.mUnk_0e = 0;
        if (transfer->mUnk_00.mUnk_10.mUnk_cb != 0) {
            transfer->mUnk_00.mUnk_10.mUnk_cb(&transfer->mUnk_00);
        }
    }
    if (transfer->mUnk_00.mUnk_08 == 0) {
        transfer->mUnk_00.mUnk_00 = 0;
    }
}
