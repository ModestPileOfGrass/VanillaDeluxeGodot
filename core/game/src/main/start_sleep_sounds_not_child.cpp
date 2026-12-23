#include "main/start_sleep_sounds_not_child.h"
#include "main/key_history_main_loop.h"

#pragma thumb on
s32 StartSleepInSoundFrameCountNotChild(void) {
    return StartSoundUnlessState9(10, 60);
}

s32 StartSleepOutSoundFrameCountNotChild(void) {
    return StartSoundUnlessState9(11, 120);
}
#pragma thumb off
