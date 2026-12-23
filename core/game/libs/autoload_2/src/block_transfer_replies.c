#include "block_transfer_replies.h"
#include "multiboot_parent_state_machine.h"

s32 ReplyToBlockCountRequest(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    u16 m;
    s32 r;
    u8 e;
    u8 f;
    r = 0;
    f = a->mUnk_1d4[b].mUnk_00;
    r = r;
    m = 1 << b;
    e = f;
    if (e == 2) {
        Unk02072498S *s = &a->mUnk_1d4[b];
        if (s->mUnk_01 == 2) {
            r = WriteBlockCountReplyPacket(c, m, s->mUnk_02, WBT_NumOfRegisteredBlock(), WBT_GetOwnPacketLength(),
                                           WBT_GetPeerPacketLength());
            s->mUnk_00 = 1;
        }
    }
    return r;
}

s32 ReplyToNoMissingChunk(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    Unk02072498S *s;
    u16 m;
    s32 r;

    s = &a->mUnk_1d4[b];
    m = 1 << b;
    r = 0;
    if (s->mUnk_00 == 2) {
        if (s->mUnk_01 == 8) {
        r = WriteNoMissingChunkReplyPacket(c, m, s->mUnk_02, s->mUnk_10);
        s->mUnk_00 = 1;
        }
    }
    return r;
}

s32 ReplyToBytesPacket(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    Unk02072498S *s;
    u16 m;
    s32 r;

    s = &a->mUnk_1d4[b];
    m = 1 << b;
    r = 0;
    if (s->mUnk_00 == 2) {
        if (s->mUnk_01 == 10) {
        r = WriteBytesReplyPacket(c, m, s->mUnk_02);
        s->mUnk_00 = 1;
        }
    }
    return r;
}

s32 ReplyToBlockDataRequest(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    s32 r;
    Unk02072498E *e;
    Unk02072498S *s;
    WBTBlockInfoList *n;
    u8 *p;
    s32 i;
    s32 m;

    e = &a->mUnk_138;
    s = &a->mUnk_1d4[b];
    r = 0;
    if (s->mUnk_00 == 2) {
        if (WBT_GetOwnAid() == 0) {
            m = 0xfffe;
        } else {
            m = 1;
        }
        if (s->mUnk_01 == 4) {
            n = FindBlockById(s->mUnk_10);
            if (n != 0) {
                i = PickSendChunkIndex(s->mUnk_10, s->mUnk_14);
                if (i != -1) {
                    if (n->mUnk_32 == 0) {
                        p = WBTi_GetPacketBuffer(s->mUnk_10, i);
                        r = WriteBlockDataPacket(c, m, s->mUnk_02, s->mUnk_10, i, p, WBT_GetOwnPacketLength());
                    } else if (n->mUnk_32 == 1) {
                        e->mUnk_14.a.mUnk_14 = s->mUnk_10;
                        e->mUnk_14.a.mUnk_18 = i;
                        e->mUnk_14.a.mUnk_20 = WBT_GetOwnPacketLength();
                        e->mUnk_14.a.mUnk_1c = 0;
                        WBTi_NotifySystemCallback(a, 13, b, 0);
                        if (e->mUnk_14.a.mUnk_1c != 0) {
                            r = WriteBlockDataPacket(c, m, s->mUnk_02, e->mUnk_14.a.mUnk_14, e->mUnk_14.a.mUnk_18,
                                             e->mUnk_14.a.mUnk_1c, e->mUnk_14.a.mUnk_20);
                        }
                    }
                }
            }
            s->mUnk_00 = 1;
        }
    }
    return r;
}

s32 ReplyToBlockNodeRequest(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    s32 r;
    s32 m;
    u8 *p;
    Unk02072498S *s;

    s = &a->mUnk_1d4[b];
    r = 0;
    if (s->mUnk_00 == 2) {
        if (WBT_GetOwnAid() == 0) {
            m = 0xffff;
        } else {
            m = 1;
        }
        if (s->mUnk_01 == 6) {
            p = WBTi_GetPacketBuffer(s->mUnk_10, s->mUnk_14);
            if (p != 0) {
                r = WriteBlockNodePacket(c, m, s->mUnk_02, s->mUnk_10, s->mUnk_14, p, WBT_GetOwnPacketLength());
                s->mUnk_00 = 1;
            }
        }
    }
    return r;
}

s32 ReplyToBlockNodeRequestAlways(Unk02072498 *a, s32 b, u8 *c, s32 d) {
    s32 r;
    s32 m;
    u8 *p;
    Unk02072498S *s;

    s = &a->mUnk_1d4[b];
    r = 0;
    if (s->mUnk_00 == 2) {
        if (WBT_GetOwnAid() == 0) {
            m = 0xffff;
        } else {
            m = 1;
        }
        if (s->mUnk_01 == 6) {
            p = WBTi_GetPacketBuffer(s->mUnk_10, s->mUnk_14);
            r = WriteBlockNodePacket(c, m, s->mUnk_02, s->mUnk_10, s->mUnk_14, p, WBT_GetOwnPacketLength());
            s->mUnk_00 = 1;
        }
    }
    return r;
}

s32 WBTi_CheckRequest(Unk02072498 *transfer, u8 *buffer, s32 bufferSize) {
    s32 i;
    Unk02072498B *q;
    s32 t;
    s32 r;
    u16 d;
    r = 0;
    switch (transfer->mUnk_00.mUnk_00) {
        case 2:
            return WriteBlockCountRequestPacket(buffer, transfer->mUnk_00.mUnk_08, transfer->mUnk_00.mUnk_0c,
                                                WBT_GetOwnPacketLength(), WBT_GetPeerPacketLength());

        case 4:

        case 6:
            for (i = r; i < 16; i++) {
                q = &transfer->mUnk_1d4[i].mUnk_24;
                if (transfer->mUnk_00.mUnk_08 & (u16) (1 << i)) {
                    t = WBTi_FindBitmapIndex(q);
                    d = transfer->mUnk_00.mUnk_08;
                    if (t == -1) {
                        r = WriteNoMissingChunkPacket(buffer, (u16) (1 << i), transfer->mUnk_00.mUnk_0c,
                                                      transfer->mUnk_00.mUnk_14.a.mUnk_14);
                    } else {
                        d = transfer->mUnk_00.mUnk_08;
                        if (transfer->mUnk_00.mUnk_00 == 4) {
                            r = WriteBlockDataRequestPacket(buffer, d, transfer->mUnk_00.mUnk_0c,
                                                            transfer->mUnk_00.mUnk_14.a.mUnk_14, t);
                        } else {
                            r = WriteBlockNodeRequestPacket(buffer, d, transfer->mUnk_00.mUnk_0c,
                                                            transfer->mUnk_00.mUnk_14.a.mUnk_14, t);
                        }
                    }
                    if (r != 0) {
                        return r;
                    }
                }
            }

            break;

        case 10:
            return WriteBytesPacket(buffer, transfer->mUnk_00.mUnk_08, transfer->mUnk_00.mUnk_0c,
                                    transfer->mUnk_00.mUnk_14.c.mUnk_14, transfer->mUnk_00.mUnk_14.c.mUnk_1d);
    }

    return r;
}
