// The direct link: takes the place of the wireless library (libs/autoload_2/src/file_archive_access.cpp).
//
// The original sends one record per console and turn: buttons, touch, and a few bytes the menus use to wait for each
// other. Both consoles always do the same work, so the bytes of the others are a copy of our own. What really comes from
// outside is only the buttons and the touch position. The game's own connection code above this stays as it is.
#include "coop.h"
#include "platform.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/wireless_connection_stages.h"
#include "main/input_repeat.h"
#include "main/text_panel.h"
#include "main/text_reader_and_canvas.h"
#include "file_archive_access.h"
#include "autoload_3/multiboot_parent_state.h"
#include "autoload_3/multiboot_wireless_work_buffers.h"
#include "autoload_3/wireless_and_multiboot_state.h"

extern "C" {
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
extern u16 gParticipantCount;
extern CoopPad coop_pads[COOP_MAX_PLAYERS];
u32 coop_name(s32 player, u16 *out);

void coop_link_opponent(void) {
    NickName name;
    u32 length = coop_name(coop_own ^ 1, name.mGlyphCodes);
    WriteText(&gArgumentSourceText, &name, length);
}

u32 coop_link_start(void) {
    gMultiBootParentActive = 1;
    gFakeScanActive = 0;
    gWirelessSessionActive = 1;
    gLinkLevelAvailable = 1;
    gUsesBlockSession = 0;
    return 1;
}

u32 coop_link_share(const void *own) {
    if (coop_minigames()) return coop_minigames_share((void *) own);  // every console really runs
    memset(gParticipantPresent, 0, 16);
    gParticipantCount = 0;
    if (gWirelessSessionActive == 0) return 0;
    for (s32 i = 0; i < coop_players; i++) {
        SharedRecord *r = (SharedRecord *) &gParticipantRecords[i];
        memcpy(r, own, sizeof(ParticipantRecord));
        const CoopPad *p = &coop_pads[i];
        r->mDownBits = p->buttons;
        r->mTouchDown = p->touch_x >= 0;
        r->mTouchX = p->touch_x >= 0 ? p->touch_x : 0;
        r->mTouchY = p->touch_x >= 0 ? p->touch_y : 0;
        if (r->mPayloadCode == RECORD_PAYLOAD_PARTICIPANT_INFO) {
            ParticipantInfo *info = &r->mPayload.mInfo;
            info->mFavoriteColorAndParticipantIndex = (info->mFavoriteColorAndParticipantIndex & 0xf) | i << 4;
            info->mMacAddress[5] = i;
            info->mNickNameLength = coop_name(i, info->mNickName.mGlyphCodes);
        }
        gParticipantPresent[i] = 1;
        gParticipantCount++;
    }
    return 1;
}

// Before the link the menus of all cores follow the first player.
int coop_link_is_child(void) { return gOwnParticipantIndex != 0; }

u32 coop_link_stop(void) {
    memset(gParticipantPresent, 0, 16);
    gParticipantCount = 1;
    gLinkLevelAvailable = 0;
    gWirelessSessionActive = 0;
    gUsesBlockSession = 0;
    gFakeScanActive = 0;
    return 1;
}
}
