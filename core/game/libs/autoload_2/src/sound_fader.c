#include "sound_fader.h"
#include "sound_archive_stream.h"
#include "linked_list_ops.h"

void NNSi_SndFaderSet(NNSSndFader *fade, s32 target, s32 steps) {
    fade->mOrigin = NNSi_SndFaderGet(fade);
    fade->mTarget = target;
    fade->mFrame = steps;
    fade->mCounter = 0;
}

s32 NNSi_SndFaderGet(NNSSndFader *fade) {
    s32 s;

    if (fade->mCounter >= fade->mFrame) {
        return fade->mTarget;
    }
    s = fade->mOrigin;
    return s + fade->mCounter * (fade->mTarget - s) / fade->mFrame;
}

void NNSi_SndFaderUpdate(NNSSndFader *fade) {
    if (fade->mCounter < fade->mFrame) {
        fade->mCounter++;
    }
}

// Returns whether NNSSndFader.mCounter has reached NNSSndFader.mFrame.
u32 NNSi_SndFaderIsFinished(NNSSndFader *fade) {
    return fade->mCounter >= fade->mFrame;
}

// Returns record number entry (12 bytes) of the sequence archive, or 0 when entry is out of range or the record's first
// word is -1.
NNSSndSeqArcSeqInfo *NNSi_SndSeqArcGetSeqInfo(NNSSndSeqArc *archive, s32 entry) {
    NNSSndSeqArcSeqInfo *record;

    if (entry < 0) {
        return 0;
    }
    if (entry >= archive->mCount) {
        return 0;
    }
    record = PTR_AT(NNSSndSeqArcSeqInfo, archive->mInfo, entry * 12);
    if (record->mOffset == -1) {
        return 0;
    }
    return record;
}
