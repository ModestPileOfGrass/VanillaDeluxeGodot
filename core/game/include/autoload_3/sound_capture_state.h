#pragma once

#include "types.h"
#include "thread_sync_and_console_info_6.h"
#include "sound_player_control.h"

extern OSMessageQueue sMesgQ;
extern OSMessage gCaptureMessageSlots[8];
extern CaptureParam sCapParam;
extern EffectInfo sEffectInfoBuffer[8];
extern OSThread gCaptureThread;
