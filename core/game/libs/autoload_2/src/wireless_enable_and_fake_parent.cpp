#include "coop.h"  // PORT: coop
#include "wireless_enable_and_fake_parent.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "wireless_init_and_command_send.h"
#include "file_archive_access.h"
#include "wireless_link_control.h"
#include "block_request_state_types.h"
#include "tick_counter.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "multiboot_task_thread_and_fake_parent.h"

#include "autoload_3/wireless_and_multiboot_state.h"
#include "autoload_3/multiboot_wireless_work_buffers.h"
#include "autoload_3/multiboot_fake_parent_game_infos.h"
#include "main/zero_rotation.h"
#include "types.h"

static inline BOOL func_02046090_inline(u64 a) {
    BOOL b;

    if (OS_GetTick() - a > gWirelessTimeoutTicks) {
        b = 1;
    } else {
        b = 0;
    }
    return b;
}

ParentEntry *RefreshFakeParentTables(void) {
    ParentEntry a;
    Unk0208e7e0 b;
    u16 i;
    if (gFakeScanState != 3) {
        i = 0;
        if (i < 4) {
            do {
                if (MB_FakeGetParentBssDesc(i, &a)) {
                    gScannedParentEntries[i] = a;
                } else {
                    MI_CpuFill8(&gScannedParentEntries[i], 0, sizeof(ParentEntry));
                }
                if (MB_FakeGetParentGameInfo(i, &b)) {
                    gFakeParentGameInfos[i] = b;
                } else {
                    MI_CpuFill8(&gFakeParentGameInfos[i], 0, sizeof(Unk0208e7e0));
                }
                i++;
            } while (i < 4);
        }
    }
    return gScannedParentEntries;
}

Unk0208e7e0 *GetFakeParentGameInfoTable(void) {
    return gFakeParentGameInfos;
}

BOOL TryEndFakeScanAndFreeBuffer(void) {
    u64 a;

    MB_FakeEndScan();
    a = OS_GetTick();
    while (GetFakeScanState() != 3) {
        if (func_02046090_inline(a)) {
            return 0;
        }
    }
    StartFakeChildEnd();
    a = OS_GetTick();
    while (GetFakeChildState() != 20) {
        if (func_02046090_inline(a)) {
            return 0;
        }
    }
    if (TryShutDownWireless() == 0) {
        return 0;
    }
    FreeToCurrentHeap(gFakeChildWorkBuffer);
    gFakeChildWorkBuffer = 0;
    return 1;
}

BOOL TryEntryToFakeParent(void *a) {
    u64 b;

    MB_FakeEndScan();
    b = OS_GetTick();
    while (GetFakeScanState() != 3) {
        if (func_02046090_inline(b)) {
            TryEndFakeScanAndFreeBuffer();
            return 0;
        }
    }
    if (MB_FakeEntryToParent((u32) a)) {
        return 1;
    }
    TryEndFakeScanAndFreeBuffer();
    return 0;
}

BOOL IsFakeChildState11(void) {
    return GetFakeChildState() == 11;
}

s32 IsFakeScanActive(void) {
    return gFakeScanActive;
}

BOOL IsFakeChildStateOneOfFour(void) {
    if (GetFakeChildState() == 4 || GetFakeChildState() == 3 || GetFakeChildState() == 6 || GetFakeChildState() == 19) {
        return 1;
    }
    return 0;
}

void SetWirelessEnabledFlag(WirelessMessage *) {
    gWirelessEnabledFlag = 1;
}

BOOL TryInitAndEnableWireless(void) {
    if (coop_linked) return gWirelessEnabledFlag = 1;  // PORT: coop
    if (WM_Init(gWirelessInitWork, 1) == 0) {
        if (WM_Enable(SetWirelessEnabledFlag) == 2) {
            return 1;
        }
        TryDisableAndFinishWireless();
    }
    return 0;
}

void ClearWirelessEnabledFlag(WirelessMessage *) {
    gWirelessEnabledFlag = 0;
}

BOOL TryDisableAndFinishWireless(void) {
    u64 a;

    if (coop_linked) return gWirelessEnabledFlag = 0, 1;  // PORT: coop
    if (gWirelessEnabledFlag != 0) {
        if (WM_Disable(ClearWirelessEnabledFlag) != 2) {
            return 0;
        }
        a = OS_GetTick();
        while (gWirelessEnabledFlag != 0) {
            if (func_02046090_inline(a)) {
                return 0;
            }
        }
    }
    return WM_Finish() == 0;
}

s32 IsWirelessEnabled(void) {
    return gWirelessEnabledFlag;
}

inline ZeroRotation::ZeroRotation() {
    mAngleX = 0;
    mAngleY = 0;
    mAngleZ = 0;
}

ZeroRotation gZeroRotation;
