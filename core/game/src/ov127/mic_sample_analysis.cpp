#include "ov127/mic_sample_analysis.h"
#include "types.h"
#include "ov127/common.h"
#include "main/file_slot_loading.h"
#include "main/frame_counter.h"
#include "ov127/climb_decor_marker_entries.h"

u32 ClampMicSample(u32 sample) {
    if (sample == 255) {
        sample = 254;
    }
    return sample;
}

u32 ClampMicSampleHalfword(u32 sample) {
    if (sample == 0xfff0) {
        sample = 0xffe0;
    }
    return sample;
}

s32 GetMicSampleAmplitude(s32 sample) {
    if (sample > 127 && sample <= 254) {
        return sample - 127;
    }
    return 127 - sample;
}

void MicState::InitMicSampleAnalysis() {
    s32 i;
    gAnalysisMicState = this;
    gIsMicAnalysisActive = 1;
    gMicLevel = 0;
    gMicMatchCount = 0;
    for (i = 0; i < 4; i++) {
        gMicPeriodBuckets[i] = 0;
    }
}

void StartMicSampleAnalysis() {
    gIsMicAnalysisActive = 1;
}

BOOL IsMicSampleAnalysisActive() {
    return gIsMicAnalysisActive;
}

void StopMicSampleAnalysis() {
    if (gIsMicAnalysisActive == 0) {
        return;
    }
    gIsMicAnalysisActive = 0;
    gMicLevel = 0;
    gMicMatchCount = 0;
}

void SetMicLimitLevel(u8 limitLevel) {
    gMicLimitLevel[0] = limitLevel;
}

u8 gMicLevel;
MicState *gAnalysisMicState;
s32 gMicCrossingRate;
s32 gMicMatchCount;
s32 gIsMicAnalysisActive;
u8 gMicPeriodBuckets[4];
s32 gMicPeakAmplitude;
s32 gMicLoudCount;
s32 gMicLongestPeriods[7];

u8 ComputeMicLevelFromSamples() {
    s32 tailCrossingIndex;
    u8 *lastAddress;
    u32 writeIndex;
    s32 clampedRate;
    s32 previousSample;
    s32 shortestPeriod;
    s32 longestPeriod;
    s32 lastCrossingIndex;
    s32 crossingsSeen;
    s32 requiredMatches;
    s32 windowSize;
    u32 rateQuotient;
    s32 bufferSize;
    s8 *buffer;
    s32 crossingCount;
    s32 peakAmplitude;
    u32 bucketWidth;
    s32 hasMatch;
    s32 amplitudeScanIndex;
    s32 crossingScanIndex;
    s32 loudCount;
    s32 sampleValue;
    s32 periodLength;
    s32 bucketIndex;
    s32 windowScale;
    s32 crossingRate;
    s32 scaledLongestPeriod;
    s32 scaledLoudCount;

    crossingCount = 0;
    clampedRate = 0;
    peakAmplitude = 0;
    previousSample = 0;
    lastCrossingIndex = 9999;
    longestPeriod = 0;
    crossingsSeen = 0;
    loudCount = 0;
    requiredMatches = 2;
    bufferSize = gAnalysisMicState->mAutoParam.mSize;
    windowSize = bufferSize;
    rateQuotient = _u32_div_f(0x1ff61fe, gAnalysisMicState->mAutoParam.mRate);
    bucketWidth = rateQuotient * 25 / 8000;
    if (gIsMicAnalysisActive == 0) {
        return 0;
    }
    if (bufferSize > 1024) {
        windowSize = 1024;
    }
    shortestPeriod = windowSize;
    lastAddress = (u8 *) MIC_GetLastSamplingAddress();
    buffer = (s8 *) gAnalysisMicState->mAutoParam.mBuffer;
    writeIndex = (u32) lastAddress - (u32) buffer;
    if (writeIndex >= windowSize / 8) {
        amplitudeScanIndex = writeIndex - windowSize / 8;
        DC_InvalidateRange(buffer + amplitudeScanIndex, writeIndex);
        for (; amplitudeScanIndex < writeIndex; amplitudeScanIndex++) {
            if (gAnalysisMicState->mAutoParam.mType == MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
                sampleValue = GetMicSampleAmplitude(ClampMicSampleHalfword((u8) buffer[amplitudeScanIndex]));
            } else {
                sampleValue = buffer[amplitudeScanIndex];
                if (sampleValue < 0) {
                    sampleValue = -sampleValue;
                }
            }
            if (sampleValue >= 125) {
                loudCount++;
            }
            if (sampleValue > peakAmplitude) {
                peakAmplitude = sampleValue;
            }
        }
    } else {
        amplitudeScanIndex = bufferSize - (windowSize / 8 - writeIndex);
        DC_InvalidateRange(buffer + amplitudeScanIndex, windowSize);
        for (; amplitudeScanIndex < bufferSize; amplitudeScanIndex++) {
            if (gAnalysisMicState->mAutoParam.mType == MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
                sampleValue = GetMicSampleAmplitude(ClampMicSample((u8) buffer[amplitudeScanIndex]));
            } else {
                sampleValue = buffer[amplitudeScanIndex];
                if (sampleValue < 0) {
                    sampleValue = -sampleValue;
                }
            }
            if (sampleValue >= 125) {
                loudCount++;
            }
            if (sampleValue > peakAmplitude) {
                peakAmplitude = sampleValue;
            }
        }
        DC_InvalidateRange(buffer, writeIndex);
        for (amplitudeScanIndex = 0; amplitudeScanIndex < writeIndex; amplitudeScanIndex++) {
            if (gAnalysisMicState->mAutoParam.mType == MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
                sampleValue = GetMicSampleAmplitude(ClampMicSample((u8) buffer[amplitudeScanIndex]));
            } else {
                sampleValue = buffer[amplitudeScanIndex];
                if (sampleValue < 0) {
                    sampleValue = -sampleValue;
                }
            }
            if (sampleValue >= 125) {
                loudCount++;
            }
            if (sampleValue > peakAmplitude) {
                peakAmplitude = sampleValue;
            }
        }
    }
    for (bucketIndex = 0; bucketIndex < 4; bucketIndex++) {
        gMicPeriodBuckets[bucketIndex] = 0;
    }
    if (writeIndex > windowSize) {
        crossingScanIndex = bufferSize;
    } else {
        crossingScanIndex = bufferSize - (windowSize - writeIndex);
    }
    for (; crossingScanIndex < bufferSize; crossingScanIndex++) {
        if (gAnalysisMicState->mAutoParam.mType != MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
            sampleValue = buffer[crossingScanIndex] + 127;
        } else {
            sampleValue = ClampMicSample((u8) buffer[crossingScanIndex]);
        }
        if (peakAmplitude > 30) {
            if (sampleValue > 127 && previousSample <= 127) {
                crossingsSeen++;
                if (lastCrossingIndex == 9999 || crossingsSeen < 3) {
                    crossingCount++;
                    lastCrossingIndex = crossingScanIndex;
                } else {
                    periodLength = crossingScanIndex - lastCrossingIndex;
                    crossingCount++;
                    if (periodLength > longestPeriod) {
                        longestPeriod = periodLength;
                    }
                    if (periodLength < shortestPeriod) {
                        shortestPeriod = periodLength;
                    }
                    lastCrossingIndex = crossingScanIndex;
                    for (bucketIndex = 0; bucketIndex < 4; bucketIndex++) {
                        if (bucketIndex == 4) {
                            if (periodLength > bucketIndex * bucketWidth) {
                                gMicPeriodBuckets[bucketIndex]++;
                                bucketIndex = 4;
                            }
                        } else {
                            if (periodLength > bucketIndex * bucketWidth) {
                                if (periodLength <= (bucketIndex + 1) * bucketWidth) {
                                    gMicPeriodBuckets[bucketIndex]++;
                                    bucketIndex = 4;
                                }
                            }
                        }
                    }
                }
            }
            previousSample = sampleValue;
        }
    }
    if (writeIndex > windowSize) {
        crossingScanIndex = writeIndex - windowSize;
    } else {
        crossingScanIndex = 0;
    }
    if (lastCrossingIndex != 9999) {
        tailCrossingIndex = lastCrossingIndex - bufferSize;
    } else {
        tailCrossingIndex = crossingScanIndex;
    }
    for (; crossingScanIndex < writeIndex; crossingScanIndex++) {
        if (gAnalysisMicState->mAutoParam.mType != MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
            sampleValue = buffer[crossingScanIndex] + 127;
        } else {
            sampleValue = ClampMicSample((u8) buffer[crossingScanIndex]);
        }
        if (peakAmplitude > 30) {
            if (sampleValue > 127 && previousSample <= 127) {
                periodLength = crossingScanIndex - tailCrossingIndex;
                crossingCount++;
                tailCrossingIndex = crossingScanIndex;
                if (periodLength > longestPeriod) {
                    longestPeriod = periodLength;
                }
                if (periodLength < shortestPeriod) {
                    shortestPeriod = periodLength;
                }
                for (bucketIndex = 0; bucketIndex < 4; bucketIndex++) {
                    if (bucketIndex == 4) {
                        if (periodLength > bucketIndex * bucketWidth) {
                            gMicPeriodBuckets[bucketIndex]++;
                            bucketIndex = 4;
                        }
                    } else {
                        if (periodLength > bucketIndex * bucketWidth) {
                            if (periodLength <= (bucketIndex + 1) * bucketWidth) {
                                gMicPeriodBuckets[bucketIndex]++;
                                bucketIndex = 4;
                            }
                        }
                    }
                }
            }
            previousSample = sampleValue;
        }
    }
    windowScale = 1024 / (windowSize / 10);
    scaledLoudCount = loudCount * windowScale / 10;
    crossingRate = (crossingCount << 3) * windowScale / 10;
    for (bucketIndex = 0; bucketIndex < 4; bucketIndex++) {
        gMicPeriodBuckets[bucketIndex] = gMicPeriodBuckets[bucketIndex] * windowScale / 10;
    }
    rateQuotient = _u32_div_f(8000, rateQuotient / 10);
    gMicPeakAmplitude = peakAmplitude;
    gMicCrossingRate = crossingRate;
    gMicLoudCount = scaledLoudCount;
    scaledLongestPeriod = longestPeriod * rateQuotient / 10;
    gMicLongestPeriods[0] = scaledLongestPeriod;
    gMicLevel = 0;
    hasMatch = 0;
    if (crossingRate > 99) {
        if (gAnalysisMicState->mAutoParam.mType == MICROPHONE_SAMPLE_TYPE_BYTES_FIRST) {
            GetMicSampleAmplitude(ClampMicSample(*lastAddress));
        }
        clampedRate = crossingRate;
        if (crossingRate > 1883) {
            clampedRate = 1883;
        }
        switch (gMicLimitLevel[0]) {
            case 2:
                if (crossingRate >= 100 && crossingRate < 200) {
                    if (peakAmplitude >= 70 && gMicPeriodBuckets[0] <= 9 && gMicPeriodBuckets[0] >= 5 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 3 && gMicPeriodBuckets[2] <= 7 &&
                        gMicPeriodBuckets[2] >= 1 && gMicPeriodBuckets[3] <= 7 && gMicPeriodBuckets[3] >= 1 &&
                        scaledLongestPeriod <= 600 && scaledLongestPeriod >= 80) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 200 && crossingRate < 300) {
                    if (peakAmplitude >= 90 && gMicPeriodBuckets[0] <= 32 && gMicPeriodBuckets[0] >= 14 &&
                        gMicPeriodBuckets[1] <= 6 && gMicPeriodBuckets[1] >= 2 && gMicPeriodBuckets[2] <= 5 &&
                        gMicPeriodBuckets[2] >= 1 && gMicPeriodBuckets[3] <= 4 && scaledLongestPeriod <= 500 &&
                        scaledLongestPeriod >= 79) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 300 && crossingRate < 400) {
                    if (peakAmplitude >= 100 && gMicPeriodBuckets[0] <= 40 && gMicPeriodBuckets[0] >= 24 &&
                        gMicPeriodBuckets[1] <= 19 && gMicPeriodBuckets[1] >= 2 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[2] >= 1 && gMicPeriodBuckets[3] <= 2 && scaledLongestPeriod <= 400 &&
                        scaledLongestPeriod >= 65) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 400 && crossingRate < 500) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 89 && gMicPeriodBuckets[0] >= 31 &&
                        gMicPeriodBuckets[1] <= 18 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[3] <= 1 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 35 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 500 && crossingRate < 600) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 109 && gMicPeriodBuckets[0] >= 41 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 1 &&
                        gMicPeriodBuckets[3] <= 1 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 5) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 600 && crossingRate < 700) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 130 && gMicPeriodBuckets[0] >= 66 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 6) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 700 && crossingRate < 800) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 142 && gMicPeriodBuckets[0] >= 66 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 200 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 800 && crossingRate < 900) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 150 && gMicPeriodBuckets[0] >= 76 &&
                        gMicPeriodBuckets[1] <= 9 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 900 && crossingRate < 1100) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 160 && gMicPeriodBuckets[0] >= 90 &&
                        gMicPeriodBuckets[1] <= 7 && gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 15 && scaledLoudCount >= 8) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1100 && crossingRate < 1300) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] < 170 && gMicPeriodBuckets[0] >= 120 &&
                        gMicPeriodBuckets[1] <= 4 && gMicPeriodBuckets[2] < 2 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 13 && scaledLoudCount >= 9) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1300 && crossingRate < 1500) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 190 && gMicPeriodBuckets[0] >= 150 &&
                        gMicPeriodBuckets[1] <= 2 && gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 13 && scaledLoudCount >= 15) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1500 && crossingRate < 1883) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] >= 180 && gMicPeriodBuckets[1] <= 2 &&
                        gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 &&
                        scaledLongestPeriod >= 9 && scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                } else {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[1] == 0 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 && scaledLongestPeriod >= 5 &&
                        scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                }
                break;
            case 1:
                if (crossingRate >= 100 && crossingRate < 200) {
                    if (peakAmplitude >= 70 && gMicPeriodBuckets[0] <= 9 && gMicPeriodBuckets[0] >= 1 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 7 &&
                        gMicPeriodBuckets[3] <= 7 && scaledLongestPeriod <= 600 && scaledLongestPeriod >= 80) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 200 && crossingRate < 300) {
                    if (peakAmplitude >= 90 && gMicPeriodBuckets[0] <= 32 && gMicPeriodBuckets[0] >= 9 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 2 && gMicPeriodBuckets[2] <= 6 &&
                        gMicPeriodBuckets[2] >= 1 && gMicPeriodBuckets[3] <= 4 && scaledLongestPeriod <= 500 &&
                        scaledLongestPeriod >= 79) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 300 && crossingRate < 400) {
                    if (peakAmplitude >= 100 && gMicPeriodBuckets[0] <= 40 && gMicPeriodBuckets[0] >= 20 &&
                        gMicPeriodBuckets[1] <= 19 && gMicPeriodBuckets[1] >= 2 && gMicPeriodBuckets[2] <= 5 &&
                        gMicPeriodBuckets[2] >= 1 && gMicPeriodBuckets[3] <= 3 && scaledLongestPeriod <= 400 &&
                        scaledLongestPeriod >= 61) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 400 && crossingRate < 500) {
                    if (peakAmplitude >= 115 && gMicPeriodBuckets[0] <= 89 && gMicPeriodBuckets[0] >= 22 &&
                        gMicPeriodBuckets[1] <= 18 && gMicPeriodBuckets[1] >= 6 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[3] <= 3 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 35) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 500 && crossingRate < 600) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 109 && gMicPeriodBuckets[0] >= 41 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[3] <= 1 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 1) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 600 && crossingRate < 700) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 130 && gMicPeriodBuckets[0] >= 61 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 3 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 6) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 700 && crossingRate < 800) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 142 && gMicPeriodBuckets[0] >= 66 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 1 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 200 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 800 && crossingRate < 900) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 150 && gMicPeriodBuckets[0] >= 76 &&
                        gMicPeriodBuckets[1] <= 9 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 1 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 125 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 900 && crossingRate < 1100) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 160 && gMicPeriodBuckets[0] >= 90 &&
                        gMicPeriodBuckets[1] <= 7 && gMicPeriodBuckets[2] <= 1 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 115 && scaledLongestPeriod >= 20 && scaledLoudCount >= 8) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1100 && crossingRate < 1300) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] < 170 && gMicPeriodBuckets[0] >= 120 &&
                        gMicPeriodBuckets[1] <= 4 && gMicPeriodBuckets[2] <= 1 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 32 && scaledLoudCount >= 9) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1300 && crossingRate < 1500) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 190 && gMicPeriodBuckets[0] >= 150 &&
                        gMicPeriodBuckets[1] <= 2 && gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 32 && scaledLoudCount >= 15) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1500 && crossingRate < 1883) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] >= 180 && gMicPeriodBuckets[1] <= 2 &&
                        gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 &&
                        scaledLongestPeriod >= 28 && scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                } else {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[1] == 0 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 && scaledLongestPeriod >= 29 &&
                        scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                }
                break;
            case 0:
                requiredMatches = 1;
                if (crossingRate >= 100 && crossingRate < 200) {
                    if (peakAmplitude >= 30 && gMicPeriodBuckets[0] <= 13 && gMicPeriodBuckets[0] >= 1 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 7 &&
                        gMicPeriodBuckets[3] <= 7 && scaledLongestPeriod <= 600 && scaledLongestPeriod >= 80) {
                        hasMatch = requiredMatches;
                    }
                } else if (crossingRate >= 200 && crossingRate < 300) {
                    if (peakAmplitude >= 40 && gMicPeriodBuckets[0] <= 20 && gMicPeriodBuckets[0] >= 6 &&
                        gMicPeriodBuckets[1] <= 17 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 6 &&
                        gMicPeriodBuckets[3] <= 4 && scaledLongestPeriod <= 500 && scaledLongestPeriod >= 79) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 300 && crossingRate < 400) {
                    if (peakAmplitude >= 50 && gMicPeriodBuckets[0] <= 40 && gMicPeriodBuckets[0] >= 20 &&
                        gMicPeriodBuckets[1] <= 19 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 5 &&
                        gMicPeriodBuckets[3] <= 3 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 61) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 400 && crossingRate < 500) {
                    if (peakAmplitude >= 80 && gMicPeriodBuckets[0] <= 89 && gMicPeriodBuckets[0] >= 22 &&
                        gMicPeriodBuckets[1] <= 18 && gMicPeriodBuckets[1] >= 6 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[3] <= 3 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 35) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 500 && crossingRate < 600) {
                    if (peakAmplitude == 100 && gMicPeriodBuckets[0] <= 109 && gMicPeriodBuckets[0] >= 41 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 4 &&
                        gMicPeriodBuckets[3] <= 1 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 1) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 600 && crossingRate < 700) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 130 && gMicPeriodBuckets[0] >= 61 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 3 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 400 && scaledLongestPeriod >= 30 &&
                        scaledLoudCount >= 6) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 700 && crossingRate < 800) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 142 && gMicPeriodBuckets[0] >= 66 &&
                        gMicPeriodBuckets[1] <= 14 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 1 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 200 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 800 && crossingRate < 900) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 150 && gMicPeriodBuckets[0] >= 76 &&
                        gMicPeriodBuckets[1] <= 9 && gMicPeriodBuckets[1] >= 1 && gMicPeriodBuckets[2] <= 1 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 125 && scaledLongestPeriod >= 15 &&
                        scaledLoudCount >= 7) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 900 && crossingRate < 1100) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 160 && gMicPeriodBuckets[0] >= 90 &&
                        gMicPeriodBuckets[1] <= 7 && gMicPeriodBuckets[2] <= 1 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 115 && scaledLongestPeriod >= 20 && scaledLoudCount >= 8) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1100 && crossingRate < 1300) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] < 170 && gMicPeriodBuckets[0] >= 120 &&
                        gMicPeriodBuckets[1] <= 4 && gMicPeriodBuckets[2] <= 1 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 32 && scaledLoudCount >= 9) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1300 && crossingRate < 1500) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] <= 190 && gMicPeriodBuckets[0] >= 150 &&
                        gMicPeriodBuckets[1] <= 2 && gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 &&
                        scaledLongestPeriod <= 100 && scaledLongestPeriod >= 32 && scaledLoudCount >= 15) {
                        hasMatch = 1;
                    }
                } else if (crossingRate >= 1500 && crossingRate < 1883) {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[0] >= 180 && gMicPeriodBuckets[1] <= 2 &&
                        gMicPeriodBuckets[2] == 0 && gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 &&
                        scaledLongestPeriod >= 28 && scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                } else {
                    if (peakAmplitude == 127 && gMicPeriodBuckets[1] == 0 && gMicPeriodBuckets[2] == 0 &&
                        gMicPeriodBuckets[3] == 0 && scaledLongestPeriod <= 100 && scaledLongestPeriod >= 29 &&
                        scaledLoudCount >= 28) {
                        hasMatch = 1;
                    }
                }
                break;
        }
    }
    if (hasMatch == 1) {
        if (gMicMatchCount >= requiredMatches) {
            if (clampedRate >= 1883) {
                gMicLevel = 255;
            } else {
                gMicLevel = clampedRate / 7 - 13;
            }
        } else {
            gMicMatchCount++;
        }
    } else {
        gMicMatchCount = 0;
    }
    return gMicLevel;
}
