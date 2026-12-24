#include "ov127/mic_sampling.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/input_repeat.h"
#include "ov127/mic_sample_analysis.h"
#include "main/frame_counter.h"
#include "ov127/common.h"
#include "cache_range_operations.h"
#include "power_management_commands.h"

extern "C" u8 hw_mic_level;  // PORT: core/platform/platform.h

MicState gMicState;

void InitMicSampleAnalysisFromState() {
    (GetMicStateIfSetup())->InitMicSampleAnalysis();
}

// PORT: the strength of a breath comes in with the buttons of the step (hw_mic_level, from the player's microphone if it is
// turned on), so run-ahead, saved states, recordings and online play have it exactly. Without a microphone: these minigames
// read no buttons, so holding X, Y, L or R is blowing. 48 is a steady breath, the original gives 1 to 255.
u8 ComputeMicLevel() {
    const u8 level = ComputeMicLevelFromSamples();
    const u16 blow = DOWN_AND_PRESSED_BITS_X | DOWN_AND_PRESSED_BITS_Y | DOWN_AND_PRESSED_BITS_R_AND_L;
    if (level == 0 && hw_mic_level != 0) return hw_mic_level;
    return level == 0 && (gParticipantInputBits[gOwnParticipantInputIndex & 3].mDownBits & blow) != 0 ? 48 : level;
}

void InitMicHardware() {
    MIC_Init();
    PM_Init();
    PM_SetAmp(1);
    PM_SetAmpGain(2);
    gMicState.mAmpGain = 2;
    gMicState.mIsSetup = 0;
}

MicState *MicSetup::InitMicStateFromSetup() {
    gMicState.mIsSetup = 1;
    gMicState.mPeakAmplitude = 0;
    gMicState.mPeakIndex = 0;
    gMicState.mCopiedCount = 0;
    gMicState.mIsSampling = 0;
    gMicState.mCopyBuffer = mCopyBuffer;
    gMicState.mPeakFlags = mPeakFlags;
    gMicState.mCopyCapacity = mCopyCapacity;
    gMicState.mAutoParam.mType = mSampleType;
    gMicState.mAutoParam.mBuffer = mRingBuffer;
    gMicState.mAutoParam.mSize = mRingBufferSize;
    gMicState.mAutoParam.mRate = _u32_div_f(0x01ff61fe, mSampleRate);
    gMicState.mAutoParam.mLoopEnable = 1;
    gMicState.mAutoParam.mFullCallback = NULL;
    return &gMicState;
}

u32 StartMicSampling() {
    u32 result;
    void *buffer;
    if (gMicState.mIsSampling != 0) {
        return 1;
    }
    result = MIC_StartAutoSampling(&gMicState.mAutoParam);
    buffer = gMicState.mAutoParam.mBuffer;
    gMicState.mIsSampling = 1;
    gMicState.mReadPtr = buffer;
    return result;
}

void StopMicSampling() {
    if (gMicState.mIsSampling == 0) {
        return;
    }
    MIC_StopAutoSampling();
    gMicState.mIsSampling = 0;
}

u16 CopyMicSamples() {
    s16 peakIndex;
    u32 lastAddress;
    s16 peakAmplitude;
    s16 copiedCount;
    s16 *halfwordDestination;
    s8 *byteDestination;
    s32 sampleValue;
    s16 **sourcePtrAddress;
    MicState *micState;
    u32 flagsCopy;
    s32 flagsReread;
    s32 flagsLoaded;
    if (gMicState.mPauseRemaining != 0) {
        if (gMicState.mIsClearRequested != 0) {
            gMicState.mPeakIndex = 0;
            gMicState.mPeakAmplitude = 0;
            gMicState.mIsClearRequested = 0;
        }
        if (gMicState.mPauseRemaining != PAUSE_REMAINING_NO_COUNTDOWN) {
            gMicState.mPauseRemaining = gMicState.mPauseRemaining - 1;
        }
    } else if (gMicState.mIsSetup != 0 && gMicState.mIsSampling != 0 && gMicState.mReadPtr != NULL) {
        lastAddress = MIC_GetLastSamplingAddress();
        copiedCount = (peakIndex = (peakAmplitude = 0));
        DC_InvalidateRange((void *) ((u32) gMicState.mReadPtr & ~31), 32);
        switch (gMicState.mAutoParam.mType) {
            case MICROPHONE_SAMPLE_TYPE_BYTES_FIRST:

            case MICROPHONE_SAMPLE_TYPE_BYTES_SECOND:
                byteDestination = (s8 *) gMicState.mCopyBuffer;
                break;

            case MICROPHONE_SAMPLE_TYPE_HALFWORDS_FIRST:

            case MICROPHONE_SAMPLE_TYPE_HALFWORDS_SECOND:

            case MICROPHONE_SAMPLE_TYPE_HALFWORDS_THIRD:

            case MICROPHONE_SAMPLE_TYPE_HALFWORDS_FOURTH:
                halfwordDestination = (s16 *) gMicState.mCopyBuffer;
                sourcePtrAddress = (s16 **) (&gMicReadPtr);
                break;
        }

        while ((u32) gMicState.mReadPtr != lastAddress && copiedCount < gMicState.mCopyCapacity) {
            switch (gMicState.mAutoParam.mType) {
                case MICROPHONE_SAMPLE_TYPE_BYTES_FIRST:

                case MICROPHONE_SAMPLE_TYPE_BYTES_SECOND:
                    *byteDestination = *(gMicReadPtr++);
                    sampleValue = *(byteDestination++);
                    break;

                case MICROPHONE_SAMPLE_TYPE_HALFWORDS_FIRST:

                case MICROPHONE_SAMPLE_TYPE_HALFWORDS_SECOND:

                case MICROPHONE_SAMPLE_TYPE_HALFWORDS_THIRD:

                case MICROPHONE_SAMPLE_TYPE_HALFWORDS_FOURTH:
                    *halfwordDestination = *((*sourcePtrAddress)++);
                    sampleValue = *(halfwordDestination++);
                    break;
            }

            micState = &gMicState;
            flagsLoaded = micState->mPeakFlags;
            flagsCopy = flagsLoaded;
            if (gMicState.mPeakFlags & PEAK_FLAG_TRACK_INDEX || flagsCopy & PEAK_FLAG_TRACK_AMPLITUDE) {
                s16 amplitude = (sampleValue < 0) ? (-sampleValue) : (sampleValue);
                if (peakAmplitude < amplitude) {
                    flagsReread = gMicState.mPeakFlags;
                    if (flagsReread & PEAK_FLAG_TRACK_AMPLITUDE) {
                        peakAmplitude = amplitude;
                    }
                    if (flagsReread & PEAK_FLAG_TRACK_INDEX) {
                        peakIndex = copiedCount;
                    }
                }
            }
            copiedCount++;
            if (gMicState.mReadPtr >= (u8 *) gMicState.mAutoParam.mBuffer + gMicState.mAutoParam.mSize) {
                gMicState.mReadPtr = gMicState.mAutoParam.mBuffer;
            }
            if (((u32) gMicState.mReadPtr & 31) == 0) {
                DC_InvalidateRange(gMicState.mReadPtr, 32);
            }
        }

        if (lastAddress != 0 && (u32) gMicState.mReadPtr != lastAddress) {
            micState->mReadPtr = (void *) lastAddress;
            micState = &gMicState;
        }
        gMicState.mPeakAmplitude = peakAmplitude;
        gMicState.mPeakIndex = peakIndex;
        gMicState.mCopiedCount = copiedCount;
    } else {
        gMicState.mCopiedCount = 0;
        gMicState.mPeakIndex = 0;
        gMicState.mPeakAmplitude = 0;
    }
    return gMicState.mCopiedCount;
}

void WriteMicAmpGain(u32 gain) {
    if (gMicState.mAmpGain == gain) {
        return;
    }
    if ((u8) gain > 3) {
        gain = 3;
    }
    PM_SetAmpGain(gain);
    gMicState.mAmpGain = gain;
}

MicState *GetMicStateIfSetup() {
    if (gMicState.mIsSetup == 0) {
        return NULL;
    }
    return &gMicState;
}

RibbonTarget::RibbonTarget() {
    mRibbonContactKind = 0;
}

void RibbonTarget::ClearRibbonContactKind() {
    mRibbonContactKind = 0;
}
