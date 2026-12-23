#pragma once

#include "types.h"

typedef struct NNSSndArc NNSSndArc;
typedef struct NNSSndHeap NNSSndHeap;

extern s32 gSeqArcSlotCursor;
extern s32 gCurrentSeqPlayerIndex;
extern s32 gPlayerVolume;
extern s32 gTempoRaised;
extern s32 gArc29Seq40StartedFlag;
extern s32 gArc25Seq10StartedFlagStartAndUpdate;
extern s32 gArc25Seq10StartedFlagUpdateOnly;
extern s32 gArc25Seq11StartedFlag;
extern s32 gSeqArcStartVolume;
extern s32 gCurrentSeqNo;
extern s32 gBaseSoundHeapState;
extern s32 gCurrentSoundHeapState;
extern s32 gSeqStartDelayCount;
extern s32 gCaptureOutputEffect;
extern s32 gSoundCharacterIndex;
extern s32 gTrackMuteFlag;
extern s32 gFileSoundInitDone;
extern struct NNSSndHeap *gSndHeap;
extern s32 gUnreadSetByFileSoundInit;
extern struct NNSSndArc *gCurrentSoundArchive;
extern s32 gPreviousPositionOffset;
extern s32 gSoundSetupDone;
extern s32 gSoundUpdateEnabled;
extern s32 gSeqStartBlockFlag;
extern s32 gLoadedSoundGroup;
extern s16 gSeqVariableValues[4];
extern struct KindTableRecord **gKindRecordsByNumber;
