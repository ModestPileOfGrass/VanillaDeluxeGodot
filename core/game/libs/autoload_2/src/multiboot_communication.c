#include "multiboot_communication.h"
#include "wireless_link_control.h"
#include "wireless_beacon_wep_settings.h"
#include "cpu_copy_clear_16.h"
#include "multiboot_child_port_message.h"
#include "multiboot_cache_and_task_info.h"
#include "cache_range_operations.h"
#include "multiboot_parent_state_machine_2.h"
#include "multiboot_beacon_and_game_info.h"

extern Unk02098048 *p_mbi_param;
#include "autoload_3/wireless_buffer_state.h"
#include "dma_copy_fill_wait_6.h"
#include "multiboot_communication_2.h"

#include "main/halt_with_registers.h"

u16 mbi_life_table_no __attribute__((aligned(4))) = 0xffff;
u16 mbi_life_mp __attribute__((aligned(4))) = 0x28;
u16 mbi_life_cam __attribute__((aligned(4))) = 0x28;
u16 mbi_life_frame __attribute__((aligned(4))) = 0xffff;
u16 *gMultibootGameNameCursor = gMultibootGameNameText;

void MBi_ChildCallback(WirelessMessage *result) {
    Unk02098048 *b;
    Unk02078f50E *f;
    s32 e;
    Unk02078f50E *c;

    b = p_mbi_param;
    switch (result->mCommand) {
        case 0:
            if (result->mResultCode != 0) {
                b->mUnk_51c(0x100, result);
                return;
            }
            b->mUnk_51c(21, result);
            MBi_CheckWmErrcode(29,
                          WM_SetLifeTime(MBi_ChildCallback, mbi_life_table_no, mbi_life_cam, mbi_life_frame,
                                         mbi_life_mp));
            return;
        case 29:
            if (result->mResultCode != 0) {
                b->mUnk_51c(0x100, result);
                return;
            }
            gScanParams.mScanBuf = b->mUnk_440;
            if (gScanParams.mChannel == 0) {
                gScanParams.mChannel = 1;
            }
            if (gScanParams.mMaxChannelTime == 0) {
                gScanParams.mMaxChannelTime = 200;
            }
            gScanParams.mUnk_08 = 0xff;
            gScanParams.mUnk_09 = 0xff;
            gScanParams.mUnk_0a = 0xff;
            gScanParams.mUnk_0b = 0xff;
            gScanParams.mUnk_0c = 0xff;
            gScanParams.mUnk_0d = 0xff;
            b->mUnk_5e4 = 1;
            b->mUnk_5e8 = 1;
            MBi_CheckWmErrcode(10, WM_StartScan((void (*)(void *))MBi_ChildCallback, &gScanParams));
            return;
        case 10:
            if (result->mResultCode != 0) {
                b->mUnk_51c(0x100, result);
                return;
            }
            switch (result->mReplyState) {
                case 3:
                    return;
                case 5:
                    f = b->mUnk_600;
                    for (e = 0; e < b->mUnk_5e0; e++) {
                        if (result->mMacAddress[0] == f[e].mUnk_c0.mMacAddress[0] &&
                            result->mMacAddress[1] == f[e].mUnk_c0.mMacAddress[1] &&
                            result->mMacAddress[2] == f[e].mUnk_c0.mMacAddress[2] &&
                            result->mMacAddress[3] == f[e].mUnk_c0.mMacAddress[3] &&
                            result->mMacAddress[4] == f[e].mUnk_c0.mMacAddress[4] &&
                            result->mMacAddress[5] == f[e].mUnk_c0.mMacAddress[5]) {
                            f[e].mUnk_c0.mGameInfoLength = result->mGameInfoLength;
                            f[e].mUnk_c0.mGameInfo = result->mGameInfo;
                            c = &b->mUnk_600[e];
                            DC_InvalidateRange(c, 0xc0);
                            MI_DmaCopy16(gDmaNo, b->mUnk_440, c, 0xc0);
                            b->mUnk_5ec = e;
                            goto done;
                        }
                    }
                    if (e < 16) {
                        c = &f[e];
                        b->mUnk_5e0 = e + 1;
                        MIi_CpuCopy16(result, &c->mUnk_c0, 0xb8);
                        c = &b->mUnk_600[e];
                        DC_InvalidateRange(c, 0xc0);
                        MI_DmaCopy16(gDmaNo, b->mUnk_440, c, 0xc0);
                        b->mUnk_5ec = e;
                    }
                done:
                    b->mUnk_51c(4, result);
                    if (b->mUnk_5e4 == 0) {
                        return;
                    }
                    if (b->mUnk_5e8 != 0) {
                        if (changeScanChannel((WMscanParam *) &gScanParams) == 0) {
                            MBi_CommEnd();
                        }
                    }
                    MBi_CheckWmErrcode(
                        10, WM_StartScan((void (*)(void *))MBi_ChildCallback, &gScanParams));
                    return;
                case 4:
                    b->mUnk_51c(5, result);
                    if (b->mUnk_5e4 == 0) {
                        return;
                    }
                    if (b->mUnk_5e8 != 0) {
                        if (changeScanChannel((WMscanParam *) &gScanParams) == 0) {
                            MBi_CommEnd();
                        }
                    }
                    MBi_CheckWmErrcode(
                        10, WM_StartScan((void (*)(void *))MBi_ChildCallback, &gScanParams));
                    return;
                default:
                    b->mUnk_51c(0x100, result);
                    return;
            }
        case 11:
            if (result->mResultCode != 0) {
                b->mUnk_51c(0x100, result);
                return;
            }
            MBi_CheckWmErrcode(12, WM_StartConnectEx((void (*)(void *)) MBi_ChildCallback, b->mUnk_520, 0, 1, 0));
            return;
        case 12:
            if (result->mResultCode != 0) {
                b->mUnk_5e0 = 0;
                b->mUnk_51c(11, result);
                return;
            }
            switch (result->mReplyState) {
                case 6:
                    b->mUnk_52a = 0;
                    b->mUnk_528 = 1;
                    return;
                case 7:
                    b->mUnk_5e2 = result->mBusyRatio;
                    b->mUnk_51c(6, result);
                    b->mUnk_52a = 1;
                    if (WM_SetPortCallback(1, (void (*)(void *)) ProcessMultiBootChildPortMessage, 0) != 0) {
                        return;
                    }
                    MBi_CheckWmErrcode(14,
                                       WM_StartMPEx((void (*)(void *)) MBi_ChildCallback, b->mUnk_504, b->mUnk_51a,
                                                    (u32) b->mUnk_40, b->mUnk_518, b->mUnk_52c == 0, 0, 0, 0, 1, 1));
                    return;
                case 9:
                    b->mUnk_51c(10, result);
                    b->mUnk_52a = 0;
                    b->mUnk_528 = 0;
                    return;
                case 26:
                    return;
                default:
                    b->mUnk_51c(0x100, result);
                    return;
            }
        case 14:
            switch (result->mState) {
                case 10:
                    b->mUnk_528 = 1;
                    if (MBi_IsSendEnabled() == 0) {
                        return;
                    }
                    b->mUnk_51c(25, 0);
                    return;
                case 12:
                    return;
                case 13:
                    return;
                default:
                    b->mUnk_51c(0x100, result);
                    return;
            }
        case 15:
            b->mUnk_50c = 0;
            if (result->mResultCode == 0) {
                b->mUnk_51c(8, result);
            } else if (result->mResultCode == 9) {
                b->mUnk_51c(41, result);
            } else {
                b->mUnk_51c(18, result);
            }
            b->mUnk_51c(25, 0);
            return;
        case 1:
            if (result->mResultCode != 0) {
                b->mEndStarted = 0;
                b->mUnk_51c(0x100, result);
                return;
            }
            b->mUnk_52a = 0;
            p_mbi_param->mUnk_528 = 0;
            MBi_CheckWmErrcode(2, WM_End(MBi_ChildCallback));
            return;
        case 2:
            if (result->mResultCode != 0) {
                b->mEndStarted = 0;
                b->mUnk_51c(0x100, result);
                return;
            }
            b->mUnk_50d = 0;
            mbc->mUnk_1316 = 0;
            b->mUnk_51c(17, result);
            return;
        case 21:
            if (MBi_IsSendEnabled() == 0) {
                return;
            }
            b->mUnk_51c(25, 0);
            return;
        case 0x80:
            switch (result->mState) {
                case 22:
                    HaltWithRegisters();
                    break;
                case 23:
                    break;
            }
            return;
        default:
            b->mUnk_51c(0x100, result);
            return;
    }
}
