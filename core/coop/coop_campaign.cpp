// The campaign for several players: level start, who "the player" is for a thing, shared lives, the shared camera.
// The original already has two places for players in every part of the level code, used for Mario vs. Luigi. What is
// missing is here. See docs/COOP.md.
#include "coop.h"
#include "platform.h"
#include "types.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_kinds.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/halt_screen_text_dump.h"
#include "main/save_blocks.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/slot_players.h"
#include "main/wireless_connection_stages.h"
#include "ov000/camera_process.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"

enum {
    PLAYER = 0x15,          // kind of the player object
    SCROLL_EDGE_MARKER = 0x115,
    SCROLL_ZONE_MARKER = 0x11a,
    PIXEL = 0x1000,
    CAMERA_STEP = 0x6000,   // the shared camera moves at most this much faster than the players
    CAMERA_FAR = 384 * PIXEL,
    EDGE = 24 * PIXEL,      // the leader stays this far from the border
};

extern "C" {
extern CoopPad coop_pads[COOP_MAX_PLAYERS];
CoopRules coop_rules;
int coop_menu_player;
static struct {
    s32 x, y;
    s32 valid;
    u32 frames;  // steps in this part of the level: fewer than before means a new part
} sCamera;

int coop_campaign(void) { return coop_mode == COOP_CAMPAIGN && coop_players > 1; }

// In menus and on the map the first player's buttons are those of everyone, if the rules say so.
u32 coop_buttons(u32 player) {
    if (player >= (u32) coop_players) return 0;
    u32 bits = coop_pads[player].buttons;
    if (player == 0 && gCurrentKind != 3 && coop_rules.map_player_one == 0)
        for (s32 i = 1; i < coop_players; i++) bits |= coop_pads[i].buttons;
    return bits;
}

int coop_touch(u32 player, void *record) {
    if (player >= (u32) coop_players) return 0;
    SharedRecord *r = (SharedRecord *) record;
    const CoopPad *p = &coop_pads[player];
    if (player == 0 && gCurrentKind != 3 && coop_rules.map_player_one == 0)  // the map and its menus: as with the buttons
        for (s32 i = 1; i < coop_players && p->touch_x < 0; i++) p = &coop_pads[i];
    r->mTouchDown = p->touch_x >= 0;
    r->mTouchX = p->touch_x >= 0 ? p->touch_x : 0;
    r->mTouchY = p->touch_x >= 0 ? p->touch_y : 0;
    return 1;
}

void coop_level_start(u8 *mask, u8 *first, u8 *second) {
    if (!coop_campaign()) return;
    *mask = (1 << coop_players) - 1;
    *second = *first ^ 1;
    sCamera.valid = FALSE;
    coop_menu_player = 0;
}

// Camera limits set by a boss or a marker count for everyone in its part of the level.
int coop_limit_slots(int slot) {
    s32 mask = 1 << slot;
    if (!coop_campaign()) return mask;
    SlotPlayer *own = GetObjectBySlot(slot);
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *p = GetObjectBySlot(i);
        if (p != NULL && own != NULL && (coop_rules.camera == COOP_CAMERA_SHARED || p->mContainingRectId == own->mContainingRectId))
            mask |= 1 << i;
    }
    return mask;
}

int coop_rules_slots(void) { return coop_campaign() ? 1 : GetSlotCount(); }
int coop_purse(int slot) { return coop_campaign() && !coop_rules.separate_lives && (u32) slot < 2 ? 0 : slot; }

// ---------------------------------------------------------------- who is in the game
static BOOL plays(SlotPlayer *p) { return coop_player_plays(p); }

int coop_others_play(int slot) {
    if (!coop_campaign() || gCurrentKind != 3) return 0;
    for (s32 i = 0; i < coop_players; i++)
        if (i != slot && plays(GetObjectBySlot(i))) return 1;
    return 0;
}

// The nearest player who plays, or the nearest of all when nobody does.
static s32 nearest(const Vector *pos) {
    s32 best = 0;
    s64 distance = 0;
    BOOL bestPlays = FALSE, any = FALSE;
    for (s32 i = 0; i < coop_players; i++) {
        SlotPlayer *p = GetObjectBySlot(i);
        if (p == NULL) continue;
        s64 dx = (p->mPos.x - pos->x) >> 12, dy = (p->mPos.y - pos->y) >> 12, d = dx * dx + dy * dy;
        BOOL in = plays(p);
        if (any && (in < bestPlays || (in == bestPlays && d >= distance))) continue;
        any = TRUE, bestPlays = in, distance = d, best = i;
    }
    return best;
}

// Things written for one player ask for the current player. In the campaign that is the nearest one, on every core.
// Players, banners and panels keep the player whose view is shown.
void coop_focus(void *process) {
    Process *p = (Process *) process;
    if (gCurrentKind != 3) return;
    if (p->mKindNumber >= PROCESS_KIND_WATER_SURFACE && p->mKindNumber <= PROCESS_KIND_POISON_SURFACE) {
        gCurrentSlot = 0;  // water, lava and poison note their height for one player: it is the same one for all
        return;
    }
    if (p->mKindNumber == PLAYER)
        for (s32 i = 1; i < 2; i++) {
            gSurfaceInitValueBySlot[i] = gSurfaceInitValueBySlot[0];
            gSurfaceHeights[i] = gSurfaceHeights[0];
            gPrevSurfaceHeights[i] = gPrevSurfaceHeights[0];
        }
    if (gLoopProcNumber == 5 || p->mCategory != 2 || p->mKindNumber == PLAYER || p->mKindNumber == PROCESS_KIND_ROUND_BANNER)
        gCurrentSlot = coop_own;
    else if (coop_rules.camera == COOP_CAMERA_SHARED && (p->mKindNumber == SCROLL_EDGE_MARKER || p->mKindNumber == SCROLL_ZONE_MARKER))
        gCurrentSlot = 0;
    else gCurrentSlot = nearest(&((WorldObject *) p)->mPos);
}

void coop_unfocus(void) {
    if (gCurrentKind == 3) gCurrentSlot = coop_own;
}

// ---------------------------------------------------------------- the shared camera
// Follows one player exactly. With several it looks at the middle between them; when they are too far apart, the one
// who moves away stays in the picture and the others are held at the border (coop_player.cpp).
static s32 clamp(s32 v, s32 low, s32 high) { return v < low ? low : v > high ? high : v; }

void coop_view_center(int slot) {
    if (!coop_campaign() || coop_rules.camera != COOP_CAMERA_SHARED) return;
    if (slot == 0) {
        SlotPlayer *in[COOP_MAX_PLAYERS];
        s32 n = 0;
        for (s32 i = 0; i < coop_players; i++)
            if (plays(GetObjectBySlot(i))) in[n++] = GetObjectBySlot(i);
        if (n == 0) {
            if (!sCamera.valid) return;  // the level starts
        } else {
            Vector goal = gSlotViewCenterPos[in[0]->mOwnerSlot];
            if (in[0]->mOwnerSlot != 0) goal = in[0]->mPos;
            if (n > 1) {
                SlotPlayer *a = in[0], *b = in[1];
                if (a->mPos.x > b->mPos.x) a = in[1], b = in[0];  // a is left
                s32 half = gViewWidth[0] / 2 - EDGE;
                goal.x = a->mPos.x / 2 + b->mPos.x / 2;
                if (b->mPos.x - a->mPos.x > 2 * half) {
                    // Away from the other wins; both or none: to the right, where the levels lead.
                    BOOL left = a->mVelocity.x < 0 && b->mVelocity.x <= 0;
                    goal.x = left ? a->mPos.x + half : b->mPos.x - half;
                }
                goal.y = a->mPos.y / 2 + b->mPos.y / 2;
            }
            // Another part of the level, or a pipe to a place far away: there at once. Nothing wakes up before the camera sees it.
            s32 far_x = goal.x - sCamera.x, far_y = goal.y - sCamera.y;
            if ((u32) gCourseFrames < sCamera.frames || far_x > CAMERA_FAR || far_x < -CAMERA_FAR || far_y > CAMERA_FAR || far_y < -CAMERA_FAR) sCamera.valid = FALSE;
            sCamera.frames = gCourseFrames;
            if (!sCamera.valid) {
                sCamera.x = goal.x, sCamera.y = goal.y, sCamera.valid = TRUE;
            } else {
                // No jump when a player joins or leaves. While the goal is near the camera is exactly on it.
                sCamera.x = clamp(goal.x, sCamera.x - CAMERA_STEP, sCamera.x + CAMERA_STEP);
                sCamera.y = clamp(goal.y, sCamera.y - CAMERA_STEP - 0x2000, sCamera.y + CAMERA_STEP + 0x2000);
            }
        }
    }
    gSlotViewCenterPos[slot].x = sCamera.x;
    gSlotViewCenterPos[slot].y = sCamera.y;
}

void coop_views_shared(void) {
    if (!coop_campaign() || coop_rules.camera != COOP_CAMERA_SHARED) return;
    for (s32 i = 1; i < 2; i++) {
        gViewLeft[i] = gViewLeft[0];
        gViewTop[i] = gViewTop[0];
        gViewWidth[i] = gViewWidth[0];
        gViewHeight[i] = gViewHeight[0];
        gZoom[i] = gZoom[0];
        gHorizontalScrolls[i] = gHorizontalScrolls[0];
        gVerticalScrolls[i] = gVerticalScrolls[0];
    }
}
}
