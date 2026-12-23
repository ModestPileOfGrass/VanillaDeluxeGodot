#include "finished_command_and_player_status.h"
#include "cache_range_operations.h"
#include "autoload_3/sound_shared_work.h"
#include "autoload_2/texture_vram_bank_and_sound_volume_tables.h"


u16 SND_CalcChannelVolume(s32 dB) {
    u32 b;
    u32 h;

    if (dB < -723) {
        dB = -723;
    } else if (dB > 0) {
        dB = 0;
    }
    b = VolumeTable[dB + 723];
    if (dB < -240) {
        h = 3;
    } else if (dB < -120) {
        h = 2;
    } else if (dB < -60) {
        h = 1;
    } else {
        h = 0;
    }
    return b | (h << 8);
}

u32 SND_GetPlayerStatus(void) {
    DC_InvalidateRange(&SNDi_SharedWork->mPlayerStatus, 4);
    return SNDi_SharedWork->mPlayerStatus;
}

// Reads variable varNo of player playerNo from the shared work area after invalidating its cache line.
s32 SND_GetPlayerLocalVariable(s32 playerNo, s32 varNo) {
    DC_InvalidateRange(&SNDi_SharedWork->mPlayer[playerNo].mVariable[varNo], 2);
    return SNDi_SharedWork->mPlayer[playerNo].mVariable[varNo];
}

u32 SNDi_GetFinishedCommandTag(void) {
    DC_InvalidateRange(SNDi_SharedWork, 4);
    return SNDi_SharedWork->mFinishCommandTag;
}
