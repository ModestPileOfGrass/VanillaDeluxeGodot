#include "sequence_pause.h"
#include "sound_command_requests.h"

void SND_PauseSeq(u32 a, u32 b) {
    PushCommand_impl(4, a, b, 0, 0);
}
