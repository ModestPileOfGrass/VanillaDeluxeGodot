#include "autoload_3/wireless_buffer_state.h"
#include "multiboot_communication_2.h"
#include "wireless_beacon_wep_settings.h"
#include "wireless_link_control.h"
#include "multiboot_parent_state_machine_2.h"
#include "multiboot_communication.h"
#include "multiboot_beacon_and_game_info.h"
#include "multiboot_cache_and_task_info.h"
#include "dma_copy_fill_wait_5.h"

extern Unk02098048 *p_mbi_param;

#include "main/halt_with_registers.h"

u32 mbi_power_save_mode = 1;
u16 gMultibootGameNameText[10] = {'m', 'u', 'l', 't', 'i', 'b', 'o', 'o', 't', 0};

void MBi_ParentCallback(WirelessMessage *a) {
    u32 c;
    u32 b;

    switch (a->mCommand) {
        case 0:
            if (a->mResultCode != 0) {
                p_mbi_param->mUnk_51c(0x100, a);
                return;
            }
            MBi_OnInitializeDone();
            return;
        case 29:
            if (a->mResultCode != 0) {
                p_mbi_param->mUnk_51c(0x100, a);
                return;
            }
            MBi_CheckWmErrcode(7, WM_SetParentParameter(MBi_ParentCallback, &p_mbi_param->mParentParameter));
            return;
        case 7:
            p_mbi_param->mUnk_51c(21, a);
            MBi_CheckWmErrcode(25, WM_SetBeaconIndication(MBi_ParentCallback, 1));
            return;
        case 25:
            if (a->mResultCode != 0) {
                p_mbi_param->mUnk_51c(0x100, a);
                return;
            }
            MBi_CheckWmErrcode(8, WMi_StartParentEx((void (*)(void *)) MBi_ParentCallback, mbi_power_save_mode));
            return;
        case 8:
            if (a->mResultCode != 0) {
                p_mbi_param->mUnk_51c(0x100, a);
                return;
            }
            switch (a->mReplyState) {
                case 0:
                    p_mbi_param->mUnk_52a = 0;
                    p_mbi_param->mUnk_528 = 0;
                    return;
                case 7:
                    if (p_mbi_param->mEndStarted == 1) {
                        return;
                    }
                    p_mbi_param->mUnk_52a |= 1 << a->mLength;
                    p_mbi_param->mUnk_51c(0, a);
                    if (p_mbi_param->mUnk_528 == 0 && mbc->mUnk_131c == 0) {
                        mbc->mUnk_131c = 1;
                        MBi_CheckWmErrcode(14, WM_StartMPEx((void (*)(void *)) MBi_ParentCallback,
                                                            p_mbi_param->mUnk_504, p_mbi_param->mUnk_51a,
                                                            (u32) p_mbi_param->mUnk_40, p_mbi_param->mUnk_518,
                                                            p_mbi_param->mUnk_52c == 0 ? 1 : 0, 0, 0, 0, 1, 1));
                        return;
                    }
                    if (MBi_IsSendEnabled() == 0) {
                        return;
                    }
                    p_mbi_param->mUnk_51c(25, 0);
                    return;
                case 9:
                    p_mbi_param->mUnk_52a &= ~(1 << a->mLength);
                    p_mbi_param->mUnk_51c(1, a);
                    return;
                case 2:
                    if (p_mbi_param->mEndStarted == 1) {
                        return;
                    }
                    p_mbi_param->mUnk_51c(28, a);
                    return;
                case 26:
                    return;
                default:
                    p_mbi_param->mUnk_51c(0x100, a);
                    return;
            }
        case 14:
            mbc->mUnk_131c = 0;
            switch (a->mState) {
                case 10:
                    p_mbi_param->mUnk_528 = 1;
                    p_mbi_param->mUnk_51c(25, 0);
                    return;
                case 11:
                    p_mbi_param->mUnk_51c(3, a->mRecvBuf);
                    return;
                default:
                    p_mbi_param->mUnk_51c(0x100, a);
                    return;
            }
        case 15:
            if (mbc->mUnk_74c8 != 0) {
                for (c = 0, b = 0; b < 15; b++) {
                    if (mbc->mChildState[b] != 0) {
                        c++;
                        if (c >= 2) {
                            break;
                        }
                    }
                }
                if (c == 1) {
                    OS_SpinWait(0x32c8);
                }
            }
            p_mbi_param->mUnk_50c = 0;
            if (a->mResultCode == 0) {
                p_mbi_param->mUnk_51c(2, a);
                p_mbi_param->mUnk_51c(25, 0);
            } else if (a->mResultCode == 10) {
                p_mbi_param->mUnk_51c(42, a);
            } else {
                p_mbi_param->mUnk_51c(19, a);
                p_mbi_param->mUnk_51c(25, 0);
            }
            return;
        case 1:
            if (mbc->mUnk_1320 == 0) {
                if (a->mResultCode != 0) {
                    p_mbi_param->mEndStarted = 0;
                    p_mbi_param->mUnk_51c(0x100, a);
                    return;
                }
                p_mbi_param->mUnk_52a = 0;
                p_mbi_param->mUnk_528 = 0;
                MBi_CheckWmErrcode(2, WM_End(MBi_ParentCallback));
                return;
            }
            WM_SetPortCallback(1, 0, 0);
            WM_SetIndCallback(0);
        case 2:
            if (a->mResultCode != 0) {
                p_mbi_param->mEndStarted = 0;
                p_mbi_param->mUnk_51c(0x100, a);
                return;
            }
            p_mbi_param->mUnk_50d = 0;
            mbc->mUnk_1316 = 0;
            p_mbi_param->mUnk_51c(17, a);
            return;
        case 13:
            if (a->mResultCode != 0) {
                return;
            }
            p_mbi_param->mUnk_52a &= ~a->mBusyRatio;
            return;
        case 0x80:
            switch (a->mState) {
                case 16:
                    p_mbi_param->mUnk_51c(29, a);
                    return;
                case 17:
                    p_mbi_param->mUnk_51c(31, a);
                    return;
                case 18:
                    p_mbi_param->mUnk_51c(32, a);
                    return;
                case 19:
                    p_mbi_param->mUnk_51c(33, a);
                    return;
                case 22:
                    HaltWithRegisters();
                    return;
                case 23:
                    break;
            }
            break;
        default:
            p_mbi_param->mUnk_51c(0x100, a);
            return;
    }
}
