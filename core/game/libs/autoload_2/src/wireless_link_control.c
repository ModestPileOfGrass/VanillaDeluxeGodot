#include "wireless_link_control.h"
#include "wireless_init_and_command_send.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cache_range_operations.h"
#include "wireless_system_commands.h"
#include "multiboot_communication.h"
#include "dma_copy_fill_wait_5.h"
#include "reset_interrupts_halt_5.h"
#include "card_removal_handling.h"

s32 StartMpFromParameterBlock(void (*messageHandler)(void *), void *recvBuf, s32 recvBufSize, u32 sendBuf,
                              u16 sendBufSize, Unk02070e48 *parameterBlock) {
    WMArm9Buf *w;
    WMStatus *s;
    Unk0207101c command;
    s32 result;

    w = WMi_GetSystemWork();
    s = w->mStatusArea;
    result = WMi_CheckStateEx(2, 7, 8);
    if (result != 0) {
        return result;
    }
    DC_InvalidateRange(&s->mOwnMemberIndex, 2);
    DC_InvalidateRange(&s->mUnk_c6, 2);
    if (s->mOwnMemberIndex != 0) {
        if (s->mUnk_c6 != 1) {
            return 3;
        }
    }
    DC_InvalidateRange(&s->mMpFlag, 4);
    if (s->mMpFlag == 1) {
        return 3;
    }
    if ((recvBufSize & 0x3f) != 0) {
        return 6;
    }
    if ((sendBufSize & 0x1f) != 0) {
        return 6;
    }
    DC_InvalidateRange(&s->mUnk_9c, 2);
    if (s->mUnk_9c == 0) {
        if (recvBufSize < WM_GetMPReceiveBufferSize()) {
            return 6;
        }
        if (sendBufSize < WM_GetMPSendBufferSize()) {
            return 6;
        }
    }
    WMi_SetCallbackTable(14, messageHandler);
    MIi_CpuClear32(0, &command, 0x30);
    command.mUnk_00 = 14;
    command.mUnk_04 = recvBuf;
    command.mUnk_08 = (u32) recvBufSize >> 1;
    command.mUnk_0c = sendBuf;
    command.mUnk_10 = sendBufSize;
    MIi_CpuCopy32(parameterBlock, command.mUnk_14, 28);
    result = WMi_SendCommandDirect(&command, 0x30);
    if (result == 0) {
        result = 2;
    }
    return result;
}

s32 WM_StartMPEx(void (*callback)(void *), void *recvBuf, s32 recvBufSize, u32 sendBuf, u16 sendBufSize, u16 mpFreq,
                 u16 defaultRetryCount, s32 minPollBmpMode, s32 singlePacketMode, s32 fixFreqMode,
                 s32 ignoreFatalError) {
    Unk02070e48 parameterBlock;
    MIi_CpuClear32(0, &parameterBlock, 28);
    parameterBlock.mUnk_00 = 0x1e03;
    parameterBlock.mUnk_04 = mpFreq;
    parameterBlock.mUnk_16 = defaultRetryCount;
    parameterBlock.mUnk_18 = minPollBmpMode;
    parameterBlock.mUnk_06 = mpFreq;
    parameterBlock.mUnk_19 = singlePacketMode;
    parameterBlock.mUnk_1a = ignoreFatalError;
    if (fixFreqMode != 0) {
        parameterBlock.mUnk_00 |= 4;
        parameterBlock.mUnk_08 = mpFreq;
    }
    return StartMpFromParameterBlock(callback, recvBuf, recvBufSize, sendBuf, (u32) sendBufSize, &parameterBlock);
}

s32 StartMpWithDefaultOptions(void (*messageHandler)(void *), void *recvBuf, u16 recvBufSize, u32 sendBuf,
                              u16 sendBufSize, u16 mpFreq) {
    Unk02070e48 parameterBlock;

    MIi_CpuClear32(0, &parameterBlock, 28);
    parameterBlock.mUnk_00 = 3;
    parameterBlock.mUnk_04 = mpFreq;
    parameterBlock.mUnk_06 = mpFreq;
    return StartMpFromParameterBlock(messageHandler, recvBuf, recvBufSize, sendBuf, sendBufSize, &parameterBlock);
}

s32 SetMpParameterFromBlock(void (*messageHandler)(void *), void *parameterBlock) {
    Unk02070e90 command;
    s32 result;

    WMi_GetSystemWork();
    result = WMi_CheckInitialized();
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(0x23, messageHandler);
    MIi_CpuClear32(0, &command, 0x20);
    command.mUnk_00 = 0x23;
    MIi_CpuCopy32(parameterBlock, command.mUnk_04, 28);
    result = WMi_SendCommandDirect(&command, 0x20);
    if (result == 0) {
        result = 2;
    }
    return result;
}

s32 SetMpParameterWithFrequency(void (*messageHandler)(void *), u16 mpFreq) {
    Unk02070e48 parameterBlock;

    MIi_CpuClear32(0, &parameterBlock, 28);
    parameterBlock.mUnk_00 = 3;
    parameterBlock.mUnk_04 = mpFreq;
    parameterBlock.mUnk_06 = mpFreq;
    return SetMpParameterFromBlock(messageHandler, &parameterBlock);
}

s32 WM_SetMPDataToPortEx(void (*a)(void *), void *b, void *c, s32 d, u16 e, u16 f, u16 g) {
    s32 y;
    s32 n;
    s32 x;
    WMStatus *s;
    WMArm9Buf *w;
    s32 r;

    x = 1;
    w = WMi_GetSystemWork();
    s = w->mStatusArea;
    r = WMi_CheckStateEx(2, 9, 10);
    if (r != 0) {
        return r;
    }
    DC_InvalidateRange(&s->mUnk_3c, 2);
    n = s->mUnk_3c;
    DC_InvalidateRange(&s->mOwnMemberIndex, 2);
    if (s->mOwnMemberIndex == 0) {
        y = x;
    } else {
        y = 0;
    }
    if (y == 1) {
        DC_InvalidateRange(&s->mConnectedChildren, 2);
        x = s->mConnectedChildren;
        DC_InvalidateRange(&s->mMpReadyBitmap, 2);
    }
    if (c == NULL) {
        return 6;
    }
    if (x == 0) {
        return 7;
    }
    DC_InvalidateRange(&s->mUnk_7c, 2);
    if (c == s->mUnk_7c) {
        return 6;
    }
    if (d + (y != 0 ? 4 : 2) > n) {
        return 6;
    }
    if (d == 0) {
        return 6;
    }
    DC_StoreRange(c, d);
    r = WMi_SendCommand(15, 7, c, d, e, f, g, a, b);
    if (r == 0) {
        r = 2;
    }
    return r;
}

s32 WM_EndMP(WirelessMessageCallback callback) {
    WMArm9Buf *work;
    s32 result;

    work = WMi_GetSystemWork();
    result = WMi_CheckStateEx(2, WIRELESS_UNIT_PHASE_PARENT_WITH_MP, WIRELESS_UNIT_PHASE_CHILD_WITH_MP);
    if (result != 0) {
        return result;
    }
    DC_InvalidateRange(&work->mStatusArea->mMpFlag, 4);
    if (work->mStatusArea->mMpFlag == 0) {
        return 3;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_STOP_EXCHANGE, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_STOP_EXCHANGE, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Enables the wireless hardware (command 3). Needs state 0.
s32 WM_Enable(WirelessMessageCallback callback) {
    WMArm9Buf *work;
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_DISABLED);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_ACTIVATE, (void (*)(void *))callback);
    work = WMi_GetSystemWork();
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_ACTIVATE, 3, work->mWM7, work->mStatusArea, work->mMessageArea);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Disables the wireless hardware (command 4). Needs state 1.
s32 WM_Disable(WirelessMessageCallback callback) {
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_ENABLED);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_DEACTIVATE, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_DEACTIVATE, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Sets up the system buffer with WM_Init, then starts the wireless hardware (command 0).
s32 WM_Initialize(void *wmSysBuf, WirelessMessageCallback callback, u16 dmaNo) {
    WMArm9Buf *work;
    s32 result;

    result = WM_Init(wmSysBuf, dmaNo);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_POWER_UP_STACK, (void (*)(void *))callback);
    work = WMi_GetSystemWork();
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_POWER_UP_STACK, 3, work->mWM7, work->mStatusArea, work->mMessageArea);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Resets the wireless state back to idle (command 1). Needs state 2 or later.
s32 WM_Reset(WirelessMessageCallback callback) {
    s32 result;

    result = WMi_CheckIdle();
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_RESTART, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_RESTART, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Shuts the wireless hardware down (command 2). Needs state 2.
s32 WM_End(WirelessMessageCallback callback) {
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_POWERED_ON);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_CLOSE_STACK, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_CLOSE_STACK, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

// Sets the parent parameters (command 7). Needs state 2; game info and beacon data sizes are limited to 0x200 bytes.
s32 WM_SetParentParameter(WirelessMessageCallback callback, ParentParameter *pparaBuf) {
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_POWERED_ON);
    if (result != 0) {
        return result;
    }
    if (pparaBuf == 0) {
        return 6;
    }
    if (pparaBuf->mUserGameInfoLength != 0) {
        if (pparaBuf->mUserGameInfo == 0) {
            return 6;
        }
    }
    if (pparaBuf->mParentMaxSize + (pparaBuf->mKsFlag != 0 ? 0x2a : 0) > 0x200 ||
        pparaBuf->mChildMaxSize + (pparaBuf->mKsFlag != 0 ? 6 : 0) > 0x200) {
        return 6;
    }
    WmCheckParentParameter(pparaBuf);
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_CONFIGURE_HOST, (void (*)(void *))callback);
    DC_StoreRange(pparaBuf, 0x40);
    if (pparaBuf->mUserGameInfoLength != 0) {
        DC_StoreRange(pparaBuf->mUserGameInfo, pparaBuf->mUserGameInfoLength);
    }
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_CONFIGURE_HOST, 1, pparaBuf);
    if (result == 0) {
        return 2;
    }
    return result;
}

u32 WmCheckParentParameter(const ParentParameter *param) {
    if (param->mUserGameInfoLength > GAME_INFO_LENGTH_LIMIT) {
        return 0;
    }
    if (param->mBeaconPeriod < BEACON_PERIOD_MIN || param->mBeaconPeriod > BEACON_PERIOD_MAX) {
        return 0;
    }
    if (param->mChannel < 1 || param->mChannel > CHANNEL_NUMBER_LIMIT) {
        return 0;
    }
    return 1;
}

s32 WMi_StartParentEx(void (*a)(void *), u32 b) {
    WMArm9Buf *w;
    s32 r;

    r = WMi_CheckStateEx(1, 2);
    if (r != 0) {
        return r;
    }
    w = WMi_GetSystemWork();
    w->mUnk_150 = 0;
    w->mUnk_14c = 0;
    WMi_SetCallbackTable(8, a);
    r = WMi_SendCommand(8, 1, b);
    if (r == 0) {
        r = 2;
    }
    return r;
}

s32 WM_StartParent(void (*a)(void *)) {
    return WMi_StartParentEx(a, 1);
}

s32 WM_EndParent(WirelessMessageCallback callback) {
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_PARENT_STARTED);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_CLOSE_HOST, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_CLOSE_HOST, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

s32 WM_StartScan(void (*a)(void *), ScanParam *b) {
    Unk0207077cM m;
    s32 r;

    r = WMi_CheckStateEx(3, 2, 3, 5);
    if (r != 0) {
        return r;
    }
    if (b == NULL) {
        return 6;
    }
    if (b->mScanBuf == 0) {
        return 6;
    }
    if (b->mChannel < 1 || b->mChannel > 14) {
        return 6;
    }
    WMi_SetCallbackTable(10, a);
    m.mUnk_00 = 10;
    m.mUnk_02 = b->mChannel;
    m.mUnk_04 = b->mScanBuf;
    m.mUnk_08 = b->mMaxChannelTime;
    m.mUnk_0a[0] = b->mUnk_08;
    m.mUnk_0a[1] = b->mUnk_09;
    m.mUnk_0a[2] = b->mUnk_0a;
    m.mUnk_0a[3] = b->mUnk_0b;
    m.mUnk_0a[4] = b->mUnk_0c;
    m.mUnk_0a[5] = b->mUnk_0d;
    r = WMi_SendCommandDirect(&m, 16);
    if (r == 0) {
        r = 2;
    }
    return r;
}

s32 WM_EndScan(WirelessMessageCallback callback) {
    s32 result;

    result = WMi_CheckStateEx(1, WIRELESS_UNIT_PHASE_SCANNING);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_STOP_SEARCH, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_STOP_SEARCH, 0);
    if (result == 0) {
        return 2;
    }
    return result;
}

s32 WM_StartConnectEx(void (*a)(void *), u16 *b, void *c, u32 d, u16 e) {
    WMArm9Buf *w;
    Unk02070658 m;
    s32 r;

    r = WMi_CheckStateEx(1, 2);
    if (r != 0) {
        return r;
    }
    if (b == NULL) {
        return 6;
    }
    DC_StoreRange(b, *b << 1);
    w = WMi_GetSystemWork();
    w->mUnk_150 = 0;
    w->mUnk_14c = 0;
    WMi_SetCallbackTable(12, a);
    m.mUnk_00 = 12;
    m.mUnk_04 = b;
    if (c != NULL) {
        MI_CpuCopy8(c, m.mUnk_08, 24);
    } else {
        MI_CpuFill8(m.mUnk_08, 0, 24);
    }
    m.mUnk_20 = d;
    m.mUnk_26 = e;
    r = WMi_SendCommandDirect(&m, 0x28);
    if (r == 0) {
        r = 2;
    }
    return r;
}

s32 WM_Disconnect(void (*callback)(void *), u32 aid) {
    WMArm9Buf *w;
    s32 r;

    w = WMi_GetSystemWork();
    r = WMi_CheckStateEx(5, 7, 9, 8, 10, 11);
    if (r != 0) {
        return r;
    }
    if (w->mStatusArea->mState == 7 || w->mStatusArea->mState == 9) {
        if (aid < 1 || aid > 15) {
            return 6;
        }
        DC_InvalidateRange(&w->mStatusArea->mConnectedChildren, 2);
        if ((w->mStatusArea->mConnectedChildren & (1 << aid)) == 0) {
            return 7;
        }
    } else if (aid != 0) {
        return 6;
    }
    WMi_SetCallbackTable(13, callback);
    r = WMi_SendCommand(13, 1, 1 << aid);
    if (r == 0) {
        r = 2;
    }
    return r;
}

s32 WM_SetIndCallback(void (*callback)(void *)) {
    u32 i;
    s32 r;

    i = OS_DisableInterrupts();
    r = WMi_CheckInitialized();
    if (r != 0) {
        OS_RestoreInterrupts(i);
        return r;
    }
    WMi_GetSystemWork()->mIndicationCallback = callback;
    OS_RestoreInterrupts(i);
    return 0;
}

s32 WM_SetPortCallback(u16 a, void (*b)(void *), void *c) {
    Unk02070424 m;
    u32 i;
    s32 r;
    WMArm9Buf *w;

    if (b != NULL) {
        MI_CpuFill8(&m, 0, sizeof(m));
        m.mUnk_00 = 0x82;
        m.mUnk_02 = 0;
        m.mUnk_04 = 25;
        m.mUnk_06 = a;
        m.mUnk_08 = 0;
        m.mUnk_0c = 0;
        m.mUnk_10 = 0;
        m.mUnk_1a = 0xffff;
        m.mUnk_1c = c;
        m.mUnk_12 = 0;
        OS_GetMacAddress(m.mUnk_14);
    }
    i = OS_DisableInterrupts();
    r = WMi_CheckInitialized();
    if (r != 0) {
        OS_RestoreInterrupts(i);
        return r;
    }
    w = WMi_GetSystemWork();
    w->mPortCallbacks[a] = b;
    w->mPortCallbackArgs[a] = c;
    if (b != NULL) {
        m.mUnk_22 = WM_GetConnectedAIDs();
        m.mUnk_20 = WM_GetAID();
        b(&m);
    }
    OS_RestoreInterrupts(i);
    return 0;
}

s32 WM_ReadStatus(void *statusBuf) {
    WMArm9Buf *w;
    s32 r;

    w = WMi_GetSystemWork();
    r = WMi_CheckInitialized();
    if (r != 0) {
        return r;
    }
    if (statusBuf == NULL) {
        return 6;
    }
    DC_InvalidateRange(w->mStatusArea, 0x7c0);
    MIi_CpuCopyFast(w->mStatusArea, statusBuf, 0x7c0);
    return 0;
}

s32 WM_GetMPSendBufferSize(void) {
    WMArm9Buf *w;

    w = WMi_GetSystemWork();
    if (WMi_CheckStateEx(2, 7, 8) != 0) {
        return 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mMpFlag, 4);
    if (w->mStatusArea->mMpFlag == 1) {
        return 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mUnk_3c, 4);
    return (w->mStatusArea->mUnk_3c + 31) & ~31;
}

s32 WM_GetMPReceiveBufferSize(void) {
    WMArm9Buf *w;
    s32 f;
    u32 n;

    w = WMi_GetSystemWork();
    if (WMi_CheckStateEx(2, 7, 8) != 0) {
        return 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mMpFlag, 4);
    if (w->mStatusArea->mMpFlag == 1) {
        return 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mOwnMemberIndex, 2);
    if (w->mStatusArea->mOwnMemberIndex == 0) {
        f = 1;
    } else {
        f = 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mMpRecvBufSize, 2);
    n = w->mStatusArea->mMpRecvBufSize;
    if (f != 1) {
        return (n + 0x51 & ~0x1f) << 1;
    }
    DC_InvalidateRange(&w->mStatusArea->mMaxEntry, 2);
    return ((n + 12) * w->mStatusArea->mMaxEntry + 0x29 & ~0x1f) << 1;
}

WMMpRecvData *WM_ReadMPData(WMMpRecvHeader *header, u32 aid) {
    WMArm9Buf *w;
    WMMpRecvData *arr[16];
    s32 i;
    u16 c;
    WMMpRecvData *d;
    w = WMi_GetSystemWork();
    if (WMi_CheckInitialized() != 0) {
        return 0;
    }
    if (aid < 1 || aid > 15) {
        return 0;
    }
    DC_InvalidateRange(&w->mStatusArea->mConnectedChildren, 2);
    if ((w->mStatusArea->mConnectedChildren & 1 << aid) == 0) {
        return 0;
    }
    if (header->mCount == 0) {
        return 0;
    }
    arr[0] = &header->mData;
    i = 0;
    do {
        if (aid == arr[i]->mAid) {
            return arr[i];
        }
        i++;
        c = *((volatile u16 *) (&header->mLength));
        d = *((WMMpRecvData *volatile *) (&arr[i - 1]));
        arr[i] = (WMMpRecvData *) (c + (u32) d);
    } while (i < header->mCount);
    return 0;
}

u16 WM_GetAllowedChannel(void) {
    if (WMi_CheckInitialized() != 0) {
        return 0x8000;
    }
    return SYSTEM_WORK_PTR->mNvramUserInfo.mAllowedChannel;
}

u16 WM_GetLinkLevel(void) {
    WMArm9Buf *w;

    w = WMi_GetSystemWork();
    if (WMi_CheckInitialized() != 0) {
        return 0;
    }
    DC_InvalidateRange(w->mStatusArea, 2);
    switch (w->mStatusArea->mState) {
    case 9:
        DC_InvalidateRange(&w->mStatusArea->mConnectedChildren, 2);
        if (w->mStatusArea->mConnectedChildren == 0) {
            return 0;
        }
    case 10:
    case 11:
        DC_InvalidateRange(&w->mStatusArea->mLinkLevel, 2);
        return w->mStatusArea->mLinkLevel;
    default:
        return 0;
    }
}

u16 WM_GetDispersionBeaconPeriod(void) {
    u8 address[6];
    s32 index;
    u16 sum;

    OS_GetMacAddress(address);
    for (index = 0, sum = 0; index < 6; index++) {
        sum = sum + address[index];
    }
    sum = sum + SYSTEM_WORK_PTR->mVblankCount;
    sum = sum * 7;
    return sum % 20 + 200;
}

u16 WM_GetDispersionScanPeriod(void) {
    u8 address[6];
    s32 index;
    u16 sum;

    OS_GetMacAddress(address);
    for (index = 0, sum = 0; index < 6; index++) {
        sum = sum + address[index];
    }
    sum = sum + SYSTEM_WORK_PTR->mVblankCount;
    sum = sum * 13;
    return sum % 10 + 30;
}
