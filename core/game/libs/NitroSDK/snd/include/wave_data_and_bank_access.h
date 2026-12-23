#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct UnsignedHalfwordPair {
    /* 00 */ u16 mFirst;
    /* 02 */ u16 mSecond;
} UnsignedHalfwordPair;

// A simple instrument: mWave, then the pair mSecondPair and the halfword mLastHalfword, copied unchanged.
typedef struct InstSimple {
    /* 00 */ UnsignedHalfwordPair mWave;
    /* 04 */ UnsignedHalfwordPair mKeyAndEnvelope;
    /* 08 */ u16 mReleaseAndPan;
} InstSimple;

// Values of SNDInstData.mType. The five simple types share the InstSimple layout; the code does not tell them apart.
enum {
    INSTRUMENT_KIND_SIMPLE_FIRST = 1,
    INSTRUMENT_KIND_SIMPLE_SECOND,
    INSTRUMENT_KIND_SIMPLE_THIRD,
    INSTRUMENT_KIND_SIMPLE_FOURTH,
    INSTRUMENT_KIND_SIMPLE_FIFTH,
    INSTRUMENT_KIND_DRUM_SET = 0x10,
    INSTRUMENT_KIND_KEY_SPLIT,
};

// An instrument entry: mType, then mWave, mKeyAndEnvelope and mReleaseAndPan as in InstSimple.
typedef struct SNDInstData {
    /* 00 */ u8 mType;
    /* 02 */ UnsignedHalfwordPair mWave;
    /* 06 */ UnsignedHalfwordPair mKeyAndEnvelope;
    /* 0a */ u16 mReleaseAndPan;
} SNDInstData;

// Two bytes (the second minus the first plus one is the number of entries), then the 12-byte entries.
typedef struct InstDrumSet {
    /* 00 */ u8 mMin;
    /* 01 */ u8 mMax;
    /* 02 */ SNDInstData mInstOffset[1];
} InstDrumSet;

#define KEY_SPLIT_ARRAY_LENGTH 8

// Eight bytes (0 for an unused entry), then eight 12-byte entries.
typedef struct InstKeySplit {
    /* 00 */ u8 mKey[KEY_SPLIT_ARRAY_LENGTH];
    /* 08 */ SNDInstData mInstOffset[KEY_SPLIT_ARRAY_LENGTH];
} InstKeySplit;

// Position in the entries of an SNDBankData, set by SND_GetFirstInstDataPos and advanced by SND_GetNextInstData.
typedef struct SNDInstPos {
    /* 00 */ u32 mPrgNo;
    /* 04 */ u32 mIndex;
} SNDInstPos;

typedef struct SNDWaveArc SNDWaveArc;

// A bank's link to a wave archive: mWaveArc and the next link in that archive's chain.
typedef struct SNDWaveArcLink {
    /* 00 */ SNDWaveArc *mWaveArc;
    /* 04 */ struct SNDWaveArcLink *mNext;
} SNDWaveArcLink;

// Bank file: four wave archive links, then the instrument offsets that SND_GetNextInstData walks.
typedef struct SNDBankData {
    /* 00 */ u8 mUnk_00[0x18];
    /* 18 */ SNDWaveArcLink mWaveArcLink[4];
    /* 38 */ u32 mInstCount;
    /* 3c */ u32 mInstOffset[];
} SNDBankData;

typedef struct SNDWaveArc {
    /* 00 */ u8 mUnk_00[8];
    /* 08 */ u32 mFileSize;
    /* 0c */ u8 mUnk_0c[0xc];
    /* 18 */ SNDWaveArcLink *mTopLink;
    /* 1c */ u8 mReserved[0x1c];
    /* 38 */ u32 mWaveCount;
    /* 3c */ u32 mWaveOffset[];
} SNDWaveArc;

void *SND_GetWaveDataAddress(SNDWaveArc *waveArc, u32 index);
void SND_SetWaveDataAddress(SNDWaveArc *waveArc, u32 index, void *address);
u32 SND_GetWaveDataCount(SNDWaveArc *waveArc);
u32 SND_GetNextInstData(SNDBankData *bank, SNDInstData *inst, SNDInstPos *pos);
void SND_GetFirstInstDataPos(SNDInstPos *pos);
void SND_DestroyWaveArc(SNDWaveArc *waveArc);
void SND_DestroyBank(SNDBankData *bank);
void SND_AssignWaveArc(SNDBankData *bank, s32 index, SNDWaveArc *waveArc);

#ifdef __cplusplus
}
#endif
