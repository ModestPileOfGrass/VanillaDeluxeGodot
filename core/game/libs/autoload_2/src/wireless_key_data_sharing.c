#include "wireless_key_data_sharing.h"
#include "wireless_init_and_command_send.h"
#include "wireless_link_control.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "dma_copy_fill_wait_5.h"
#include "card_removal_handling.h"
#include "bit_count.h"
#include "wireless_system_commands.h"

s32 WM_EndKeySharing(WMDataSharingInfo *buf) {
    return WM_EndDataSharing(buf);
}

s32 WM_StartDataSharing(WMDataSharingInfo *dsInfo, u16 port, u32 aidBitmap, u32 dataLength, s32 doubleMode) {
    s32 r;
    s32 i;
    u16 x;
    u16 k;
    u8 *p;
    u32 n;
    u32 v;

    x = 1;
    r = WMi_CheckStateEx(2, 9, 10);
    if (r != 0) {
        return r;
    }
    if (dsInfo == NULL) {
        return 6;
    }
    if (port >= 16) {
        return 6;
    }
    if (aidBitmap == 0) {
        return 6;
    }
    k = WM_GetAID();
    if (k == 0) {
        x = GetMpAidBitmap();
    }
    MIi_CpuClearFast(0, dsInfo, 0x820);
    dsInfo->mWriteIndex = 0;
    dsInfo->mSendIndex = 0;
    dsInfo->mReadIndex = 0;
    dsInfo->mMemberDataSize = dataLength;
    dsInfo->mPort = port;
    dsInfo->mMemberMask = 0;
    dsInfo->mDoubleMode = doubleMode != 0;
    v = (u16) (aidBitmap | 1 << k);
    dsInfo->mMemberMask = v;
    n = CountSetBits(v);
    dsInfo->mStationNumber = n;
    dsInfo->mDataSetLength = dataLength * n;
    if (dsInfo->mDataSetLength > 0x1fc) {
        dsInfo->mMemberMask = 0;
        return 6;
    }
    dsInfo->mDataSetLength = dsInfo->mDataSetLength + 4;
    dsInfo->mStatus = 1;
    if (k == 0) {
        for (i = 0; i < 4; i++) {
            dsInfo->mDs[i].mAidBitmap = dsInfo->mMemberMask & (x | 1);
        }
        WM_SetPortCallback(port, (void (*)(void *)) WmDataSharingReceiveCallback_Parent, dsInfo);
        for (i = 0, p = (u8 *) dsInfo; i < (dsInfo->mDoubleMode == 1 ? 2 : 1); p += 0x200, i++) {
            dsInfo->mWriteIndex = (dsInfo->mWriteIndex + 1) & 3;
            r = WM_SetMPDataToPortEx((void (*)(void *)) WmDataSharingSetDataCallback, dsInfo, p, dsInfo->mDataSetLength,
                                   dsInfo->mMemberMask & x, dsInfo->mPort, 1);
            if (r == 7) {
                dsInfo->mSeqNum[i] = 0xffff;
                dsInfo->mSendIndex = (dsInfo->mSendIndex + 1) & 3;
            } else if (r != 0) {
                if (r != 2) {
                    dsInfo->mStatus = 5;
                    return 1;
                }
            }
        }
    } else {
        dsInfo->mSendIndex = 3;
        WM_SetPortCallback(port, (void (*)(void *)) WmDataSharingReceiveCallback_Child, dsInfo);
    }
    return 0;
}

s32 WM_EndDataSharing(WMDataSharingInfo *dsInfo) {
    s32 r;

    r = WMi_CheckStateEx(2, 9, 10);
    if (r != 0) {
        return r;
    }
    if (dsInfo == NULL) {
        return 6;
    }
    if (dsInfo->mMemberMask == 0) {
        return 3;
    }
    WM_SetPortCallback(dsInfo->mPort, NULL, NULL);
    dsInfo->mMemberMask = 0;
    dsInfo->mStatus = 0;
    return 0;
}

s32 WM_StepDataSharing(WMDataSharingInfo *dsInfo, void *sendData, void *receiveData) {
    u16 m;
    u16 aid;
    s32 got;
    s32 fb;
    u16 i;
    s32 ret;
    s32 r;
    u8 *p;
    r = WMi_CheckStateEx(2, 9, 10);
    if (r != 0) {
        return r;
    }
    if (dsInfo == 0) {
        return 6;
    }
    if (sendData == 0) {
        return 6;
    }
    if (receiveData == 0) {
        return 6;
    }
    aid = WM_GetAID();
    if (aid == 0) {
        m = GetMpAidBitmap();
    }
    if (dsInfo->mStatus == 5) {
        return 1;
    }
    if (dsInfo->mStatus != 1 && dsInfo->mStatus != 4) {
        return 3;
    }
    ret = 5;
    if (aid == 0) {
        got = 0;
        fb = 0;
        if (dsInfo->mStatus == 4) {
            dsInfo->mStatus = 1;
            i = dsInfo->mWriteIndex + 3 & 3;
            r = WM_SetMPDataToPortEx((void (*)(void *)) WmDataSharingSetDataCallback, dsInfo, &dsInfo->mDs[(u32) i],
                                   dsInfo->mDataSetLength, dsInfo->mMemberMask & m, dsInfo->mPort, 1);
            if (r == 7) {
                dsInfo->mSeqNum[i] = 0xffff;
                dsInfo->mSendIndex = dsInfo->mSendIndex + 1 & 3;
            } else if (r != 0) {
                if (r != 2) {
                    dsInfo->mStatus = ret;
                    return 1;
                }
            }
        }
        if (dsInfo->mReadIndex != dsInfo->mSendIndex) {
            dsInfo->mDs[dsInfo->mReadIndex].mAidBitmap |= 1;
            MIi_CpuCopy16(&dsInfo->mDs[dsInfo->mReadIndex], receiveData, 0x200);
            got = 1;
            ret = 0;
            dsInfo->mCurrentSeqNum = dsInfo->mSeqNum[dsInfo->mReadIndex];
            dsInfo->mReadIndex = dsInfo->mReadIndex + 1 & 3;
            if (dsInfo->mDoubleMode == 0 && m != 0 && dsInfo->mDs[dsInfo->mWriteIndex].mAidBitmap == 1) {
                fb = got;
            } else {
                fb = 0;
            }
        }
        WmDataSharingSendDataSet(dsInfo, 0);
        if (got != 0) {
            WmDataSharingReceiveData(dsInfo, 0, sendData);
            if (dsInfo->mDoubleMode == 0) {
                WmDataSharingSendDataSet(dsInfo, fb);
            }
        }
        goto done;
    }
    r = 0;
    if (dsInfo->mStatus == 4) {
        dsInfo->mStatus = 1;
        r = 1;
    } else if (dsInfo->mReadIndex != dsInfo->mWriteIndex) {
        if ((dsInfo->mDs[dsInfo->mReadIndex].mAidBitmap & 1) == 0) {
            dsInfo->mDs[dsInfo->mReadIndex].mAidBitmap |= 1;
        } else {
            MIi_CpuCopy16(&dsInfo->mDs[dsInfo->mReadIndex], receiveData, 0x200);
            dsInfo->mCurrentSeqNum = dsInfo->mSeqNum[dsInfo->mReadIndex];
            dsInfo->mReadIndex = dsInfo->mReadIndex + 1 & 3;
            r = 1;
            ret = 0;
        }
    }
    if (r != 0) {
        p = (u8 *) (&dsInfo->mDs[dsInfo->mSendIndex]) + 0x20;
        MIi_CpuCopy16(sendData, p, dsInfo->mMemberDataSize);
        r = WM_SetMPDataToPortEx((void (*)(void *)) WmDataSharingSetDataCallback, dsInfo, p, dsInfo->mMemberDataSize,
                               dsInfo->mMemberMask, dsInfo->mPort, 1);
        dsInfo->mSendIndex = dsInfo->mSendIndex + 1 & 3;
        if (r != 2) {
            if (r != 0) {
                dsInfo->mStatus = 5;
                ret = 1;
            }
        }
    }
done:
    return ret;
}

void WmDataSharingSetDataCallback(PortSendCallbackMessage *a) {
    WMArm9Buf *w;
    WMDataSharingInfo *d;
    void (*cb)(void *);
    u16 t;

    w = WMi_GetSystemWork();
    cb = w->mPortCallbacks[a->mUnk_0a];
    d = w->mPortCallbackArgs[a->mUnk_0a];
    if (cb != (void (*)(void *)) WmDataSharingReceiveCallback_Parent &&
        cb != (void (*)(void *)) WmDataSharingReceiveCallback_Child) {
        return;
    }
    if (d == NULL) {
        return;
    }
    if (d != a->mDataSharingInfo) {
        return;
    }
    t = WM_GetAID();
    if (a->mResultCode == 0) {
        if (t != 0) {
            return;
        }
        d->mSeqNum[d->mSendIndex] = a->mSeqNo >> 1;
        d->mSendIndex = (d->mSendIndex + 1) & 3;
    } else if (a->mResultCode == 10) {
        if (t != 0) {
            d->mSendIndex = (d->mSendIndex + 3) & 3;
        }
        d->mStatus = 4;
    } else {
        d->mStatus = 5;
    }
}

void WmDataSharingReceiveCallback_Parent(PortSendCallbackMessage *portMessage) {
    WMDataSharingInfo *d;
    u16 n;
    u32 i;
    WMDataSet *b;
    u16 c;
    d = portMessage->mUnk_1c;
    if (d == 0) {
        return;
    }
    switch (portMessage->mResultCode) {
        case 0:
            switch (portMessage->mUnk_04) {
                case 21:
                    WmDataSharingReceiveData(d, portMessage->mUnk_12, portMessage->mUnk_0c);
                    WmDataSharingSendDataSet(d, 0);
                    break;

                case 7:
                    WmDataSharingSendDataSet(d, 0);
                    break;

                case 9:

                case 26: {
                    enum { K1 = 1 } m = 1;
                    n = *((volatile u16 *) (&portMessage->mUnk_12));
                    n = n;
                    i = OS_DisableInterrupts();
                    c = d->mWriteIndex;
                    (b = &d->mDs[c])->mAidBitmap &= ~(m << n);
                    if (d->mDoubleMode == 1) {
                        d->mDs[(u16) (c + 1 & 3)].mAidBitmap &= ~(m << n);
                    }
                    OS_RestoreInterrupts(i);
                    WmDataSharingSendDataSet(d, 0);
                    if (d->mDoubleMode == 1) {
                        WmDataSharingSendDataSet(d, 0);
                    }
                    break;
                }

                case 25:
                    break;
            }

            break;

        default:
            d->mStatus = 5;
            break;
    }
}

void WmDataSharingReceiveCallback_Child(PortSendCallbackMessage *a) {
    WMDataSharingInfo *d;
    u16 aid;
    u32 len;
    u16 mask;
    u16 *p;

    d = a->mUnk_1c;
    if (d == NULL) {
        return;
    }
    if (a->mResultCode == 0) {
        switch (a->mUnk_04) {
        case 7:
        case 9:
        case 25:
        case 26:
            break;
        case 21:
            p = a->mUnk_0c;
            len = a->mUnk_10;
            mask = *p;
            aid = WM_GetAID();
            if (len != d->mDataSetLength) {
                if (len > 0x200) {
                    len = 0x200;
                }
            }
            if (len < 4) {
                return;
            }
            if ((mask & 1 << aid) == 0) {
                return;
            }
            MIi_CpuCopy16(p, &d->mDs[d->mWriteIndex], len);
            d->mSeqNum[d->mWriteIndex] = a->mSeqNo >> 1;
            d->mWriteIndex = (d->mWriteIndex + 1) & 3;
            break;
        }
    } else {
        d->mStatus = 5;
    }
}

void WmDataSharingReceiveData(WMDataSharingInfo *dsInfo, u32 aid, void *data) {
    u16 m;
    u16 i;
    u8 *p;
    u32 o;

    m = 1 << aid;
    if ((dsInfo->mMemberMask & m) == 0) {
        return;
    }
    i = dsInfo->mWriteIndex;
    if ((m & dsInfo->mDs[i].mAidBitmap) == 0) {
        if (dsInfo->mDoubleMode != 1) {
            return;
        }
        i = (i + 1) & 3;
        if ((m & dsInfo->mDs[i].mAidBitmap) == 0) {
            return;
        }
    }
    p = WmGetSharedDataAddress(dsInfo, dsInfo->mMemberMask, dsInfo->mDs[i].mData, aid);
    if (data != NULL) {
        MIi_CpuCopy16(data, p, dsInfo->mMemberDataSize);
    } else {
        MIi_CpuClear16(0, p, dsInfo->mMemberDataSize);
    }
    o = OS_DisableInterrupts();
    dsInfo->mDs[i].mAidBitmap &= ~m;
    dsInfo->mDs[i].mArrivedMembers |= m;
    OS_RestoreInterrupts(o);
}

void WmDataSharingSendDataSet(WMDataSharingInfo *dsInfo, s32 delayed) {
    u32 o;
    u16 w;
    u16 mask;
    u16 n;
    u16 x;
    s32 r;

    o = OS_DisableInterrupts();
    if (dsInfo->mDs[dsInfo->mWriteIndex].mAidBitmap == 0) {
        mask = GetMpAidBitmap();
        w = dsInfo->mWriteIndex;
        n = (w + 1) & 3;
        if (dsInfo->mDoubleMode == 1) {
            x = (n + 1) & 3;
        } else {
            x = n;
        }
        MIi_CpuClear16(0, &dsInfo->mDs[x], 0x200);
        dsInfo->mDs[x].mAidBitmap = dsInfo->mMemberMask & (mask | 1);
        dsInfo->mWriteIndex = n;
        dsInfo->mDs[w].mAidBitmap = dsInfo->mMemberMask;
        if (delayed == 1) {
            dsInfo->mDs[w].mAidBitmap &= ~1;
        }
        OS_RestoreInterrupts(o);
        r = WM_SetMPDataToPortEx((void (*)(void *)) WmDataSharingSetDataCallback, dsInfo, &dsInfo->mDs[w],
                               dsInfo->mDataSetLength, dsInfo->mMemberMask & mask, dsInfo->mPort, 1);
        if (r == 7) {
            dsInfo->mSeqNum[w] = 0xffff;
            dsInfo->mSendIndex = (dsInfo->mSendIndex + 1) & 3;
        } else if (r != 0) {
            if (r != 2) {
                dsInfo->mStatus = 5;
            }
        }
    } else {
        OS_RestoreInterrupts(o);
    }
}

u8 *WM_GetSharedDataAddress(WMDataSharingInfo *dsInfo, WMDataSet *receiveData, u32 aid) {
    u32 mask;
    u32 held;
    u32 arrived;

    arrived = receiveData->mArrivedMembers;
    mask = 1 << aid;
    held = receiveData->mAidBitmap;
    if (dsInfo == 0) {
        return 0;
    }
    if (receiveData == 0) {
        return 0;
    }
    if ((held & mask) == 0) {
        return 0;
    }
    if ((arrived & mask) == 0) {
        return 0;
    }
    return WmGetSharedDataAddress(dsInfo, held, receiveData->mData, aid);
}

// Returns the data of station aid in receiveBuf: the data of the stations in aidBitmap that come before it are skipped.
u8 *WmGetSharedDataAddress(WMDataSharingInfo *dsInfo, u32 aidBitmap, u8 *receiveBuf, u32 aid) {
    return receiveBuf + dsInfo->mMemberDataSize * CountSetBits(aidBitmap & ((1 << aid) - 1));
}
