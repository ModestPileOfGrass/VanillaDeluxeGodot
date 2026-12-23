#include "block_transfer_next_command.h"
#include "multiboot_parent_state_machine.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "multiboot_parent_state_machine.h"
#include "block_transfer_replies.h"

s32 WBTi_SwitchNextCommand(Unk02072230 *transfer, void *buffer, s32 unused) {
    s32 r;
    s32 i;
    u32 t;
    Unk02072230E *p;
    s32 *q;

    r = 0;
    q = &transfer->mUnk_9c;
    if (transfer->mUnk_00 != 0) {
        return r;
    }
    if (*q == 0) {
        return r;
    }
    AdvanceRequestId();
    t = GetRequestId();
    switch (*q) {
    case 2:
        MIi_CpuCopy32(q, transfer, 0x9c);
        transfer->mUnk_0c = t;
        r = WBT_GetOwnPacketLength();
        r = WriteBlockCountRequestPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, r, WBT_GetPeerPacketLength());
        break;
    case 6:
        MIi_CpuCopy32(q, transfer, 0x9c);
        transfer->mUnk_0c = t;
        p = transfer->mUnk_1f8;
        for (i = 0; i < 16; i++, p++) {
            if ((transfer->mUnk_08 >> i & 1) != 0) {
                WBTi_InitBitmap((Unk02072498B *) p, transfer->mUnk_18, p->mUnk_1c, (u8 *) transfer->mUnk_1c[i]);
            }
        }
        if (*q == 4) {
            r = WriteBlockDataRequestPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, transfer->mUnk_14, 0);
        } else {
            r = WriteBlockNodeRequestPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, transfer->mUnk_14, 0);
        }
        break;
    case 4:
        MIi_CpuCopy32(q, transfer, 0x9c);
        transfer->mUnk_0c = t;
        p = transfer->mUnk_1f8;
        for (i = 0; i < 16; i++, p++) {
            if ((transfer->mUnk_08 >> i & 1) != 0) {
                WBTi_InitBitmap((Unk02072498B *) p, transfer->mUnk_18, transfer->mUnk_5c[i],
                                (u8 *) transfer->mUnk_1c[i]);
            }
        }
        if (*q == 4) {
            r = WriteBlockDataRequestPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, transfer->mUnk_14, 0);
        } else {
            r = WriteBlockNodeRequestPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, transfer->mUnk_14, 0);
        }
        break;
    case 10:
        MIi_CpuCopy32(q, transfer, 0x9c);
        transfer->mUnk_0c = t;
        r = WriteBytesPacket(buffer, transfer->mUnk_08, transfer->mUnk_0c, &transfer->mUnk_14,
                             transfer->mUnk_1c_b.mUnk_1d);
        break;
    }
    *q = 0;
    return r;
}
