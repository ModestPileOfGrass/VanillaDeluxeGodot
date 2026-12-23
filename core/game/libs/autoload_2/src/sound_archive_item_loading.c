#include "sound_archive_item_loading.h"
#include "sound_archive_stream.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "linked_list_ops.h"
#include "sound_fader.h"
#include "wave_data_and_bank_access.h"
#include "thread_sync_and_console_info_7.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "sound_archive_load.h"

#include "autoload_3/sound_archive_state.h"
#include "autoload_3/sound_command_list.h"
#include "autoload_3/sound_stream_player_slots.h"
#include "autoload_3/sound_stream_player_mutex.h"
#include "sound_player_control.h"

struct NNSSndHeap;
typedef struct NNSSndSeqPlayer NNSSndSeqPlayer;
typedef struct NNSSndHandle NNSSndHandle;

void ForceStopStrm_(NNSSndStrmPlayer *player) {
    OS_LockMutex(&data_02093c5c);
    if (sPrepareThread != 0) {
        OS_LockMutex((OSMutex *)(sPrepareThread + 0x4c8));
    }
    if (player->mPlayFlag) {
        NNS_SndStrmStop(&player->mStream);
    }
    if (player->mActiveFlag) {
        player->mUnk_16c(player);
    }
    ReleasePlayerAndItsCommands(player);
    OS_UnlockMutex(&data_02093c5c);
    if (sPrepareThread != 0) {
        OS_UnlockMutex((OSMutex *)(sPrepareThread + 0x4c8));
    }
}

void ReleasePlayerAndItsCommands(NNSSndStrmPlayer *a) {
    if (!a->mActiveFlag) {
        return;
    }
    FreeChannel(a);
    a->mUnk_164(a);
    RemoveCommandByPlayer(gPlayerCommandList, (s32) a);
    if (sPrepareThread != 0) {
        RemoveCommandByPlayer(sPrepareThread + 0x4e0, (s32) a);
    }
    FreePlayer(a);
}

void FreeChannel(NNSSndStrmPlayer *a) {
    if (a->mAllocChannelCount == 0) {
        return;
    }
    a->mAllocChannelCount--;
    if (a->mAllocChannelCount == 0) {
        NNS_SndStrmFreeChannel(&a->mStream);
    }
}

void RemoveCommandByPlayer(void *commandList, s32 player) {
    u32 s;
    s32 *p;
    s32 *n;

    s = OS_DisableInterrupts();
    for (p = NNS_FndGetNextListObject(commandList, 0); p != 0; p = n) {
        n = NNS_FndGetNextListObject(commandList, p);
        if (p[2] == player) {
            NNS_FndRemoveListObject(commandList, p);
            FreeCommandBuffer(p);
        }
    }
    OS_RestoreInterrupts(s);
}

void FreeCommandBuffer(void *a) {
    u32 s;

    s = OS_DisableInterrupts();
    NNS_FndAppendListObject((NNSFndList *) sFreeCommandList, a);
    OS_RestoreInterrupts(s);
}

s32 NNS_SndArcPlayerSetup(void *heap) {
    s32 i;
    Unk0205f7fcQ *p;
    s32 j;
    NNS_SndArcGetCurrent();
    for (i = 0; i < 32; i++) {
        p = NNS_SndArcGetPlayerInfo(i);
        if (p == 0) {
            continue;
        }
        NNS_SndPlayerSetPlayableSeqCount(i, p->mUnk_00);
        NNS_SndPlayerSetAllocatableChannel(i, p->mUnk_02);
        if (p->mUnk_04 == 0 || heap == 0) {
            continue;
        }
        for (j = 0; j < p->mUnk_00; j++) {
            if (NNS_SndPlayerCreateHeap(i, heap, p->mUnk_04) == 0) {
                return 0;
            }
        }
    }

    return 1;
}

s32 NNS_SndArcPlayerStartSeq(void *handle, s32 seqNo) {
    NNSSndArcSeqInfo *l;

    l = NNS_SndArcGetSeqInfo(seqNo);
    if (l == 0) {
        return 0;
    }
    return StartSeq(handle, l->mUnk_09, l->mUnk_04, l->mUnk_08, l, seqNo);
}

s32 NNS_SndArcPlayerStartSeqArc(void *handle, u32 seqArcNo, s32 index) {
    u32 *k;
    void *r;
    NNSSndSeqArcSeqInfo *l;

    k = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (k == 0) {
        return 0;
    }
    r = NNS_SndArcGetFileAddress(*k);
    if (r == 0) {
        return 0;
    }
    l = NNSi_SndSeqArcGetSeqInfo(r, index);
    if (l == 0) {
        return 0;
    }
    return StartSeqArc(handle, l->mParam.mPlayerNo, l->mParam.mBankNo, l->mParam.mPlayerPrio, l, r, seqArcNo,
                       index);
}

s32 StartSeq(void *handle, s32 playerNo, u32 bankNo, s32 playerPrio, NNSSndArcSeqInfo *info, s32 seqNo) {
    void *p;
    void *q;
    void *s;
    void *r;

    p = NNSi_SndPlayerAllocSeqPlayer(handle, playerNo, playerPrio);
    if (p == 0) {
        return 0;
    }
    q = NNSi_SndPlayerAllocHeap(playerNo, p);
    if (NNSi_SndArcLoadBank(bankNo, 6, q, 0, &r) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(p);
        return 0;
    }
    if (NNSi_SndArcLoadSeq(seqNo, 1, q, 0, &s) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(p);
        return 0;
    }
    NNSi_SndPlayerStartSeq(p, s + ((Unk0205f7fcF *) s)->mUnk_18, 0, r);
    NNS_SndPlayerSetInitialVolume(handle, info->mUnk_06);
    NNS_SndPlayerSetChannelPriority(handle, info->mUnk_07);
    NNS_SndPlayerSetSeqNo(handle, seqNo);
    return 1;
}

s32 StartSeqArc(void *handle, s32 playerNo, u32 bankNo, s32 playerPrio, NNSSndSeqArcSeqInfo *sound, void *seqArc, s32 seqArcNo,
                s32 index) {
    void *p;
    void *r;

    p = NNSi_SndPlayerAllocSeqPlayer(handle, playerNo, playerPrio);
    if (p == 0) {
        return 0;
    }
    if (NNSi_SndArcLoadBank(bankNo, 6, NNSi_SndPlayerAllocHeap(playerNo, p), 0, &r) != 0) {
        NNSi_SndPlayerFreeSeqPlayer(p);
        return 0;
    }
    NNSi_SndPlayerStartSeq(p, seqArc + ((Unk0205f7fcF *) seqArc)->mUnk_18, sound->mOffset, r);
    NNS_SndPlayerSetInitialVolume(handle, sound->mParam.mVolume);
    NNS_SndPlayerSetChannelPriority(handle, sound->mParam.mChannelPrio);
    NNS_SndPlayerSetSeqArcNo(handle, seqArcNo, index);
    return 1;
}

s32 NNS_SndArcLoadGroup(s32 groupNo, void *heap) {
    return NNSi_SndArcLoadGroup(groupNo, heap) == 0;
}

s32 NNS_SndArcLoadSeq(u32 seqNo, void *heap) {
    return NNSi_SndArcLoadSeq(seqNo, 255, heap, 1, 0) == 0;
}

s32 NNSi_SndArcLoadGroup(u32 groupNo, void *heap) {
    Unk0205f7fcT *t = NNS_SndArcGetGroupInfo(groupNo);
    u32 i;
    if (t == 0) {
        return 1;
    }
    for (i = 0; i < t->mUnk_00; i++) {
        Unk0205f7fcE *e = &t->mUnk_04[i];
        s32 rc;
        switch (e->mUnk_00) {
            case 0:
                rc = NNSi_SndArcLoadSeq(e->mUnk_04, e->mUnk_01, heap, 1, 0);
                if (rc != 0) {
                    return rc;
                }
                break;

            case 3:
                rc = NNSi_SndArcLoadSeqArc(e->mUnk_04, e->mUnk_01, heap, 1, 0);
                if (rc != 0) {
                    return rc;
                }
                break;

            case 1:
                rc = NNSi_SndArcLoadBank(e->mUnk_04, e->mUnk_01, heap, 1, 0);
                if (rc != 0) {
                    return rc;
                }
                break;

            case 2:
                rc = NNSi_SndArcLoadWaveArc(e->mUnk_04, e->mUnk_01, heap, 1, 0);
                if (rc != 0) {
                    return rc;
                }
                break;
        }
    }
    return 0;
}

s32 NNSi_SndArcLoadSeq(u32 seqNo, u32 loadFlag, void *heap, s32 bSetAddr, void **pData) {
    Unk0205f7fcK *k;
    void *r;
    s32 rc;

    k = NNS_SndArcGetSeqInfo(seqNo);
    if (k == 0) {
        return 2;
    }
    rc = NNSi_SndArcLoadBank(k->mUnk_04, loadFlag, heap, bSetAddr, 0);
    if (rc != 0) {
        return rc;
    }
    if (loadFlag & 1) {
        r = LoadSeq(k->mUnk_00, heap, bSetAddr);
        if (r == 0) {
            return 6;
        }
    } else {
        r = NNS_SndArcGetFileAddress(k->mUnk_00);
    }
    if (pData != 0) {
        *pData = r;
    }
    return 0;
}

s32 NNSi_SndArcLoadSeqArc(u32 seqArcNo, u32 loadFlag, void *heap, s32 bSetAddr, void **pData) {
    u32 *k;
    void *r;

    k = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (k == 0) {
        return 3;
    }
    if (loadFlag & 8) {
        r = LoadSeqArc(*k, heap, bSetAddr);
        if (r == 0) {
            return 7;
        }
    } else {
        r = NNS_SndArcGetFileAddress(*k);
    }
    if (pData != 0) {
        *pData = r;
    }
    return 0;
}

s32 NNSi_SndArcLoadBank(u32 bankNo, u32 loadFlag, void *heap, s32 bSetAddr, void **pData) {
    Unk0205f7fcJ *j;
    Unk0205f7fcI *m;
    void *r;
    void *w;
    s32 i;
    s32 rc;
    u32 f;

    j = NNS_SndArcGetBankInfo(bankNo);
    if (j == 0) {
        return 4;
    }
    if (loadFlag & 2) {
        r = LoadBank(j->mUnk_00, heap, bSetAddr);
        if (r == 0) {
            return 8;
        }
    } else {
        r = NNS_SndArcGetFileAddress(j->mUnk_00);
    }
    f = loadFlag & 4;
    for (i = 0; i < 4; i++) {
        if (j->mUnk_04[i] == 0xffff) {
            continue;
        }
        m = NNS_SndArcGetWaveArcInfo(j->mUnk_04[i]);
        if (m == 0) {
            return 5;
        }
        rc = NNSi_SndArcLoadWaveArc(j->mUnk_04[i], loadFlag, heap, bSetAddr, &w);
        if (rc != 0) {
            return rc;
        }
        if ((m->mUnk_03 & 1) && f != 0) {
            if (LoadSingleWaves(w, r, i, m->mUnk_00, heap) == 0) {
                return 9;
            }
        }
        if (r != 0 && w != 0) {
            SND_AssignWaveArc(r, i, w);
        }
    }
    if (pData != 0) {
        *pData = r;
    }
    return 0;
}

s32 NNSi_SndArcLoadWaveArc(u32 waveArcNo, u32 loadFlag, void *heap, s32 bSetAddr, void **pData) {
    Unk0205f7fcI *m;
    void *r;

    m = NNS_SndArcGetWaveArcInfo(waveArcNo);
    if (m == 0) {
        return 5;
    }
    if (loadFlag & 4) {
        if ((m->mUnk_03 & 1)) {
            r = LoadWaveArcTable(m->mUnk_00, heap, bSetAddr);
        } else {
            r = LoadWaveArc(m->mUnk_00, heap, bSetAddr);
        }
        if (r == 0) {
            return 9;
        }
    } else {
        r = NNS_SndArcGetFileAddress(m->mUnk_00);
    }
    if (pData != 0) {
        *pData = r;
    }
    return 0;
}

void *NNSi_SndArcLoadFile(u32 fileId, void (*callback)(void *fileId, s32 callback, void *data1, u32 data2), void *data1,
                          void *data2, void *heap) {
    s32 s;
    void *r;

    s = NNS_SndArcGetFileSize(fileId);
    if (s == 0) {
        return 0;
    }
    if (heap == 0) {
        return 0;
    }
    r = NNS_SndHeapAlloc(heap, s + 32, (void (*)(void *, s32, void *, s32)) callback, data1,
                         (s32) data2);
    if (r == 0) {
        return 0;
    }
    if (s != NNS_SndArcReadFile(fileId, r, s, 0)) {
        return 0;
    }
    DC_StoreRange(r, s);
    return r;
}

void *LoadSeq(u32 fileId, void *heap, s32 bSetAddr) {
    void *r;
    void *d;

    r = NNS_SndArcGetFileAddress(fileId);
    if (r == 0) {
        d = bSetAddr ? NNS_SndArcGetCurrent() : 0;
        r = NNSi_SndArcLoadFile(fileId, SeqDisposeCallback, d, (void *) fileId, heap);
        if (bSetAddr != 0 && r != 0) {
            NNS_SndArcSetFileAddress(fileId, r);
        }
    }
    return r;
}

void *LoadSeqArc(u32 fileId, void *heap, s32 bSetAddr) {
    void *r;
    void *d;

    r = NNS_SndArcGetFileAddress(fileId);
    if (r == 0) {
        d = bSetAddr ? NNS_SndArcGetCurrent() : 0;
        r = NNSi_SndArcLoadFile(fileId, SeqDisposeCallback, d, (void *) fileId, heap);
        if (bSetAddr != 0 && r != 0) {
            NNS_SndArcSetFileAddress(fileId, r);
        }
    }
    return r;
}

void *LoadBank(u32 fileId, void *heap, s32 bSetAddr) {
    void *r;
    void *d;

    r = NNS_SndArcGetFileAddress(fileId);
    if (r == 0) {
        d = bSetAddr ? NNS_SndArcGetCurrent() : 0;
        r = NNSi_SndArcLoadFile(fileId, BankDisposeCallback, d, (void *) fileId, heap);
        if (bSetAddr != 0 && r != 0) {
            NNS_SndArcSetFileAddress(fileId, r);
        }
    }
    return r;
}

void *LoadWaveArc(u32 fileId, void *heap, s32 bSetAddr) {
    void *r;
    void *d;

    r = NNS_SndArcGetFileAddress(fileId);
    if (r == 0) {
        d = bSetAddr ? NNS_SndArcGetCurrent() : 0;
        r = NNSi_SndArcLoadFile(fileId, WaveArcDisposeCallback, d, (void *) fileId, heap);
        if (bSetAddr != 0 && r != 0) {
            NNS_SndArcSetFileAddress(fileId, r);
        }
    }
    return r;
}

static inline s32 func_0205f7fc_inline(s32 n) {
    return n + 60;
}

void *LoadWaveArcTable(u32 fileId, void *heap, s32 bSetAddr) {
    void *r;
    void *d;
    s32 q;
    s32 n;
    r = NNS_SndArcGetFileAddress(fileId);
    if (r == 0) {
        if (NNS_SndArcReadFile(fileId, &sWaveArcHeader, 60, 0) != 60) {
            return 0;
        }
        n = sWaveArcHeader.mUnk_38 * 4;
        q = n * 2 + 60;
        if (heap == 0) {
            return 0;
        }
        d = (bSetAddr) ? (NNS_SndArcGetCurrent()) : (0);
        r = NNS_SndHeapAlloc(heap, q + 32,
                             (void (*)(void *, s32, void *, s32)) WaveArcTableDisposeCallback, d, fileId);
        if (r == 0) {
            return 0;
        }
        if (NNS_SndArcReadFile(fileId, r, n + 60, 0) != func_0205f7fc_inline(n)) {
            return 0;
        }
        MI_CpuCopy8(r + 60, r + 60 + ((s32 *) r)[14] * 4, n);
        MI_CpuFill8(r + 60, 0, n);
        DC_StoreRange(r, q);
        if (bSetAddr != 0) {
            NNS_SndArcSetFileAddress(fileId, r);
        }
    }
    return r;
}
