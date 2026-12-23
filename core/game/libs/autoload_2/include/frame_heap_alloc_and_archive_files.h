#pragma once

#include "types.h"
#include "heap_expanded_allocator.h"
#include "sound_archive_stream.h"

typedef struct NNSiFndFrmHeapHead NNSiFndFrmHeapHead;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02056aecA {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u16 mUnk_08;
} Unk02056aecA;

typedef struct NNSFndArchive {
    /* 00 */ FSArchive mFsArchive;
    /* 5c */ void *mArcBinary;
    /* 60 */ Unk02056aecA *mFatData;
    /* 64 */ u8 *mFileImage;
} NNSFndArchive;

void *AllocFromTail_(NNSiFndFrmHeapHead *frmHeap, u32 size, u32 alignment);
void *AllocFromHead_(NNSiFndFrmHeapHead *a, u32 b, u32 c);
NNSFndHeapHandle InitFrameHeap(NNSFndHeapHandle startAddress, void *endAddress, u16 optFlag);
u32 TryOpenArchiveFileById(FSFile *a, NNSFndArchive *b, u32 c);
u8 *NNS_FndGetArchiveFileByIndex(NNSFndArchive *a, u32 b);
u32 ArchiveUnload(NNSFndArchive *archive);
u32 ArchiveLoadFromMemory(NNSFndArchive *archive, const u8 *name, void *header);

#ifdef __cplusplus
}
#endif
