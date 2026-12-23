#pragma once

#include "types.h"

class ColorApproach {
public:
    ColorApproach();
    virtual ~ColorApproach();
    BOOL ApproachColor(s32 color, s32 stepFraction);
    s16 ApproachChannel(s16 *channel, s16 target, s16 step);

    /* 04 */ s16 mChannels[3];
    /* 0a */ s16 mTargetChannels[3];
    /* 10 */ s16 mChannelPerCall[3];
};
