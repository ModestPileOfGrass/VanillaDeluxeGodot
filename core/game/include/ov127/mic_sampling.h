#pragma once

#include "types.h"
#include "main/file_slot.h"

struct MicState;

// Amplifier gain level the microphone starts with.
#define MICROPHONE_AMP_GAIN_INITIAL 2

// Highest amplifier gain level WriteMicAmpGain accepts.
#define MICROPHONE_AMP_GAIN_LIMIT 3

#define RIBBON_TARGET_CONTACT_KIND_CROSSED 1

#define RIBBON_TARGET_CONTACT_KIND_SMALL_OFFSET 2

#define RIBBON_TARGET_CONTACT_KIND_ENDPOINT 3

class RibbonTarget {
public:
    RibbonTarget();
    virtual Vector *GetPosition() = 0;
    virtual Vector *GetPrevPosition() = 0;
    virtual Vector *GetVelocity() = 0;
    virtual BOOL IsCrossable() = 0;
    virtual void ClearRibbonContactKind();

    /* 04 */ Vector mCrossDirection;
    /* 14 */ s32 mCrossOffset;
    /* 18 */ s32 mCrossHalfLength;
    /* 1c */ u16 mRibbonContactKind;
};

typedef struct MicSetup {
    MicState *InitMicStateFromSetup();
    /* 00 */ void *mRingBuffer;
    /* 04 */ s32 mRingBufferSize;
    /* 08 */ void *mCopyBuffer;
    /* 0c */ u16 mCopyCapacity;
    /* 10 */ u32 mSampleType;
    /* 14 */ u32 mSampleRate;
    /* 18 */ s32 mPeakFlags;
} MicSetup;

MicState *GetMicStateIfSetup();

void WriteMicAmpGain(u32 gain);

u16 CopyMicSamples();

void StopMicSampling();

u32 StartMicSampling();

void InitMicHardware();

u8 ComputeMicLevel();

void InitMicSampleAnalysisFromState();

#define PEAK_FLAG_TRACK_INDEX 1

#define PAUSE_REMAINING_NO_COUNTDOWN 255

#define MICROPHONE_SAMPLE_TYPE_HALFWORDS_FIRST 1

#define MICROPHONE_SAMPLE_TYPE_HALFWORDS_SECOND 3

#define MICROPHONE_SAMPLE_TYPE_HALFWORDS_THIRD 4

#define MICROPHONE_SAMPLE_TYPE_HALFWORDS_FOURTH 5

#define gMicReadPtr (*(s8 **) ((u8 *) &gMicState + 0x34))  // PORT: was a symbol inside gMicState
