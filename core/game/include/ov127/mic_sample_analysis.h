#pragma once

#include "types.h"

u8 ComputeMicLevelFromSamples();

void SetMicLimitLevel(u8 limitLevel);
void StopMicSampleAnalysis();

BOOL IsMicSampleAnalysisActive();

void StartMicSampleAnalysis();

s32 GetMicSampleAmplitude(s32 sample);

u32 ClampMicSampleHalfword(u32 sample);
u32 ClampMicSample(u32 sample);

extern u8 gMicLevel;
extern s32 gMicMatchCount;
extern s32 gMicPeakAmplitude;
extern s32 gMicCrossingRate;
extern s32 gMicLoudCount;
extern s32 gMicLongestPeriods[];
extern s32 gIsMicAnalysisActive;
extern u8 gMicPeriodBuckets[4];
