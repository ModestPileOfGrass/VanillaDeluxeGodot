#include "multiboot_task_thread_and_fake_parent.h"
#include "wireless_system_commands.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler_2.h"
#include "wireless_link_control.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/multiboot_task_work.h"
#include "autoload_3/multiboot_file_work.h"
#include "multiboot_beacon_and_game_info.h"
#include "cache_all_ops_and_dma_start.h"
#include "autoload_2/multiboot_scan_default_bytes.h"

extern void _Z17HaltWithRegistersv(void);

u8 *MBi_SetRecvBufferFromParent(MBCommParentBlockHeader *message, u8 *buffer) {
    message->mType = *buffer++;
    switch (message->mType) {
        case 4:
            message->mFid = *buffer++;
            message->mFid |= *buffer++ << 8;
            message->mSeqno = *buffer++;
            message->mSeqno |= *buffer++ << 8;
            break;
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
            break;
        default:
            return 0;
    }
    return buffer;
}

void MBi_WMSetBuffer(Unk0207c1e4 *a) {
    wmWork = a;
    a->mUnk_0c = 0;
    wmWork->mUnk_1a = 0;
    wmWork->mUnk_1e = 0;
    wmWork->mUnk_20 = 0;
    wmWork->mUnk_1c = 0;
    wmWork->mUnk_04 = 0;
    wmWork->mUnk_08 = 0;
    wmWork->mUnk_00 = 0;
}

void MBi_WMSetCallback(void *a) {
    u32 e = OS_DisableInterrupts();

    wmWork->mUnk_00 = a;
    OS_RestoreInterrupts(e);
}

void MBi_WMStartConnect(Unk0207c0d4 *a) {
    s32 r;

    wmWork->mUnk_1a = 0;
    wmWork->mUnk_1c = 0;
    wmWork->mUnk_10 = (a->mUnk_4e + 33) & ~31;
    wmWork->mUnk_12 = ((a->mUnk_4c + 85) & ~31) << 1;
    wmWork->mUnk_14 = a->mUnk_4c;
    wmWork->mUnk_16 = a->mUnk_4e;
    wmWork->mUnk_18 = wmWork->mUnk_14 - 6;
    MBi_SetChildMPMaxSize(wmWork->mUnk_16);
    r = WM_StartConnectEx((void (*)(void *)) MBi_WMStateOutStartConnect, (u16 *) a, NULL, 1, 0);
    if (r == 2) {
        return;
    }
    if (wmWork->mUnk_00 != 0) {
        wmWork->mUnk_00(11, 0);
    }
}

void MBi_WMStateOutStartConnect(Unk0207b298 *a) {
    s32 v;

    if (a->mUnk_02 != 0) {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(11, a);
        }
        return;
    }
    v = a->mUnk_08;
    switch (v) {
    case 1:
    case 2:
        break;
    case 9:
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(10, 0);
        }
        break;
    case 7:
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(6, a);
        }
        break;
    default:
        break;
    case 26:
        break;
    }
}

void MBi_ChildStartMP(Unk0207b6e4 *a, void *b) {
    Unk0207b1ec m;
    Unk0207b1ec n;
    s32 r;
    Unk0207c1e4 *p;

    wmWork->mUnk_04 = a;
    wmWork->mUnk_08 = b;
    r = WM_SetPortCallback(1, (void (*)(void *)) ChildPortCallback, NULL);
    if (r != 0) {
        p = wmWork;
        if (p->mUnk_00 == 0) {
            return;
        }
        m.mUnk_02 = r;
        m.mUnk_00 = 14;
        p->mUnk_00(255, &m);
        return;
    }
    p = wmWork;
    r = WM_StartMPEx((void (*)(void *)) ChildStateOutStartMP, b, p->mUnk_12, (u32) a, p->mUnk_10, 1, 0, 0, 0, 1, 1);
    if (r == 2) {
        return;
    }
    p = wmWork;
    if (p->mUnk_00 == 0) {
        return;
    }
    n.mUnk_02 = r;
    n.mUnk_00 = 14;
    p->mUnk_00(255, &n);
}

void ChildStateOutStartMP(Unk0207b298 *a) {
    Unk0207b1ec m;
    Unk0207b1ec n;
    u16 v = a->mUnk_02;
    u16 w;

    if (v != 0) {
        if (v == 15) {
            return;
        }
        if (v == 9) {
            return;
        }
        if (v == 13) {
            return;
        }
        w = a->mUnk_00;
        if (wmWork->mUnk_00 == 0) {
            return;
        }
        m.mUnk_02 = v;
        m.mUnk_00 = w;
        wmWork->mUnk_00(256, &m);
    } else {
        switch (a->mUnk_04) {
        case 10:
            wmWork->mUnk_1a = 1;
            wmWork->mUnk_20 = 0;
            wmWork->mUnk_1e = 0;
            if (wmWork->mUnk_00 != 0) {
                wmWork->mUnk_00(20, 0);
            }
            if (wmWork->mUnk_00 != 0) {
                wmWork->mUnk_00(25, 0);
            }
            break;
        case 12:
        case 13:
            break;
        case 11:
        default:
            w = a->mUnk_00;
            if (wmWork->mUnk_00 == 0) {
                return;
            }
            n.mUnk_02 = 1;
            n.mUnk_00 = w;
            wmWork->mUnk_00(256, &n);
            break;
        }
    }
}

void MBi_WMDisconnect(void) {
    Unk0207b1ec m;
    s32 r;
    Unk0207c1e4 *p;

    wmWork->mUnk_1c = 1;
    r = WM_EndMP(MBi_WMStateOutEndMP);
    if (r == 2) {
        return;
    }
    wmWork->mUnk_1c = 0;
    p = wmWork;
    if (p->mUnk_00 == 0) {
        return;
    }
    m.mUnk_02 = r;
    m.mUnk_00 = 16;
    p->mUnk_00(255, &m);
}

void MBi_WMStateOutEndMP(WirelessMessage *a) {
    Unk0207b1ec m;

    if (a->mResultCode != 0) {
        u16 v;
        u16 w;

        wmWork->mUnk_1c = 0;
        v = a->mResultCode;
        w = a->mCommand;
        if (wmWork->mUnk_00 == 0) {
            return;
        }
        m.mUnk_00 = w;
        m.mUnk_02 = v;
        wmWork->mUnk_00(256, &m);
    } else {
        wmWork->mUnk_1a = 0;
        MBi_WMStateInDisconnect();
    }
}

void MBi_WMStateInDisconnect(void) {
    Unk0207b1ec m;
    s32 r = WM_Disconnect((void (*)(void *))((void (*)(void *)) MBi_WMStateOutDisconnect), 0);
    Unk0207c1e4 *p;

    if (r == 2) {
        return;
    }
    wmWork->mUnk_1c = 0;
    p = wmWork;
    if (p->mUnk_00 == 0) {
        return;
    }
    m.mUnk_02 = r;
    m.mUnk_00 = 13;
    p->mUnk_00(255, &m);
}

void MBi_WMStateOutDisconnect(WirelessMessage *a) {
    Unk0207b1ec m;
    Unk0207c1e4 *p;
    u16 v;
    u16 w;

    wmWork->mUnk_1c = 0;
    v = a->mResultCode;
    if (v != 0) {
        w = a->mCommand;
        p = wmWork;
        if (p->mUnk_00 == 0) {
            return;
        }
        m.mUnk_02 = v;
        m.mUnk_00 = w;
        p->mUnk_00(256, &m);
    } else {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(15, 0);
        }
    }
}

void MBi_WMReset(void) {
    Unk0207b1ec m;
    s32 r = WM_Reset(MBi_WMStateOutReset);
    Unk0207c1e4 *p;

    if (r == 2) {
        return;
    }
    p = wmWork;
    if (p->mUnk_00 == 0) {
        return;
    }
    m.mUnk_02 = r;
    m.mUnk_00 = 1;
    p->mUnk_00(255, &m);
}

void MBi_WMStateOutReset(WirelessMessage *a) {
    Unk0207b1ec m;
    Unk0207c1e4 *p;
    u16 v = a->mResultCode;

    if (v != 0) {
        u16 w = a->mCommand;
        p = wmWork;
        if (p->mUnk_00 == 0) {
            return;
        }
        m.mUnk_02 = v;
        m.mUnk_00 = w;
        p->mUnk_00(256, &m);
    } else {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(15, 0);
        }
    }
}

s32 IsSendEnabled(void) {
    s32 r = 0;
    s32 t = r;
    Unk0207c1e4 *p = wmWork;

    if (p->mUnk_1a == 1) {
        if (p->mUnk_20 == 0) {
            t = 1;
        }
    }
    if (t != 0 && p->mUnk_1c == 0) {
        r = 1;
    }
    return r;
}

void ChildPortCallback(Unk0207b298 *a) {
    if (a->mUnk_02 != 0) {
        return;
    }
    switch (a->mUnk_04) {
    case 7:
    case 9:
    case 25:
    case 26:
        break;
    case 21:
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(9, a);
        }
        break;
    }
}

s32 MBi_MPSendToParent(s32 a, u16 b, void *c) {
    s32 r;

    DC_FlushRange(c, 4);
    DC_WaitWriteBufferEmpty();
    if (IsSendEnabled() == 0) {
        return 1;
    }
    r = WM_SetMPDataToPortEx((void (*)(void *)) ProcessMpSendToParentMessage, 0, c, (u16) a, b, 1, 3);
    if (r == 2) {
        wmWork->mUnk_20 = 1;
        r = 2;
    }
    return r;
}

void ProcessMpSendToParentMessage(Unk0207b298 *a) {
    wmWork->mUnk_20 = 0;
    if (a->mUnk_02 == 0) {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(8, a);
        }
    } else if (a->mUnk_02 == 9) {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(41, a);
        }
    } else {
        if (wmWork->mUnk_00 != 0) {
            wmWork->mUnk_00(18, a);
        }
    }
    if (wmWork->mUnk_00 != 0) {
        wmWork->mUnk_00(25, 0);
    }
}

void MBi_WMClearCallback(void) {
    WM_SetPortCallback(1, (void (*)(void *)) 0, NULL);
}

void SetupFakeChild(Unk0207b6e4 *workBuffer, void *userRecord) {
    if (mbf_initialize != 0) {
        return;
    }
    mbf_initialize = 1;
    MI_CpuFill8(workBuffer, 0, sizeof(*workBuffer));
    mbf_work = workBuffer;
    workBuffer->mChildState = 0;
    MI_CpuCopy8(userRecord, mbf_work->mUnk_05c4, 22);
    MBi_SetBeaconRecvStatusBuffer(mbf_work->mUnk_05e8);
    MB_InitRecvGameInfoStatus();
    SetScanLockFunctions((void (*)(void *)) MBFi_ScanLock, MBFi_ScanUnlock);
}

void StartFakeChildEnd(void) {
    if (mbf_work->mEndStarted != 0) {
        return;
    }
    mbf_work->mEndStarted = 1;
    switch (mbf_work->mChildState) {
    case 0:
        if (mbf_work->mUnk_5ef8 != 0) {
            mbf_work->mUnk_5ef8 = 0;
            return;
        }
        if (mbf_work->mUnk_5efc != 0) {
            return;
        }
        MBFi_EndComplete();
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 14:
    case 19:
        MBi_WMReset();
        break;
    case 5:
    case 7:
    case 8:
    case 9:
        MBi_WMDisconnect();
        break;
    case 11:
    case 12:
        MBFi_EndComplete();
        break;
    case 10:
        break;
    default:
        _Z17HaltWithRegistersv();
        break;
    }
}

void MBFi_EndComplete(void) {
    mbf_initialize = 0;
    mbf_work->mEndStarted = 0;
    MBi_WMClearCallback();
    MBFi_CommChangeChildState(20, 0);
}

s32 MB_FakeGetWorkSize(void) {
    return 0x5f20;
}

void MB_FakeSetCStateCallback(void *a) {
    u32 e = OS_DisableInterrupts();

    mbf_work->mChildStateCallback = a;
    OS_RestoreInterrupts(e);
}

void MBFi_CommChangeChildState(s32 a, void *b) {
    u32 e = OS_DisableInterrupts();

    mbf_work->mChildState = a;
    OS_RestoreInterrupts(e);
    if (mbf_work->mChildStateCallback != 0) {
        mbf_work->mChildStateCallback(a, b);
    }
}

void StartFakeScan(void *stateHandler, u32 gameGroupId) {
    mbf_work->mScanHandler = stateHandler;
    mbf_work->mGameGroupId = gameGroupId;
    mbf_work->mUnk_0584 = 0;
    mbf_work->mUnk_0580 = &mbf_work->mUnk_04c0;
    mbf_work->mUnk_5ef8 = 1;
    mbf_work->mUnk_5f00 = 0;
    mbf_work->mUnk_05ee = 0;
    MBFi_StateInStartScan();
}

void MBFi_StateInStartScan(void) {
    Unk0207b6e4 *r4 = mbf_work;
    s32 r;

    if (r4->mUnk_5f00 != 0) {
        r4->mUnk_0586 = 0xdc;
    } else {
        u8 *d = r4->mUnk_0588.mUnk_00;

        r4->mUnk_0588.mUnk_00[0] = gScanDefaultBytes.mUnk_00[0];
        d[1] = gScanDefaultBytes.mUnk_00[1];
        d[2] = gScanDefaultBytes.mUnk_00[2];
        d[3] = gScanDefaultBytes.mUnk_00[3];
        d[4] = gScanDefaultBytes.mUnk_00[4];
        d[5] = gScanDefaultBytes.mUnk_00[5];
        mbf_work->mUnk_0586 = 10;
        if (RotateChannel() == 0) {
            MBFi_ScanErrorCallback(30, 0);
            return;
        }
    }
    if (mbf_work->mUnk_0584 == 0) {
        mbf_work->mUnk_0584 = 1;
    }
    r = WM_StartScan((void (*)(void *)) MBFi_StateOutStartScanParent, (ScanParam *) &mbf_work->mUnk_0580);
    if (r != 2) {
        MBFi_ScanErrorCallback(10, r);
    }
}

void MBFi_StateOutStartScanParent(Unk0207b298 *a) {
    if (a->mUnk_02 != 0) {
        MBFi_ScanErrorCallback(10, a->mUnk_02);
        return;
    }
    switch (a->mUnk_08) {
    case 3:
        return;
    case 5:
        if (a->mUnk_3c == mbf_work->mGameGroupId) {
            DC_InvalidateRange(&mbf_work->mUnk_04c0, 0xc0);
            MB_RecvGameInfoBeacon((u32) MBFi_CommBeaconRecvCallback, a->mUnk_12, &mbf_work->mUnk_04c0);
            MB_CountGameInfoLifetime((void (*)(s32, s32, s32)) MBFi_CommBeaconRecvCallback, 1);
        }
    case 4:
        MB_CountGameInfoLifetime((void (*)(s32, s32, s32)) MBFi_CommBeaconRecvCallback, 0);
        if (mbf_work->mUnk_5ef8 != 0) {
            MBFi_StateInStartScan();
        } else {
            MBFi_StateInEndScan();
        }
        break;
    default:
        MBFi_ScanErrorCallback(10, 1);
        break;
    }
}

void MBFi_ScanCallback(s32 a, Unk0207af04 *b, u16 c) {
    Unk0207b238 m;

    if (mbf_work->mScanHandler == 0) {
        return;
    }
    m.mUnk_00 = c;
    if (b != 0) {
        m.mUnk_04 = b;
        m.mUnk_08 = &b->mUnk_4c0;
    } else {
        m.mUnk_04 = 0;
        m.mUnk_08 = 0;
    }
    mbf_work->mScanHandler(a, &m);
}

void MBFi_ScanErrorCallback(u16 a, u16 b) {
    Unk0207b1ec m;

    if (mbf_work->mScanHandler == 0) {
        return;
    }
    m.mUnk_00 = a;
    m.mUnk_02 = b;
    mbf_work->mScanHandler(2, &m);
}

void MBFi_ScanLock(Unk0207b190 *a) {
    Unk0207b6e4 *t;
    u8 *d;

    mbf_work->mUnk_5f00 = 1;
    t = mbf_work;
    t->mUnk_0588.mUnk_00[0] = a->mUnk_00[0];
    d = t->mUnk_0588.mUnk_00;
    d[1] = a->mUnk_00[1];
    d[2] = a->mUnk_00[2];
    d[3] = a->mUnk_00[3];
    d[4] = a->mUnk_00[4];
    d[5] = a->mUnk_00[5];
}

void MBFi_ScanUnlock(void) {
    mbf_work->mUnk_5f00 = 0;
}

void MBFi_CommBeaconRecvCallback(s32 a, Unk0207af04 *b, u16 c) {
    switch (a) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        MBFi_ScanCallback(0, b, c);
        break;
    case 3:
        MBFi_ScanCallback(1, b, c);
        break;
    }
}

s32 RotateChannel(void) {
    u16 m = WM_GetAllowedChannel();

    if (m == 0x8000 || m == 0) {
        return 0;
    }
    mbf_work->mUnk_0584 = mbf_work->mUnk_0584 + 1;
    do {
        mbf_work->mUnk_0584 = mbf_work->mUnk_0584 + 1;
        if (mbf_work->mUnk_0584 > 16) {
            mbf_work->mUnk_0584 = 1;
        }
    } while ((m & (1 << (mbf_work->mUnk_0584 - 1))) == 0);
    return 1;
}

void MB_FakeEndScan(void) {
    mbf_work->mUnk_5ef8 = 0;
    mbf_work->mUnk_5efc = 1;
}

void MBFi_StateInEndScan(void) {
    s32 r = WM_EndScan(MBFi_StateOutEndScan);

    if (r != 2) {
        MBFi_ScanErrorCallback(11, r);
    }
}

void MBFi_StateOutEndScan(WirelessMessage *a) {
    if (a->mResultCode != 0) {
        MBFi_ScanErrorCallback(11, a->mResultCode);
        return;
    }
    mbf_work->mUnk_5efc = 0;
    if (mbf_work->mEndStarted != 0) {
        MBFi_EndComplete();
        return;
    }
    MBFi_ScanCallback(3, 0, 0);
}

s32 MB_FakeEntryToParent(u32 a) {
    Unk0207af04 *p = (Unk0207af04 *) MB_GetGameInfoRecvList(a);

    if (p == 0) {
        return 0;
    }
    mbf_work->mUnk_5f08 = p->mUnk_4b8;
    mbf_work->mUnk_5f0c = p->mUnk_4b5;
    MBi_WMSetBuffer(&mbf_work->mUnk_05a0);
    MBi_WMSetCallback(MBFi_WMCallback);
    MBFi_CommChangeChildState(1, 0);
    MI_CpuCopy8(&p->mUnk_4c0, &mbf_work->mUnk_04c0, sizeof(p->mUnk_4c0));
    MBi_WMStartConnect(&mbf_work->mUnk_04c0);
    return 1;
}

void MBFi_WMCallback(s32 a, Unk0207abfc *b) {
    switch (a) {
        case 11:
            MBFi_CommChangeChildState(3, 0);
            break;

        case 6:
            MBFi_CommChangeChildState(2, b);
            MBi_ChildStartMP(mbf_work, &mbf_work->mUnk_0020);
            break;

        case 10:
            MBFi_CommChangeChildState(4, b);
            break;

        case 25:
            MBFi_CommChildSendData();
            break;

        case 9:
            MBFi_CommChildRecvData((WMPortRecvCallback *) b);
            break;

        case 15:
            if (mbf_work->mChildState == 10) {
                MBFi_CommChangeChildState(11, 0);
            } else {
                MBFi_CommChangeChildState(12, 0);
            }
            if (mbf_work->mEndStarted == 0) {
                return;
            }
            MBFi_EndComplete();
            break;

        case 41:
            break;

        case 255: {
            u16 c;
            u16 rc;
            u16 v = b->mUnk_02;
            if (mbf_work->mChildStateCallback == 0) {
                return;
            }
            switch (v) {
                case 1:

                case 4:

                case 5:

                case 6:

                case 8:

                case 9:
                    rc = 9;
                    break;

                case 15:
                default:
                    rc = 8;
                    break;
            }

            c = rc;
            mbf_work->mChildStateCallback(19, &c);
            break;
        }

        case 256: {
            u16 d;
            u16 rd;
            u16 v = b->mUnk_00;
            if (mbf_work->mChildStateCallback == 0) {
                return;
            }
            switch (v) {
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
                    rd = 9;
                    break;

                case 9:
                default:
                    rd = 8;
                    break;
            }

            d = rd;
            mbf_work->mChildStateCallback(19, &d);
            break;
        }

        case 16:
            break;

        case 24:
            break;
    }
}

void MBFi_CommChildRecvData(WMPortRecvCallback *a) {
    MBCommParentBlockHeader m;

    MBi_SetRecvBufferFromParent(&m, a->mData);
    switch (m.mType) {
    case 1:
        if (mbf_work->mChildState != 2) {
            return;
        }
        MBFi_CommChangeChildState(5, 0);
        break;
    case 2:
        if (mbf_work->mChildState != 5) {
            return;
        }
        MBFi_CommChangeChildState(6, 0);
        break;
    case 6:
        if (mbf_work->mChildState != 5) {
            return;
        }
        MBFi_CommChangeChildState(14, 0);
        break;
    case 3:
        if (mbf_work->mChildState != 5) {
            return;
        }
        MBFi_CommChangeChildState(7, 0);
        break;
    case 4:
        if (mbf_work->mChildState == 7) {
            MBFi_CommChangeChildState(8, 0);
        }
        if (mbf_work->mChildState != 8) {
            return;
        }
        MBFi_CommChangeChildState(9, 0);
        break;
    case 5:
        if (mbf_work->mChildState == 9) {
            MBFi_CommChangeChildState(10, 0);
            return;
        }
        if (mbf_work->mChildState != 10) {
            return;
        }
        MBi_WMDisconnect();
        break;
    case 0:
        break;
    }
}

void MBFi_CommChildSendData(void) {
    Unk0207c474 m;
    u32 t;
    struct {
        u32 mUnk_00;
        u8 mUnk_04[22];
        u16 mUnk_1a;
        u8 mUnk_1c;
    } l;

    switch (mbf_work->mChildState) {
    case 5:
        l.mUnk_00 = mbf_work->mUnk_5f08;
        l.mUnk_1a = 1;
        l.mUnk_1c = mbf_work->mUnk_5f0c;
        MI_CpuCopy8(mbf_work->mUnk_05c4, l.mUnk_04, 22);
        m.mUnk_00 = 7;
        m.mUnk_02 = MBi_SendRequestDataPiece(m.mUnk_03, &l);
        if (MBi_MakeChildSendBuffer(&m, mbf_work->mChildSendBuffer) == 0) {
            return;
        }
        MBi_MPSendToParent(8, 0xffff, mbf_work->mChildSendBuffer);
        break;
    case 7:
        m.mUnk_00 = 8;
        MBi_MakeChildSendBuffer(&m, mbf_work->mChildSendBuffer);
        MBi_MPSendToParent(8, 0xffff, mbf_work->mChildSendBuffer);
        break;
    case 9:
        m.mUnk_00 = 10;
        MBi_MakeChildSendBuffer(&m, mbf_work->mChildSendBuffer);
        MBi_MPSendToParent(8, 0xffff, mbf_work->mChildSendBuffer);
        break;
    case 10:
        m.mUnk_00 = 11;
        MBi_MakeChildSendBuffer(&m, mbf_work->mChildSendBuffer);
        MBi_MPSendToParent(8, 0xffff, mbf_work->mChildSendBuffer);
        break;
    case 8:
        break;
    default:
        m.mUnk_00 = 0;
        MBi_MakeChildSendBuffer(&m, mbf_work->mChildSendBuffer);
        MBi_MPSendToParent(8, 0xffff, mbf_work->mChildSendBuffer);
        break;
    }
}

s32 MB_FakeGetParentGameInfo(u32 a, void *b) {
    u32 e;
    Unk0207af04 *p;

    if (a >= 16) {
        return 0;
    }
    e = OS_DisableInterrupts();
    p = (Unk0207af04 *) MB_GetGameInfoRecvList(a);
    if (p == 0) {
        OS_RestoreInterrupts(e);
        return 0;
    }
    MI_CpuCopy8(p, b, 0x4c0);
    OS_RestoreInterrupts(e);
    return 1;
}

s32 MB_FakeGetParentBssDesc(u32 index, void *destination) {
    u32 e;
    Unk0207af04 *p;

    if (index >= 16) {
        return 0;
    }
    e = OS_DisableInterrupts();
    p = (Unk0207af04 *) MB_GetGameInfoRecvList(index);
    if (p == 0) {
        OS_RestoreInterrupts(e);
        return 0;
    }
    MI_CpuCopy8(&p->mUnk_4c0, destination, sizeof(p->mUnk_4c0));
    OS_RestoreInterrupts(e);
    return 1;
}

void MBi_TaskThread(Unk0207a674 *argument) {
    Unk0207a674Q *q;
    u32 e;
    u32 f;
    u32 g;
    u32 h;
    void (*cb)(Unk0207a674Q *argument);

    while (1) {
        e = OS_DisableInterrupts();
        if (argument->mUnk_c0 == 0) {
            do {
                OS_SetThreadPriority(&argument->mUnk_00, 0);
                OS_SleepThread(NULL);
            } while (argument->mUnk_c0 == 0);
        }
        q = argument->mUnk_c0;
        argument->mUnk_c0 = argument->mUnk_c0->mUnk_00;
        OS_SetThreadPriority(&argument->mUnk_00, q->mUnk_04 >> 1);
        OS_RestoreInterrupts(e);
        if (q->mUnk_08 != 0) {
            q->mUnk_08(q);
        }
        f = OS_DisableInterrupts();
        cb = q->mUnk_0c;
        g = OS_GetThreadPriority(&argument->mUnk_00);
        if (argument->mUnk_c0 == 0) {
            h = 0;
        } else if (g < (argument->mUnk_c0->mUnk_04 >> 1)) {
            h = argument->mUnk_c0->mUnk_04 >> 1;
        } else {
            h = g;
        }
        if (h != g) {
            OS_SetThreadPriority(&argument->mUnk_00, h);
        }
        q->mUnk_00 = 0;
        q->mUnk_04 = q->mUnk_04 & ~1;
        if (cb != 0) {
            cb(q);
        }
        if (q == &argument->mUnk_c4) {
            break;
        }
        OS_RestoreInterrupts(f);
    }
    OS_ExitThread();
}

Unk0207c1e4 *wmWork;
u16 mbf_initialize;
Unk0207b6e4 *mbf_work;
