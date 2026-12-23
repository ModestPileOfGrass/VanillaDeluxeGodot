#include "multiboot_task_thread_and_fake_parent.h"
#include "wireless_system_commands.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler_2.h"
#include "wireless_link_control.h"
#include "multiboot_parent_callback_and_block_info.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/multiboot_request_buffer.h"
#include "arm_fifo_messaging.h"
#include "lock_id_release_and_owner.h"
#include "lock_word_and_bus_ownership_4.h"
#include "cartridge_unlock.h"
#include "main/cpu_set_and_wait_loop.h"

void CTRDGi_ChangeLatestAccessCycle(CTRDGLockByProc *a) {
    a->mUnk_00 = (reg_MI_EXMEMCNT & 12) >> 2;
    a->mUnk_04 = (reg_MI_EXMEMCNT & 16) >> 4;
    reg_MI_EXMEMCNT = (reg_MI_EXMEMCNT & ~12) | 12;
    reg_MI_EXMEMCNT = reg_MI_EXMEMCNT & ~16;
}

void CTRDGi_RestoreAccessCycle(CTRDGLockByProc *a) {
    reg_MI_EXMEMCNT = (a->mUnk_00 << 2) | (reg_MI_EXMEMCNT & ~12);
    reg_MI_EXMEMCNT = (a->mUnk_04 << 4) | (reg_MI_EXMEMCNT & ~16);
}

void CTRDGi_LockByProcessor(u16 lockID, CTRDGLockByProc *info) {
    while (1) {
        info->mUnk_04 = OS_DisableInterrupts();
        info->mUnk_00 = OS_ReadOwnerOfLockWord(&SYSTEM_WORK_PTR->mLockCartridge) & 0x40;
        if (info->mUnk_00 != 0) {
            return;
        }
        if (OS_TryLockCartridge(lockID) == 0) {
            return;
        }
        OS_RestoreInterrupts(info->mUnk_04);
        SVC_WaitByLoop(1);
    }
}

void CTRDGi_UnlockByProcessor(u16 lockID, CTRDGLockByProc *info) {
    if (info->mUnk_00 == 0) {
        OS_UnLockCartridge(lockID);
    }
    OS_RestoreInterrupts(info->mUnk_04);
}

void CTRDGi_SendtoPxi(u32 a) {
    while (PXI_SendWordByFifo(13, a, 0) != 0) {
        SVC_WaitByLoop(1);
    }
}

void MBi_SetChildMPMaxSize(s32 packetSize) {
    gPieceSizes.mPieceSize = packetSize - 2;
    gPieceSizes.mPieceCount = 30 / gPieceSizes.mPieceSize;
    gPieceSizes.mBufSize = 30;
}

void MBi_SetParentPieceBuffer(MbRequestPieceBuf *buffer) {
    req_buf = buffer;
    MI_CpuFill8(buffer, 0, sizeof(*buffer));
}

void MBi_ClearParentPieceBuffer(s32 child) {
    if (req_buf == 0) {
        return;
    }
    MI_CpuFill8(&req_buf->mUnk_000[child - 1], 0, 30);
    req_buf->mDataBmp[child - 1] = 0;
}

u8 *MBi_MakeParentSendBuffer(MBCommParentBlockHeader *message, u8 *output) {
    u8 *c = output;

    *c++ = message->mType;
    switch (message->mType) {
        case 4:
            *c++ = message->mFid;
            *c++ = (message->mFid & 0xff00) >> 8;
            *c++ = message->mSeqno;
            *c++ = (message->mSeqno & 0xff00) >> 8;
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
    return c;
}

void *MBi_SetRecvBufferFromChild(u8 *bytes, Unk0207c474 *message, s32 child) {
    u8 *r;

    message->mUnk_00 = bytes[0];
    switch (message->mUnk_00) {
        case 7:
            if (IsGetAllRequestData(child) != 0) {
                return &req_buf->mUnk_000[child - 1];
            }
            message->mUnk_02 = bytes[1];
            if (message->mUnk_02 > gPieceSizes.mPieceCount) {
                return 0;
            }
            MI_CpuCopy8(bytes + 2, message->mUnk_03, gPieceSizes.mPieceSize);
            r = MBi_ReceiveRequestDataPiece(message, child);
            break;
        case 8:
            r = bytes + 3;
            *(u16 *) &message->mUnk_02 = bytes[1] & 0xff;
            *(u16 *) &message->mUnk_02 = *(u16 *) &message->mUnk_02 | ((bytes[2] << 8) & 0xff00);
            break;
        case 9:
            r = bytes + 3;
            *(u16 *) &message->mUnk_02 = bytes[1] & 0xff;
            *(u16 *) &message->mUnk_02 = *(u16 *) &message->mUnk_02 | ((bytes[2] << 8) & 0xff00);
            MI_CpuCopy8(r, &message->mUnk_03[1], gPieceSizes.mPieceSize);
            r += gPieceSizes.mPieceSize;
            break;
        default:
            return 0;
    }
    return r;
}

void *MBi_ReceiveRequestDataPiece(Unk0207c474 *message, s32 child) {
    MbRequestPieceBuf *t = req_buf;
    u8 c;

    if (t == 0) {
        return 0;
    }
    c = message->mUnk_02;
    if (c > gPieceSizes.mPieceCount) {
        return 0;
    }
    MI_CpuCopy8(message->mUnk_03, (u8 *) &t->mUnk_000[child - 1] + c * gPieceSizes.mPieceSize, gPieceSizes.mPieceSize);
    req_buf->mDataBmp[child - 1] |= 1 << c;
    if (IsGetAllRequestData(child) != 0) {
        return &req_buf->mUnk_000[child - 1];
    }
    return 0;
}

s32 IsGetAllRequestData(s32 child) {
    u16 i;

    for (i = 0; i < gPieceSizes.mPieceCount; i++) {
        if ((req_buf->mDataBmp[child - 1] & (1 << i)) == 0) {
            return 0;
        }
    }
    return 1;
}

u8 *MBi_MakeChildSendBuffer(Unk0207c474 *message, u8 *buffer) {
    u8 *c = buffer;

    *c++ = message->mUnk_00;
    switch (message->mUnk_00) {
        case 7:
            *c++ = message->mUnk_02;
            if (message->mUnk_02 > gPieceSizes.mPieceCount) {
                return 0;
            }
            MI_CpuCopy8(message->mUnk_03, c, gPieceSizes.mPieceSize);
            c += gPieceSizes.mPieceSize;
            break;
        case 9:
            *c = *(u16 *) &message->mUnk_02;
            c[1] = (*(u16 *) &message->mUnk_02 & 0xff00) >> 8;
            c += 2;
            MI_CpuCopy8(&message->mUnk_03[1], c, gPieceSizes.mPieceSize);
            c += gPieceSizes.mPieceSize;
            break;
        case 8:
        case 10:
        case 11:
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        default:
            return 0;
    }
    return c;
}

u8 MBi_SendRequestDataPiece(void *output, void *pieces) {
    gLastPieceIndex = (gLastPieceIndex + 1) % gPieceSizes.mPieceCount;
    MI_CpuCopy8(pieces + gLastPieceIndex * gPieceSizes.mPieceSize, output, gPieceSizes.mPieceSize);
    return gLastPieceIndex;
}

u8 gLastPieceIndex;
MbRequestPieceBuf *req_buf;
PieceSizes gPieceSizes;
