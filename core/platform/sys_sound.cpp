// Whose sound is it? Online a sound that comes from the partner waits until it is certain, the player's own is heard at
// once (host_sound.h). Each sound command is marked when the game makes it, by the object that runs at that moment.
#include "ov010/slot_player.h"
#include "platform.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"
#include "autoload_2/object_lists.h"
#include "main/display_and_geometry_init.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/process_lists.h"
#include "main/slot_players.h"
#include "main/set_next_and_loaded_object_id.h"
#include "stream_main_and_output_effects.h"

extern "C" CallbackInfo sCallbackInfo;
void *hw_running_object;       // the Process whose step runs, set in itcm/process.cpp
static u8 sOwner[256];         // for each record of sCommandArray

static s32 owner_now(void) {
    Process *p = (Process *) hw_running_object;
    if (p == NULL || gCurrentKind != 3) return 0;
    SlotPlayer *one = GetObjectBySlot(0), *two = GetObjectBySlot(1);
    if ((void *) p == (void *) one) return 1;
    if ((void *) p == (void *) two) return 2;
    if (p->mCategory != 2 || one == NULL || two == NULL) return 0;
    // Something else: it belongs to the player who is close to it when the other one is far away.
    const s32 *at = (const s32 *) p + 0x60 / 4;
    s32 far[2];
    for (s32 i = 0; i < 2; i++) {
        const SlotPlayer *q = i ? two : one;
        const s32 dx = (at[0] - q->mPos.x) >> 12, dy = (at[1] - q->mPos.y) >> 12;
        far[i] = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
    }
    if (far[0] < 96 && far[1] > 192) return 1;
    if (far[1] < 96 && far[0] > 192) return 2;
    return 0;
}

extern "C" {
void hw_sound_command(const void *record) {  // from PushCommand_impl
    const s32 i = (const SNDCommand *) record - sCommandArray;
    if (i >= 0 && i < 256) sOwner[i] = (u8) owner_now();
}
int sound_owner(const void *record) {
    const s32 i = (const SNDCommand *) record - sCommandArray;
    return i >= 0 && i < 256 ? sOwner[i] : 0;
}
void sound_connect(void) { snd_effect_type = (const int *) &sCallbackInfo.mType; }
}
