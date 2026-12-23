#include "wireless_system_commands.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "wireless_init_and_command_send.h"
#include "cache_range_operations.h"
#include "card_removal_handling.h"
#include "wireless_link_control.h"
#include "autoload_3/cartridge_pulled_out_state.h"
#include "autoload_3/wireless_manager_state.h"
#include "autoload_3/wireless_port_callback_record.h"
#include "main/halt_with_registers.h"

s32 WMi_CheckStateEx(s32 paramNum, ...) {
    char *b;
    s32 c;
    s32 d;
    s32 e;
    c = WMi_CheckInitialized();
    if (c != 0) {
        return c;
    }
    DC_InvalidateRange(wm9buf->mStatusArea, 2);
    d = *((u16 *) wm9buf->mStatusArea);
    b = (char *) (((u32) (&paramNum) & ~3) + 4);
    c = 3;
    if (paramNum == 0) {
        goto done;
    }
    e = 0;
    do {
        if (*((s32 *) ((b += 4) - 4)) == d) {
            c = e;
        }
    } while (--paramNum != 0);
done:
    return c;
}

void WmReceiveFifo(u32 tag, WirelessMessage *callback, s32 err) {
    u32 l;
    WMArm9Buf *p = wm9buf;
    u32 i;
    u32 j;
    u32 m;
    u32 k;
    u16 d;
    void (*e)(void *tag);
    u8 *g;
    u8 *f;
    u32 h;
    Unk0206f558P *n;
    if (err != 0) {
        return;
    }
    DC_InvalidateRange(p->mMessageArea, 0x100);
    if (p->mScanOnlyFlag == 0) {
        DC_InvalidateRange(p->mStatusArea, 0x800);
    }
    if (callback != p->mMessageArea) {
        DC_InvalidateRange(callback, 0x100);
    }
    d = callback->mCommand;
    if (d >= 0x2c) {
        if (d == 0x80) {
            if (callback->mResultCode == 0x13) {
                HaltWithRegisters();
            }
            e = p->mIndicationCallback;
            if (e != 0) {
                e(callback);
            }
        } else if (d == 0x82) {
            Unk0206f558P *r = (Unk0206f558P *) callback;
            if (p->mPortCallbacks[callback->mPort] != 0) {
                r->mUnk_1c = p->mPortCallbackArgs[callback->mPort];
                r->mUnk_22 = p->mUnk_14c;
                DC_InvalidateRange(r->mUnk_08, p->mStatusArea->mUnk_72);
                p->mPortCallbacks[callback->mPort](callback);
            }
        } else if (d == 0x81) {
            Unk0206f558P *r = (Unk0206f558P *) callback;
            callback->mCommand = 0xf;
            if (r->mUnk_1c != 0) {
                ((void (*)(void *tag)) r->mUnk_1c)(callback);
            }
        }
    } else {
        if (d == 14) {
            if ((u16) (callback->mState + 0xfff5) <= 1) {
                if (callback->mResultCode == 0) {
                    DC_InvalidateRange(((Unk0206f558P *) callback)->mUnk_08, p->mStatusArea->mUnk_72);
                }
            }
        }
        d = callback->mCommand;
        if (d == 2 && callback->mResultCode == 0) {
            e = p->mCommandCallbacks[d];
            WM_Finish();
            if (e == 0) {
                return;
            }
            e(callback);
            return;
        }
        e = p->mCommandCallbacks[d];
        if (e != 0) {
            e(callback);
            if (wmInitialized == 0) {
                return;
            }
        }
        d = callback->mCommand;
        if (d == 8 || d == 12) {
            if (d == 8) {
                g = callback->mMacAddress;
                f = callback->mPeerBytes;
                i = callback->mReplyState;
                j = callback->mLength;
                k = callback->mAid;
                h = callback->mUnk_2c;
                l = callback->mUnk_2e;
                m = 0;
            } else if (d == 12) {
                h = callback->mUnk_16;
                j = 0;
                i = callback->mReplyState;
                m = callback->mUnk_0a;
                k = callback->mUnk_0c;
                l = callback->mUnk_18;
                f = 0;
                g = (u8 *) (&callback->mLength);
            }
            if (i == 7 || i == 9 || i == 0x1a) {
                if (i == 7) {
                    p->mUnk_14c |= 1 << j;
                } else {
                    p->mUnk_14c &= ~(1 << j);
                }
                p->mUnk_150 = m;
                MI_CpuFill8(&gPortCallbackEvent, 0, sizeof(gPortCallbackEvent));
                gPortCallbackEvent.mUnk_00 = 0x82;
                gPortCallbackEvent.mUnk_04 = i;
                gPortCallbackEvent.mUnk_12 = j;
                gPortCallbackEvent.mUnk_20 = m;
                gPortCallbackEvent.mUnk_02 = 0;
                gPortCallbackEvent.mUnk_08 = 0;
                gPortCallbackEvent.mUnk_0c = 0;
                gPortCallbackEvent.mUnk_10 = 0;
                gPortCallbackEvent.mUnk_22 = p->mUnk_14c;
                gPortCallbackEvent.mUnk_1a = 0xffff;
                gPortCallbackEvent.mUnk_3c = k;
                MI_CpuCopy8(g, gPortCallbackEvent.mUnk_14, 6);
                if (f != 0) {
                    MIi_CpuCopy16(f, gPortCallbackEvent.mUnk_24, 24);
                } else {
                    MIi_CpuClear16(0, gPortCallbackEvent.mUnk_24, 24);
                }
                gPortCallbackEvent.mUnk_40 = m == 0 ? h : l;
                gPortCallbackEvent.mUnk_42 = m == 0 ? l : h;
                n = &gPortCallbackEvent;
                for (d = 0; d < 16; d++) {
                    n->mUnk_06 = d;
                    if (p->mPortCallbacks[d] != 0) {
                        n->mUnk_1c = p->mPortCallbackArgs[d];
                        p->mPortCallbacks[d](&gPortCallbackEvent);
                    }
                }
            }
        }
    }
    DC_InvalidateRange(p->mMessageArea, 0x100);
    WmClearFifoRecvFlag();
    if (callback == p->mMessageArea) {
        return;
    }
    callback->mCommand |= 0x8000;
    DC_StoreRange(callback, 0x100);
}

u16 wmInitialized;
WMArm9Buf *wm9buf;
OSMessageQueue bufMsgQ;
OSMessage bufMsg[10];
Unk0206f558P gPortCallbackEvent;

void WmClearFifoRecvFlag(void) {
    if ((SYSTEM_WORK_PTR->mWmCallbackControl & 1) != 0) {
        SYSTEM_WORK_PTR->mWmCallbackControl &= ~1;
    }
}
