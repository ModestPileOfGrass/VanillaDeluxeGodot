#include "coop.h"  // PORT: coop
#include "file_archive_access.h"
#include "scanned_parent_and_mp_flag.h"
#include "block_message_and_child_lookup.h"
#include "channel_measure_and_wireless_state.h"
#include "card_enable_and_lock.h"
#include "thread_scheduler_2.h"
#include "multiboot_parent_state_machine.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "wireless_link_control.h"
#include "wireless_system_commands.h"
#include "reset_interrupts_halt_5.h"
#include "key_sharing_start_and_entry.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "block_session_buffer_and_receive.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "child_bootable_and_pair_apply.h"
#include "file_archive_access_7.h"
#include "file_archive_access_6.h"
#include "overlay_rom_loader.h"
#include "dma_copy_fill_wait_5.h"
#include "file_handle_setup.h"
#include "block_request_and_port_messages.h"
#include "thread_scheduler_2.h"
#include "tick_counter_2.h"
#include "tick_counter.h"
#include "multiboot_parent_state_machine.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "cache_range_operations.h"
#include "autoload_3/wireless_and_multiboot_state.h"
#include "file_archive_access_5.h"
#include "file_archive_access_2.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "multiboot_beacon_and_game_info.h"
#include "wireless_key_data_sharing.h"
#include "hash_digest_and_scan_match.h"
#include "wireless_beacon_wep_settings.h"
#include "card_backup_identify_and_requests.h"
#include "lock_id_get.h"
#include "lock_id_release_and_owner.h"

#include "autoload_3/multiboot_parent_state.h"
#include "autoload_3/multiboot_fake_parent_game_infos.h"
#include "autoload_3/multiboot_scan_parameters_and_shared_records.h"
#include "archive_load_and_table_reading.h"
#include "heap_block_free_and_resize.h"
#include "parent_start_and_heap_forwarding.h"
#include "cache_all_ops_and_dma_start.h"
extern const u8 gBlockRegisterZeroBytes[0x20] = {0};
u8 gParentMaxEntry = 3;
u16 gParticipantCount = 1;
u16 gFakeScanState = 2;
u16 gParentChannelValue = 0xffff;
u32 gFakeChildState = 20;
u16 *gParentStateFieldPtrTable[6] = {&gMultiBootParentState.mUnk_02, &gMultiBootParentState.mUnk_04,
                         &gMultiBootParentState.mUnk_06, &gMultiBootParentState.mUnk_08,
                         &gMultiBootParentState.mUnk_0a, &gMultiBootParentState.mUnk_0c};

#include "autoload_3/backup_block_string.h"
#include "autoload_3/multiboot_wireless_work_buffers.h"
#include "main/halt_screen_and_irq_wait.h"
#include "signed_unsigned_division.h"




static inline u32 func_02046644_inline(u64 t) {
    if (OS_GetTick() - t > gWirelessTimeoutTicks) {
        return 1;
    }
    return 0;
}

typedef struct Unk02046644 {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u8 mUnk_02[0x14];
    /* 16 */ OwnerInfo mUnk_16;
} Unk02046644;

u32 ReadBackupBlockWithFallback(u8 *buffer, u32 size, u32 blockNumber) {
    u8 d[10];
    s32 g;
    u32 e;
    u32 h;
    u32 f;
    u32 i;
    u16 s;
    u8 *q;
    u32 n;
    u16 j;
    u8 *k;
    u8 *l = 0;
    s32 m;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        return 1;
    }
    e = CARD_GetBackupTotalSize() >> 1;
    blockNumber = blockNumber << 7;
    if (e <= blockNumber) {
        return 1;
    }
    if (size > e - blockNumber - 10) {
        return 1;
    }
    g = OS_GetLockID();
    if (g == -3) {
        return 1;
    }
    h = 0;
    CARD_LockBackup(g);
    if (CARDi_RequestStreamCommand(blockNumber, (u32) d, 10, h, NULL, 0, 6, 1, 0) != 1 ||
        CARDi_RequestStreamCommand(blockNumber + 10, (u32) buffer, size, h, NULL, 0, 6, 1, 0) != 1) {
        h = 1;
    }
    CARD_UnlockBackup(g);
    j = d[0] & 0xff | d[1] << 8 & 0xff00;
    i = 0;
    f = i;
    if (h == 0) {
        k = d;
        l = gBackupBlockString;
        f = 1;
        for (; i < 8; i++, k++, l++) {
            if (*l != k[2]) {
                f = 0;
                break;
            }
        }

        if (f != 0) {
            s = 0;
            q = gBackupBlockString;
            for (n = 0; n < 8; n++, q++) {
                s += *q;
            }
            for (n = 0; n < size; n++) {
                s = ((s << 1) & 0xfffe) | ((s >> 15) & 1);
                s = s ^ (buffer[n] & 0xff);
            }
            if (s == j) {
                OS_ReleaseLockID(g);
                return 0;
            }
        }
    }
    CARD_LockBackup(g);
    h = e + blockNumber;
    if (CARDi_RequestStreamCommand(h, (u32) d, 10, 0, NULL, 0, 6, 1, 0) != 1 ||
        CARDi_RequestStreamCommand(h + 10, (u32) buffer, size, 0, NULL, 0, 6, 1, 0) != 1) {
        CARD_UnlockBackup(g);
        OS_ReleaseLockID(g);
        return 1;
    }
    CARD_UnlockBackup(g);
    j = d[0] & 0xff | d[1] << 8 & 0xff00;
    k = d;
    l = gBackupBlockString;
    for (i = 0; i < 8; i++, k++, l++) {
        if (*l != k[2]) {
            OS_ReleaseLockID(g);
            return (f != 0) ? (2) : (3);
        }
    }

    s = 0;
    q = gBackupBlockString;
    for (n = 0; n < 8; n++, q++) {
        s += *q;
    }
    for (n = 0; n < size; n++) {
        s = ((s << 1) & 0xfffe) | ((s >> 15) & 1);
        s = s ^ (buffer[n] & 0xff);
    }
    if (s == j) {
        CARD_LockBackup(g);
        CARDi_RequestStreamCommand((s32) d, blockNumber, 10, 0, NULL, 0, 8, 10, 2);
        CARDi_RequestStreamCommand((u32) buffer, blockNumber + 10, size, 0, NULL, 0, 8, 10, 2);
        CARD_UnlockBackup(g);
        OS_ReleaseLockID(g);
        return 0;
    }
    OS_ReleaseLockID(g);
    return 2;
}

void *AllocFromCurrentHeapViaAllocFromHeap(u32 a) {
    return AllocFromHeap(gCurrentHeap, a);
}

void FreeToCurrentHeapViaWrapper(void *a) {
    FreeToHeapWrapper(gCurrentHeap, a);
}

void *ForwardAllocFromCurrentHeap(u32 a) {
    return AllocFromCurrentHeapViaAllocFromHeap(a);
}

void *AllocBufferFromCurrentHeap(u32 a) {
    return AllocFromCurrentHeapViaAllocFromHeap(a);
}

void operator delete(void *a) {
    FreeToCurrentHeapViaWrapper(a);
}

static inline u32 func_02046c88_inline(void) {
    return SYSTEM_WORK_PTR->mWmBootBuf.mBootType == 2;
}

void ForwardFreeToCurrentHeap(void *a) {
    FreeToCurrentHeapViaWrapper(a);
}

void SetWirelessState(s32 state) {
    gWirelessState = state;
}

void RecordFirstWirelessResult(s32 result) {
    if ((u32) (gWirelessState - 9) > 1) {
        gWirelessResult = result;
    }
}

u32 TrySetParentParameter(void) {
    s32 a;

    SetWirelessState(3);
    a = WM_SetParentParameter(ProcessSetParentParameterMessage, &gParentParameter);
    if (a == 2) {
        return 1;
    }
    RecordFirstWirelessResult(a);
    SetWirelessState(9);
    return 0;
}

void ProcessSetParentParameterMessage(WirelessMessage *a) {
    if (a->mResultCode != 0) {
        RecordFirstWirelessResult(a->mResultCode);
        SetWirelessState(9);
        return;
    }
    if (gParentWepKeyCallback != 0) {
        if (TrySetParentWepKey() != 0) {
            return;
        }
        SetWirelessState(9);
    } else {
        if (TryStartParent() != 0) {
            return;
        }
        SetWirelessState(9);
    }
}

u32 TrySetParentWepKey(void) {
    s32 a;

    SetWirelessState(3);
    a = WM_SetWEPKey(ProcessSetParentWepKeyMessage, gParentWepKeyCallback(gWepKeyBuffer, &gParentParameter), gWepKeyBuffer);
    if (a == 2) {
        return 1;
    }
    RecordFirstWirelessResult(a);
    SetWirelessState(9);
    return 0;
}

void ProcessSetParentWepKeyMessage(WirelessMessage *a) {
    if (a->mResultCode != 0) {
        RecordFirstWirelessResult(a->mResultCode);
        SetWirelessState(9);
        return;
    }
    if (TryStartParent() != 0) {
        return;
    }
    SetWirelessState(9);
}

u32 TryStartParent(void) {
    s32 a;

    if ((u32) (gWirelessState - 4) <= 2) {
        return 1;
    }
    a = WM_StartParent((void (*)(void *)) ProcessStartParentMessage);
    if (a != 2) {
        RecordFirstWirelessResult(a);
        return 0;
    }
    gConnectMessageValue = 0;
    gIndexBitMask = 1;
    return 1;
}

void ProcessStartParentMessage(Unk0204baf0 *a) {
    u16 b;
    u32 d;
    s32 c;

    b = 1 << a->mUnk_10;
    d = a->mUnk_02;
    if (d != 0) {
        RecordFirstWirelessResult(d);
        SetWirelessState(9);
        return;
    }
    switch (a->mUnk_08) {
    case 7:
        if (gConnectMessageCallback != 0 && gConnectMessageCallback(a) == 0) {
            c = WM_Disconnect(NULL, a->mUnk_10);
            if (c != 2) {
                RecordFirstWirelessResult(c);
                SetWirelessState(9);
            }
        } else {
            gIndexBitMask |= b;
        }
        break;
    case 9:
        gUnreadStoredMessageField = a->mUnk_12;
        gIndexBitMask = gIndexBitMask & (~b);
        break;
    case 0:
        if (TryStartParentMp() == 0) {
            SetWirelessState(9);
        }
        break;
    case 2:
    case 26:
        break;
    }
}

u32 TryStartParentMp(void) {
    s32 a;

    if ((u32) (gWirelessState - 4) <= 2) {
        return 1;
    }
    SetWirelessState(4);
    a = StartMpWithDefaultOptions((void (*)(void *)) ProcessParentSharingMessage, gReceiveBuffer, gReceiveBufferSize,
                                  (u32) gSendBuffer, gSendBufferSize, 1);
    if (a == 2) {
        return 1;
    }
    RecordFirstWirelessResult(a);
    return 0;
}

void ProcessParentSharingMessage(WirelessMessage *a) {
    s32 b;

    if (a->mResultCode != 0) {
        RecordFirstWirelessResult(a->mResultCode);
        SetWirelessState(9);
        return;
    }
    switch (a->mState) {
    case 10:
        if (gConnectionKind == 2) {
            if (gWirelessState == 4) {
                if (TryStartParentKeySharing() != 0) {
                    return;
                }
                SetWirelessState(9);
                return;
            }
            if (gWirelessState == 6) {
                return;
            }
        } else if (gConnectionKind == 4) {
            b = WM_StartDataSharing(&gDataSharingInfo, 13, 15, 62, 1);
            if (b != 0) {
                RecordFirstWirelessResult(b);
                SetWirelessState(9);
            } else {
                SetWirelessState(5);
            }
            return;
        }
        SetWirelessState(4);
        break;
    case 11:
    case 12:
    case 13:
        break;
    }
}

u32 TryStartParentKeySharing(void) {
    s32 a;

    SetWirelessState(6);
    a = WM_StartKeySharing(&gKeySharingInfo, 13);
    if (a == 0) {
        return 1;
    }
    RecordFirstWirelessResult(a);
    return 0;
}

u32 TryEndParentKeySharingAndMp(void) {
    s32 a;

    a = WM_EndKeySharing(&gKeySharingInfo);
    if (a != 0) {
        RecordFirstWirelessResult(a);
        return 0;
    }
    if (TryEndParentMp() != 0) {
        return 1;
    }
    ResetWirelessOrSetStateTen();
    return 0;
}

BOOL TryEndParentMp(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_EndMP(ProcessEndParentMpMessage);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessEndParentMpMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        ResetWirelessOrSetStateTen();
        return;
    }
    if (TryEndParent() != 0) {
        return;
    }
    ResetWirelessOrSetStateTen();
}

BOOL TryEndParent(void) {
    s32 r;

    r = WM_EndParent(ProcessEndParentMessage);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessEndParentMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        return;
    }
    SetWirelessState(1);
}

void SetScanGameInfoCheckFlag(void) {
    gScanGameInfoCheckFlag = 1;
}

BOOL TryStartScanForParent(void (*messageHandler)(void *), u16 *b, u16 c) {
    SetWirelessState(2);
    gScanMatchCallback = messageHandler;
    gScanFixedChannel = c;
    gScanParameterBlock.mUnk_04 = 0;
    gEndScanOnMatchFlag = 0;
    gScanParameterBlock.mUnk_0c = b[2];
    gScanParameterBlock.mUnk_0a = b[1];
    gScanParameterBlock.mUnk_08 = b[0];
    if (TryStartScanOnNextChannel() != 0) {
        return 1;
    }
    SetWirelessState(9);
    return 0;
}

BOOL TryStartScanOnNextChannel(void) {
    s32 r;
    u16 c = WM_GetAllowedChannel();
    u16 t;
    if (c == 0x8000) {
        RecordFirstWirelessResult(3);
        return 0;
    }
    if (c == 0) {
        RecordFirstWirelessResult(0x16);
        return 0;
    }
    t = gScanFixedChannel;
    if (t == 0) {
        do {
            (&gScanParameterBlock)->mUnk_04 = ((Unk0204ae54C *) (&gScanParameterBlock))->mUnk_04 + 1;
            if (gScanParameterBlock.mUnk_04 > 16) {
                gScanParameterBlock.mUnk_04 = 1;
            }
        } while ((c & 1 << gScanParameterBlock.mUnk_04 - 1) == 0);
    } else {
        gScanParameterBlock.mUnk_04 = t;
    }
    gScanParameterBlock.mUnk_06 = WM_GetDispersionScanPeriod();
    gScanParameterBlock.mUnk_00 = gParentDescriptionBuffer;
    r = WM_StartScan((void (*)(void *)) ProcessStartScanMessage, (ScanParam *) &gScanParameterBlock);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessStartScanMessage(Unk0204ae54 *m) {
    if (m->mUnk_02 != 0) {
        RecordFirstWirelessResult(m->mUnk_02);
        SetWirelessState(9);
        return;
    }
    if (gWirelessState != 2) {
        if (TryEndScan() != 0) {
            return;
        }
        SetWirelessState(9);
        return;
    }
    if (m->mUnk_08 == 3) {
        return;
    }
    if (m->mUnk_08 != 4 && m->mUnk_08 == 5) {
        DC_InvalidateRange(gParentDescriptionBuffer, 0xc0);
        if (gScanGameInfoCheckFlag != 0 && IsScanGameInfoMatch((Unk0207ce20 *) gParentDescriptionBuffer) != 0) {
            if (gScanMatchCallback != 0) {
                gScanMatchCallback(gParentDescriptionBuffer);
            }
        } else if (m->mUnk_36 >= 8 && m->mUnk_3c == gParentParameter.mGgid && (m->mUnk_43 & 3) == 1) {
            if (gScanMatchCallback != 0) {
                gScanMatchCallback(gParentDescriptionBuffer);
            }
            if (gEndScanOnMatchFlag != 0) {
                if (TryEndScan() != 0) {
                    return;
                }
                SetWirelessState(9);
                return;
            }
        }
    }
    if (TryStartScanOnNextChannel() != 0) {
        return;
    }
    SetWirelessState(9);
}

static inline BOOL func_020473bc_inline(u64 t) {
    BOOL r;

    if (OS_GetTick() - t > gWirelessTimeoutTicks) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

static inline BOOL func_0204785c_inline(u64 t) {
    BOOL r;

    if (OS_GetTick() - t > 0x4fe752) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

static inline BOOL func_020472a8_inline(ParentEntry *a, ParentEntry *b) {
    BOOL r;

    if (a->mUnk_04[0] == b->mUnk_04[0] && a->mUnk_04[1] == b->mUnk_04[1] && a->mUnk_04[2] == b->mUnk_04[2] &&
        a->mUnk_04[3] == b->mUnk_04[3] && a->mUnk_04[4] == b->mUnk_04[4] && a->mUnk_04[5] == b->mUnk_04[5]) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

BOOL MoveWirelessStateTwoToThree(void) {
    if (gWirelessState != 2) {
        return 0;
    }
    SetWirelessState(3);
    return 1;
}

BOOL TryEndScan(void) {
    s32 r;

    r = WM_EndScan(ProcessEndScanMessage);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessEndScanMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        return;
    }
    SetWirelessState(1);
    if (gEndScanOnMatchFlag == 0) {
        return;
    }
    if (gChildWepKeyCallback != 0) {
        if (TrySetChildWepKey() != 0) {
            return;
        }
        SetWirelessState(9);
        return;
    }
    if (TryStartConnect() != 0) {
        return;
    }
    SetWirelessState(9);
}

BOOL TrySetChildWepKey(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_SetWEPKey(ProcessSetChildWepKeyMessage, (u32) gChildWepKeyCallback(gWepKeyBuffer, gParentDescriptionBuffer), gWepKeyBuffer);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    SetWirelessState(9);
    return 0;
}

void ProcessSetChildWepKeyMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        SetWirelessState(9);
        return;
    }
    if (TryStartConnect() != 0) {
        return;
    }
    SetWirelessState(9);
}

BOOL TryStartConnect(void) {
    s32 r;
    u16 f;

    if ((u32) (gWirelessState - 4) <= 2) {
        return 1;
    }
    SetWirelessState(3);
    f = gChildWepKeyCallback != 0 ? 1 : 0;
    r = WM_StartConnectEx((void (*)(void *)) ProcessStartConnectMessage, (u16 *) gParentDescriptionBuffer, NULL, 1, f);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessStartConnectMessage(Unk0204ae54 *m) {
    if (m->mUnk_02 != 0) {
        RecordFirstWirelessResult(m->mUnk_02);
        if (m->mUnk_02 == 12) {
            SetWirelessState(9);
            return;
        }
        if (m->mUnk_02 == 11) {
            SetWirelessState(9);
            return;
        }
        if (m->mUnk_02 == 1) {
            SetWirelessState(8);
            return;
        }
        SetWirelessState(9);
        return;
    }
    if (m->mUnk_08 == 8) {
        return;
    }
    if (m->mUnk_08 == 7) {
        SetWirelessState(4);
        if (TryStartChildKeySharingMp() != 0) {
            gConnectMessageValue = m->mUnk_0a;
            return;
        }
        SetWirelessState(3);
        return;
    }
    if (m->mUnk_08 == 6) {
        return;
    }
    if (m->mUnk_08 == 9) {
        gUnreadStoredMessageField = m->mUnk_0c;
        RecordFirstWirelessResult(20);
        SetWirelessState(9);
        return;
    }
    if (m->mUnk_08 == 26) {
        return;
    }
    SetWirelessState(9);
}

BOOL TryStartChildKeySharingMp(void) {
    s32 r;

    r = StartMpWithDefaultOptions((void (*)(void *)) ProcessChildSharingMessage, gReceiveBuffer, gReceiveBufferSize,
                                  (u32) gSendBuffer, gSendBufferSize, 1);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessChildSharingMessage(WirelessMessage *m) {
    u16 e = m->mResultCode;
    s32 r;

    if (e != 0) {
        if (e == 15) {
            return;
        }
        if (e == 9) {
            return;
        }
        if (e == 13) {
            return;
        }
        RecordFirstWirelessResult(e);
        ResetWirelessOrSetStateTen();
        return;
    }
    switch (m->mState - 10) {
    case 0:
        if (gConnectionKind == 3) {
            if (gWirelessState == 6) {
                return;
            }
            if (gWirelessState == 4) {
                if (TryStartChildKeySharing() != 0) {
                    return;
                }
                EndConnectionByConnectionKind();
                return;
            }
        } else if (gConnectionKind == 5) {
            r = WM_StartDataSharing(&gDataSharingInfo, 13, 15, 62, 1);
            if (r != 0) {
                RecordFirstWirelessResult(r);
                EndConnectionByConnectionKind();
                return;
            }
            SetWirelessState(5);
            return;
        }
        SetWirelessState(4);
        return;
    case 1:
    case 2:
    case 3:
    default:
        return;
    }
}

BOOL TryStartChildKeySharing(void) {
    s32 r;

    if (gWirelessState == 6) {
        return 1;
    }
    if (gWirelessState != 4) {
        return 0;
    }
    SetWirelessState(6);
    r = WM_StartKeySharing(&gKeySharingInfo, 13);
    if (r == 0) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

BOOL TryEndChildKeySharingAndMp(void) {
    s32 r;

    if (gWirelessState != 6) {
        return 0;
    }
    SetWirelessState(3);
    r = WM_EndKeySharing(&gKeySharingInfo);
    if (r != 0) {
        RecordFirstWirelessResult(r);
        return 0;
    }
    return TryEndChildMp() != 0;
}

BOOL TryEndChildMp(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_EndMP(ProcessEndChildMpMessage);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessEndChildMpMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        EndConnectionByConnectionKind();
        return;
    }
    if (TryDisconnectFromParent() != 0) {
        return;
    }
    SetWirelessState(9);
}

BOOL TryDisconnectFromParent(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_Disconnect((void (*)(void *)) ProcessDisconnectMessage, 0);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    ResetWirelessOrSetStateTen();
    return 0;
}

void ProcessDisconnectMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        RecordFirstWirelessResult(m->mResultCode);
        return;
    }
    SetWirelessState(1);
}

BOOL TryResetWireless(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_Reset(ProcessResetMessage);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ProcessResetMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        SetWirelessState(9);
        RecordFirstWirelessResult(m->mResultCode);
        return;
    }
    SetWirelessState(1);
}

void ProcessEndWirelessMessage(WirelessMessage *m) {
    if (m->mResultCode != 0) {
        SetWirelessState(10);
        return;
    }
    SetWirelessState(0);
}

void SetParentGgid(u32 ggid) {
    gParentParameter.mGgid = ggid;
}

void SetParentUserGameInfo(u32 userGameInfo, u16 length) {
    gParentParameter.mUserGameInfo = (struct UserGameInfo *) userGameInfo;
    gParentParameter.mUserGameInfoLength = length;
}

u16 GetIndexBitMask(void) {
    return gIndexBitMask;
}

static inline void func_02047f30_inline(void *a) {
    if (a) {
        u32 s = OS_DisableInterrupts();
        gBlockSession->mUnk_14(gBlockSession->mUnk_18, 0, a);
        OS_RestoreInterrupts(s);
    }
}

s32 GetWirelessState(void) {
    return gWirelessState;
}

BOOL TryStartMeasureWithMacSeed(void) {
    u16 mac[3];
    s32 r;
    u32 a;
    OS_GetMacAddress(mac);
    a = ((OSSystemWork *) HW_PTR(0x027ffc00))->mVblankCount;
    gChannelPickSeed = mac[0] + a + mac[1] + mac[2];
    gChannelPickSeed = gChannelPickSeed * 0x10dcd + 0x3039;
    gPickedChannel = 0;
    gLowestMeasuredValue = 101;
    SetWirelessState(3);
    r = MeasureNextAllowedChannel(1);
    if (r == 24) {
        RecordFirstWirelessResult(24);
        SetWirelessState(9);
        return 0;
    }
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    SetWirelessState(9);
    return 0;
}

u16 MeasureNextAllowedChannel(u16 channel) {
    u16 allowedChannels = WM_GetAllowedChannel();

    if (allowedChannels == 0x8000) {
        RecordFirstWirelessResult(3);
        SetWirelessState(9);
        return 3;
    }
    if (allowedChannels == 0) {
        RecordFirstWirelessResult(0x16);
        SetWirelessState(9);
        return 24;
    }
    if (((1 << (channel - 1)) & allowedChannels) == 0) {
        do {
            channel = channel + 1;
            if (channel > 16) {
                return 24;
            }
        } while (((1 << (channel - 1)) & allowedChannels) == 0);
    }
    return StartChannelMeasurement((void (*)(void *)) ProcessMeasureChannelMessage, channel);
}

void ProcessMeasureChannelMessage(Unk0204a1ccE *a) {
    u16 b = a->mUnk_02;
    u16 c;
    u16 d;
    s32 r;

    if (b != 0) {
        RecordFirstWirelessResult(b);
        SetWirelessState(9);
        return;
    }
    c = a->mUnk_08;
    d = a->mUnk_0a;
    if (gLowestMeasuredValue > d) {
        gLowestMeasuredValue = d;
        gLowestMeasuredChannelMask = 1 << (c - 1);
    } else if (gLowestMeasuredValue == d) {
        gLowestMeasuredChannelMask |= 1 << (c - 1);
    }
    r = MeasureNextAllowedChannel(c + 1);
    if (r == 24) {
        SetWirelessState(7);
        return;
    }
    if (r == 2) {
        return;
    }
    SetWirelessState(9);
}

s32 StartChannelMeasurement(void (*messageHandler)(void *), s32 channel) {
    return WM_MeasureChannel(messageHandler, 3, 17, channel, 30);
}

u16 PickChannelFromLowestMeasured(void) {
    SetWirelessState(1);
    gPickedChannel = PickRandomChannelFromMask(gLowestMeasuredChannelMask);
    return gPickedChannel;
}

s16 PickRandomChannelFromMask(u16 a) {
    s16 i;
    s16 r = 0;
    u16 n = 0;
    u16 k;
    u32 s;
    for (i = 0; i < 16; i++) {
        if (a & 1 << i) {
            r = i + 1;
            n++;
        }
    }

    if (n <= 1) {
        return r;
    }
    s = gChannelPickSeed * 0x10dcd + 0x3039;
    gChannelPickSeed = s;
    k = n * (s & 0xff) >> 8;
    for (i = 0; i < 16; i++) {
        if (a & 1) {
            if (k == 0) {
                return i + 1;
            }
            k--;
        }
        a >>= 1;
    }

    return 0;
}


BOOL ClearWirelessSizesAndInitialize(void) {
    gReceiveBufferSize = 0;
    gSendBufferSize = 0;
    gUnreadClearedWithSendBufferSize = 0;
    gConnectMessageValue = 0;
    gIndexBitMask = 1;
    gWirelessResult = 0;
    gParentParameter.mUserGameInfo = 0;
    gParentParameter.mUserGameInfoLength = 0;
    gConnectMessageCallback = 0;
    if (TryInitializeWireless() != 0) {
        return 1;
    }
    return 0;
}

void HaltOnIndicationCode(Unk0204a1ccE *a) {
    if (a->mUnk_02 != 8) {
        return;
    }
    SetWirelessState(9);
    HaltWithRegisters();
}

BOOL TryInitializeWireless(void) {
    s32 r;

    SetWirelessState(3);
    r = WM_Initialize(gWirelessInitWork, ProcessInitializeMessage, 1);
    if (r == 2) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    SetWirelessState(10);
    return 0;
}

void ProcessInitializeMessage(WirelessMessage *a) {
    s32 r;

    if (a->mResultCode != 0) {
        RecordFirstWirelessResult(a->mResultCode);
        SetWirelessState(10);
        return;
    }
    r = WM_SetIndCallback((void (*)(void *)) HaltOnIndicationCode);
    if (r != 0) {
        RecordFirstWirelessResult(r);
        SetWirelessState(10);
        return;
    }
    SetWirelessState(1);
}

BOOL TrySetupParentParameter(s32 kind, u16 groupId, u16 channel) {
    gReceiveBufferSize = 0x200;
    gSendBufferSize = 0x100;
    gConnectionKind = kind;
    SetWirelessState(3);
    gParentParameter.mTgid = groupId;
    gParentParameter.mChannel = channel;
    gParentParameter.mBeaconPeriod = WM_GetDispersionBeaconPeriod();
    gParentParameter.mEntryFlag = 1;
    gParentParameter.mParentMaxSize = 0xfc;
    gParentParameter.mChildMaxSize = 0x3e;
    gParentParameter.mMaxEntry = gParentMaxEntry;
    gParentParameter.mCsFlag = 0;
    gParentParameter.mMultiBootFlag = 0;
    gParentParameter.mKsFlag = (kind == 2);
    if (kind == 0 || kind == 2 || kind == 4) {
        return TrySetParentParameter();
    }
    return 0;
}

BOOL TryConnectToParent(s32 kind, void *parentDescription) {
    gReceiveBufferSize = 0x280;
    gSendBufferSize = 0x40;
    gConnectionKind = kind;
    SetWirelessState(3);
    if (kind == 1 || kind == 3 || kind == 5) {
        MI_CpuCopy8(parentDescription, gParentDescriptionBuffer, 0xc0);
        DC_FlushRange(gParentDescriptionBuffer, 0xc0);
        DC_WaitWriteBufferEmpty();
        if (gChildWepKeyCallback != 0) {
            return TrySetChildWepKey();
        }
        return TryStartConnect();
    }
    return 0;
}

void SetConnectMessageCallback(s32 a) {
    gConnectMessageCallback = (s32 (*)(Unk0204baf0 *)) a;
}

s32 GetSharedDataAddress(s32 a) {
    return (s32)WM_GetSharedDataAddress(&gDataSharingInfo, (WMDataSet *)gDataSharingDataSet, a);
}

BOOL TryStepDataSharing(u8 *a) {
    s32 r = WM_StepDataSharing(&gDataSharingInfo, a, gDataSharingDataSet);

    if (r == 7) {
        return 1;
    }
    if (r == 5) {
        RecordFirstWirelessResult(r);
        return 0;
    }
    if (r == 0) {
        return 1;
    }
    RecordFirstWirelessResult(r);
    return 0;
}

void ResetWirelessOrSetStateTen(void) {
    if (TryResetWireless() != 0) {
        return;
    }
    SetWirelessState(10);
}

void EndConnectionByConnectionKind(void) {
    u32 s = gWirelessState;

    if (s == 1) {
        return;
    }
    if (s != 6 && s != 5 && s != 4) {
        SetWirelessState(3);
        ResetWirelessOrSetStateTen();
        return;
    }
    SetWirelessState(3);
    switch (gConnectionKind) {
    case 3:
        if (TryEndChildKeySharingAndMp() != 0) {
            return;
        }
        ResetWirelessOrSetStateTen();
        break;
    case 1:
    case 5:
        if (TryEndChildMp() != 0) {
            return;
        }
        ResetWirelessOrSetStateTen();
        break;
    case 2:
        if (TryEndParentKeySharingAndMp() != 0) {
            return;
        }
        ResetWirelessOrSetStateTen();
        break;
    case 0:
    case 4:
        if (TryEndParentMp() != 0) {
            return;
        }
        ResetWirelessOrSetStateTen();
        break;
    }
}

BOOL TryEndWireless(void) {
    SetWirelessState(3);
    if (WM_End(ProcessEndWirelessMessage) == 2) {
        return 1;
    }
    SetWirelessState(9);
    return 0;
}

u16 GetConnectMessageValue(void) {
    return gConnectMessageValue;
}

void SetupMultiBootParent(s32 a, s32 b) {
    Unk0204a1ccB x;
    Unk0204a1ccC o;

    OS_GetOwnerInfo((OwnerInfo *)&o);
    x.mUnk_00 = (x.mUnk_00 & ~0xf) | (o.mUnk_01 & 0xf);
    x.mUnk_01 = o.mUnk_18;
    MI_CpuCopy8(o.mUnk_04, x.mUnk_02, o.mUnk_18 * 2);
    x.mUnk_00 &= ~0xf0;
    u16 *q1 = x.mUnk_16;
    q1[0] = 0;
    q1[1] = 0;
    q1[2] = 0;
    q1[3] = 0;
    q1[4] = 0;
    q1[5] = 0;
    q1[6] = 0;
    gMultiBootParentState.mUnk_00 = x.mUnk_16[0];
    gMultiBootParentState.mUnk_02 = x.mUnk_16[1];
    gMultiBootParentState.mUnk_04 = x.mUnk_16[2];
    gMultiBootParentState.mUnk_06 = x.mUnk_16[3];
    gMultiBootParentState.mUnk_08 = x.mUnk_16[4];
    gMultiBootParentState.mUnk_0a = x.mUnk_16[5];
    gMultiBootParentState.mUnk_0c = x.mUnk_16[6];
    gMultiBootInitBuffer = AllocFromHeapEx(gSavedCurrentHeap, 0xc000, 32);
    if (MB_Init((u32) gMultiBootInitBuffer, (MBUserInfo *) &x, a, b, 1) != 0) {
        HaltWithRegisters();
    }
    MB_SetParentCommParam(0x100, 3);
    MB_CommSetParentStateCallback((void (*)(s32, s32, s32)) ProcessMultiBootParentState);
    SetMultiBootParentState(1);
}

void StartMultiBootParentAndRegisterFile(const u8 **a, u16 b) {
    SetMultiBootParentState(2);
    if (MB_StartParent(b) != 0) {
        SetMultiBootParentState(7);
        return;
    }
    if (TryRegisterMultiBootFile(a) != 0) {
        return;
    }
    HaltWithRegisters();
}



BOOL TryRegisterMultiBootFile(const u8 **a) {
    FSFile f;
    FSFile *h;
    BOOL r = 0;
    u32 n;

    if (*a == 0) {
        h = 0;
    } else {
        FS_InitFile(&f);
        if (FS_OpenFile(&f, *a) == 0) {
            return 0;
        }
        h = &f;
    }
    n = MB_GetSegmentLength(h);
    if (n != 0) {
        gMultiBootSegmentBuffer = AllocFromHeapEx(gSavedCurrentHeap, n, 32);
        if (gMultiBootSegmentBuffer != 0) {
            if (MB_ReadSegment(h, (SegmentBuffer *) gMultiBootSegmentBuffer, n) != 0) {
                if (MB_RegisterFile((u8 *) a, (SegmentBuffer *) gMultiBootSegmentBuffer) != 0) {
                    r = 1;
                }
            }
            if (r == 0) {
                FreeToHeap(gSavedCurrentHeap, gMultiBootSegmentBuffer);
            }
        }
    }
    if (h == &f) {
        FS_CloseFile(&f);
    }
    return r;
}

void ApplyPairOneOrDropChild(s32 a) {
    u32 i;
    u16 m;

    if (MB_CommResponseRequest(a, 1) == 0) {
        m = ~(1 << a);
        i = OS_DisableInterrupts();
        gMultiBootParentState.mUnk_02 &= m;
        gMultiBootParentState.mUnk_04 &= m;
        gMultiBootParentState.mUnk_06 &= m;
        gMultiBootParentState.mUnk_08 &= m;
        gMultiBootParentState.mUnk_0a &= m;
        gMultiBootParentState.mUnk_0c &= m;
        OS_RestoreInterrupts(i);
        MB_DisconnectChild(a);
        return;
    }
}

void ApplyPairZeroAndForgetChild(s32 a) {
    u16 m;
    u32 i;

    if (MB_CommResponseRequest(a, 0) == 0) {
        m = ~(1 << a);
        i = OS_DisableInterrupts();
        gMultiBootParentState.mUnk_02 &= m;
        gMultiBootParentState.mUnk_04 &= m;
        gMultiBootParentState.mUnk_06 &= m;
        gMultiBootParentState.mUnk_08 &= m;
        gMultiBootParentState.mUnk_0a &= m;
        gMultiBootParentState.mUnk_0c &= m;
        OS_RestoreInterrupts(i);
        MB_DisconnectChild(a);
        return;
    }
    i = OS_DisableInterrupts();
    gMultiBootParentState.mUnk_04 &= ~(1 << a);
    gMultiBootParentState.mUnk_02 &= ~(1 << a);
    OS_RestoreInterrupts(i);
}

void ApplyPairTwoAndMoveChildBit(s32 a) {
    u16 m;
    u32 i;

    if (MB_CommResponseRequest(a, 2) == 0) {
        m = ~(1 << a);
        i = OS_DisableInterrupts();
        gMultiBootParentState.mUnk_02 &= m;
        gMultiBootParentState.mUnk_04 &= m;
        gMultiBootParentState.mUnk_06 &= m;
        gMultiBootParentState.mUnk_08 &= m;
        gMultiBootParentState.mUnk_0a &= m;
        gMultiBootParentState.mUnk_0c &= m;
        OS_RestoreInterrupts(i);
        MB_DisconnectChild(a);
        return;
    }
    i = OS_DisableInterrupts();
    gMultiBootParentState.mUnk_06 &= ~(1 << a);
    gMultiBootParentState.mUnk_08 |= 1 << a;
    OS_RestoreInterrupts(i);
}

void SetParentStateThreeDropStageOneChildren(void) {
    u16 i;
    u16 m;
    u32 e;

    SetMultiBootParentState(3);
    for (i = 1; i < 16; i++) {
        if ((gMultiBootParentState.mUnk_02 & (1 << i)) && GetChildStage(i) == 1) {
            m = ~(1 << i);
            e = OS_DisableInterrupts();
            gMultiBootParentState.mUnk_02 &= m;
            gMultiBootParentState.mUnk_04 &= m;
            gMultiBootParentState.mUnk_06 &= m;
            gMultiBootParentState.mUnk_08 &= m;
            gMultiBootParentState.mUnk_0a &= m;
            gMultiBootParentState.mUnk_0c &= m;
            OS_RestoreInterrupts(e);
            MB_DisconnectChild(i);
        }
    }
}

BOOL AreMultiBootChildrenBootable(void) {
    u16 i;

    if (gMultiBootParentState.mUnk_02 == 0) {
        return 0;
    }
    for (i = 1; i < 16; i++) {
        if (gMultiBootParentState.mUnk_02 & (1 << i)) {
            if (MB_CommIsBootable(i) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

void ApplyPairThreeToMask0aChildren(void) {
    u16 i;
    u16 r = 0;
    u32 m;
    u16 n;
    u32 intr;
    for (i = 1; i < 16; i++) {
        m = 1 << i;
        if (gMultiBootParentState.mUnk_0a & m) {
            if (MB_CommResponseRequest(i, 3) == 0) {
                n = ~m;
                intr = OS_DisableInterrupts();
                gMultiBootParentState.mUnk_02 &= n;
                gMultiBootParentState.mUnk_04 &= n;
                gMultiBootParentState.mUnk_06 &= n;
                gMultiBootParentState.mUnk_08 &= n;
                gMultiBootParentState.mUnk_0a &= n;
                gMultiBootParentState.mUnk_0c &= n;
                OS_RestoreInterrupts(intr);
                MB_DisconnectChild(i);
            } else {
                r = r | m;
            }
        }
    }

    if (r == 0) {
        SetMultiBootParentState(7);
    } else {
        SetMultiBootParentState(4);
    }
}

void EndMultiBootToIdle(void) {
    SetMultiBootParentState(6);
    MB_EndToIdle();
}

void EndMultiBootIfStateFourMasksMatch(void) {
    if (gMultiBootParentState.mUnk_00 != 4) {
        return;
    }
    if (gMultiBootParentState.mUnk_02 != gMultiBootParentState.mUnk_0c) {
        return;
    }
    MB_EndToIdle();
}

void ProcessMultiBootParentState(u32 a, u32 b, Unk02049db4 *c) {
    u32 intr;
    u16 m;
    u8 *p;

    switch (b) {
    case 2:
        if (GetMultiBootParentState() != 2) {
            return;
        }
        intr = OS_DisableInterrupts();
        gMultiBootParentState.mUnk_02 |= 1 << a;
        OS_RestoreInterrupts(intr);
        gChildRecords[a - 1].mUnk_16[0] = c->mUnk_0a[0];
        gChildRecords[a - 1].mUnk_16[1] = c->mUnk_0a[1];
        gChildRecords[a - 1].mUnk_16[2] = c->mUnk_0a[2];
        gChildRecords[a - 1].mUnk_16[3] = c->mUnk_0a[3];
        gChildRecords[a - 1].mUnk_16[4] = c->mUnk_0a[4];
        gChildRecords[a - 1].mUnk_16[5] = c->mUnk_0a[5];
        gChildRecords[a - 1].mUnk_1c = a;
        break;
    case 3:
        if (GetChildStage(a) == 6) {
            return;
        }
        m = ~(1 << a);
        intr = OS_DisableInterrupts();
        gMultiBootParentState.mUnk_02 &= m;
        gMultiBootParentState.mUnk_04 &= m;
        gMultiBootParentState.mUnk_06 &= m;
        gMultiBootParentState.mUnk_08 &= m;
        gMultiBootParentState.mUnk_0a &= m;
        gMultiBootParentState.mUnk_0c &= m;
        OS_RestoreInterrupts(intr);
        EndMultiBootIfStateFourMasksMatch();
        break;
    case 10:
        if (GetMultiBootParentState() != 2) {
            ApplyPairZeroAndForgetChild(a);
            return;
        }
        gMultiBootParentState.mUnk_04 |= 1 << a;
        ApplyPairOneOrDropChild(a);
        p = MB_CommGetChildUser(a);
        if (p != 0) {
            MI_CpuCopy8(p, &gChildRecords[a - 1], 22);
        }
        break;
    case 14:
        gMultiBootParentState.mUnk_04 &= ~(1 << a);
        gMultiBootParentState.mUnk_06 |= 1 << a;
        ApplyPairTwoAndMoveChildBit(a);
        break;
    case 7:
        gMultiBootParentState.mUnk_08 &= ~(1 << a);
        gMultiBootParentState.mUnk_0a |= 1 << a;
        break;
    case 9:
        gMultiBootParentState.mUnk_0a &= ~(1 << a);
        gMultiBootParentState.mUnk_0c |= 1 << a;
        EndMultiBootIfStateFourMasksMatch();
        break;
    case 12:
        if (GetMultiBootParentState() == 4) {
            SetMultiBootParentState(5);
        } else {
            SetMultiBootParentState(0);
        }
        gFreeMultiBootBuffersFlag = 1;
        break;
    case 13:
        switch (c->mUnk_00) {
        case 1:
        case 2:
        case 9:
            SetMultiBootParentState(7);
            break;
        case 8:
            break;
        }
        break;
    case 1:
    case 4:
    case 5:
    case 6:
    case 8:
    case 11:
        break;
    default:
        HaltWithRegisters();
        break;
    }
}

void SetMultiBootParentState(u16 state) {
    gMultiBootParentState.mUnk_00 = state;
}

u16 GetMultiBootParentState(void) {
    return gMultiBootParentState.mUnk_00;
}

u16 GetParentStateFieldByIndex(u32 a) {
    return *gParentStateFieldPtrTable[a];
}

s32 GetChildStage(u32 childIndex) {
    Unk0208b838 s;
    u32 intr;
    u16 m;

    intr = OS_DisableInterrupts();
    m = 1 << childIndex;
    if ((gMultiBootParentState.mUnk_02 & m) == 0) {
        OS_RestoreInterrupts(intr);
        return 0;
    }
    MI_CpuCopy8(&gMultiBootParentState, &s, 14);
    OS_RestoreInterrupts(intr);
    if (s.mUnk_04 & m) {
        return 2;
    }
    if (s.mUnk_06 & m) {
        return 3;
    }
    if (s.mUnk_08 & m) {
        return 4;
    }
    if (s.mUnk_0a & m) {
        return 5;
    }
    if (s.mUnk_0c & m) {
        return 6;
    }
    return 1;
}

u8 *FindChildRecord(u32 childIndex) {
    if (gMultiBootParentState.mUnk_02 & (1 << childIndex)) {
        return (u8 *) &gChildRecords[childIndex - 1];
    }
    return 0;
}

u16 FindChildIndexByMacAddress(u8 *a) {
    u16 i;
    u16 mask = gMultiBootParentState.mUnk_02;
    s32 sameAll;
    s32 sameFirstFive;
    s32 sameFirstFour;
    s32 sameFirstThree;
    s32 sameFirstTwo;
    for (i = 1; i < 4; i++) {
        if (mask & 1 << i) {
            sameAll = 0;
            sameFirstFive = 0;
            sameFirstFour = 0;
            sameFirstThree = 0;
            sameFirstTwo = 0;
            if (a[0] == gChildRecords[i - 1].mUnk_16[0]) {
                if (a[1] == gChildRecords[i - 1].mUnk_16[1]) {
                    sameFirstTwo = 1;
                }
            }
            if (sameFirstTwo) {
                if (a[2] == gChildRecords[i - 1].mUnk_16[2]) {
                    sameFirstThree = 1;
                }
            }
            if (sameFirstThree) {
                if (a[3] == gChildRecords[i - 1].mUnk_16[3]) {
                    sameFirstFour = 1;
                }
            }
            if (sameFirstFour) {
                if (a[4] == gChildRecords[i - 1].mUnk_16[4]) {
                    sameFirstFive = 1;
                }
            }
            if (sameFirstFive) {
                if (a[5] == gChildRecords[i - 1].mUnk_16[5]) {
                    sameAll = 1;
                }
            }
            if (sameAll) {
                return gChildRecords[i - 1].mUnk_1c;
            }
        }
    }

    return 0;
}

u8 *GetChildMacAddress(u32 a) {
    if (!(gMultiBootParentState.mUnk_02 & 1 << a)) {
        return 0;
    }
    return gChildRecords[a - 1].mUnk_16;
}

s32 FSi_ReadMemoryCore(FSArchive *archive, void *dst, u32 pos, u32 size) {
    MI_CpuCopy8((const void *) pos, dst, size);
    return 0;
}

s32 ReloadRomArchiveWriteCallback(FSArchive *a, const void *b, u32 c, u32 d) {
    return 1;
}

s32 ProcessRomArchiveCommand(FSFile *a, u32 b) {
    switch (b) {
    case 0:
        if (gBlockSession == 0 || gBlockSession->mUnk_0c != 2) {
            return 5;
        }
        if (a->mArg.w.mUnk_08 == 0) {
            return 0;
        }
        ReallocBufferAndSendBlockMessage((Unk02048ed4 *)a);
        return 6;
    case 1:
        return 4;
    default:
        return 8;
    }
}

void ReadHeaderRangesIntoBlock(FSFile *a, s32 b) {
    Unk020496c0 hd;
    FSFile f;
    u32 s;
    Unk020496c0B v[4];
    u32 z[4];
    s32 d;
    u32 *buf;
    s32 total;
    u32 m;
    u32 *q[4];
    s32 i;
    u32 o;
    Unk020496c0 *h;
    u32 *t;
    u32 intr;
    u32 *p;
    BOOL c;
    s32 x;
    u32 j;
    total = 0;
    c = a == 0;
    d = !c && b != 0;
    FS_InitFile(&f);
    FS_CreateFileFromRom(&f, 0, 0x7fffffff);
    if (c) {
        s = 0;
        o = s;
        h = (Unk020496c0 *) HW_PTR(0x027ffe00);
    } else {
        h = &hd;
        s32 n = a->mPosition - a->mProp.w.mUnk_04;
        s = n + a->mProp.w.mUnk_04;
        o = s;
        FS_ReadFile(a, h, 0x60);
        FS_SeekFile(a, n, 0);
    }
    if (!d) {
        v[0].mUnk_00 = h->mUnk_48;
        v[0].mUnk_04 = h->mUnk_4c;
        v[1].mUnk_00 = h->mUnk_40;
        v[1].mUnk_04 = h->mUnk_44;
        v[2].mUnk_00 = h->mUnk_50;
        v[2].mUnk_04 = h->mUnk_54;
        v[3].mUnk_00 = h->mUnk_58;
        v[3].mUnk_04 = h->mUnk_5c;
    } else {
        o = 0;
        v[0] = *(Unk020496c0B *) HW_PTR(0x027ffe48);
        v[1] = *(Unk020496c0B *) HW_PTR(0x027ffe40);
        v[2].mUnk_00 = h->mUnk_50 + s;
        v[2].mUnk_04 = h->mUnk_54;
        v[3].mUnk_00 = h->mUnk_58 + s;
        v[3].mUnk_04 = h->mUnk_5c;
    }
    total += 4;
    for (x = 0; x < 4; x++) {
        z[x] = v[x].mUnk_04 + 31 & ~31;
        total += z[x] + 4;
    }

    if (d) {
        for (i = 2; i < 4; i++) {
            j = (v[i].mUnk_04 >> 5 << 3) + 31 & ~31;
            z[0] += j;
            total += j;
        }
    }
    intr = OS_DisableInterrupts();
    buf = (u32 *) gBlockSession->mUnk_14(gBlockSession->mUnk_18, total, 0);
    OS_RestoreInterrupts(intr);
    *buf = o;
    t = buf + 1;
    for (i = 0; i < 4; i++) {
        q[i] = t;
        p = q[i];
        *p = v[i].mUnk_04;
        FS_SeekFile(&f, o + v[i].mUnk_00, 0);
        FS_ReadFile(&f, p + 1, *p);
        t = PTR_AT(u32, t, (z[i] + 4));
    }

    if (d) {
        s32 k;
        s32 y;
        Unk020496c0B *vv;
        u32 l;
        Unk020496c0C *w;
        s32 n;
        Unk020496c0B *e;
        vv = (Unk020496c0B *) (q[0] + 1);
        l = *q[0] >> 3;
        m = s + h->mUnk_48;
        e = &vv[l];
        for (k = 2; k < 4; k++) {
            p = q[k];
            w = (Unk020496c0C *) (p + 1);
            y = *p >> 5;
            for (n = 0; n < y; n++) {
                FS_SeekFile(&f, m + (w[n].mUnk_18 << 3), 0);
                FS_ReadFile(&f, e, 8);
                vv[l].mUnk_00 += s;
                vv[l].mUnk_04 += s;
                w[n].mUnk_18 = l;
                l++;
                e++;
            }
        }

        *q[0] = l << 3;
    }
    DC_FlushRange(buf, total);
    DC_WaitWriteBufferEmpty();
    FS_CloseFile(&f);
    gBlockSession->mUnk_20 = buf;
    gBlockSession->mUnk_24 = total;
}

u32 ReloadRomArchiveFromBlock(u32 *a) {
    u32 r;
    FSArchive *h;
    Unk020495e0 v[4];
    s32 i;

    h = FS_FindArchive((const u8 *) "rom", 3);
    FS_UnloadArchive(h);
    FS_SetArchiveProc(h, ProcessRomArchiveCommand, -1);
    r = *a++;
    for (i = 0; i < 4; i++) {
        v[i].mUnk_00 = (u32)(a + 1);
        v[i].mUnk_04 = *a;
        a = (u32 *)(v[i].mUnk_00 + ((v[i].mUnk_04 + 31) & ~31));
    }
    FS_LoadArchive(h, 0, v[0].mUnk_00, v[0].mUnk_04, v[1].mUnk_00, v[1].mUnk_04, FSi_ReadMemoryCore,
                   ReloadRomArchiveWriteCallback);
    FS_AttachOverlayTable(0, v[2].mUnk_00, v[2].mUnk_04);
    FS_AttachOverlayTable(1, v[3].mUnk_00, v[3].mUnk_04);
    return r;
}

void ProcessSendBytesMessage(Unk02049578 *a) {
    Unk0208b7c4 *g = gBlockSession;

    if (g == 0) {
        return;
    }
    if (g->mUnk_0c == 0) {
        return;
    }
    if (g->mUnk_00 == 0) {
        return;
    }
    if (a->mUnk_08 != 0) {
        return;
    }
    g->mUnk_440.mUnk_3554 = 0;
    SendNextPendingBlockMessage();
}

BOOL TrySendBlockMessage(u8 a, u16 b, u32 c, s32 d) {
    Unk020494f8 s;
    Unk0208b7c4 *g = gBlockSession;
    s.mUnk_00.f.mUnk_0a = a;
    s.mUnk_04 = c;
    s.mUnk_00.f.mUnk_0c = d;
    s.mUnk_00.f.mUnk_0b = (u8) (g->mUnk_28 >> 8);
    s.mUnk_08 = g->mUnk_28;
    return TrySendBytes(b, &s, 9, (u32) ProcessSendBytesMessage);
}

void SendNextPendingBlockMessage(void) {
    s32 c;
    Unk02048890E *f;
    s32 d;
    s32 b;
    s32 m;
    Unk02048890E *e;
    Unk0208b7c4 *g = gBlockSession;
    BlockRequestState *h = &g->mUnk_440;
    s32 a;

    if (g == 0) {
        return;
    }
    if (g->mUnk_00 == 0) {
        return;
    }
    if (h->mUnk_3554 != 0) {
        return;
    }
    h->mUnk_354c = h->mUnk_354c & h->mUnk_3558;
    h->mUnk_3550 = h->mUnk_3550 & h->mUnk_3558;
    h->mUnk_355c = h->mUnk_355c & h->mUnk_3558;
    h->mUnk_3568 = h->mUnk_3568 & h->mUnk_3558;
    if (h->mUnk_3560 != 0 && h->mUnk_3564 == 0) {
        a = h->mUnk_356c;
        s32 k = g->mUnk_2c;
        s32 z = 0;
        h->mUnk_3560 = z;
        g->mUnk_28 = a;
        WBT_SetPacketSize(a, k);
        if (h->mUnk_3568 == 0) {
            return;
        }
        if (TrySendBlockMessage(1, h->mUnk_3568, z, z) == 0) {
            return;
        }
        h->mUnk_3554 = 1;
        h->mUnk_3568 = z;
        return;
    }
    a = h->mUnk_354c;
    if (a == 0) {
        return;
    }
    b = h->mUnk_3550;
    f = 0;
    if (b != 0 && b == (b & a)) {
        c = 1;
    } else {
        c = 0;
    }
    if (c != 0) {
        a = b;
    } else {
        a = a & ~b;
    }
    e = h->mUnk_0000;
    d = 0;
    for (;;) {
        m = 1 << d;
        if (m > a) {
            break;
        }
        if ((m & a) != 0) {
            if (f == 0) {
                f = e;
            } else if (f->mUnk_00.f.mUnk_0a != e->mUnk_00.f.mUnk_0a || f->mUnk_04 != e->mUnk_04) {
                a = a & ~m;
            }
        }
        e++;
        d++;
    }
    if (c != 0) {
        if (a != b) {
            h->mUnk_3550 = 0;
        }
    }
    if (f == 0) {
        return;
    }
    switch (f->mUnk_00.f.mUnk_0a) {
    case 0:
        f->mUnk_00.f.mUnk_0a = 1;
        break;
    case 2:
        f->mUnk_00.f.mUnk_0a = 3;
        h->mUnk_355c = h->mUnk_355c & ~a;
        break;
    }
    if (TrySendBlockMessage(f->mUnk_00.f.mUnk_0a, a, f->mUnk_04, 1) == 0) {
        return;
    }
    h->mUnk_3554 = 1;
    h->mUnk_354c = h->mUnk_354c & ~a;
}

void RegisterBlockForNode(BlockRequestState *h, Unk02048890N *n, u32 k) {
    u32 s;
    s32 m;
    s32 i;
    s32 *p;
    Unk02048890E *e;
    u32 a;
    u32 c;
    s = OS_DisableInterrupts();
    if (gBlockSession != 0 && gBlockSession->mUnk_0c != 0) {
        m = n->mUnk_88;
        n->mUnk_88 = 0;
        h->mUnk_354c = h->mUnk_354c | m;
        if (n->mUnk_84 <= 0) {
            u32 len = n->mUnk_38.mProp.p.mUnk_08 - n->mUnk_38.mProp.p.mUnk_04;
            u8 *buf = 0;
            c = n->mUnk_8c;
            if (len <= 0x400) {
                buf = n->mUnk_c0[0];
            }
            a = c;
            WBT_RegisterBlock((WBTBlockInfoList *) &n->mUnk_04, a, (void *) gBlockRegisterZeroBytes, buf, len, 0);
            MoveBlockNodeToStateTwoList(h, n);
        }
        p = &n->mUnk_84;
        e = h->mUnk_0000;
        i = 0;
        for (;;) {
            s32 b = 1 << i;
            if (b > m) {
                break;
            }
            if ((b & m) != 0) {
                p = &n->mUnk_84;
                *p = *p + 1;
                e->mUnk_04 = n->mUnk_8c;
            }
            i++;
            e++;
        }
    }
    OS_RestoreInterrupts(s);
}

Unk02048890N *FindStateTwoBlockNodeByRange(BlockRequestState *h, s32 a, s32 b) {
    Unk02048890N *n;

    for (n = h->mUnk_3544; n != 0; n = n->mUnk_00) {
        if (n->mUnk_80 == 2 && a == n->mUnk_38.mProp.p.mUnk_04 &&
            b == n->mUnk_38.mProp.p.mUnk_08 - n->mUnk_38.mProp.p.mUnk_04) {
            return n;
        }
    }
    return n;
}

Unk02048890N *FindOrTakeStateOneBlockNode(BlockRequestState *h, s32 a, s32 b) {
    Unk02048890N *n;

    for (n = h->mUnk_3548; n != 0; n = n->mUnk_00) {
        if (n->mUnk_80 == 1 && n->mUnk_90 == a && n->mUnk_94 == b) {
            break;
        }
    }
    if (n == 0) {
        n = TakeFreeBlockNode(h);
        n->mUnk_84 = 0;
        n->mUnk_90 = a;
        n->mUnk_94 = b;
        WakeBlockReadThread();
    }
    return n;
}

Unk02048890N *FindStateTwoBlockNodeByWord04(BlockRequestState *h, s32 a) {
    Unk02048890N *n;

    for (n = h->mUnk_3544; n != 0; n = n->mUnk_00) {
        if (n->mUnk_80 == 2 && n->mUnk_04 == a) {
            return n;
        }
    }
    return n;
}

void MoveBlockNodeBetweenLists(Unk02048890N **a, Unk02048890N **b, Unk02048890N *c) {
    u32 s;
    Unk02048890N *t;

    s = OS_DisableInterrupts();
    if (*a != 0) {
        do {
            t = *a;
            if (t == c) {
                *a = c->mUnk_00;
                while (*b != 0) {
                    b = &(*b)->mUnk_00;
                }
                *b = c;
                c->mUnk_00 = 0;
                break;
            }
            a = &t->mUnk_00;
        } while (*a != 0);
    }
    OS_RestoreInterrupts(s);
}

Unk02048890N *TakeFreeBlockNode(BlockRequestState *h) {
    Unk02048890N *n;

    n = h->mUnk_3540;
    MoveBlockNodeBetweenLists(&h->mUnk_3540, &h->mUnk_3548, n);
    n->mUnk_80 = 1;
    h->mUnk_3564 = h->mUnk_3564 + 1;
    return n;
}

void MoveBlockNodeToStateTwoList(BlockRequestState *h, Unk02048890N *n) {
    MoveBlockNodeBetweenLists(&h->mUnk_3548, &h->mUnk_3544, n);
    n->mUnk_80 = 2;
}

void MoveBlockNodeToStateThreeList(BlockRequestState *h, Unk02048890N *n) {
    MoveBlockNodeBetweenLists(&h->mUnk_3544, &h->mUnk_3548, n);
    n->mUnk_80 = 3;
}

void MoveBlockNodeToFreeList(BlockRequestState *h, Unk02048890N *n) {
    MoveBlockNodeBetweenLists(&h->mUnk_3548, &h->mUnk_3540, n);
    n->mUnk_80 = 0;
    h->mUnk_3564 = h->mUnk_3564 - 1;
}

void ReallocBufferAndSendBlockMessage(Unk02048ed4 *a) {
    BlockRequestState *h = &gBlockSession->mUnk_440;

    ReallocBlockSessionBuffer((Unk02048120 *)h, a->mUnk_38);
    gBlockSession->mUnk_1c = a;
    if (TrySendBlockMessage(0, 1, h->mUnk_0b04 + a->mUnk_2c, a->mUnk_38) == 0) {
        HaltWithRegisters();
    }
}

void SendMpDataToPort(void) {
    Unk0208b7c4 *g = gBlockSession;
    s32 f = g->mUnk_00;
    u16 x;
    u16 y;
    u8 *b;

    if (f != 0) {
        x = g->mUnk_28;
    } else {
        x = g->mUnk_2c;
    }
    if (g->mUnk_04 == 0) {
        return;
    }
    b = g->mUnk_40;
    if (f != 0) {
        y = WBT_MpParentSendHook(b, x);
    } else {
        y = WBT_MpChildSendHook(b, x);
    }
    g->mUnk_08 = WM_SetMPDataToPortEx((void (*)(void *)) SendNextPendingBlockMessageAndMpData, NULL, b, y, 0xffff, g->mUnk_30, 3) == 2;
    g->mUnk_04 = gBlockSession->mUnk_08 == 0;
}

void SendNextPendingBlockMessageAndMpData(void) {
    Unk0208b7c4 *g = gBlockSession;

    if (g == 0) {
        return;
    }
    if (g->mUnk_0c == 0) {
        return;
    }
    g->mUnk_04 = 1;
    SendNextPendingBlockMessage();
    SendMpDataToPort();
}

void ProcessPortMessage(Unk02048c50 *a) {
    Unk0208b7c4 *g = gBlockSession;
    BlockRequestState *h = &g->mUnk_440;
    s32 bit;
    u32 x;
    u16 y;

    if (g == 0) {
        return;
    }
    if (g->mUnk_0c == 0) {
        return;
    }
    switch (a->mUnk_04) {
    case 7:
        if (g->mUnk_00 == 0) {
            return;
        }
        if (g->mUnk_08 != 0) {
            return;
        }
        SendMpDataToPort();
        break;
    case 9:
        if (g->mUnk_00 == 0) {
            return;
        }
        bit = 1 << a->mUnk_12;
        h->mUnk_3558 = h->mUnk_3558 & ~bit;
        CancelRequestForAids(bit);
        break;
    case 21:
        x = a->mUnk_0c;
        y = a->mUnk_10;
        if (g->mUnk_00 != 0) {
            u16 k = a->mUnk_12;
            h->mUnk_3558 = h->mUnk_3558 | (1 << k);
            WBT_MpParentRecvHook((u8 *) x, y, k);
        } else {
            WBT_MpChildRecvHook((u8*) x, y);
        }
        break;
    case 25:
    case 26:
        break;
    }
}

void ProcessBlockRequestMessage(Unk02048890M *p) {
    s32 index;
    Unk02048890D *argsA;
    BlockRequestState *state;
    BlockRequestState *stateB;
    s32 entryOffset;
    s32 bitsC;
    s32 word;
    s32 joined;
    s32 mask;
    u32 irqState;
    Unk02048890N *entryFound;
    s32 length;
    s32 position;
    s32 offset;
    s32 oldBlock;
    s32 newBlock;
    s32 i;
    s32 j;
    s32 newPosition;
    Unk02048890N *node;
    Unk02048890N *target;
    Unk02048890D *argsB;
    Unk02048890E *slot;

    index = WBT_AidbitmapToAid(p->mUnk_0a);
    if (p->mUnk_00 != 12) {
        return;
    }
    switch (p->mUnk_04) {
    case 2:
    case 8:
        break;
    case 10:
        argsA = &p->mUnk_14;
        state = &gBlockSession->mUnk_440;
        entryOffset = index * sizeof(Unk02048890E);
        slot = &state->mUnk_0000[index];
        slot->mUnk_00 = argsA->mUnk_00;
        slot->mUnk_04 = argsA->mUnk_04;
        slot->mUnk_08 = argsA->mUnk_08.b[0];
        slot->mUnk_09 = argsA->mUnk_08.parts.mMiddle;
        slot->mUnk_0b = argsA->mUnk_08.b[3];
        switch (argsA->mUnk_00.f.mUnk_0a) {
        case 0:
            bitsC = argsA->mUnk_00.f.mUnk_0c;
            word = argsA->mUnk_04;
            joined = (argsA->mUnk_00.f.mUnk_0b << 8) | argsA->mUnk_08.b[0];
            state = &gBlockSession->mUnk_440;
            if (state->mUnk_3560 != 0 || joined != gBlockSession->mUnk_28) {
                state->mUnk_3560 = 1;
                state->mUnk_3568 = state->mUnk_3568 | (1 << index);
                state->mUnk_355c = state->mUnk_355c | (1 << index);
                return;
            }
            node = FindStateTwoBlockNodeByRange(state, word, bitsC);
            if (node != 0) {
                state->mUnk_354c = state->mUnk_354c | (1 << index);
                (PTR_AT(Unk02048890E, state->mUnk_0000, entryOffset))->mUnk_04 = node->mUnk_8c;
                node->mUnk_84 = node->mUnk_84 + 1;
                mask = 1 << index;
            } else {
                node = FindOrTakeStateOneBlockNode(state, word, bitsC);
                node->mUnk_88 = node->mUnk_88 | (1 << index);
                mask = 1 << index;
            }
            state->mUnk_355c = state->mUnk_355c | mask;
            break;
        case 2:
            stateB = &gBlockSession->mUnk_440;
            irqState = OS_DisableInterrupts();
            stateB->mUnk_354c = stateB->mUnk_354c | (1 << index);
            entryFound = FindStateTwoBlockNodeByWord04(stateB, argsA->mUnk_04);
            if (entryFound != 0) {
                entryFound->mUnk_84 = entryFound->mUnk_84 - 1;
                if (entryFound->mUnk_84 <= 0) {
                    entryFound->mUnk_88 = 0;
                    WBT_UnregisterBlock(argsA->mUnk_04);
                    MoveBlockNodeToStateThreeList(stateB, entryFound);
                    WakeBlockReadThread();
                }
            }
            OS_RestoreInterrupts(irqState);
            break;
        }
        break;
    case 13:
        argsB = &p->mUnk_14;
        {
            u32 w = argsB->mUnk_00.w;
            state = &gBlockSession->mUnk_440;
            argsB->mUnk_08.w = 0;
            target = FindStateTwoBlockNodeByWord04(state, w);
        }
        if (target == 0) {
            return;
        }
        length = argsB->mUnk_0c;
        oldBlock = target->mUnk_98;
        newBlock = argsB->mUnk_04;
        if (target->mUnk_9c != 2) {
            if (!((target->mUnk_38.mStat & 1) ? TRUE : FALSE)) {
                target->mUnk_9c = 2;
            }
        }
        position = length * oldBlock;
        target->mUnk_98 = newBlock;
        for (i = 0; i < 2; i++) {
            if (i == target->mUnk_9c) {
                continue;
            }
            offset = position - target->mUnk_a4[i];
            if (offset < 0) {
                continue;
            }
            if (offset + length > 0x400) {
                continue;
            }
            argsB->mUnk_04 = oldBlock;
            argsB->mUnk_08.p = &target->mUnk_c0[i][offset];
            break;
        }
        if (target->mUnk_9c != 2) {
            return;
        }
        newPosition = length * newBlock;
        j = 0;
        do {
            offset = newPosition - target->mUnk_a4[j];
            if (offset >= 0 && offset + length <= 0x400) {
                break;
            }
            j++;
        } while (j < 2);
        if (j < 2) {
            return;
        }
        j = target->mUnk_a0;
        do {
            j++;
            if (j >= 2) {
                j = 0;
            }
        } while (j == i);
        target->mUnk_a0 = j;
        target->mUnk_9c = j;
        newPosition &= -512;
        target->mUnk_a4[j] = newPosition;
        FS_SeekFile(&target->mUnk_38, newPosition, 0);
        FS_ReadFileAsync(&target->mUnk_38, target->mUnk_c0[j], 0x400);
        break;
    }
}

void ReallocBlockSessionBuffer(Unk02048120 *a, s32 b) {
    u32 c;
    s32 d;
    u32 e;
    void *f;

    if (b < 0) {
        b = a->mUnk_b08;
        a->mUnk_b08 = 0;
    }
    if (a->mUnk_b08 >= b) {
        return;
    }
    a->mUnk_b08 = b;
    func_02047f30_inline(a->mUnk_b00);
    d = gBlockSession->mUnk_28 - 14;
    c = _u32_div_f(a->mUnk_b08 + d - 1, d);
    c = ((c + 31) >> 2) << 4;
    e = OS_DisableInterrupts();
    f = gBlockSession->mUnk_14(gBlockSession->mUnk_18, c, 0);
    OS_RestoreInterrupts(e);
    a->mUnk_b00 = f;
    a->mUnk_080[0] = a->mUnk_b00;
}

void ProcessBlockReceiveMessage(Unk020484b0 *a) {
    u32 b;
    Unk0208b7c4 *c;
    Unk02048120 *d;
    u32 e;
    void *f;
    Unk02048ed4 *g;
    u32 h;
    Unk0204873c *i;
    FSArchive *j;

    b = WBT_AidbitmapToAid(a->mUnk_0a);
    c = gBlockSession;
    d = &c->mUnk_440_a;
    switch (a->mUnk_00) {
    case 2:
        if (a->mUnk_08 != 0) {
            return;
        }
        c->mUnk_28 = a->mUnk_14.mUnk_0b.mUnk_16 + 14;
        gBlockSession->mUnk_2c = a->mUnk_14.mUnk_0b.mUnk_18 + 14;
        if (gBlockSession->mUnk_20 == 0) {
            TryRequestBlockNode(1, 0, d, (u32) ProcessBlockReceiveMessage);
            return;
        }
        if (gBlockSession->mUnk_1c == 0) {
            return;
        }
        ReallocBlockSessionBuffer(d, -1);
        ReallocBufferAndSendBlockMessage(gBlockSession->mUnk_1c);
        return;
    case 6:
        c->mUnk_24 = d->mUnk_000[b]->mUnk_04;
        h = gBlockSession->mUnk_24;
        e = OS_DisableInterrupts();
        f = gBlockSession->mUnk_14(gBlockSession->mUnk_18, h, 0);
        OS_RestoreInterrupts(e);
        gBlockSession->mUnk_20 = f;
        ReallocBlockSessionBuffer(d, gBlockSession->mUnk_24);
        d->mUnk_040[b] = gBlockSession->mUnk_20;
        TryRequestBlockData(1, 0x20000, d->mUnk_040, gBlockSession->mUnk_24, d->mUnk_080,
                            (u32) ProcessBlockReceiveMessage);
        return;
    case 4:
        if (a->mUnk_08 != 0) {
            return;
        }
        if (c->mUnk_0c != 2) {
            DC_FlushRange(c->mUnk_20, c->mUnk_24);
            d->mUnk_b04 = ReloadRomArchiveFromBlock((u32 *) gBlockSession->mUnk_20);
            gBlockSession->mUnk_0c = 2;
            if (gBlockSession->mUnk_10 == 0) {
                return;
            }
            gBlockSession->mUnk_10(0);
            return;
        }
        if (TrySendBlockMessage(2, 1, d->mUnk_b0c, 1) == 0) {
            HaltWithRegisters();
        }
        return;
    case 12:
        if (a->mUnk_04 != 10) {
            return;
        }
        i = &a->mUnk_14.mUnk_0a;
        switch (i->mUnk_00) {
        case 1:
            if (i->mUnk_0c == 0) {
                TryRequestBlockCount(1, (u32) ProcessBlockReceiveMessage);
                return;
            }
            d->mUnk_b0c = i->mUnk_04;
            d->mUnk_040[b] = gBlockSession->mUnk_1c->mUnk_30;
            TryRequestBlockData(1, d->mUnk_b0c, d->mUnk_040, gBlockSession->mUnk_1c->mUnk_38, d->mUnk_080,
                                (u32) ProcessBlockReceiveMessage);
            return;
        case 3:
            g = c->mUnk_1c;
            j = g->mUnk_08;
            c->mUnk_1c = 0;
            g->mUnk_2c = g->mUnk_2c + g->mUnk_38;
            FS_NotifyArchiveAsyncEnd(j, 0);
            return;
        }
        return;
    }
}

void InitBlockSession(u32 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d) {
    Unk0208b7c4 *e;
    u16 f;

    e = (Unk0208b7c4 *) c(d, 0x39c0, 0);
    if (e == 0) {
        HaltWithRegisters();
    }
    gBlockSession = e;
    FS_Init(-1);
    f = a;
    e->mUnk_30 = f;
    e->mUnk_04 = 0;
    e->mUnk_08 = 0;
    e->mUnk_0c = 0;
    e->mUnk_10 = b;
    e->mUnk_14 = c;
    e->mUnk_18 = d;
    e->mUnk_1c = 0;
    e->mUnk_24 = 0;
    e->mUnk_20 = 0;
    e->mUnk_28 = 0;
    e->mUnk_2c = 14;
    gUnreadClearedByBlockSessionInit = 0;
    if (WM_SetPortCallback(f, (void (*)(void *)) ProcessPortMessage, NULL) != 0) {
        HaltWithRegisters();
    }
}

void StartParentBlockSession(u16 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d, s32 e, FSFile *f,
                             s32 g) {
    u32 h;
    Unk0208b7c4 *i;
    Unk02048204 *j;
    Unk020487c0 *l;
    Unk020487c0 *m;

    h = OS_DisableInterrupts();
    if (gBlockSessionActive == 0) {
        gBlockSessionActive = 1;
        InitBlockSession(a, b, c, d);
        OS_RestoreInterrupts(h);
        i = *(Unk0208b7c4 *volatile *) &gBlockSession;
        j = &i->mUnk_440_b;
        i->mUnk_00 = 1;
        MI_CpuFill8(j, 0, sizeof(*j));
        DC_FlushRange(j, 0x3570);
        DC_WaitWriteBufferEmpty();
        l = j->mUnk_00c0;
        j->mUnk_3540 = l;
        for (;;) {
            l->mUnk_000 = l + 1;
            FS_InitFile(&l->mUnk_038);
            l->mUnk_084 = 0;
            l->mUnk_080 = 0;
            l->mUnk_08c = (l + 0x10001) - j->mUnk_00c0;
            m = l->mUnk_000;
            if (m >= &j->mUnk_00c0[6]) {
                l->mUnk_000 = 0;
                break;
            }
            l = m;
        }
        j->mUnk_3550 = 0;
        j->mUnk_354c = 0;
        j->mUnk_3554 = 0;
        j->mUnk_3544 = 0;
        j->mUnk_3548 = 0;
        i->mUnk_28 = e;
        j->mUnk_3558 = 1;
        j->mUnk_355c = 0;
        j->mUnk_3560 = 0;
        j->mUnk_3568 = 0;
        j->mUnk_3564 = 0;
        j->mUnk_356c = i->mUnk_28;
        DC_FlushRange(j, 0x3570);
        DC_WaitWriteBufferEmpty();
        SetupBlockTransferParent(i->mUnk_28, i->mUnk_2c, (u32) ProcessBlockRequestMessage);
        ReadHeaderRangesIntoBlock(f, g);
        l = j->mUnk_3540;
        j->mUnk_3540 = l->mUnk_000;
        l->mUnk_000 = j->mUnk_3544;
        j->mUnk_3544 = l;
        l->mUnk_084 = 1;
        MI_CpuFill8(l, 0, sizeof(*l));
        WBT_RegisterBlock((WBTBlockInfoList *) l->mUnk_004, 0x20000, (void *) gBlockRegisterZeroBytes, i->mUnk_20,
                          gBlockSession->mUnk_24, 0);
        i->mUnk_0c = 1;
        StartBlockReadThread();
        return;
    }
    OS_RestoreInterrupts(h);
}


void StartChildBlockSession(u16 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d) {
    u32 e;
    Unk0208b7c4 *f;
    Unk02048120 *g;
    s32 h;
    Unk02048404 *j;

    e = OS_DisableInterrupts();
    if (gBlockSessionActive == 0) {
        gBlockSessionActive = 1;
        InitBlockSession(a, b, c, d);
        OS_RestoreInterrupts(e);
        f = gBlockSession;
        g = &f->mUnk_440_a;
        f->mUnk_00 = 0;
        DC_FlushRange(g, 0xb10);
        DC_WaitWriteBufferEmpty();
        j = g->mUnk_0c0;
        h = 0;
        do {
            g->mUnk_000[h] = j;
            g->mUnk_040[h] = 0;
            g->mUnk_080[h] = 0;
            h++;
            j++;
        } while (h < 16);
        g->mUnk_b00 = 0;
        g->mUnk_b08 = 0;
        g->mUnk_b0c = 0;
        DC_FlushRange(g, 0xb10);
        DC_WaitWriteBufferEmpty();
        SetupBlockTransferChild((u32) ProcessBlockReceiveMessage);
        f->mUnk_0c = 1;
        return;
    }
    OS_RestoreInterrupts(e);
}

void StartBlockSessionRoleAndSendMp(void) {
    Unk0208b7c4 *a;
    Unk02048120 *b;

    gBlockSession->mUnk_04 = 1;
    a = gBlockSession;
    if (a->mUnk_00 == 0) {
        b = &a->mUnk_440_a;
        WM_ReadStatus(b->mUnk_340);
        WBT_SetOwnAid(b->mUnk_4c8);
        TryRequestBlockCount(1, (u32) ProcessBlockReceiveMessage);
    } else {
        a->mUnk_0c = 2;
        if (gBlockSession->mUnk_10 != 0) {
            gBlockSession->mUnk_10(0);
        }
    }
    SendMpDataToPort();
}

void StopBlockSession(void) {
    Unk0208b7c4 *a;
    u32 b;
    void *c;
    Unk0208b7c4 *d;
    Unk02048120 *e;
    Unk02048ed4 *f;
    FSArchive *g;

    a = gBlockSession;
    b = OS_DisableInterrupts();
    if (gBlockSessionActive != 0) {
        c = a->mUnk_20;
        if (c != 0) {
            func_02047f30_inline(c);
            a->mUnk_20 = 0;
            a->mUnk_24 = 0;
        }
        a->mUnk_0c = 0;
        if (gBlockSession->mUnk_00 == 0) {
            e = &a->mUnk_440_a;
            f = a->mUnk_1c;
            if (f != 0) {
                g = f->mUnk_08;
                a->mUnk_1c = 0;
                FS_NotifyArchiveAsyncEnd(g, 5);
            }
            func_02047f30_inline(e->mUnk_b00);
        } else {
            JoinBlockReadThread();
        }
        WBT_End();
        WM_SetPortCallback(gBlockSession->mUnk_30, (void (*)(void *)) 0, NULL);
        d = gBlockSession;
        func_02047f30_inline(d);
        gBlockSession = 0;
        gBlockSessionActive = 0;
    }
    OS_RestoreInterrupts(b);
}

u32 GetBlockSessionState(void) {
    if (gBlockSession != 0) {
        return gBlockSession->mUnk_0c;
    }
    return 0;
}

u32 GetBlockSessionMask3558OrZero(void) {
    if (gBlockSessionActive == 0 || gBlockSession->mUnk_00 == 0) {
        return 0;
    }
    return gBlockSession->mUnk_440.mUnk_3558;
}

void SetBlockSessionMask3550SansBitZero(u32 a) {
    u32 s = OS_DisableInterrupts();

    gBlockSession->mUnk_440.mUnk_3550 = a & ~1;
    OS_RestoreInterrupts(s);
}

void WakeBlockReadThread(void) {
    OS_WakeupThreadDirect(&gBlockReadThreadWork.mUnk_400);
}

void WorkerBlockReadLoop(void *a) {
    BlockRequestState *q = &gBlockSession->mUnk_440;
    s32 i;
    u32 s;
    Unk02048890N *r;

    for (;;) {
        s = OS_DisableInterrupts();
        r = q->mUnk_3548;
        while (r == 0) {
            if (gBlockSession->mUnk_0c == 0) {
                OS_RestoreInterrupts(s);
                return;
            }
            OS_SleepThread(0);
            r = q->mUnk_3548;
        }
        OS_RestoreInterrupts(s);
        if (r->mUnk_80 == 1) {
            FS_CreateFileFromRom(&r->mUnk_38, r->mUnk_90, r->mUnk_94);
            for (i = 0; i < 2; i++) {
                r->mUnk_a4[i] = i * 0x400;
                FS_ReadFile(&r->mUnk_38, r->mUnk_c0[i], 0x400);
            }
            r->mUnk_98 = 0;
            r->mUnk_a0 = 1;
            r->mUnk_9c = 2;
            s = OS_DisableInterrupts();
            RegisterBlockForNode(q, r, 1);
            OS_RestoreInterrupts(s);
        } else {
            FS_CloseFile(&r->mUnk_38);
            s = OS_DisableInterrupts();
            MoveBlockNodeToFreeList(q, r);
            OS_RestoreInterrupts(s);
        }
    }
}

void StartBlockReadThread(void) {
    Unk0208c3c0 *const p = &gBlockReadThreadWork;
    p->mUnk_4c4 = 0;
    p->mUnk_4c0 = p->mUnk_4c4;
    OS_CreateThread(&p->mUnk_400, (void (*)(u32)) WorkerBlockReadLoop, (u32) p, p->mUnk_000 + sizeof(p->mUnk_000),
                    sizeof(p->mUnk_000), 15);
    OS_WakeupThreadDirect(&p->mUnk_400);
}

void JoinBlockReadThread(void) {
    u8 *p = (u8 *)&gBlockReadThreadWork;

    if (OS_IsThreadTerminated((OSThread *) (p + 0x400)) == 0) {
        p += 0x400;
        do {
            OS_WakeupThreadDirect((struct OSThread *) p);
            OS_JoinThread((OSThread *) p);
        } while (OS_IsThreadTerminated((OSThread *) p) == 0);
    }
}

void ProcessIndicationMessage(u16 *a) {
    if (a[2] == 0x10) {
        gUnreadSetByIndicationMessage = 2;
    }
}

void *AllocOrFreeBlockSessionBuffer(void *a, s32 b, void *c) {
    u32 s;

    s = ExchangeHeapBits(gSavedCurrentHeap, 0x8000);
    ExchangeHeapBits(gSavedCurrentHeap, s | HEAP_FLAG_LOCK_ANY_PROC_MODE);
    if (c == 0) {
        c = AllocFromHeapEx(gSavedCurrentHeap, b, 0x20);
    } else {
        FreeToHeap(gSavedCurrentHeap, c);
        c = 0;
    }
    ExchangeHeapBits(gSavedCurrentHeap, s);
    return c;
}

void DiscardBlockSessionState(void) {
    GetBlockSessionState();
}

u32 HasChildWithMacAddress(u8 *a) {
    return FindChildIndexByMacAddress(a + 10) != 0;
}

u32 TryInitWirelessWithTimeout(s32 a) {
    u64 t;
    gWirelessSessionActive = 1;
    MI_CpuFill8(gParticipantPresent, 0, 16);
    MI_CpuFill8(gScannedParentEntries, 0, sizeof(gScannedParentEntries));
    gUnreadSetByScanGameInfoMatch = 0;
    gScannedParentCount = 0;
    gUnreadSetByIndicationMessage = 0;
    gParticipantCount = 1;
    gUnreadClearedByWirelessInit = 0;
    gUnreadStoredMessageField = 0;
    if (ClearWirelessSizesAndInitialize() == 0) {
        return 0;
    }
    if (a != 0) {
        SetConnectMessageCallback((s32) HasChildWithMacAddress);
    }
    if (WM_SetIndCallback((void (*)(void *)) ProcessIndicationMessage) != 0) {
        TryShutDownWireless();
        return 0;
    }
    t = OS_GetTick();
    while (GetWirelessState() != 1) {
        if (func_020473bc_inline(t)) {
            TryShutDownWireless();
            return 0;
        }
    }

    return 1;
}

u32 TryMeasureChannelAndShutDown(void) {
    u32 n;
    u32 r = 0;
    u64 t;

    if (ClearWirelessSizesAndInitialize() == 0) {
        return 0;
    }
    t = OS_GetTick();
    while (TryStartMeasureWithMacSeed() == 0) {
        if (func_020473bc_inline(t)) {
            goto L_done;
        }
    }
    t = OS_GetTick();
    while (GetWirelessState() != 7) {
        if (func_0204785c_inline(t)) {
            goto L_done;
        }
    }
    gParentChannelValue = PickChannelFromLowestMeasured();
    r = 1;
L_done:
    EndConnectionByConnectionKind();
    n = 1;
    t = OS_GetTick();
    while (GetWirelessState() != 1) {
        if (func_020473bc_inline(t)) {
            if (n != 0) {
                ResetWirelessOrSetStateTen();
                n--;
                t = OS_GetTick();
            } else {
                return 0;
            }
        }
    }
    t = OS_GetTick();
    while (TryEndWireless() == 0) {
        if (func_020473bc_inline(t)) {
            return 0;
        }
    }
    t = OS_GetTick();
    while (GetWirelessState() != 0) {
        if (func_020473bc_inline(t)) {
            return 0;
        }
    }
    return r;
}

void InitParentSessionState(u64 a) {
    Heap *p = gCurrentHeap;

    gSavedCurrentHeap = p;
    gLinkLevelAvailable = 0;
    gTickSeededValue = 0;
    gParentChannelValue = 0xffff;
    gMultiBootParentActive = 0;
    gFakeScanActive = 0;
    gMpParameterFlag = 0;
    gMultiBootFileArgument = 0;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gUsesBlockSession = 1;
    } else {
        gUsesBlockSession = 0;
    }
    gWirelessTimeoutTicks = a;
    gParentMaxEntry = 3;
    gWirelessSessionActive = 0;
    gWirelessEnabledFlag = 0;
}

void ClearMpParameterFlagIfSecondHalfwordZero(u16 *a) {
    if (a[1] == 0) {
        gMpParameterFlag = 0;
    }
}

u32 TrySetMpParameterClearingFlag(void) {
    if (coop_linked) return 1;  // PORT: coop
    if (gUsesBlockSession != 0) {
        SetBlockSessionMask3550SansBitZero(0);
    }
    if (SetMpParameterWithFrequency((void (*)(void *)) ClearMpParameterFlagIfSecondHalfwordZero, 1) != 2) {
        return 0;
    } else {
        return 1;
    }
}

void SetMpParameterFlagIfSecondHalfwordZero(u16 *a) {
    if (a[1] == 0) {
        gMpParameterFlag = 1;
    }
}

u32 TrySetMpParameterRaisingFlag(void) {
    if (coop_linked) return 1;  // PORT: coop
    if (gUsesBlockSession != 0) {
        SetBlockSessionMask3550SansBitZero(GetBlockSessionMask3558OrZero());
    }
    if (SetMpParameterWithFrequency((void (*)(void *)) SetMpParameterFlagIfSecondHalfwordZero, 0) != 2) {
        return 0;
    } else {
        return 1;
    }
}

u32 GetMpParameterFlag(void) {
    return gMpParameterFlag;
}

u32 TryStartParentWithUserGameInfo(u32 a, u8 b, u32 c, u16 d) {
    u64 t;

    if (coop_linked) return coop_link_start();  // PORT: coop
    if (gWirelessSessionActive != 0) {
        return 0;
    }
    gMultiBootParentActive = 1;
    gFakeScanActive = 0;
    gStartFirstArgument = a;
    gParentMaxEntry = b;
    SetParentGgid(a);
    if (gUsesBlockSession == 0) {
        if (TryMeasureChannelAndShutDown() == 0) {
            return 0;
        }
    }
    if (TryInitWirelessWithTimeout(gUsesBlockSession) == 0) {
        return 0;
    }
    if (gUsesBlockSession == 0) {
        gTickSeededValue = OS_GetTickLo();
    }
    SetParentUserGameInfo(c, d);
    gTickSeededValue++;
    if (TrySetupParentParameter(4, gTickSeededValue, gParentChannelValue) == 0) {
        TryShutDownWireless();
        return 0;
    }
    if (gUsesBlockSession != 0) {
        t = OS_GetTick();
        while (SetMpParameterWithFrequency((void (*)(void *)) SetMpParameterFlagIfSecondHalfwordZero, 0) != 2) {
            if (func_020473bc_inline(t)) {
                TryShutDownWireless();
                return 0;
            }
        }
        StartParentBlockSession(1, (void (*)(s32 a)) DiscardBlockSessionState, AllocOrFreeBlockSessionBuffer, NULL, 0xfc, 0, 1);
        SetBlockSessionMask3550SansBitZero(0);
        t = OS_GetTick();
        while (GetMpParameterFlag() == 0) {
            if (func_020473bc_inline(t)) {
                TryShutDownWireless();
                return 0;
            }
        }
        StartBlockSessionRoleAndSendMp();
        t = OS_GetTick();
        while (GetBlockSessionState() != 2) {
            if (func_020473bc_inline(t)) {
                TryShutDownWireless();
                return 0;
            }
        }
    }
    gLinkLevelAvailable = 1;
    return 1;
}

void AddScannedParentDescription(ParentEntry *a) {
    u32 i;

    if (IsScanGameInfoMatch((struct Unk0207ce20 *) a) != 0) {
        gUnreadSetByScanGameInfoMatch = 1;
        return;
    }
    for (i = 0; i < gScannedParentCount; i++) {
        if (func_020472a8_inline(&gScannedParentEntries[i], a)) {
            MI_CpuCopy8(a, &gScannedParentEntries[i], sizeof(ParentEntry));
            return;
        }
    }
    if (gScannedParentCount < 4) {
        MI_CpuCopy8(a, &gScannedParentEntries[gScannedParentCount], sizeof(ParentEntry));
        gScannedParentCount++;
    }
}

u32 TryStartParentScan(u32 a, u8 *b) {
    u64 t;

    if (gWirelessSessionActive != 0) {
        return 0;
    }
    gMultiBootParentActive = 0;
    gStartFirstArgument = a;
    SetParentGgid(a);
    if (TryInitWirelessWithTimeout(0) == 0) {
        return 0;
    }
    SetScanGameInfoCheckFlag();
    t = OS_GetTick();
    if (GetWirelessState() != 1) {
        do {
            if (func_02046644_inline(t)) {
                TryShutDownWireless();
                return 0;
            }
        } while (GetWirelessState() != 1);
    }
    if (TryStartScanForParent((void (*)(void *)) AddScannedParentDescription, (u16 *) b, 0) != 0) {
        return 1;
    }
    TryShutDownWireless();
    return 0;
}

ParentEntry *GetParentEntries(void) {
    return gScannedParentEntries;
}

u32 TryConnectToParentEntryOrShutDown(u32 a) {
    u64 t;
    u32 r;

    t = OS_GetTick();
    if (MoveWirelessStateTwoToThree() == 0) {
        do {
            if (func_02046644_inline(t)) {
                TryShutDownWireless();
                return 0;
            }
        } while (MoveWirelessStateTwoToThree() == 0);
    }
    for (;;) {
        r = GetWirelessState();
        if (r == 1) {
            break;
        }
        if (r == 9) {
            TryShutDownWireless();
            return 0;
        }
    }
    if (a < gScannedParentCount) {
        if (TryConnectToParent(5, &gScannedParentEntries[a]) != 0) {
            t = OS_GetTick();
            if (GetWirelessState() != 5) {
                do {
                    if (func_02046644_inline(t) || GetWirelessState() == 8) {
                        TryShutDownWireless();
                        return 0;
                    }
                } while (GetWirelessState() != 5);
            }
            gLinkLevelAvailable = 1;
            if (gUsesBlockSession != 0) {
                StartChildBlockSession(1, (void (*)(s32 a))DiscardBlockSessionState, (void * (*)(void *, s32, void *))AllocOrFreeBlockSessionBuffer, NULL);
                StartBlockSessionRoleAndSendMp();
            }
            return 1;
        }
        TryShutDownWireless();
        return 0;
    }
    TryShutDownWireless();
    return 0;
}

u32 IsBlockSessionUnusedOrStateTwo(void) {
    if (gUsesBlockSession == 0 || GetBlockSessionState() == 2) {
        return 1;
    }
    return 0;
}

u32 TryShareParticipantRecords(void *a) {
    u16 i;
    void *r;

    if (coop_linked) return coop_link_share(a);  // PORT: coop
    MI_CpuCopy8(a, gDataSharingSendBuffer, sizeof(gDataSharingSendBuffer));
    MI_CpuFill8(gParticipantPresent, 0, 16);
    if (GetWirelessState() == 5 && TryStepDataSharing(gDataSharingSendBuffer) != 0) {
        gParticipantCount = 0;
        for (i = 0; i < 4; i++) {
            r = (void *) GetSharedDataAddress(i);
            if (r != 0) {
                MI_CpuCopy8(r, &gParticipantRecords[i], sizeof(ParticipantRecord));
                gParticipantPresent[i] = 1;
                gParticipantCount++;
            }
        }
        return 1;
    }
    gParticipantCount = 1;
    return 0;
}

ParticipantRecord *FindParticipantRecord(u32 a) {
    if (a < 4 && gParticipantPresent[a] == 1) {
        return &gParticipantRecords[a];
    }
    return 0;
}

u32 TryShutDownWireless(void) {
    u64 t;
    u32 n;

    if (coop_linked) return coop_link_stop();  // PORT: coop
    if (gWirelessSessionActive != 0) {
        EndConnectionByConnectionKind();
        n = 1;
        t = OS_GetTick();
        if (GetWirelessState() != 1) {
            do {
                if (func_02046644_inline(t)) {
                    if (n != 0) {
                        ResetWirelessOrSetStateTen();
                        n--;
                        t = OS_GetTick();
                    } else {
                        return 0;
                    }
                }
            } while (GetWirelessState() != 1);
        }
        if (gUsesBlockSession != 0) {
            StopBlockSession();
        }
        t = OS_GetTick();
        if (TryEndWireless() == 0) {
            do {
                if (func_02046644_inline(t)) {
                    return 0;
                }
            } while (TryEndWireless() == 0);
        }
        t = OS_GetTick();
        if (GetWirelessState() != 0) {
            do {
                if (func_02046644_inline(t)) {
                    return 0;
                }
            } while (GetWirelessState() != 0);
        }
    }
    gLinkLevelAvailable = 0;
    MI_CpuFill8(gParticipantPresent, 0, 16);
    gUsesBlockSession = 0;
    gFakeScanActive = 0;
    gMpParameterFlag = 0;
    gUnreadSetByScanGameInfoMatch = 0;
    gWirelessSessionActive = 0;
    return 1;
}

u32 ConnectionMB_IsMultiBootChild(void) {
    return SYSTEM_WORK_PTR->mWmBootBuf.mBootType == 2;
}


u32 IsMultiBootParentActive(void) {
    if (coop_linked && coop_link_is_child()) return 0;  // PORT: coop
    return gMultiBootParentActive;
}

u32 IsMultiBootParentInactive(void) {
    return IsMultiBootParentActive() == 0;  // PORT: coop
}

u32 IsParticipantPresent(u32 a) {
    if (a < 4) {
        return gParticipantPresent[a];
    }
    return 0;
}

u32 GetParticipantCount(void) {
    return gParticipantCount;
}

u16 GetOwnParticipantIndex(void) {
    if (coop_linked) return coop_own;  // PORT: coop
    return GetConnectMessageValue();
}

u32 GetLinkLevel(void) {
    if (gLinkLevelAvailable == 0) {
        return 0;
    }
    if (coop_linked) return coop_link_bars();  // PORT: coop
    return WM_GetLinkLevel();
}

u32 IsWirelessState8To10(void) {
    if (coop_linked) return 0;  // PORT: coop
    if (GetWirelessState() == 8 || GetWirelessState() == 9 || GetWirelessState() == 10) {
        return 1;
    }
    return 0;
}

u32 GetParticipantBitMask(void) {
    return GetIndexBitMask();
}

u32 TryClearEntryFlag(void) {
    if (coop_linked) return 1;  // PORT: coop
    return WM_SetEntry(0, 0) == 2;
}

u32 TryStartMultiBootParentSession(u32 a, u32 b) {
    gMultiBootParentActive = 1;
    gFakeScanActive = 0;
    gFreeMultiBootBuffersFlag = 0;
    gStartFirstArgument = a;
    SetParentGgid(a);
    if (TryMeasureChannelAndShutDown() == 0) {
        return 0;
    }
    gUsesBlockSession = 1;
    gMultiBootFileArgument = b;
    gTickSeededValue = OS_GetTickLo();
    gTickSeededValue = gTickSeededValue + 1;
    SetupMultiBootParent(gStartFirstArgument, gTickSeededValue);
    return 1;
}

u32 AdvanceMultiBootParentSession(u32 a) {
    gLinkLevelAvailable = 0;
    switch (GetMultiBootParentState()) {
        case 1:
            StartMultiBootParentAndRegisterFile((const u8 **) gMultiBootFileArgument, gParentChannelValue);
            break;
        case 2:
            gLinkLevelAvailable = 1;
            if (a == 6) {
                EndMultiBootToIdle();
                gUsesBlockSession = 0;
            }
            if (GetParentStateFieldByIndex(2) != 0 || GetParentStateFieldByIndex(3) != 0 || GetParentStateFieldByIndex(4) != 0) {
                if (a == 3) {
                    SetParentStateThreeDropStageOneChildren();
                }
            }
            break;
        case 3:
            gLinkLevelAvailable = 1;
            if (AreMultiBootChildrenBootable() != 0) {
                ApplyPairThreeToMask0aChildren();
            } else if (GetParentStateFieldByIndex(2) == 0 && GetParentStateFieldByIndex(3) == 0 && GetParentStateFieldByIndex(4) == 0) {
                EndMultiBootToIdle();
                gUsesBlockSession = 0;
            }
            break;
        case 4:
            gLinkLevelAvailable = 1;
            if (GetParentStateFieldByIndex(5) == 0 && GetParentStateFieldByIndex(4) == 0) {
                EndMultiBootToIdle();
                gUsesBlockSession = 0;
            }
            break;
        case 5:
            gLinkLevelAvailable = 1;
            break;
        case 7:
            EndMultiBootToIdle();
            gUsesBlockSession = 0;
            break;
    }
    if (gFreeMultiBootBuffersFlag != 0) {
        if (gMultiBootSegmentBuffer != 0) {
            FreeToHeap(gSavedCurrentHeap, gMultiBootSegmentBuffer);
            gMultiBootSegmentBuffer = 0;
        }
        if (gMultiBootInitBuffer != 0) {
            FreeToHeap(gSavedCurrentHeap, gMultiBootInitBuffer);
            gMultiBootInitBuffer = 0;
        }
        gFreeMultiBootBuffersFlag = 0;
    }
    return GetMultiBootParentState();
}

u8 *FindChildRecordUnlessStage0Or1(u32 a) {
    u32 r = GetChildStage(a);
    u8 *p;

    if (r != 0 && r != 1) {
        p = FindChildRecord(a);
        if (p == 0) {
            return 0;
        }
        return p;
    }
    return 0;
}

void *GetBootDataPointerIfMultiBootChild(void) {
    if (func_02046c88_inline()) {
        return (void *) HW_PTR(0x027ffbe0);
    }
    return 0;
}

u8 *FindChildMacAddressUnlessStage0Or1(u32 a) {
    u32 r = GetChildStage(a);
    u8 *p;

    if (r != 0 && r != 1) {
        p = GetChildMacAddress(a);
        if (p == 0) {
            return 0;
        }
        return p;
    }
    return 0;
}

void SetFakeScanState(u16 state) {
    gFakeScanState = state;
}

u32 GetFakeScanState(void) {
    return gFakeScanState;
}

void SetFakeChildState(u32 state) {
    gFakeChildState = state;
}

u32 GetFakeChildState(void) {
    return gFakeChildState;
}

u32 TryStartFakeScan(u32 a) {
    Unk02046644 b;
    u64 t;

    if (gWirelessSessionActive != 0) {
        return 0;
    }
    gMultiBootParentActive = 0;
    gFakeScanActive = 1;
    gFakeScanState = 2;
    gFakeChildState = 20;
    MI_CpuFill8(gFakeParentGameInfos, 0, sizeof(gFakeParentGameInfos));
    gStartFirstArgument = a;
    SetParentGgid(a);
    if (TryInitWirelessWithTimeout(0) == 0) {
        return 0;
    }
    OS_GetOwnerInfo(&b.mUnk_16);
    b.mUnk_00 = (b.mUnk_00 & ~0xf) | (b.mUnk_16.mFavoriteColor & 0xf);
    b.mUnk_01 = b.mUnk_16.mNickNameLength;
    MI_CpuCopy8(b.mUnk_16.mNickName, b.mUnk_02, b.mUnk_01 * 2);
    b.mUnk_00 = (b.mUnk_00 & ~0xf0) | 0x70;
    gFakeChildWorkBuffer = AllocFromCurrentHeapEx(MB_FakeGetWorkSize(), 32);
    SetupFakeChild((Unk0207b6e4 *) gFakeChildWorkBuffer, &b);
    MB_FakeSetCStateCallback((void (*)(u32)) SetFakeChildState);
    StartFakeScan((void (*)(u16)) SetFakeScanState, gStartFirstArgument);
    t = OS_GetTick();
    while (GetFakeScanState() != 2) {
        if (func_02046644_inline(t)) {
            return 0;
        }
    }
    return 1;
}
