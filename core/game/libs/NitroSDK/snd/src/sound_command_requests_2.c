#include "sound_command_requests_2.h"
#include "sound_command_requests.h"

// Sets the tempo ratio of the player (a 2-byte value at offset 0x1a of its record).
void SND_SetPlayerTempoRatio(int playerNo, int ratio) {
    SNDi_SetPlayerParam(playerNo, 0x1a, ratio, 2);
}

// Sets the volume of the player (a 2-byte value at offset 6 of its record).
void SND_SetPlayerVolume(int playerNo, int volume) {
    SNDi_SetPlayerParam(playerNo, 6, volume, 2);
}

// Sets the channel priority of the player (a 1-byte value at offset 4 of its record).
void SND_SetPlayerChannelPriority(int playerNo, int prio) {
    SNDi_SetPlayerParam(playerNo, 4, prio, 1);
}

// Sets local variable varNo of the player.
void SND_SetPlayerLocalVariable(int playerNo, int varNo, int var) {
    PushCommand_impl(0xa, playerNo, varNo, var, 0);
}
