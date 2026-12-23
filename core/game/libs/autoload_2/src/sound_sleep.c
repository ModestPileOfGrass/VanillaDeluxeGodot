#include "sound_sleep.h"
#include "sound_player_control.h"

// Wake-up callback: restarts the capture.
void EndSleep(void *arg) {
    NNSi_SndCaptureEndSleep();
}
