// The minigames with 2 to 4 consoles: what the wireless library did, and the number that is compared online. The consoles
// themselves: group.h. Everything above the wireless library is the game's own code.
#include "coop.h"
#include "group.h"
#include "platform.h"
#include "state.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/common.h"
#include "main/display_and_geometry_init.h"
#include "main/end_fade_process.h"
#include "main/wireless_connection_stages.h"
#include "file_archive_access.h"
#include "autoload_3/multiboot_wireless_work_buffers.h"
#include "autoload_3/multiboot_parent_state.h"
#include "autoload_3/wireless_and_multiboot_state.h"
#include "ov130/entry_menu_screen.h"
#include "autoload_3/root_list_and_random_state.h"

extern "C" {
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
extern u16 gParticipantCount;

int coop_minigames(void) { return coop_mode == COOP_MINIGAMES; }

u32 coop_minigames_share(void *own) {
    static u8 all[COOP_MAX_PLAYERS][64];
    memset(gParticipantPresent, 0, 16);
    gParticipantCount = 1;
    if (gWirelessSessionActive == 0) return 0;
    SharedRecord *mine = (SharedRecord *) own;
    if (mine->mPayloadCode == RECORD_PAYLOAD_PARTICIPANT_INFO) {  // the address in the DS tells the consoles apart
        ParticipantInfo *info = &mine->mPayload.mInfo;
        info->mFavoriteColorAndParticipantIndex = (info->mFavoriteColorAndParticipantIndex & 0xf) | coop_own << 4;
        info->mMacAddress[5] = coop_own;
    }
    if (!group_exchange(own, sizeof(ParticipantRecord), all)) return 0;
    for (s32 i = 0; i < coop_players; i++) {
        memcpy(&gParticipantRecords[i], all[i], sizeof(ParticipantRecord));
        gParticipantPresent[i] = 1;
    }
    gParticipantCount = coop_players;
    return 1;
}

static u64 sHash;
static void mix(const void *data, u32 bytes) {
    for (u32 i = 0; i < bytes / 4; i++) {
        sHash = (sHash ^ ((const u32 *) data)[i]) * 0x9e3779b97f4a7c15ull;
        sHash ^= sHash >> 29;
    }
}
static s32 sScene;  // object number of the page or game. Part of the saved state, so it goes back with it
u64 coop_console_hash(void) {
    if (!coop_minigames()) return coop_hash();                     // Mario vs. Luigi: the same on both
    if (gRequestedObjectId != 0x181) sScene = gRequestedObjectId;  // 0x181 = nothing is asked for, the last one runs
    u32 numbers[3] = {state_checksum(), gRequestedObjectId, gConnectionState};
    sHash = 0x6a09e667f3bcc909ull;
    mix(numbers, sizeof numbers);
    mix(gParticipantRecords, 60 * coop_players);
    mix(&gByteExchangeRandomState, sizeof gByteExchangeRandomState);
    return sHash;
}
}

// For tests and the display: 0 scene (object number), 1 the game chosen last, 2 its strength, then for 4 players the rank
// of the last game and the points so far.
#include "ov130/hub_screen.h"
#include "ov130/entry_cell_tables.h"
extern "C" void coop_minigames_look(s32 out[11]) {
    out[0] = sScene;
    out[1] = gPickedRecordIndex;
    out[2] = gSelectedLevel;
    for (s32 i = 0; i < 4; i++) {
        out[3 + i] = gPlayerRanks[i];
        out[7 + i] = gPlayerCounts[i];
    }
}
