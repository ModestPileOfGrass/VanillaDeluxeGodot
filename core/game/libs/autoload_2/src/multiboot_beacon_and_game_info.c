#include "multiboot_beacon_and_game_info.h"
#include "multiboot_communication.h"
#include "cpu_copy_clear_16.h"
#include "reset_interrupts_halt_5.h"
#include "dma_copy_fill_wait_5.h"
#include "wireless_system_commands.h"
#include "wireless_link_control.h"
#include "file_handle_setup.h"
#include "file_archive_access_7.h"
#include "arm_fifo_messaging.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "file_archive_access_6.h"
#include "wireless_init_and_command_send.h"
#include "multiboot_cache_and_task_info.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "game_info_block_types.h"

extern Unk02077340G *mbrsp;
#include "autoload_3/multiboot_send_and_receive_state.h"
extern Unk02098048 *p_mbi_param;
#include "autoload_3/wireless_buffer_state.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "multiboot_communication_2.h"

extern s32 WM_SetGameInfo(void (*callback)(void *), void *userGameInfo, u32 userGameInfoSize, u32 ggid, u16 tgid,
                          u8 attr);
#include "main/halt_with_registers.h"

u32 MBi_GetBeaconPeriodDispersion(void) {
    u8 a[6];
    u32 b;
    s32 i;

    OS_GetMacAddress(a);
    i = 0;
    b = 0;
    for (; i < 6; i++) {
        b += a[i];
    }
    b = (b + SYSTEM_WORK_PTR->mVblankCount) * 7;
    return b % 20;
}

s32 MB_Init(u32 buffer, MBUserInfo *user, u32 ggid, u32 tgid, u32 dmaNo) {
    Unk02098048 *f;
    Unk0209804c *g;
    u32 h;
    s32 i;
    u16 *k;
    u16 *m;
    if (mbc != 0 && mbc->mUnk_1316 != 0) {
        return 2;
    }
    f = (Unk02098048 *) (buffer + 31 & ~31);
    g = (Unk0209804c *) ((u32) f + 0x1e1f & ~31);
    if (tgid == 0x10000) {
        tgid = WM_GetNextTgid();
    }
    h = OS_DisableInterrupts();
    gDmaNo = dmaNo;
    p_mbi_param = f;
    mbc = g;
    MIi_CpuClear32(0, f, 0x1e00);
    MIi_CpuClear16(0, g, 0x1340);
    m = f->mUnk_530;
    for (i = 0; i < user->mNameLength; i++) {
        *(m++) = user->mName[i];
    }

    k = f->mGameName;
    for (i = 0; i < 16; i++) {
        if (*gMultibootGameNameCursor == 0) {
            break;
        }
        *(k++) = *(gMultibootGameNameCursor++);
    }

    MI_CpuCopy8(user, &g->mUnk_1300, 22);
    if (user->mNameLength < 10) {
        g->mUnk_1300.mName[user->mNameLength] = 0;
    }
    f->mSendDataSize = 0x100;
    f->mReceiveDataSize = 8;
    f->mUnk_518 = 0;
    f->mUnk_51a = 0;
    f->mUnk_52c = 1;
    f->mUnk_504 = g->mUnk_0400;
    f->mParentParameter.mEntryFlag = 0;
    f->mParentParameter.mMultiBootFlag = 0;
    f->mParentParameter.mCsFlag = 1;
    f->mParentParameter.mKsFlag = 0;
    f->mParentParameter.mGgid = ggid;
    f->mParentParameter.mTgid = tgid;
    f->mParentParameter.mBeaconPeriod = MBi_GetBeaconPeriodDispersion() + 200;
    f->mParentParameter.mMaxEntry = 15;
    f->mUnk_50c = 0;
    f->mUnk_50d = 0;
    g->mUnk_1316 = 1;
    g->mUnk_131c = 0;
    OS_RestoreInterrupts(h);
    return 0;
}

u32 MBi_IsCommSizeValid(u32 sendDataSize, u32 receiveDataSize, u32 maxChildren) {
    if (sendDataSize > 0x1fe || sendDataSize < 0xe4) {
        return 0;
    }
    if (receiveDataSize > 16 || receiveDataSize < 8) {
        return 0;
    }
    return (s32) (0x14a + (sendDataSize + 38) * 4 + maxChildren * (((receiveDataSize + 32) << 2) + 0x70)) < 0x15e0;
}

u32 MB_SetParentCommParam(s32 sendDataSize, s32 maxChildren) {
    u32 c;

    c = OS_DisableInterrupts();
    if (p_mbi_param->mUnk_50d != 0) {
        OS_RestoreInterrupts(c);
        return 0;
    }
    if (MBi_IsCommSizeValid(sendDataSize, 8, maxChildren) == 0) {
        OS_RestoreInterrupts(c);
        return 0;
    }
    p_mbi_param->mParentParameter.mMaxEntry = maxChildren;
    p_mbi_param->mSendDataSize = sendDataSize;
    p_mbi_param->mReceiveDataSize = 8;
    OS_RestoreInterrupts(c);
    return 1;
}

s32 MBi_StartCommon(void) {
    s32 a;

    p_mbi_param->mUnk_528 = 0;
    p_mbi_param->mUnk_52a = 0;
    p_mbi_param->mEndStarted = 0;
    p_mbi_param->mGameName[8] = 0;
    MBi_SetMaxScanTime(10);
    if (mbc->mUnk_1320 == 0) {
        do {
            a = WM_Initialize(wmBuf, p_mbi_param->mWirelessCallback, gDmaNo);
        } while (a == 4);
        if (a != 2) {
            return 8;
        }
        WM_SetIndCallback((void (*)(void *)) (p_mbi_param->mWirelessCallback));
        p_mbi_param->mUnk_50d = 1;
        return 0;
    }
    WM_SetIndCallback((void (*)(void *)) (p_mbi_param->mWirelessCallback));
    p_mbi_param->mUnk_50d = 1;
    MBi_OnInitializeDone();
    return 0;
}

s32 MBi_StartParentCore(u16 channel) {
    u32 b;
    u32 c;
    s32 d;
    s32 i;

    b = OS_DisableInterrupts();
    p_mbi_param->mParentParameter.mChannel = channel;
    wmBuf = (void *) (((u32) mbc + 0x7d1f) & ~31);
    c = (u32) mbc->mStateCallback;
    MIi_CpuClear16(0, mbc->mUnk_1340, 0x69c0);
    MB_CommSetParentStateCallback((void (*)(s32, s32, s32))(c));
    mbc->mChunkSize = p_mbi_param->mSendDataSize - 6;
    MBi_SetChildMPMaxSize(p_mbi_param->mReceiveDataSize);
    MBi_SetParentPieceBuffer(&mbc->mParentPieceBuffer);
    for (i = 0; i < 15; i++) {
        mbc->mChildState[i] = 0;
        mbc->mEntryOfChild[i] = -1;
    }
    mbc->mEntryCount = 0;
    MIi_CpuClear16(0, mbc->mEntries, 0x5d40);
    MI_CpuFill8(mbc->mUnk_1754, 0, 30);
    p_mbi_param->mUnk_524 = 1;
    p_mbi_param->mUnk_51c = (void (*)(u32, void *)) MBi_CommParentCallback;
    p_mbi_param->mWirelessCallback = MBi_ParentCallback;
    p_mbi_param->mParentParameter.mParentMaxSize = p_mbi_param->mSendDataSize;
    p_mbi_param->mUnk_518 = (p_mbi_param->mParentParameter.mParentMaxSize + 35) & ~31;
    p_mbi_param->mParentParameter.mChildMaxSize = p_mbi_param->mReceiveDataSize;
    p_mbi_param->mUnk_51a = (((p_mbi_param->mParentParameter.mChildMaxSize + 14) * 15 + 41) & ~31) << 1;
    MB_InitSendGameInfoStatus();
    d = MBi_StartCommon();
    OS_RestoreInterrupts(b);
    mbc->mUnk_74c8 = PXI_IsCallbackReady(15, 1);
    return d;
}

s32 MB_StartParent(u16 a) {
    mbc->mUnk_1320 = 0;
    return MBi_StartParentCore(a);
}

s32 MBi_CallReset(void) {
    s32 a;

    a = WM_Reset(p_mbi_param->mWirelessCallback);
    MBi_CheckWmErrcode(1, a);
    if (a == 2) {
        a = 0;
    }
    return a;
}

void MBi_OnReset(void) {
    MBi_CallReset();
}

u32 MBi_CommEnd(void) {
    u32 a;
    u32 b;

    a = 1;
    b = OS_DisableInterrupts();
    if (p_mbi_param->mEndStarted == 0) {
        p_mbi_param->mUnk_5e4 = 0;
        p_mbi_param->mEndStarted = 1;
        if (MBi_IsTaskAvailable() != 0) {
            MBi_EndTaskThread(MBi_OnReset);
            a = 0;
        } else {
            a = MBi_CallReset();
        }
    }
    OS_RestoreInterrupts(b);
    return a;
}

void MB_EndToIdle(void) {
    u32 a;

    a = OS_DisableInterrupts();
    if (mbc->mUnk_1320 != 0) {
        HaltWithRegisters();
    }
    MBi_CommEnd();
    OS_RestoreInterrupts(a);
}

static inline s32 func_020785e8_inline(s32 d) {
    return (u8) d;
}

void MB_DisconnectChild(u32 childIndex) {
    u32 b;
    s32 d;
    s32 c;
    u16 e;
    u32 f;
    WM_Disconnect((void (*)(void *))(MBi_ParentCallback), childIndex);
    if (childIndex == 0) {
        return;
    }
    if (childIndex >= 16) {
        return;
    }
    mbc->mUnk_148a[(s32) (childIndex - 1)] = 0;
    MI_CpuFill8(&mbc->mUnk_14a8[(s32) (childIndex - 1)], 0, 4);
    MI_CpuFill8(&mbc->mUnk_1340[(s32) (childIndex - 1)], 0, 22);
    MBi_ClearParentPieceBuffer(childIndex);
    mbc->mUnk_1754[(s32) (childIndex - 1)] = 0;
    d = mbc->mEntryOfChild[(s32) (childIndex - 1)];
    if (d != -1) {
        c = (u8) d;
        e = mbc->mEntries[c].mUnk_5c6;
        mbc->mEntries[(u8) d].mUnk_5c6 = e & ~(1 << childIndex);
        mbc->mEntries[(u8) d].mUnk_5c8 =
            mbc->mEntries[func_020785e8_inline(d)].mUnk_5c8 | 1 << childIndex;
        mbc->mEntryOfChild[childIndex - 1] = -1;
        f = mbc->mEntries[(u8) d].mUnk_5c4;
        mbc->mEntries[c].mUnk_5c4 = f & ~(1 << childIndex);
    }
    b = 1 << childIndex;
    if (mbc->mAssignedChildMask & b) {
        mbc->mAssignedChildCount--;
        mbc->mAssignedChildMask &= ~b;
    }
    mbc->mChildState[(s32) (childIndex - 1)] = 0;
}

void MBi_SetMaxScanTime(u16 a) {
    gScanParams.mMaxChannelTime = a;
}

s32 MBi_SetMPData(WirelessMessageCallback callback, u32 data, u16 dataSize, u16 unusedValue, u16 childMask) {
    s32 f;

    f = WM_SetMPDataToPortEx((void (*)(void *)) callback, NULL, (void *) data, dataSize, childMask, 1, 3);
    MBi_CheckWmErrcode(15, f);
    return f;
}

u32 MBi_SendMP(u32 a, s32 b, s32 c) {
    Unk02098048 *d;
    s32 e;
    u16 f = b;
    u16 g = c;

    d = p_mbi_param;
    if (d->mUnk_528 == 0 || d->mEndStarted == 1) {
        return 1;
    }
    switch (d->mUnk_524) {
        case 1:
            e = MBi_SetMPData(d->mWirelessCallback, a, f, d->mUnk_52c == 0 ? 1000 : 0, g);
            if (e == 2) {
                p_mbi_param->mUnk_50c = 1;
            }
            return e == 2 ? 0 : e;
        case 2:
            e = MBi_SetMPData(MBi_ChildCallback, a, f, 0, g);
            if (e == 2) {
                p_mbi_param->mUnk_50c = 1;
            }
            return e == 2 ? 0 : e;
    }
    return 1;
}

s32 MBi_GetGgid(void) {
    return p_mbi_param->mParentParameter.mGgid;
}

u16 MBi_GetTgid(void) {
    return p_mbi_param->mParentParameter.mTgid;
}

u8 MBi_GetAttribute(void) {
    Unk02098048 *a;

    a = p_mbi_param;
    return (a->mParentParameter.mEntryFlag != 0 ? 1 : 0) | (a->mParentParameter.mMultiBootFlag != 0 ? 2 : 0) | (a->mParentParameter.mKsFlag != 0 ? 4 : 0) |
           (a->mParentParameter.mCsFlag != 0 ? 8 : 0);
}

s32 MBi_IsStarted(void) {
    return p_mbi_param->mUnk_50d == 1;
}

void MBi_CheckWmErrcode(u16 a, s32 b) {
    struct {
        u16 mUnk_00;
        u16 mUnk_02;
    } c;

    if (b == 2) {
        return;
    }
    if (b == 0) {
        return;
    }
    c.mUnk_00 = a;
    c.mUnk_02 = b;
    p_mbi_param->mUnk_51c(0xff, &c);
}

void MBi_SetBeaconRecvStatusBuffer(void *entryTable) {
    mbrsp = entryTable;
}

void SetScanLockFunctions(void (*lockFunction)(void *), void (*unlockFunction)(void)) {
    sLockFunc = lockFunction;
    sUnlockFunc = unlockFunction;
}

void MBi_MakeGameInfo(GameInfoEntry *entry, MBGameRegistry *params, void *record) {
    u32 d;
    u32 e;

    MIi_CpuClear16(0, entry, 0x4c0);
    entry->mDataAttr = 0;
    d = MBi_ReadIconInfo(params->mIconCharPathp, entry, 1) == 0;
    e = MBi_ReadIconInfo(params->mIconPalettePathp, entry, 0) == 0;
    if (d | e) {
        entry->mDataAttr = 1;
        MIi_CpuClearFast(0, entry, 0x220);
    }
    entry->mGgid = params->mGgid;
    if (record != 0) {
        MIi_CpuCopy16(record, entry->mParent, 22);
    }
    entry->mMaxPlayerNum = params->mMaxPlayerNum;
    MIi_CpuCopy16(params->mGameNamep, entry->mGameName, (u16) (mystrlen(params->mGameNamep) << 1));
    MIi_CpuCopy16(params->mGameIntroductionp, entry->mGameIntroduction, 0xc0);
    entry->mNowPlayerNum = 1;
    entry->mNowPlayerFlag = 1;
    entry->mBroadcastedPlayerFlag = 1;
}

u32 MBi_ReadIconInfo(const u8 *path, void *buffer, s32 isLarge) {
    FSFile d;
    u32 e;

    e = isLarge != 0 ? 0x200 : 0x20;
    if (isLarge != 0) {
        buffer = buffer + 32;
    }
    if (path == 0) {
        return 0;
    }
    FS_InitFile(&d);
    if (FS_OpenFile(&d, path) == 0) {
        return 0;
    }
    if (e != d.mProp.w.mUnk_08 - d.mProp.w.mUnk_04) {
        FS_CloseFile(&d);
        return 0;
    }
    FS_ReadFile(&d, buffer, e);
    FS_CloseFile(&d);
    return 1;
}

void MB_UpdateGameInfoMember(GameInfoEntry *entry, const void *records, u32 recordMask, u16 value) {
    s32 i;
    u8 e;

    e = 1;
    MIi_CpuCopy16(records, entry->mMember, 0x14a);
    for (i = 0; i < 15; i++) {
        if (recordMask & (2 << i)) {
            e++;
        }
    }
    entry->mNowPlayerNum = e;
    entry->mNowPlayerFlag = recordMask | 1;
    entry->mChangePlayerFlag = value;
    entry->mSeqNoVolat++;
}

s32 mystrlen(const u16 *string) {
    s32 b;

    b = 0;
    while (*string++ != 0) {
        b++;
    }
    return b;
}

void MB_AddGameInfo(GameInfoEntry *a) {
    GameInfoEntry *b;

    b = mbss.mUnk_00;
    if (b == 0) {
        mbss.mUnk_00 = a;
    } else {
        while (b->mNext != 0) {
            b = b->mNext;
        }
        b->mNext = a;
    }
    a->mNext = 0;
}

void MB_InitSendGameInfoStatus(void) {
    mbss.mUnk_00 = 0;
    mbss.mUnk_04 = 0;
    mbss.mUnk_0c = 1;
    sSendVolatCallback = 0;
    MBi_ClearSendStatus();
}

void MBi_ClearSendStatus(void) {
    mbss.mUnk_0d = 0;
    mbss.mUnk_0e = 0;
    mbss.mUnk_0f = 0;
    mbss.mUnk_10 = 0;
    mbss.mUnk_11 = 0;
}

void MB_SendGameInfoBeacon(s32 ggid, u16 tgid, s32 attr) {
    while (1) {
        switch (mbss.mUnk_0c) {
            case 0:
            case 1:
                if (MBi_ReadyBeaconSendStatus() == 0) {
                    return;
                }
                break;
            case 2:
                MBi_InitSendFixedBeacon();
                break;
            case 3:
                MBi_SendFixedBeacon(ggid, tgid, attr);
                return;
            case 4:
                MBi_InitSendVolatBeacon();
                break;
            case 5:
                MBi_SendVolatBeacon(ggid, tgid, attr);
                return;
            case 6:
                continue;
            default:
                break;
        }
    }
}

u32 MBi_ReadyBeaconSendStatus(void) {
    GameInfoEntry *a;
    GameInfoEntry *b;
    u32 c;

    a = mbss.mUnk_00;
    if (a == 0) {
        c = MBi_GetGgid();
        WM_SetGameInfo(0, &gGameInfoBlock, 0x70, c, MBi_GetTgid(), 8);
        return 0;
    }
    b = mbss.mUnk_04;
    if (b == 0 || b->mNext == 0) {
        b = a;
    } else {
        b = b->mNext;
    }
    mbss.mUnk_04 = b;
    MBi_ClearSendStatus();
    mbss.mUnk_0e = mbss.mUnk_04->mSeqNoVolat;
    mbss.mUnk_0c = 2;
    return 1;
}

void MBi_InitSendFixedBeacon(void) {
    GameInfoEntry *a;

    if (mbss.mUnk_0c != 2) {
        return;
    }
    a = mbss.mUnk_04;
    if (a->mDataAttr == 0) {
        mbss.mUnk_10 = 9;
        mbss.mUnk_08 = (u8 *) a;
    } else {
        mbss.mUnk_10 = 4;
        mbss.mUnk_08 = a->mParent;
    }
    mbss.mUnk_0c = 3;
}

void MBi_SendFixedBeacon(u32 ggid, u16 tgid, u32 attr) {
    u8 *d;
    u8 *e;

    d = &mbss.mUnk_04->mNowPlayerNum;
    e = mbss.mUnk_08;
    if (e + 0x62 <= d) {
        gGameInfoBlock.mUnk_0c.mB = 0x62;
    } else {
        gGameInfoBlock.mUnk_0c.mB = d - e;
        MIi_CpuClear16(0, (u8 *) &gGameInfoBlock.mUnk_0e + gGameInfoBlock.mUnk_0c.mB, 0x62 - gGameInfoBlock.mUnk_0c.mB);
    }
    MIi_CpuCopy16(mbss.mUnk_08, &gGameInfoBlock.mUnk_0e, gGameInfoBlock.mUnk_0c.mB);
    gGameInfoBlock.mUnk_0a = mbss.mUnk_0f;
    gGameInfoBlock.mUnk_0b = mbss.mUnk_10;
    gGameInfoBlock.mUnk_04a = mbss.mUnk_04->mDataAttr;
    gGameInfoBlock.mUnk_05 = mbss.mUnk_04->mSeqNoFixed;
    gGameInfoBlock.mUnk_06 = mbss.mUnk_0e;
    gGameInfoBlock.mUnk_00 = mbss.mUnk_04->mGgid;
    gGameInfoBlock.mUnk_04b = mbss.mUnk_04->mFileNo;
    gGameInfoBlock.mUnk_07 = mbss.mUnk_11++;
    gGameInfoBlock.mUnk_08 = 0;
    gGameInfoBlock.mUnk_08 = MBi_calc_cksum(&gGameInfoBlock.mUnk_08, 0x68);
    mbss.mUnk_0f++;
    if (mbss.mUnk_0f < mbss.mUnk_10) {
        mbss.mUnk_08 += 0x62;
    } else {
        mbss.mUnk_0c = 4;
    }
    WM_SetGameInfo(0, &gGameInfoBlock, 0x70, ggid, tgid, attr | 3);
}

void MBi_InitSendVolatBeacon(void) {
    mbss.mUnk_04->mBroadcastedPlayerFlag = 1;
    mbss.mUnk_0e = mbss.mUnk_04->mSeqNoVolat;
    mbss.mUnk_0c = 5;
}

void MBi_SendVolatBeacon(u32 ggid, u16 tgid, u32 attr) {
    u32 d;
    Unk02097f10 *h;
    s32 g;
    u32 e;
    u32 f;
    s32 i;

    if (mbss.mUnk_0e != mbss.mUnk_04->mSeqNoVolat) {
        MBi_InitSendVolatBeacon();
    }
    gGameInfoBlock.mUnk_04a = 2;
    gGameInfoBlock.mUnk_05 = mbss.mUnk_04->mSeqNoFixed;
    gGameInfoBlock.mUnk_06 = mbss.mUnk_0e;
    gGameInfoBlock.mUnk_00 = mbss.mUnk_04->mGgid;
    gGameInfoBlock.mUnk_04b = mbss.mUnk_04->mFileNo;
    gGameInfoBlock.mUnk_07 = mbss.mUnk_11++;
    gGameInfoBlock.mUnk_0a = mbss.mUnk_04->mNowPlayerNum;
    gGameInfoBlock.mUnk_0c.mH = mbss.mUnk_04->mNowPlayerFlag;
    gGameInfoBlock.mUnk_0e = mbss.mUnk_04->mChangePlayerFlag;
    if (sSendVolatCallbackTimming == 0 && sSendVolatCallback != 0) {
        sSendVolatCallback(mbss.mUnk_04->mGgid);
    }
    for (i = 0; i < 8; i++) {
        gGameInfoBlock.mUnk_68[i] = mbss.mUnk_04->mUserVolatData[i];
    }
    MIi_CpuClear16(0, gGameInfoBlock.mUnk_10, 0x58);
    d = 0;
    h = (Unk02097f10 *) gGameInfoBlock.mUnk_10;
    e = (u16) (mbss.mUnk_04->mBroadcastedPlayerFlag ^ mbss.mUnk_04->mNowPlayerFlag);
    i = 0;
    g = 0;
    for (; i < 15; i++) {
        f = 2 << i;
        if (e & f) {
            MIi_CpuCopy16(&mbss.mUnk_04->mMember[g], h, 22);
            h++;
            d++;
            mbss.mUnk_04->mBroadcastedPlayerFlag |= f;
            if (d == 4) {
                break;
            }
        }
        g += 22;
    }
    if (d < 4) {
        ((Unk02097f10 *) gGameInfoBlock.mUnk_10)[d].mUnk_00 &= ~0xf0;
    }
    gGameInfoBlock.mUnk_08 = 0;
    gGameInfoBlock.mUnk_08 = MBi_calc_cksum(&gGameInfoBlock.mUnk_08, 0x68);
    if (mbss.mUnk_04->mBroadcastedPlayerFlag == mbss.mUnk_04->mNowPlayerFlag) {
        mbss.mUnk_0c = 1;
    }
    WM_SetGameInfo(0, &gGameInfoBlock, 0x70, ggid, tgid, attr | 3);
    if (sSendVolatCallbackTimming == 1 && sSendVolatCallback != 0) {
        sSendVolatCallback(mbss.mUnk_04->mGgid);
    }
}

void MB_InitRecvGameInfoStatus(void) {
    MIi_CpuClearFast(0, mbrsp, 0x5910);
    mbrsp->mUnk_0c = 1;
}

u32 MB_RecvGameInfoBeacon(u32 a, u16 b, void *c) {
    s32 d;
    GameInfoBlock *e;
    if (MBi_CheckMBParent(c) == 0) {
        return 0;
    }
    MIi_CpuCopy16(c, &bssDescbuf, 0xc0);
    e = (GameInfoBlock *) &bssDescbuf.mUnk_4c[4];
    c = &bssDescbuf;
    brecvBuffp = (GameInfoBlock *) &bssDescbuf.mUnk_4c[4];
    if (MBi_calc_cksum(&e->mUnk_08, 0x68) != 0) {
        return 0;
    }
    d = MBi_GetStoreElement(c, (void (*)(s32, void *, s32)) a);
    if (d < 0) {
        return 0;
    }
    MBi_AnalyzeBeacon(c, d, b);
    MBi_CheckCompleteGameInfoFlagments(d, (void (*)(s32, void *, s32)) a);
    return 1;
}

u32 MBi_CheckMBParent(WMBssDesc *scanBlock) {
    if ((scanBlock->mUnk_4b & 2) == 0 || scanBlock->mUnk_40 != 1) {
        return 0;
    }
    return 1;
}

void MBi_SetSSIDToBssDesc(WMBssDesc *a, u32 b) {
    a->mSsidLength = 0x20;
    a->mUnk_0c = b;
    a->mUnk_0e = (b & -0x10000) >> 16;
    a->mUnk_10 = a->mUnk_48;
}

s32 MBi_GetStoreElement(WMBssDesc *a, void (*b)(s32, void *, s32)) {
    s32 i;
    GameInfoEntry *f;
    u16 e;
    GameInfoBlock *d;
    Unk02077340G *c;
    c = mbrsp;
    d = brecvBuffp;
    e = c->mUnk_00;
    f = c->mUnk_10;
    for (i = 0; i < 16; f++, i++) {
        if (e & 1 << i && f->mGgid == brecvBuffp->mUnk_00 && f->mUnk_4c0.mBssid[0] == a->mBssid[0] &&
            f->mUnk_4c0.mBssid[1] == a->mBssid[1] && f->mUnk_4c0.mBssid[2] == a->mBssid[2] &&
            f->mUnk_4c0.mBssid[3] == a->mBssid[3] && f->mUnk_4c0.mBssid[4] == a->mBssid[4] &&
            f->mUnk_4c0.mBssid[5] == a->mBssid[5] && c->mUnk_10[i].mFileNo == d->mUnk_04b) {
            if ((c->mUnk_04 & 1 << i) == 0) {
                MBi_LockScanTarget(i);
            }
            return i;
        }
    }

    e = c->mUnk_00;
    for (i = 0; i < 16; i++) {
        if ((e & 1 << i) == 0) {
            MIi_CpuCopy16(a, &c->mUnk_10[i].mUnk_4c0, 0xc0);
            mbrsp->mUnk_10[i].mSeqNoFixed = brecvBuffp->mUnk_05;
            mbrsp->mUnk_00 |= (u16) (1 << i);
            MBi_LockScanTarget(i);
            return i;
        }
    }

    if (b != 0) {
        b(4, 0, 0);
    }
    return -1;
}

void MBi_CheckCompleteGameInfoFlagments(s32 a, void (*b)(s32, void *, s32)) {
    Unk02077340G *c;
    GameInfoEntry *d;
    u32 e;

    c = mbrsp;
    d = &c->mUnk_10[a];
    if (d->mUnk_580 == d->mUnk_584 && d->mUnk_580 != 0 && d->mNowPlayerFlag != 0 && d->mUnk_588 == d->mNowPlayerFlag) {
        e = 1 << a;
        if (c->mUnk_04 & e) {
            return;
        }
        c->mUnk_04 |= e;
        mbrsp->mUnk_02 |= e;
        MBi_UnlockScanTarget();
        if (b != 0) {
            b(1, d, a);
        }
    } else {
        e = 1 << a;
        if ((c->mUnk_04 & e) == 0) {
            return;
        }
        c->mUnk_04 ^= e;
        if (b != 0) {
            b(2, d, a);
        }
    }
}

void MB_CountGameInfoLifetime(void (*a)(s32, s32, s32), s32 b) {
    s32 c;
    s32 i;
    GameInfoEntry *e;
    u32 d;
    c = 0;
    for (i = 0; i < 16; i++) {
        d = (u16) (1 << i);
        e = &mbrsp->mUnk_10[i];
        if (mbrsp->mUnk_00 & d) {
            e->mUnk_58a -= mbrsp->mUnk_0c;
            if (e->mUnk_58a < 0) {
                d = (u16) (1 << i);
                e->mUnk_58a = 0;
                if (mbrsp->mUnk_04 & d && a != 0) {
                    a(3, 0, i);
                }
                if (mbrsp->mUnk_06 & d) {
                    c = 1;
                }
                mbrsp->mUnk_00 &= ~d;
                MB_DeleteRecvGameInfo(i);
            }
        }
    }

    if (mbrsp->mUnk_06 != 0 && mbrsp->mUnk_08 > 0) {
        mbrsp->mUnk_08 -= mbrsp->mUnk_0c;
        if (mbrsp->mUnk_08 < 0) {
            c = 1;
        } else if (b == 0) {
            mbrsp->mUnk_0a++;
            if (mbrsp->mUnk_0a > 4) {
                c = 1;
            }
        } else {
            mbrsp->mUnk_0a = 0;
        }
    }
    if (c != 0) {
        mbrsp->mUnk_08 = 0;
        MBi_UnlockScanTarget();
    }
}

void MBi_AnalyzeBeacon(WMBssDesc *scanBlock, s32 entryIndex, u16 value) {
    GameInfoEntry *d;

    MBi_CheckTGID(scanBlock, entryIndex);
    MBi_CheckSeqNoFixed(entryIndex);
    MBi_CheckSeqNoVolat(entryIndex);
    d = &mbrsp->mUnk_10[entryIndex];
    if (d->mUnk_58e == brecvBuffp->mUnk_07) {
        d->mUnk_58f++;
        if (d->mUnk_58f > 3) {
            d->mUnk_58a = 0;
            MBi_InvalidateGameInfoBssID(d->mUnk_4c0.mBssid);
            return;
        }
    } else {
        d->mUnk_58f = 0;
    }
    d->mUnk_58e = brecvBuffp->mUnk_07;
    d->mUnk_58a = 0x1771;
    d->mGgid = brecvBuffp->mUnk_00;
    d->mFileNo = brecvBuffp->mUnk_04b;
    d->mUnk_58c = value;
    MBi_SetSSIDToBssDesc(&d->mUnk_4c0, d->mGgid);
    if (brecvBuffp->mUnk_04a == 2) {
        MBi_RecvVolatBeacon(entryIndex);
    } else {
        MBi_RecvFixedBeacon(entryIndex);
    }
}

void MBi_CheckTGID(WMBssDesc *newBlock, s32 entryIndex) {
    if (newBlock->mUnk_48 == mbrsp->mUnk_10[entryIndex].mUnk_4c0.mUnk_48) {
        return;
    }
    MB_DeleteRecvGameInfoWithoutBssdesc(entryIndex);
    MIi_CpuCopy16(newBlock, &mbrsp->mUnk_10[entryIndex].mUnk_4c0, 0xc0);
    MBi_LockScanTarget(entryIndex);
}
