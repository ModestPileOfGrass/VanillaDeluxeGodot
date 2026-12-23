#pragma once

#include "types.h"
#include "sound_player_control.h"

extern u32 sCaptureLock;
extern u32 sAlarmLock;
extern u32 sChannelLock;
extern NNSFndList gFreeSeqPlayerList;
extern NNSFndList sPrioList;
extern NNSSndSeqPlayer sSeqPlayer[16];
