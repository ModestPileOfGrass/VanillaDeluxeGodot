#include "sound_archive_load.h"
#include "file_handle_setup.h"
#include "file_archive_access_5.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "heap_frame_allocator.h"
#include "linked_list_init.h"
#include "sound_command_requests.h"
#include "sound_command_queue_6.h"
#include "linked_list_ops.h"
#include "sound_command_queue_5.h"
#include "file_archive_access_6.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "sound_command_queue_7.h"
#include "file_archive_access_7.h"
#include "autoload_3/sound_archive_state.h"
#include "wave_data_and_bank_access.h"

static inline u32 func_0205f5a8_inline(u32 *q) {
    return *((volatile u32 *) (&q[16]));
}

void DisposeCallback(void *mem, NNSSndArc *arc, u32 fileId) {
    NNSSndArc *old;
    u32 ie;

    if (arc == 0) {
        return;
    }
    ie = OS_DisableInterrupts();
    old = NNS_SndArcSetCurrent(arc);
    if (mem == NNS_SndArcGetFileAddress(fileId)) {
        NNS_SndArcSetFileAddress(fileId, 0);
    }
    NNS_SndArcSetCurrent(old);
    OS_RestoreInterrupts(ie);
}

void SeqDisposeCallback(void *mem, s32 size, void *data1, u32 data2) {
    DisposeCallback(mem, data1, data2);
    SND_InvalidateSeqData(mem, mem + size);
}

void BankDisposeCallback(void *mem, s32 size, void *data1, u32 data2) {
    DisposeCallback(mem, data1, data2);
    SND_InvalidateBankData(mem, mem + size);
    SND_DestroyBank(mem);
}

void WaveArcDisposeCallback(void *mem, s32 size, void *data1, u32 data2) {
    DisposeCallback(mem, data1, data2);
    SND_InvalidateWaveData(mem, mem + size);
    SND_DestroyWaveArc(mem);
}

void WaveArcTableDisposeCallback(void *mem, s32 size, void *data1, u32 data2) {
    DisposeCallback(mem, data1, data2);
    SND_DestroyWaveArc(mem);
}

void SingleWaveDisposeCallback(void *mem, s32 size, void *data1, s32 data2) {
    if (mem == SND_GetWaveDataAddress(data1, data2)) {
        SND_SetWaveDataAddress(data1, data2, 0);
    }
    SND_InvalidateWaveData(mem, mem + size);
}

s32 LoadSingleWave(SNDWaveArc *waveArc, u32 waveNo, u32 fileId, void *heap) {
    u32 z;
    u32 s;
    u32 *q;
    void *p;
    u32 e;
    if (SND_GetWaveDataAddress(waveArc, waveNo) != 0) {
        return 1;
    }
    q = (u32 *) waveArc;
    e = SND_GetWaveDataCount(waveArc);
    q += waveArc->mWaveCount + waveNo;
    z = (waveNo < e - 1) ? (func_0205f5a8_inline(q)) : (waveArc->mFileSize);
    s = q[15];
    z = z - s;
    if (heap == 0) {
        return 0;
    }
    p = NNS_SndHeapAlloc(heap, z + 32, SingleWaveDisposeCallback, waveArc, waveNo);
    if (p == 0) {
        return 0;
    }
    if (z != NNS_SndArcReadFile(fileId, p, z, s)) {
        return 0;
    }
    DC_StoreRange(p, z);
    SND_SetWaveDataAddress(waveArc, waveNo, p);
    return 1;
}

s32 LoadSingleWaves(SNDWaveArc *waveArc, SNDBankData *bank, u32 waveArcNo, u32 fileId, void *heap) {
    SNDInstPos pos;
    SNDInstPos tmp;
    SNDInstData inst;

    SND_GetFirstInstDataPos(&tmp);
    pos = tmp;
    if (bank == 0) {
        return 0;
    }
    while (SND_GetNextInstData(bank, &inst, &pos) != 0) {
        if (inst.mType == 1 && waveArcNo == inst.mWave.mSecond) {
            if (LoadSingleWave(waveArc, inst.mWave.mFirst, fileId, heap) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

NNSSndHeap *NNS_SndHeapCreate(void *startAddress, u32 size) {
    u32 e = (u32) startAddress + size;
    u32 s = ((u32) startAddress + 3) & ~3;
    void *h;

    if (s > e) {
        return 0;
    }
    if (e - s < 16) {
        return 0;
    }
    h = NNS_FndCreateFrmHeapEx((void *) (s + 16), e - s - 16, 0);
    if (h == 0) {
        return 0;
    }
    if (InitHeap((NNSSndHeap *) s, h) != 0) {
        return (NNSSndHeap *) s;
    }
    NNS_FndDestroyFrmHeap(h);
    return 0;
}

void NNS_SndHeapDestroy(NNSSndHeap *heap) {
    NNS_SndHeapClear(heap);
    NNS_FndDestroyFrmHeap(heap->mHandle);
}

s32 NNS_SndHeapClear(NNSSndHeap *heap) {
    NNSFndList *l;
    Unk0205f320B *p;
    s32 f = 0;

    for (l = NNS_FndGetPrevListObject(&heap->mSectionList, 0); l != 0;
         l = NNS_FndGetPrevListObject(&heap->mSectionList, 0)) {
        for (p = NNS_FndGetPrevListObject(l, 0); p != 0; p = NNS_FndGetPrevListObject(l, p)) {
            if (p->mUnk_0c != 0) {
                p->mUnk_0c(p->mUnk_20, p->mUnk_08, (void *) p->mUnk_10, p->mUnk_14);
                f = 1;
            }
        }
        NNS_FndRemoveListObject(&heap->mSectionList, l);
    }
    NNS_FndFreeToFrmHeap(heap->mHandle, 3);
    if (f != 0) {
        EraseSync();
    }
    return NewSection(heap);
}

void *NNS_SndHeapAlloc(NNSSndHeap *heap, s32 size, void (*callback)(void *heap, s32 size, void *callback, s32 data1),
                       void *data1, s32 data2) {
    Unk0205f320B *p = NNS_FndAllocFromFrmHeapEx(heap->mHandle, ((size + 31) & ~31) + 32, 32);
    NNSFndList *l;

    if (p == 0) {
        return 0;
    }
    l = NNS_FndGetPrevListObject(&heap->mSectionList, 0);
    p->mUnk_08 = size;
    p->mUnk_0c = callback;
    p->mUnk_10 = (s32) data1;
    p->mUnk_14 = data2;
    NNS_FndAppendListObject(l, p);
    return p->mUnk_20;
}

s32 NNS_SndHeapSaveState(NNSSndHeap *heap) {
    if (NNS_FndRecordStateForFrmHeap(heap->mHandle, heap->mSectionList.mCount) == 0) {
        return -1;
    }
    if (NewSection(heap) != 0) {
        return heap->mSectionList.mCount - 1;
    }
    NNS_FndFreeByStateToFrmHeap(heap->mHandle, 0);
    return -1;
}

s32 NNS_SndHeapLoadState(NNSSndHeap *heap, s32 level) {
    NNSFndList *l;
    Unk0205f320B *p = 0;
    s32 f = 0;

    if (level == 0) {
        return NNS_SndHeapClear(heap);
    }
    if (level < heap->mSectionList.mCount) {
        do {
            l = NNS_FndGetPrevListObject(&heap->mSectionList, 0);
            for (p = NNS_FndGetPrevListObject(l, p); p != 0; p = NNS_FndGetPrevListObject(l, p)) {
                if (p->mUnk_0c != 0) {
                    p->mUnk_0c(p->mUnk_20, p->mUnk_08, (void *) p->mUnk_10, p->mUnk_14);
                    f = 1;
                }
            }
            NNS_FndRemoveListObject(&heap->mSectionList, l);
        } while (level < heap->mSectionList.mCount);
    }
    NNS_FndFreeByStateToFrmHeap(heap->mHandle, level);
    if (f != 0) {
        EraseSync();
    }
    NNS_FndRecordStateForFrmHeap(heap->mHandle, heap->mSectionList.mCount);
    return NewSection(heap);
}

void InitHeapSection(void *section) {
    NNS_FndInitList(section, 0);
}

s32 InitHeap(NNSSndHeap *heap, void *handle) {
    NNS_FndInitList(&heap->mSectionList, 12);
    heap->mHandle = handle;
    return NewSection(heap) != 0;
}

s32 NewSection(NNSSndHeap *heap) {
    void *p = NNS_FndAllocFromFrmHeapEx(heap->mHandle, 20, 4);

    if (p == 0) {
        return 0;
    }
    InitHeapSection(p);
    NNS_FndAppendListObject(&heap->mSectionList, p);
    return 1;
}

void EraseSync(void) {
    s32 r = SND_GetCurrentCommandTag();

    SND_FlushCommand(1);
    SND_WaitForCommandProc(r);
}

void OpenAndSetupSoundArchiveFile(NNSSndArc *a, char *b, void *c, s32 d) {
    a->mInfo = 0;
    a->mFat = 0;
    a->mSymbol = 0;
    if (FS_ConvertPathToFileID(&a->mFileId, (const u8 *) b) == 0) {
        return;
    }
    FS_InitFile(&a->mFile);
    if (FS_OpenFileFast(&a->mFile, a->mFileId) == 0) {
        return;
    }
    a->mFileOpen = 1;
    if (NNS_SndArcSetup(a, c, d) != 0) {
        sCurrent = a;
    }
}

s32 NNS_SndArcInit(NNSSndArc *arc, const char *filePath, void *heap, s32 symbolLoadFlag) {
    arc->mInfo = 0;
    arc->mFat = 0;
    arc->mSymbol = 0;
    if (FS_ConvertPathToFileID(&arc->mFileId, (const u8 *) filePath) == 0) {
        return 0;
    }
    FS_InitFile(&arc->mFile);
    if (FS_OpenFileFast(&arc->mFile, arc->mFileId) == 0) {
        return 0;
    }
    arc->mFileOpen = 1;
    if (NNS_SndArcSetup(arc, heap, symbolLoadFlag) == 0) {
        return 0;
    }
    sCurrent = arc;
    return 1;
}

s32 NNS_SndArcSetup(NNSSndArc *arc, void *heap, s32 symbolLoadFlag) {
    s32 n;

    if (FS_SeekFile(&arc->mFile, 0, 0) == 0) {
        return 0;
    }
    if (FS_ReadFile(&arc->mFile, arc, 48) != 48) {
        return 0;
    }
    if (heap != 0) {
        arc->mInfo = NNS_SndHeapAlloc(heap, arc->mHeader.mInfoSize, (Unk0205f320Cb) InfoDisposeCallback, arc, 0);
        if (arc->mInfo == 0) {
            return 0;
        }
        if (FS_SeekFile(&arc->mFile, arc->mHeader.mInfoOffset, 0) == 0) {
            return 0;
        }
        n = FS_ReadFile(&arc->mFile, arc->mInfo, arc->mHeader.mInfoSize);
        if (n != arc->mHeader.mInfoSize) {
            return 0;
        }
        arc->mFat = NNS_SndHeapAlloc(heap, arc->mHeader.mFatSize, (Unk0205f320Cb) FatDisposeCallback, arc, 0);
        if (arc->mFat == 0) {
            return 0;
        }
        if (FS_SeekFile(&arc->mFile, arc->mHeader.mFatOffset, 0) == 0) {
            return 0;
        }
        n = FS_ReadFile(&arc->mFile, arc->mFat, arc->mHeader.mFatSize);
        if (n != arc->mHeader.mFatSize) {
            return 0;
        }
        if (symbolLoadFlag != 0 && arc->mHeader.mSymbolDataSize != 0) {
            arc->mSymbol =
                NNS_SndHeapAlloc(heap, arc->mHeader.mSymbolDataSize, (Unk0205f320Cb) SymbolDisposeCallback, arc, 0);
            if (arc->mSymbol == 0) {
                return 0;
            }
            if (FS_SeekFile(&arc->mFile, arc->mHeader.mSymbolDataOffset, 0) == 0) {
                return 0;
            }
            n = FS_ReadFile(&arc->mFile, arc->mSymbol, arc->mHeader.mSymbolDataSize);
            if (n != arc->mHeader.mSymbolDataSize) {
                return 0;
            }
        }
    }
    return 1;
}

void NNS_SndArcInitOnMemory(NNSSndArc *arc, u8 *data) {
    u32 i;
    NNSSndArcFileInfo *e;

    MIi_CpuCopy32(data, arc, 48);
    arc->mInfo = arc->mHeader.mInfoOffset == 0 ? 0 : (NNSSndArcInfo *) (data + arc->mHeader.mInfoOffset);
    arc->mFat = arc->mHeader.mFatOffset == 0 ? 0 : (NNSSndArcFat *) (data + arc->mHeader.mFatOffset);
    arc->mSymbol =
        arc->mHeader.mSymbolDataOffset == 0 ? 0 : (NNSSndArcSymbol *) (data + arc->mHeader.mSymbolDataOffset);
    for (i = 0; i < arc->mFat->mCount; i++) {
        e = &arc->mFat->mFiles[i];
        e->mMem = e->mOffset == 0 ? 0 : data + e->mOffset;
    }
    arc->mFileOpen = 0;
    sCurrent = arc;
}

NNSSndArc *NNS_SndArcSetCurrent(NNSSndArc *arc) {
    NNSSndArc *previousArc = sCurrent;

    sCurrent = arc;
    return previousArc;
}

void *NNS_SndArcGetCurrent(void) {
    return sCurrent;
}

void *NNS_SndArcGetSeqInfo(s32 seqNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mSeqOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (seqNo < 0) {
        return 0;
    }
    if (seqNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[seqNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}

void *NNS_SndArcGetSeqArcInfo(s32 seqArcNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mSeqArcOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (seqArcNo < 0) {
        return 0;
    }
    if (seqArcNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[seqArcNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}

void *NNS_SndArcGetBankInfo(s32 bankNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mBankOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (bankNo < 0) {
        return 0;
    }
    if (bankNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[bankNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}



void *NNS_SndArcGetWaveArcInfo(s32 waveArcNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mWaveArcOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (waveArcNo < 0) {
        return 0;
    }
    if (waveArcNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[waveArcNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}

void *NNS_SndArcGetPlayerInfo(s32 playerNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mPlayerInfoOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (playerNo < 0) {
        return 0;
    }
    if (playerNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[playerNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}

void *NNS_SndArcGetGroupInfo(s32 groupNo) {
    NNSSndArc *s = sCurrent;
    NNSSndArcInfo *i = s->mInfo;
    Unk0205eb00T *t;
    u8 *r;
    u32 o;

    o = i->mGroupInfoOffset;
    t = o == 0 ? 0 : PTR_AT(Unk0205eb00T, i, o);
    if (t == 0) {
        return 0;
    }
    if (groupNo < 0) {
        return 0;
    }
    if (groupNo >= t->mUnk_00) {
        return 0;
    }
    o = t->mUnk_04[groupNo];
    r = (u8 *) s->mInfo;
    return o == 0 ? 0 : r + o;
}

s32 NNS_SndArcGetFileSize(u32 fileId) {
    NNSSndArcFat *fat = sCurrent->mFat;

    if (fileId >= fat->mCount) {
        return 0;
    }
    return fat->mFiles[fileId].mSize;
}

s32 NNS_SndArcReadFile(u32 fileId, void *buffer, u32 size, s32 offset) {
    NNSSndArc *s = sCurrent;
    NNSSndArcFat *f = s->mFat;
    NNSSndArcFileInfo *e;
    u32 r;

    if (fileId >= f->mCount) {
        return -1;
    }
    e = &f->mFiles[fileId];
    r = e->mSize - offset;
    if (size > r) {
        size = r;
    }
    if (FS_SeekFile(&s->mFile, e->mOffset + offset, 0) == 0) {
        return -1;
    }
    return FS_ReadFile(&s->mFile, buffer, size);
}

void *NNS_SndArcGetFileAddress(u32 fileId) {
    NNSSndArcFat *fat = sCurrent->mFat;

    if (fileId >= fat->mCount) {
        return 0;
    }
    return fat->mFiles[fileId].mMem;
}

void NNS_SndArcSetFileAddress(u32 fileId, void *address) {
    sCurrent->mFat->mFiles[fileId].mMem = address;
}

void InfoDisposeCallback(void *mem, u32 size, void *data1, u32 data2) {
    NNSSndArc *arc = data1;

    arc->mInfo = 0;
}

void FatDisposeCallback(void *mem, u32 size, void *data1, u32 data2) {
    NNSSndArc *arc = data1;

    arc->mFat = 0;
}

void SymbolDisposeCallback(void *mem, u32 size, void *data1, u32 data2) {
    NNSSndArc *arc = data1;

    arc->mSymbol = 0;
}
