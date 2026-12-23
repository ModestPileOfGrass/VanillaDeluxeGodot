#pragma once

#include "types.h"
#include "ov129/player_counter_tally.h"

class PosIndexLiveItem : public LiveItem {
public:
    virtual void StartFromRecord(LiveItemStartRecord *startRecord);
    virtual void UpdateLiveItem() = 0;
    virtual void DrawLiveItem() = 0;
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex) = 0;
};
