#pragma once

#include "types.h"
#include "sound_archive_stream.h"
#include "linked_list_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

// File table entry: offset and size in the archive file, and the address it is loaded at.
typedef struct NNSSndArcFileInfo {
    /* 00 */ u32 mOffset;
    /* 04 */ u32 mSize;
    /* 08 */ void *mMem;
    /* 0c */ u32 mReserved;
} NNSSndArcFileInfo;

// The file table of a sound archive: mCount entries of file info (mFiles).
typedef struct NNSSndArcFat {
    /* 00 */ u8 mBlockHeader[8];
    /* 08 */ u32 mCount;
    /* 0c */ NNSSndArcFileInfo mFiles[1];
} NNSSndArcFat;

// Info block: offsets of the sequence, sequence archive, bank, wave archive, player and group tables.
typedef struct NNSSndArcInfo {
    /* 00 */ u8 mBlockHeader[8];
    /* 08 */ u32 mSeqOffset;
    /* 0c */ u32 mSeqArcOffset;
    /* 10 */ u32 mBankOffset;
    /* 14 */ u32 mWaveArcOffset;
    /* 18 */ u32 mPlayerInfoOffset;
    /* 1c */ u32 mGroupInfoOffset;
} NNSSndArcInfo;

// Symbol block of a sound archive; only a pointer to it is kept.
typedef struct NNSSndArcSymbol NNSSndArcSymbol;

// The header of a sound archive file: where the symbol, info, FAT and file image blocks are.
typedef struct NNSSndArcHeader {
    /* 00 */ u8 mFileHeader[0x10];
    /* 10 */ u32 mSymbolDataOffset;
    /* 14 */ u32 mSymbolDataSize;
    /* 18 */ u32 mInfoOffset;
    /* 1c */ u32 mInfoSize;
    /* 20 */ u32 mFatOffset;
    /* 24 */ u32 mFatSize;
    /* 28 */ u32 mFileImageOffset;
    /* 2c */ u32 mFileImageSize;
} NNSSndArcHeader;

// Sound archive.
typedef struct NNSSndArc {
    /* 00 */ NNSSndArcHeader mHeader;
    /* 30 */ u32 mFileOpen;
    /* 34 */ FSFile mFile;
    /* 7c */ FSFileID mFileId;
    /* 84 */ NNSSndArcFat *mFat;
    /* 88 */ NNSSndArcSymbol *mSymbol;
    /* 8c */ NNSSndArcInfo *mInfo;
} NNSSndArc;

void SymbolDisposeCallback(void *mem, u32 size, void *data1, u32 data2);
void FatDisposeCallback(void *mem, u32 size, void *data1, u32 data2);
void InfoDisposeCallback(void *mem, u32 size, void *data1, u32 data2);

#ifdef __cplusplus
}
#endif

typedef struct NNSSndArc NNSSndArc;
typedef struct SNDBankData SNDBankData;
typedef struct SNDWaveArc SNDWaveArc;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0205eb00T {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04[1];
} Unk0205eb00T;

typedef struct NNSSndHeap {
    /* 00 */ void *mHandle;
    /* 04 */ NNSFndList mSectionList;
} NNSSndHeap;

typedef void (*Unk0205f320Cb)(void *a, s32 b, void *c, s32 d);

typedef struct Unk0205f320B {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ s32 mUnk_08;
    /* 0c */ Unk0205f320Cb mUnk_0c;
    /* 10 */ s32 mUnk_10;
    /* 14 */ s32 mUnk_14;
    /* 18 */ u8 mUnk_18[8];
    /* 20 */ u8 mUnk_20[1];
} Unk0205f320B;

extern NNSSndArc gFileSndArc;
extern NNSSndArc gOnMemorySndArc;

void NNS_SndArcSetFileAddress(u32 fileId, void *address);
void *NNS_SndArcGetFileAddress(u32 fileId);
s32 NNS_SndArcReadFile(u32 fileId, void *buffer, u32 size, s32 offset);
s32 NNS_SndArcGetFileSize(u32 fileId);
void *NNS_SndArcGetGroupInfo(s32 groupNo);
void *NNS_SndArcGetPlayerInfo(s32 playerNo);
void *NNS_SndArcGetWaveArcInfo(s32 waveArcNo);
void *NNS_SndArcGetBankInfo(s32 bankNo);
void *NNS_SndArcGetSeqArcInfo(s32 seqArcNo);
void *NNS_SndArcGetSeqInfo(s32 seqNo);
void *NNS_SndArcGetCurrent(void);
NNSSndArc *NNS_SndArcSetCurrent(NNSSndArc *arc);
void NNS_SndArcInitOnMemory(NNSSndArc *arc, u8 *data);
s32 NNS_SndArcSetup(NNSSndArc *arc, void *heap, s32 symbolLoadFlag);
s32 NNS_SndArcInit(NNSSndArc *arc, const char *filePath, void *heap, s32 symbolLoadFlag);
void OpenAndSetupSoundArchiveFile(NNSSndArc *a, char *b, void *c, s32 d);
void EraseSync(void);
s32 NewSection(NNSSndHeap *heap);
s32 InitHeap(NNSSndHeap *heap, void *handle);
void InitHeapSection(void *section);
s32 NNS_SndHeapLoadState(NNSSndHeap *heap, s32 level);
s32 NNS_SndHeapSaveState(NNSSndHeap *heap);
void *NNS_SndHeapAlloc(NNSSndHeap *heap, s32 size, void (*callback)(void *heap, s32 size, void *callback, s32 data1),
                       void *data1, s32 data2);
s32 NNS_SndHeapClear(NNSSndHeap *heap);
void NNS_SndHeapDestroy(NNSSndHeap *heap);
NNSSndHeap *NNS_SndHeapCreate(void *startAddress, u32 size);
s32 LoadSingleWaves(SNDWaveArc *waveArc, SNDBankData *bank, u32 waveArcNo, u32 fileId, void *heap);
s32 LoadSingleWave(SNDWaveArc *waveArc, u32 waveNo, u32 fileId, void *heap);
void SingleWaveDisposeCallback(void *mem, s32 size, void *data1, s32 data2);
void WaveArcTableDisposeCallback(void *mem, s32 size, void *data1, u32 data2);
void WaveArcDisposeCallback(void *mem, s32 size, void *data1, u32 data2);
void BankDisposeCallback(void *mem, s32 size, void *data1, u32 data2);
void SeqDisposeCallback(void *mem, s32 size, void *data1, u32 data2);
void DisposeCallback(void *mem, NNSSndArc *arc, u32 fileId);

#ifdef __cplusplus
}
#endif
