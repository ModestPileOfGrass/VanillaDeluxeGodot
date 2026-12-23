#include "player_global_variable_set.h"
#include "sound_command_requests.h"

void SND_SetPlayerGlobalVariable(u32 a, u32 b) {
    PushCommand_impl(11, a, b, 0, 0);
}
